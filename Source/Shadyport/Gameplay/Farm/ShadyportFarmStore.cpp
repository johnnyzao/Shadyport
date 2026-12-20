#include "ShadyportFarmStore.h"
#include "ShadyportFarmRules.h"
#include "ShadyportCity.h"
#include "ShadyportFieldGrid.h"
#include "Dom/JsonObject.h"
#include "HAL/CriticalSection.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonSerializer.h"
#include <type_traits>
#if __has_include("ShadyportProfile.h")
#include "ShadyportProfile.h"
#endif
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#else
#include <cstdio>
#endif

namespace ShadyportFarm
{
namespace
{
    constexpr int MaxBytes=16*1024*1024;
    constexpr Time MaxUtc=253402300799LL; // Last whole second supported by FDateTime.
    constexpr auto GuidFormat=EGuidFormats::DigitsWithHyphens;
    const TCHAR* LastWarning=TEXT("");

    bool Fail(const TCHAR* Message)
    {
        if (LastWarning!=Message) UE_LOG(LogTemp,Warning,TEXT("SHADYPORT_FARM %s"),Message);
        LastWarning=Message;
        return false;
    }

    bool Unavailable()
    {
        return Fail(TEXT("Farm save unavailable. Production suspended."));
    }

    FString ProbePath()
    {
        FString Probe;
#if !UE_BUILD_SHIPPING
        FParse::Value(FCommandLine::Get(),TEXT("ShadyportBayProbe="),Probe);
#endif
        return Probe;
    }

    FString SavePath(bool bVault)
    {
        const FString Probe=ProbePath();
        if (!Probe.IsEmpty()) return FPaths::ConvertRelativePathToFull(Probe+(bVault ? TEXT(".base") : TEXT(".farm.json")));
        return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/
            (bVault ? TEXT("SaveGames/Base-v1.txt") : TEXT("SaveGames/Farm-v1.json")));
    }

    // Same-directory replacement, like ShadyportPlayTime. Never delete the destination first.
    bool Replace(const FString& Path,const FString& Text)
    {
        const FString Temp=Path+TEXT(".farm-tmp");
        auto& Files=IFileManager::Get();
        if (!Files.MakeDirectory(*FPaths::GetPath(Path),true)) return false;
        if (FFileHelper::SaveStringToFile(Text,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        {
#if PLATFORM_WINDOWS
            if (::MoveFileExW(*Temp,*Path,MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
#else
            if (std::rename(TCHAR_TO_UTF8(*Temp),TCHAR_TO_UTF8(*Path))==0) return true;
#endif
        }
        Files.Delete(*Temp,false,true);
        return false;
    }

    // During the lobby rollout the header can precede the actual codec. A stub
    // encodes even a pristine profile as empty. Never fall back on a *load* error.
    bool UsesProfile()
    {
#if __has_include("ShadyportProfile.h")
        // The profile API currently has no way to confirm that its path is isolated.
        static const bool bReady=ProbePath().IsEmpty() && !ShadyportProfile::Encode(ShadyportProfile::Fresh()).IsEmpty();
        return bReady;
#else
        return false;
#endif
    }

    class FLocalWallet final : public Wallet
    {
        FString LastRead;
    public:
        bool Read(int& Credits) override
        {
#if __has_include("ShadyportProfile.h")
            if (UsesProfile())
            {
                const auto& Profile=ShadyportProfile::Local();
                LastRead=ShadyportProfile::Encode(Profile);
                Credits=Profile.Credits;
                return !LastRead.IsEmpty() && Credits>=0;
            }
#endif
            ShadyportCity::FBase Home;
            if (!Home.Load()) return false;
            LastRead=Home.Encode();
            Credits=Home.Credits;
            return true;
        }

        bool Debit(int Before,int After) override
        {
            if (After<0 || After>=Before || LastRead.IsEmpty()) return false;
#if __has_include("ShadyportProfile.h")
            if (UsesProfile())
            {
                auto& Profile=ShadyportProfile::Local();
                if (Profile.Credits!=Before || ShadyportProfile::Encode(Profile)!=LastRead) return false;
                Profile.Credits=After;
                if (ShadyportProfile::Save()) return true;
                Profile.Credits=Before;
                return false;
            }
#endif
            ShadyportCity::FBase Home;
            if (!Home.Load() || Home.Credits!=Before || Home.Encode()!=LastRead) return false;
            Home.Credits=After;
            // FBase::Save uses a move which can unlink the old vault before the rename.
            return Home.Check() && Replace(SavePath(true),Home.Encode());
        }
    };

    bool ParseId(const char* Text,FGuid& Out)
    {
        if (!Text) return false;
        for (int I=0;I<36;++I)
            if (Text[I]<=0 || static_cast<unsigned char>(Text[I])>127) return false;
        return !Text[36] && FGuid::ParseExact(ANSI_TO_TCHAR(Text),GuidFormat,Out) && Out.IsValid();
    }

    bool Add(Stock& Target,const Stock& From)
    {
        auto AddCount=[](int& N,int Delta)
        {
            if (N<0 || Delta<0 || N>MAX_int32-Delta) return false;
            N+=Delta;
            return true;
        };
        if (!AddCount(Target.Cuttings,From.Cuttings) || !AddCount(Target.Bags,From.Bags)) return false;
        for (int I=0;I<PartCount;++I)
            if (!AddCount(Target.Plans[I],From.Plans[I]) || !AddCount(Target.Cards[I],From.Cards[I]) ||
                !AddCount(Target.Parts[I],From.Parts[I])) return false;
        return true;
    }

    // Upper bounds only. Mounted pieces can come back without taking a loose item slot.
    bool ValidShipment(const Stock& Items,bool bOutbound,bool bAllowEmpty)
    {
        Stock Check{};
        if (!Add(Check,Items) || (bOutbound && Items.Cuttings)) return false;
        constexpr int Stack=ShadyportTrade::Stack(ShadyportTrade::Cocaine);
        const int64 BagSlots=(int64(Items.Bags)+Stack-1)/Stack;
        const auto Area=[](int Kind)
        {
            const ItemShape Shape=ShapeOf(Kind);
            return int64(Shape.Width)*Shape.Height;
        };
        // FitsPouch excludes cocaine. Every stack occupies a backpack cell in both directions.
        int64 Cells=Area(Cutting)*Items.Cuttings+BagSlots;
        int64 Loose=0;
        for (int I=0;I<PartCount;++I)
        {
            if (bOutbound && Items.Cards[I]) return false;
            Cells+=Area(Blueprint+I)*Items.Plans[I]+Area(Card+I)*Items.Cards[I];
            Loose+=Area(Attachment+I)*Items.Parts[I];
        }
        if (!bAllowEmpty && !Cells && !Loose) return false;
        constexpr int Capacity=ShadyportFieldGrid::Capacity;
        if (bOutbound) return Cells+Loose<=Capacity;
        // Even counting a weapon in every cell and both mounts, each has at most three parts.
        return Cells<=Capacity && Loose<=3*(Capacity-Cells+2);
    }

    struct FPurchase
    {
        int Before=0,After=0,Op=0,Index=0,Source=0;
        bool Active() const { return Before!=0; }
    };

    struct FSnapshot
    {
        State Farm{};
        FPurchase Pending{};
        FGuid Revision,Transit,Resolved;
        bool bAccepted=false;
        Stock InFlight{};
        TArray<FGuid> Receipts;
    };

    // A single field list for both directions. Each row has an exact length.
    struct FRows
    {
        TSharedPtr<FJsonObject> Root;
        bool bReading;
        const TArray<TSharedPtr<FJsonValue>>* Input=nullptr;
        TArray<TSharedPtr<FJsonValue>> Output;
        int32 Position=0;
        bool bOk=true;

        FRows(const TSharedPtr<FJsonObject>& Object,bool bLoad) : Root(Object),bReading(bLoad) {}

        template<class T> void Number(T& Value)
        {
            if (!bReading) Output.Add(MakeShared<FJsonValueNumber>(double(Value)));
            else
            {
                int64 N=0;
                if (!Input || !Input->IsValidIndex(Position) || !(*Input)[Position++]->TryGetNumber(N) ||
                    N<0 || N>(sizeof(T)>4 ? MaxUtc : MAX_int32)) bOk=false;
                else if constexpr (std::is_same_v<T,bool>) Value=N!=0;
                else Value=static_cast<T>(N);
            }
        }

        template<class T> void Numbers(T& Values) { for (auto& V : Values) Number(V); }

        void Id(FGuid& Value)
        {
            if (!bReading) Output.Add(MakeShared<FJsonValueString>(Value.ToString(GuidFormat)));
            else
            {
                FString Text;
                if (!Input || !Input->IsValidIndex(Position) || !(*Input)[Position++]->TryGetString(Text) ||
                    !FGuid::ParseExact(Text,GuidFormat,Value)) bOk=false;
            }
        }

        template<class F> void Row(const TCHAR* Name,F Fields)
        {
            if (!bOk) return;
            Position=0;
            if (bReading && !Root->TryGetArrayField(Name,Input)) { bOk=false; return; }
            Fields();
            if (bReading) bOk=bOk && Position==Input->Num();
            else { Root->SetArrayField(Name,Output); Output.Reset(); }
        }

        void Items(const TCHAR* Name,Stock& S)
        {
            Row(Name,[&]{ Number(S.Cuttings); Number(S.Bags); Numbers(S.Plans); Numbers(S.Cards); Numbers(S.Parts); });
        }

        bool Visit(FSnapshot& Data)
        {
            State& S=Data.Farm;
            FPurchase& P=Data.Pending;
            Row(TEXT("revision"),[&]{ Id(Data.Revision); });
            Row(TEXT("utc"),[&]{ Number(S.Now); Number(S.BagDue); Number(S.PartDue); });
            Row(TEXT("pots"),[&]{ for (auto& PotSlot:S.Pots)
                { Number(PotSlot.Harvests); Number(PotSlot.Ready); Number(PotSlot.Dry); } });
            Row(TEXT("production"),[&]{ Number(S.Leaves); Number(S.Bags); Number(S.Learned); });
            Row(TEXT("upgrades"),[&]{ Numbers(S.Upgrades); });
            Row(TEXT("locker"),[&]{ Numbers(S.Locker); });
            Row(TEXT("queue"),[&]{ Number(S.Queued); Numbers(S.Queue); });
            Items(TEXT("depot"),S.Depot);
            Items(TEXT("cargo"),S.Cargo);
            Row(TEXT("pending"),[&]{ Number(P.Before); Number(P.After); Number(P.Op); Number(P.Index); Number(P.Source); });
            Row(TEXT("departure"),[&]{ Id(Data.Transit); Id(Data.Resolved); Number(Data.bAccepted); });
            Items(TEXT("inFlight"),Data.InFlight);
            Row(TEXT("receipts"),[&]{
                if (bReading) Data.Receipts.SetNum(Input->Num());
                for (auto& Guid:Data.Receipts) Id(Guid);
            });
            return bOk;
        }
    };

    bool Encode(FSnapshot& Data,FString& Text)
    {
        FRows Rows{MakeShared<FJsonObject>(),false};
        Rows.Root->SetNumberField(TEXT("version"),1);
        if (!Rows.Visit(Data)) return false;
        auto Writer=TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Text);
        if (!FJsonSerializer::Serialize(Rows.Root.ToSharedRef(),Writer)) return false;
        const uint32 Crc=FCrc::StrCrc32(*Text);
        Text.LeftChopInline(1);
        Text+=FString::Printf(TEXT(",\"crc32\":%u}"),Crc);
        return Text.Len()<=MaxBytes;
    }

    bool Decode(const FString& Text,FSnapshot& Data)
    {
        TSharedPtr<FJsonObject> Root;
        if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Root) || !Root) return false;
        FRows Rows{Root,true};
        FString Canonical;
        if (!Rows.Visit(Data) || !Encode(Data,Canonical) || !Text.Equals(Canonical,ESearchCase::CaseSensitive)) return false;
        const State& S=Data.Farm;
        if (!Data.Revision.IsValid() || !Detail::ValidProduction(S) || S.Learned>=(1u<<PartCount)) return false;
        for (int I=0;I<S.Queued;++I) if (!(S.Learned&(1u<<S.Queue[I]))) return false;
        Stock Total{};
        if (!Add(Total,S.Depot) || !Add(Total,S.Cargo) || !Add(Total,Data.InFlight) ||
            !ValidShipment(S.Cargo,true,true)) return false;
        if (Data.Transit.IsValid())
        {
            if (!ValidCargo(Data.InFlight) || ValidCargo(S.Cargo) || Data.Pending.Active()) return false;
        }
        else if (ValidCargo(Data.InFlight) || !ValidShipment(Data.InFlight,true,true)) return false;
        const FPurchase& P=Data.Pending;
        if (P.Active())
        {
            if (P.After>=P.Before || P.Source<1 || P.Source>3 ||
                (P.Op!=int(Action::Upgrade) && P.Op!=int(Action::Craft))) return false;
        }
        else if (P.After || P.Op || P.Index || P.Source) return false;
        for (const FGuid& Guid:Data.Receipts) if (!Guid.IsValid()) return false;
        return true;
    }

    FString LockName(const FString& Path)
    {
        return FString::Printf(TEXT("ShadyportFarm_%08x"),FCrc::StrCrc32(*Path.ToLower()));
    }

    bool ReadFileText(const FString& Path,FString& Text)
    {
        const int64 Size=IFileManager::Get().FileSize(*Path);
        return Size>0 && Size<=MaxBytes && FFileHelper::LoadFileToString(Text,*Path) && Text.Len()==Size;
    }

    bool NoSave(const FString& Path)
    {
        auto& Files=IFileManager::Get();
        return !Files.FileExists(*Path) && !Files.FileExists(*(Path+TEXT(".bak"))) &&
            !Files.FileExists(*(Path+TEXT(".prev")));
    }

    class FFarmStore final : public Store
    {
        Wallet& Account;
        const FString Path,Mutex;
        FSnapshot Current;
        FString LastSaved;
        Time Checkpoint=0;
        bool bStale=false;
        // A second process may only recover an unacknowledged departure after
        // its owner exits, or after Resolve has durably consumed/cancelled it.
        TUniquePtr<FSystemWideCriticalSection> DepartureLock;

        int Source() const
        {
            if (&Account!=&LocalWallet()) return 3;
            return UsesProfile() ? 2 : 1;
        }

        bool Unchanged() const
        {
            FString Disk;
            return LastSaved.IsEmpty() ? NoSave(Path) :
                ReadFileText(Path,Disk) && LastSaved.Equals(Disk,ESearchCase::CaseSensitive);
        }

        bool Save(FSnapshot& Next)
        {
            if (!Unchanged())
            {
                bStale=true;
                return Fail(TEXT("Farm save changed in another window. Restart to reload."));
            }
            Next.Revision=FGuid::NewGuid();
            FString Text;
            if (!Encode(Next,Text)) return Unavailable();
            // .prev is for inspection only. A stale copy MUST NOT be replayed
            // after a receipt, accepted departure or completed wallet debit.
            const FString Backup=Path+TEXT(".bak");
            if (!LastSaved.IsEmpty() && !Replace(Path+TEXT(".prev"),LastSaved)) return Unavailable();
            if (!IFileManager::Get().Delete(*Backup,false) || !Replace(Path,Text)) return Unavailable();
            LastSaved=MoveTemp(Text);
            Current=MoveTemp(Next);
            Checkpoint=Current.Farm.Now;
            // Failure here cannot turn an already committed action into a retry.
            if (!Replace(Backup,LastSaved))
                UE_LOG(LogTemp,Warning,TEXT("SHADYPORT_FARM backup unavailable"));
            return true;
        }

        bool Load(Time Now)
        {
            if (!LastSaved.IsEmpty()) return true;
            FSnapshot Loaded;
            if (NoSave(Path))
            {
                Loaded.Farm.Now=Now;
                Loaded.Farm.Depot.Cuttings=Rules.InitialCuttings;
                return Save(Loaded);
            }
            FString Text;
            if (!ReadFileText(Path,Text) || !Decode(Text,Loaded))
            {
                Loaded={};
                Text.Reset();
                if (!ReadFileText(Path+TEXT(".bak"),Text) || !Decode(Text,Loaded) || !Replace(Path,Text))
                    return Unavailable();
                UE_LOG(LogTemp,Warning,TEXT("SHADYPORT_FARM restored committed backup"));
            }
            Current=MoveTemp(Loaded);
            LastSaved=MoveTemp(Text);
            Checkpoint=Current.Farm.Now;
            return true;
        }

        bool Recover()
        {
            if (Current.Transit.IsValid() && !DepartureLock)
            {
                FSnapshot Next=Current;
                if (!FinishTrip(Next,false) || !Save(Next)) return false;
            }
            const FPurchase P=Current.Pending;
            if (!P.Active()) return true;
            int Credits=0;
            if (P.Source!=Source() || P.After>=P.Before || !Account.Read(Credits) ||
                (Credits!=P.Before && Credits!=P.After))
                return Fail(TEXT("Farm purchase pending. Check the vault balance."));
            FSnapshot Next=Current;
            if (Credits==P.After)
            {
                // Replay at the recorded instant BEFORE catching up offline time.
                int PriceCheck=P.Before;
                if (!Apply(Next.Farm,{Action(P.Op),P.Index},PriceCheck) || PriceCheck!=P.After)
                    return Unavailable();
            }
            Next.Pending={};
            return Save(Next);
        }

        bool FinishTrip(FSnapshot& Next,bool Accepted)
        {
            if (!Accepted && !Add(Next.Farm.Depot,Next.InFlight)) return Unavailable();
            Next.Resolved=Next.Transit;
            Next.bAccepted=Accepted;
            Next.Transit.Invalidate();
            Next.InFlight={};
            return true;
        }

    public:
        FFarmStore(Wallet& InAccount,const FString& File)
            : Account(InAccount),Path(File),Mutex(LockName(File)) {}

        const State& View() const override { return Current.Farm; }

        bool Open(Time Now,Report& Summary) override
        {
            Summary={};
            if (bStale || Now<0 || Now>MaxUtc-Rules.CraftSeconds) return false;
            const FSystemWideCriticalSection Guard(Mutex,FTimespan::FromMilliseconds(100));
            if (!Guard.IsValid() || IsRunningDedicatedServer()) return Unavailable();
            if (!Load(Now) || !Recover()) return false;
            State Advanced=Current.Farm;
            const Report Changes=Advance(Advanced,Now);
            // Deadlines are absolute. No need for synchronous I/O on every UI tick.
            if (Now<Current.Farm.Now || Changes.Leaves || Changes.Bags || Changes.Parts ||
                (Now-Checkpoint>=60 && Now!=Current.Farm.Now))
            {
                FSnapshot Next=Current;
                Next.Farm=Advanced;
                if (!Save(Next)) return false;
            }
            else Current.Farm=Advanced;
            Summary=Changes;
            LastWarning=TEXT("");
            return true;
        }

        bool Execute(Time Now,Command Cmd,Wallet& Funds) override
        {
            if (&Funds!=&Account || DepartureLock) return false;
            Report Ignored;
            if (!Open(Now,Ignored)) return false;
            const FSystemWideCriticalSection Guard(Mutex,FTimespan::FromMilliseconds(100));
            if (!Guard.IsValid()) return Unavailable();
            int Before=0;
            if ((Cmd.Op==Action::Upgrade || Cmd.Op==Action::Craft) && !Funds.Read(Before))
                return Fail(TEXT("Farm purchase pending. Check the vault balance."));
            int After=Before;
            FSnapshot Next=Current;
            if (!Apply(Next.Farm,Cmd,After) || !ValidShipment(Next.Farm.Cargo,true,true)) return false;
            if (Before==After) return Save(Next);
            if (After<0 || After>Before) return false;
            FSnapshot Journal=Current;
            Journal.Pending={Before,After,int(Cmd.Op),Cmd.Index,Source()};
            if (!Save(Journal)) return false;
            if (!Funds.Debit(Before,After))
            {
                // Debit returning false guarantees that it did not commit.
                FSnapshot Cancel=Current;
                Cancel.Pending={};
                if (!Save(Cancel)) return false;
                return Fail(TEXT("Could not save the purchase."));
            }
            return Save(Next);
        }

        bool Receive(const Receipt& Incoming) override
        {
            FGuid Id;
            if (bStale || !ParseId(Incoming.Id,Id) || !ValidShipment(Incoming.Items,false,false) || DepartureLock) return false;
            const FSystemWideCriticalSection Guard(Mutex,FTimespan::FromMilliseconds(100));
            if (!Guard.IsValid() || IsRunningDedicatedServer()) return Unavailable();
            if (!Load(FDateTime::UtcNow().ToUnixTimestamp()) || !Recover()) return false;
            if (Current.Receipts.Contains(Id)) return Unchanged();
            FSnapshot Next=Current;
            if (!Add(Next.Farm.Depot,Incoming.Items)) return false;
            Stock Check=Next.Farm.Depot;
            if (!Add(Check,Next.Farm.Cargo)) return false;
            Next.Receipts.Add(Id);
            return Save(Next);
        }

        bool Depart(Receipt& Out) override
        {
            Out={};
            if (bStale || DepartureLock || !ValidCargo(Current.Farm.Cargo) || Current.Pending.Active()) return false;
            auto Guard=MakeUnique<FSystemWideCriticalSection>(Mutex,FTimespan::FromMilliseconds(100));
            if (!Guard->IsValid()) return Unavailable();
            FSnapshot Next=Current;
            Next.Transit=FGuid::NewGuid();
            Next.InFlight=Next.Farm.Cargo;
            Next.Farm.Cargo={};
            if (!Save(Next)) return false;
            DepartureLock=MoveTemp(Guard);
            Out.Items=Current.InFlight;
            const FString Id=Current.Transit.ToString(GuidFormat);
            for (int I=0;I<36;++I) Out.Id[I]=char(Id[I]);
            return true;
        }

        bool Resolve(const char* Text,bool Accepted) override
        {
            FGuid Id;
            if (!ParseId(Text,Id)) return false;
            if (Id==Current.Resolved) return Accepted==Current.bAccepted;
            if (!DepartureLock || Id!=Current.Transit) return false;
            FSnapshot Next=Current;
            if (!FinishTrip(Next,Accepted) || !Save(Next)) return false;
            DepartureLock.Reset();
            return true;
        }
    };
}

bool ValidCargo(const Stock& Items)
{
    return ValidShipment(Items,true,false);
}

Wallet& LocalWallet()
{
    static FLocalWallet Instance;
    return Instance;
}

Store& GetStore(Wallet& Account)
{
    static FFarmStore Instance(Account,SavePath(false));
    return Instance;
}

const TCHAR* StoreWarning() { return LastWarning; }

bool WithVaultWrite(TFunctionRef<bool()> Write)
{
    const FString Path=SavePath(false);
    const FSystemWideCriticalSection Guard(LockName(Path),FTimespan::FromMilliseconds(100));
    if (!Guard.IsValid()) return false;
    if (!NoSave(Path))
    {
        FSnapshot Saved;
        FString Text;
        if (!ReadFileText(Path,Text) || !Decode(Text,Saved) || Saved.Pending.Active() ||
            Saved.Transit.IsValid()) return false;
    }
    return Write();
}
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadyportFarmStorageTest,"Shadyport.Farm.Storage",
    EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FShadyportFarmStorageTest::RunTest(const FString& Parameters)
{
    using namespace ShadyportFarm;
    FString Project=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
    FPaths::NormalizeDirectoryName(Project);
    const int32 Copy=Project.Find(TEXT("/output/copias/"));
    if (Copy!=INDEX_NONE) Project.LeftInline(Copy);
    const FString Folder=Project/TEXT("output/farm-1219")/FGuid::NewGuid().ToString();
    const FString File=Folder/TEXT("Farm-v1.json");
    const TCHAR* PreviousWarning=LastWarning;
    ON_SCOPE_EXIT
    {
        LastWarning=PreviousWarning;
        auto& Files=IFileManager::Get();
        Files.Delete(*File);
        Files.Delete(*(File+TEXT(".bak")));
        Files.Delete(*(File+TEXT(".prev")));
        Files.DeleteDirectory(*Folder,false,false);
    };

    struct FAccount final : Wallet
    {
        int BalanceNow=Rules.UpgradeCost[0]+Rules.CraftCost;
        int Debits=0;
        bool Read(int& Out) override { Out=BalanceNow; return true; }
        bool Debit(int Before,int After) override
        {
            if (BalanceNow!=Before) return false;
            BalanceNow=After;
            ++Debits;
            return true;
        }
    } Account;
    constexpr ShadyportFarm::Time Start=1800000000;
    ShadyportFarm::Report Summary{};
    FFarmStore Original(Account,File),OtherWindow(Account,File);
    if (!TestTrue(TEXT("Create and open"),Original.Open(Start,Summary) && OtherWindow.Open(Start,Summary)))
        return false;
    TestTrue(TEXT("Plant once"),Original.Execute(Start,{Action::Plant,0},Account));
    TestFalse(TEXT("Refuse stale write"),OtherWindow.Execute(Start,{Action::Plant,1},Account));
    TestTrue(TEXT("Debit once"),Original.Execute(Start,{Action::Upgrade,0},Account));

    // The revision immediately preceding commit is the actual on-disk intent.
    // Boot it once on each side of the debit and once at an unrelated balance.
    FString Intent;
    if (!TestTrue(TEXT("Read journal"),ReadFileText(File+TEXT(".prev"),Intent))) return false;
    const int Paid=Account.BalanceNow;
    Account.BalanceNow=Paid+1;
    FFarmStore Uncertain(Account,File);
    if (!Replace(File,Intent)) return false;
    TestFalse(TEXT("Refuse ambiguous balances"),Uncertain.Open(Start,Summary));
    Account.BalanceNow=Paid+Rules.UpgradeCost[0];
    FFarmStore Cancelled(Account,File);
    TestTrue(TEXT("Cancel unpaid purchase"),Cancelled.Open(Start,Summary) && !Cancelled.View().Upgrades[0]);
    Account.BalanceNow=Paid;
    if (!Replace(File,Intent)) return false;
    FFarmStore Recovered(Account,File);
    TestTrue(TEXT("Recover paid upgrade"),Recovered.Open(Start,Summary) && Recovered.View().Upgrades[0]==1 &&
        Recovered.View().Depot.Cuttings==0 && Account.Debits==1);
    Receipt Supply{"10000000-0000-4000-8000-000000000009",{}};
    TestFalse(TEXT("Reject empty receipt"),Recovered.Receive(Supply));
    Supply.Items.Bags=-1;
    TestFalse(TEXT("Reject negative bag count"),Recovered.Receive(Supply));
    constexpr int BagStack=ShadyportTrade::Stack(ShadyportTrade::Cocaine);
    constexpr int MaxBags=ShadyportFieldGrid::Capacity*BagStack;
    Supply.Items.Bags=MaxBags+1;
    TestFalse(TEXT("Reject an extra stack on return"),Recovered.Receive(Supply));
    TestFalse(TEXT("Reject an extra stack on departure"),ValidCargo(Supply.Items));
    Supply.Items.Bags=MaxBags;
    TestTrue(TEXT("Full backpack in either direction"),ValidShipment(Supply.Items,false,false) && ValidCargo(Supply.Items));
    Supply.Items.Cards[0]=1;
    Supply.Items.Bags=MaxBags-BagStack+1;
    TestFalse(TEXT("Partial stack leaves no room for a card"),Recovered.Receive(Supply));
    Supply.Items.Cards[0]=0;
    Supply.Items.Bags=1;
    TestTrue(TEXT("Accept bag-only receipt once"),Recovered.Receive(Supply) && Recovered.Receive(Supply) &&
        Recovered.View().Depot.Bags==1);
    Receipt BagTrip{};
    TestTrue(TEXT("Pack only the received bag"),Recovered.Execute(Start,{Action::Pack,0},Account) &&
        Recovered.View().Cargo.Bags==1 && !Recovered.View().Depot.Bags);
    TestTrue(TEXT("Refund rejected bag trip once"),Recovered.Depart(BagTrip) && BagTrip.Items.Bags==1 &&
        Recovered.Resolve(BagTrip.Id,false) && Recovered.Resolve(BagTrip.Id,false) &&
        Recovered.View().Depot.Bags==1 && !Recovered.View().Cargo.Bags);
    Receipt Dock{"10000000-0000-4000-8000-00000000000a",{}};
    Dock.Items.Bags=1;
    Dock.Items.Cards[0]=1;
    TestTrue(TEXT("Accept receipt"),Recovered.Receive(Dock));
    Dock.Id[35]='A';
    if (!Replace(File,TEXT("{"))) return false;
    FFarmStore Restored(Account,File);
    TestTrue(TEXT("Restore and deduplicate"),Restored.Open(Start,Summary) && Restored.Receive(Supply) && Restored.Receive(Dock) &&
        Restored.View().Depot.Bags==2 && Restored.View().Depot.Cards[0]==1);
    TestTrue(TEXT("Learn and order"),Restored.Execute(Start,{Action::Learn,0},Account) &&
        Restored.Execute(Start,{Action::Craft,0},Account));
    FString CraftIntent;
    if (!ReadFileText(File+TEXT(".prev"),CraftIntent) || !Replace(File,CraftIntent)) return false;
    {
        FFarmStore Offline(Account,File);
        if (!TestTrue(TEXT("Recover before advancing"),Offline.Open(Start+Rules.CraftSeconds,Summary) &&
            Offline.View().Locker[0]==1 && Account.Debits==2 && Account.BalanceNow==0)) return false;
        Receipt Trip{};
        TestTrue(TEXT("Disconnect before acceptance"),Offline.Execute(Start+Rules.CraftSeconds,
            {Action::Pack,0},Account) && Offline.Depart(Trip));
    }
    FFarmStore Returned(Account,File);
    Receipt Trip{};
    TestTrue(TEXT("Refund once on restart"),Returned.Open(Start,Summary) &&
        Returned.View().Depot.Bags==2 && !Returned.View().Cargo.Bags);
    TestTrue(TEXT("Confirm departure once"),Returned.Execute(Start,{Action::Pack,0},Account) &&
        Returned.Depart(Trip) && Returned.Resolve(Trip.Id,true) && Returned.Resolve(Trip.Id,true) &&
        !Returned.Resolve(Trip.Id,false));
    if (!Replace(File,TEXT("{}"))) return false;
    FFarmStore Accepted(Account,File);
    TestTrue(TEXT("No refund from stale backup"),Accepted.Open(Start,Summary) &&
        Accepted.View().Depot.Bags==1 && !Accepted.View().Cargo.Bags);
    if (!Replace(File,TEXT("broken")) || !Replace(File+TEXT(".bak"),TEXT("broken"))) return false;
    FFarmStore Broken(Account,File);
    FString Untouched;
    TestTrue(TEXT("Suspend without replacing damage"),!Broken.Open(Start,Summary) &&
        ReadFileText(File,Untouched) && Untouched==TEXT("broken"));
    return !HasAnyErrors();
}
#endif
