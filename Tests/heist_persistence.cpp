// Standalone C++20. Run in an empty test directory under output/.
#include "../Source/Shadyport/Gameplay/ShadyportVault.h"
#include "../Source/Shadyport/Gameplay/ShadyportTradeRules.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <optional>
#if defined(_WIN32)
#include <windows.h>
#endif

using namespace ShadyportVault;
using Text=std::string;
using Visit=TJournal<Text>;
using Receipt=TRecord<Text>;
const Text Old="1200,1,0,0";
const Text Bought="0,1,0,0,2,1,0,0,0";
const Text Sale="1650,1,0,0";
const Text FirstNight="2150,1,0,0,0,0,0,0,0,0,3";
const Text Redeemed="2150,1,0,0";

// Inject faults at the same boundaries as FShadyportVaultSession.
struct Storage
{
    Text Profile=Old;
    int Revision=1,Writes=0;
    std::optional<Receipt> Record;
    bool Readable=true,Writable=true,CanStage=true,CanClear=true,Valid=true;
    bool Read(Text& Data,Text& Stamp)
    {
        Data=Profile;
        Stamp=std::to_string(Revision);
        return Readable;
    }
    bool LoadRecord(Receipt& R,bool& Found)
    {
        Found=Record.has_value();
        if (Found) R=*Record;
        return Valid;
    }
    bool Stage(Receipt R)
    {
        if (!CanStage) return false;
        Record=R;
        return true;
    }
    bool AddsReward(const Text& Before,const Text& After)
    {
        return Before==Sale && After==FirstNight;
    }
    bool Clear()
    {
        if (!CanClear) return false;
        Record.reset();
        return true;
    }
    bool Replace(const Text& Next)
    {
        if (!Writable) return false;
        ++Writes;
        ++Revision;
        Profile=Next;
        return true;
    }
};

static void Reservations()
{
    Storage S;
    S.Profile=FirstNight;
    Visit A,B;
    assert(A.Open(S) && B.Open(S)); // both saw the same three picks before a write
    assert(A.Apply(S,Redeemed,Reserve));
    assert(!B.Apply(S,Redeemed,Reserve) && B.Rejected && S.Writes==1);
    assert(!Visit{}.Open(S)); // debit confirmed, delivery still unknown
    assert(A.Apply(S,Redeemed,Delivered) && !S.Record && S.Writes==1);
    assert(!A.Apply(S,Redeemed,Reserve) && !S.Record && S.Writes==1);
    assert(!B.Apply(S,FirstNight,-2) && !S.Record);
    Visit New;
    assert(New.Open(S) && New.Current==Redeemed);
    assert(!New.Apply(S,FirstNight,Delivered)); // unsolicited refund

    Storage Full;
    Full.Profile=FirstNight;
    Visit Refund;
    assert(Refund.Open(Full) && Refund.Apply(Full,Redeemed,Reserve));
    Full.Writable=false;
    assert(!Refund.Apply(Full,FirstNight,Delivered));
    Full.Writable=true;
    assert(Visit{}.Open(Full) && Full.Profile==FirstNight && Full.Writes==2);
    assert(Visit{}.Open(Full) && Full.Writes==2);

    Storage Failed;
    Failed.Profile=FirstNight;
    Visit Debiting;
    Failed.Writable=false;
    assert(Debiting.Open(Failed) && !Debiting.Apply(Failed,Redeemed,Reserve));
    Failed.Writable=true;
    assert(Visit{}.Open(Failed) && Failed.Profile==FirstNight && !Failed.Record && !Failed.Writes);
}

static void Sales()
{
    Storage S;
    Visit V;
    assert(V.Open(S) && V.Apply(S,Sale,Quote) && S.Profile==Old && S.Writes==0);
    assert(!Visit{}.Open(S)); // no speculative payment after a lost reply
    assert(V.Apply(S,Old,Cancel) && !S.Record && !S.Writes);
    assert(V.Apply(S,Sale,Quote));
    S.Writable=false;
    assert(!V.Apply(S,FirstNight,-2) && V.Rejected);
    assert(S.Record && S.Record->Before==Old && S.Record->After==FirstNight);
    S.Writable=true;
    assert(!V.Apply(S,FirstNight,0) && !S.Writes); // queued sale, same cumulative reward
    assert(!V.Apply(S,Bought,-2) && S.Record->After==FirstNight); // a rejected purchase cannot consume it
    Visit Retry;
    assert(Retry.Open(S) && Retry.Current==FirstNight && !S.Record && S.Writes==1);
    assert(Visit{}.Open(S) && S.Writes==1);

    Storage Queued;
    Visit Two;
    Queued.Writable=false;
    assert(Two.Open(Queued) && !Two.Apply(Queued,Sale,0));
    assert(!Two.Apply(Queued,FirstNight,-2) && Queued.Record->After==FirstNight);
    Queued.Writable=true;
    assert(Visit{}.Open(Queued) && Queued.Profile==FirstNight && Queued.Writes==1);

    Storage Paid;
    Visit Confirm;
    assert(Confirm.Open(Paid));
    Paid.CanClear=false;
    assert(!Confirm.Apply(Paid,Sale,0) && Paid.Profile==Sale && Paid.Record);
    Paid.CanClear=true;
    assert(Visit{}.Open(Paid) && !Paid.Record && Paid.Writes==1);

    Storage Failed;
    Failed.CanStage=false;
    Visit Declined;
    assert(Declined.Open(Failed) && !Declined.Apply(Failed,Sale,Quote));
    assert(!Failed.Record && !Failed.Writes && Declined.Rejected);

    Storage Corrupt;
    Visit ReadError;
    assert(ReadError.Open(Corrupt));
    Corrupt.Readable=false;
    assert(!ReadError.Apply(Corrupt,Sale,0) && Corrupt.Record && !Corrupt.Writes);
    Corrupt.Readable=true;
    assert(Visit{}.Open(Corrupt) && Corrupt.Profile==Sale && Corrupt.Writes==1);
}

static void Divergence()
{
    for (bool ABA : {false,true})
    {
        Storage S;
        Visit V;
        assert(V.Open(S));
        S.Profile=ABA ? Old : Bought;
        ++S.Revision;
        assert(!V.Apply(S,FirstNight,-2) && !S.Writes && S.Record->Kind==EKind::Conflict);
        assert(!Visit{}.Open(S) && S.Record && !S.Writes);
    }
    Storage S;
    Visit V;
    assert(V.Open(S));
    S.Writable=false;
    assert(!V.Apply(S,Sale,0));
    S.Writable=true;
    ++S.Revision;
    S.Profile=Bought;
    assert(!Visit{}.Open(S) && S.Profile==Bought && !S.Writes && S.Record);
    S.Valid=false;
    assert(!Visit{}.Open(S) && !S.Writes);
    S.Readable=false;
    assert(!Visit{}.Open(S) && !S.Writes);
}

static void Legacy()
{
    ShadyportTrade::Kit K;
    K.Credits=1200;
    assert(ShadyportTrade::Order(K,ShadyportTrade::Duffel1,0)==ShadyportTrade::Ok);
    assert(K.Credits==0 && K.Pack==1 && K.Owned==2);
    Storage S;
    Visit V;
    assert(V.Open(S) && V.Apply(S,Bought,-2) && !S.Record && S.Profile==Bought);
    const Text Cash="0,1,0,0,2,1,0,0,0,300";
    assert(V.Apply(S,Cash,-2) && S.Profile==Cash);
    assert(V.Apply(S,Cash,-2) && S.Writes==2);
}

#if defined(_WIN32)
// Separate OS handles, as opened by the Windows platform file backend. Check
// real sharing violations and atomic replacement without touching a game save.
static void WindowsFiles()
{
    const auto Name=L"heist_persistence.test";
    const auto Temp=L"heist_persistence.new";
    const auto Lock=L"heist_persistence.lock";
    assert(!std::filesystem::exists(Name) && !std::filesystem::exists(Temp) && !std::filesystem::exists(Lock));
    auto Open=[&]{return CreateFileW(Lock,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);};
    HANDLE A=Open();
    assert(A!=INVALID_HANDLE_VALUE && Open()==INVALID_HANDLE_VALUE && GetLastError()==ERROR_SHARING_VIOLATION);
    assert(CloseHandle(A));
    HANDLE B=Open();
    assert(B!=INVALID_HANDLE_VALUE && CloseHandle(B));
    std::ofstream(Name)<<Old;
    std::ofstream(Temp)<<Sale;
    HANDLE Reader=CreateFileW(Name,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    assert(Reader!=INVALID_HANDLE_VALUE);
    constexpr DWORD Flags=MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH;
    assert(!MoveFileExW(Temp,Name,Flags));
    Text Data;
    std::ifstream(Name)>>Data;
    assert(Data==Old && CloseHandle(Reader) && MoveFileExW(Temp,Name,Flags));
    std::ifstream(Name)>>Data;
    assert(Data==Sale && DeleteFileW(Name) && DeleteFileW(Lock));
    std::puts("PASS Windows exclusive handles and failed/successful replacement");
}
#endif

int main()
{
    Reservations();
    Sales();
    Divergence();
    Legacy();
    std::puts("PASS journal, recovery, picks, sale, conflict, ABA, legacy trade");
#if defined(_WIN32)
    WindowsFiles();
#endif
}
