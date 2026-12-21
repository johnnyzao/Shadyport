#include "ShadyportGuild.h"
#include "ShadyportBooking.h"
#include "Misc/Base64.h"
#include "HAL/FileManager.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <dpapi.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif
#include "ShadyportNametags.h"

#include "Dom/JsonObject.h"
#include "GenericPlatform/GenericPlatformHttp.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/NetworkVersion.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{

    constexpr TCHAR DefaultUrl[]=TEXT("http://127.0.0.1:8787");

    FString Field(const TSharedPtr<FJsonObject>& Json,const TCHAR* Name)
    {
        FString Value;
        if (Json.IsValid()) Json->TryGetStringField(Name,Value);
        return Value;
    }
    FString GuildFailure(const TSharedPtr<FJsonObject>& Json,int32 Status)
    {
        const FString Id=Field(Json,TEXT("code"));
        if (Id==TEXT("guild_full")) return TEXT("This guild is full.");
        if (Id==TEXT("squad_full")) return TEXT("The squad is full.");
        if (Id==TEXT("tag_taken")) return TEXT("That tag is taken. Choose another.");
        if (Id==TEXT("player_unavailable")) return TEXT("That player is unavailable.");
        if (Id==TEXT("rate_limit")) return TEXT("Too many requests. Wait a moment and try again.");
        if (Id==TEXT("invite_cooldown")) return TEXT("An invitation is already pending or was recently declined.");
        if (Id==TEXT("invite_expired")) return TEXT("This invite has expired.");
        if (Id==TEXT("request_expired")) return TEXT("This request has expired.");
        if (Id==TEXT("invalid_recovery")) return TEXT("Invalid recovery code.");
        if (Id==TEXT("has_guild")) return TEXT("That player already belongs to a guild.");
        if (Id==TEXT("has_squad")) return TEXT("That player is already in a squad.");
        if (Id==TEXT("wrong_profile")) return TEXT("Choose a squad with the same profile.");
        if (Id==TEXT("no_launch")) return TEXT("The squad leader must start a new visit.");
        if (Id==TEXT("request_limit")) return TEXT("You have too many pending requests or the guild has changed.");
        if (Id==TEXT("identity_unknown")) return TEXT("Restore your Shadyport identity.");
        if (Id==TEXT("invalid_emblem")) return TEXT("Invalid emblem.");
        if (Id==TEXT("name_taken")) return TEXT("That name is taken. Choose another.");
        if (Id==TEXT("guild_missing")) return TEXT("That guild no longer exists.");
        if (Id==TEXT("squad_missing")) return TEXT("That squad no longer exists.");
        if (Status==403) return TEXT("You do not have permission for this action.");
        if (Status==401) return TEXT("Restore your Shadyport identity.");
        return TEXT("The guild service refused the request.");
    }
    // Ids from the service are lowercase letters and digits. Anything else is refused before it reaches a URL.
    bool SafeId(const FString& Id)
    {
        if (Id.IsEmpty() || Id.Len()>24) return false;
        for (TCHAR C : Id) if (!FChar::IsDigit(C) && !(C>='a' && C<='z')) return false;
        return true;
    }
}

FString UShadyportGuild::IdentityFile()
{
#if !UE_BUILD_SHIPPING
    FString Slot;
    if (FParse::Value(FCommandLine::Get(),TEXT("GuildTestSlot="),Slot) && SafeId(Slot))
        return FPaths::Combine(FPaths::ProjectDir(),TEXT("output"),Slot,TEXT("Guild.json"));
#endif
    return FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Shadyport"),TEXT("Guild.json"));
}

void UShadyportGuild::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Url=DefaultUrl;
    Load();
    FString Override;
    if (FParse::Value(FCommandLine::Get(),TEXT("ShadyportGuild="),Override) && Override!=Url)
    {
        Url=Override;
        PlayerId.Reset(); Secret.Reset(); PublicKey.Reset(); Recent.Reset(); Tag.Reset();
    }
    if (Registered()) Save();
    SocialTicker=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this,&UShadyportGuild::SocialTick),.5f);
}

void UShadyportGuild::Load()
{
    FString Text;
    if (!FFileHelper::LoadFileToString(Text,*IdentityFile())) return;
    TSharedPtr<FJsonObject> Json;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Json) || !Json.IsValid()) return;
    if (const FString Saved=Field(Json,TEXT("url")); !Saved.IsEmpty()) Url=Saved;
    PlayerId=Field(Json,TEXT("id"));
    Alias=Field(Json,TEXT("alias"));
    Tag=Field(Json,TEXT("tag"));
    Secret=Field(Json,TEXT("secret"));
#if PLATFORM_WINDOWS
    const FString Wrapped=Field(Json,TEXT("protected"));
    if (!Wrapped.IsEmpty())
    {
        TArray<uint8> Encoded;
        if (!FBase64::Decode(Wrapped,Encoded)) return;
        DATA_BLOB Input{DWORD(Encoded.Num()),Encoded.GetData()},Output{};
        if (!CryptUnprotectData(&Input,nullptr,nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&Output)) return;
        Secret=FString(FUTF8ToTCHAR(reinterpret_cast<const ANSICHAR*>(Output.pbData),Output.cbData));
        SecureZeroMemory(Output.pbData,Output.cbData);
        LocalFree(Output.pbData);
    }
#endif
    PublicKey=Field(Json,TEXT("key"));
    Json->TryGetNumberField(TEXT("availability"),Availability);
    const TArray<TSharedPtr<FJsonValue>>* Items=nullptr;
    if (Json->TryGetArrayField(TEXT("recent"),Items))
        for (const auto& Item:*Items)
        {
            const auto M=Item->AsObject();
            if (!M || Recent.Num()>=50) break;
            ShadyportGuild::FSocial R;
            R.Id=R.Player=Field(M,TEXT("id")); R.Name=Field(M,TEXT("name")); R.Tag=Field(M,TEXT("tag"));
            M->TryGetNumberField(TEXT("seen"),R.Seen);
            if (SafeId(R.Id) && R.Seen>FDateTime::UtcNow().ToUnixTimestamp()-604800) Recent.Add(R);
        }
}

void UShadyportGuild::Save() const
{
    const auto Json=MakeShared<FJsonObject>();
    Json->SetStringField(TEXT("url"),Url);
    Json->SetStringField(TEXT("id"),PlayerId);
    Json->SetStringField(TEXT("alias"),Alias);
    Json->SetStringField(TEXT("tag"),Tag);
#if PLATFORM_WINDOWS
    if (!Secret.IsEmpty())
    {
        FTCHARToUTF8 Bytes(*Secret);
        DATA_BLOB Input{DWORD(Bytes.Length()),reinterpret_cast<BYTE*>(const_cast<ANSICHAR*>(Bytes.Get()))},Output{};
        if (!CryptProtectData(&Input,L"Shadyport",nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&Output)) return;
        Json->SetStringField(TEXT("protected"),FBase64::Encode(Output.pbData,Output.cbData));
        LocalFree(Output.pbData);
    }
#else
    Json->SetStringField(TEXT("secret"),Secret);
#endif
    Json->SetStringField(TEXT("key"),PublicKey);
    Json->SetNumberField(TEXT("availability"),Availability);
    TArray<TSharedPtr<FJsonValue>> Items;
    for (const auto& R:Recent)
    {
        auto M=MakeShared<FJsonObject>();
        M->SetStringField(TEXT("id"),R.Id); M->SetStringField(TEXT("name"),R.Name);
        M->SetStringField(TEXT("tag"),R.Tag); M->SetNumberField(TEXT("seen"),R.Seen);
        Items.Add(MakeShared<FJsonValueObject>(M));
    }
    Json->SetArrayField(TEXT("recent"),Items);
    FString Text;
    FJsonSerializer::Serialize(Json,TJsonWriterFactory<>::Create(&Text));
    const FString Path=IdentityFile();
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);
    if (FFileHelper::SaveStringToFile(Text,*(Path+TEXT(".tmp")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        IFileManager::Get().Move(*Path,*(Path+TEXT(".tmp")),true);
}

void UShadyportGuild::SetUrl(const FString& Next)
{
    FString Clean=Next.TrimStartAndEnd();
    while (Clean.EndsWith(TEXT("/"))) Clean.LeftChopInline(1);
    if (Clean.IsEmpty()) return;
    if (!Clean.StartsWith(TEXT("http://")) && !Clean.StartsWith(TEXT("https://"))) Clean=TEXT("http://")+Clean;
    if (Clean==Url) return;
    // Another service does not know this identity. Keep the alias to register again there.
    Url=Clean;
    bHeartbeat=false; bBusy=false; Retry=0; bRefreshPending=true;
    PlayerId.Reset();
    Tag.Reset();
    Secret.Reset();
    PublicKey.Reset();
    bSigningIn=false; PendingNews.Reset(); SeenNews.Reset();
    State={}; Recent.Reset(); Recovery.Reset(); LastRevision.Reset(); NextBeat=0;
    bReached=false;
    ++Revision;
    Save();
}

void UShadyportGuild::Send(const FString& Verb,const FString& Path,const TSharedPtr<FJsonObject>& Body,
    TFunction<void(int32,const TSharedPtr<FJsonObject>&)> Done,bool bBackground)
{
    auto Request=FHttpModule::Get().CreateRequest();
    Request->SetURL(Url+Path);
    Request->SetVerb(Verb);
    Request->SetTimeout(8.f);
    Request->SetHeader(TEXT("Accept"),TEXT("application/json"));
    Request->SetHeader(TEXT("X-Shadyport-Version"),FNetworkVersion::GetProjectVersion());
    if (!Secret.IsEmpty() && Path!=TEXT("/v1/identity/restore")) Request->SetHeader(TEXT("Authorization"),TEXT("Bearer ")+Secret);
    if (Body.IsValid())
    {
        FString Text;
        FJsonSerializer::Serialize(Body.ToSharedRef(),TJsonWriterFactory<>::Create(&Text));
        Request->SetHeader(TEXT("Content-Type"),TEXT("application/json"));
        Request->SetContentAsString(Text);
    }
    if (!bBackground) bBusy=true;
    TWeakObjectPtr<UShadyportGuild> Self(this);
    Request->OnProcessRequestComplete().BindLambda([Self,Done,bBackground,Origin=Url,Auth=Secret](FHttpRequestPtr,FHttpResponsePtr Response,bool bOk)
    {
        if (!Self.IsValid() || Self->Url!=Origin || Self->Secret!=Auth) return;
        if (!bBackground) Self->bBusy=false;
        TSharedPtr<FJsonObject> Json;
        const int32 Code=bOk && Response.IsValid() ? Response->GetResponseCode() : 0;
        if (Code) FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Response->GetContentAsString()),Json);
        Self->bReached=Code>0 && Code<500 && Code!=401;
        if (bBackground) { Done(Code,Json); return; }
        if (!Code) Self->Error=TEXT("The guild service is not answering. Check its address.");
        else if (Code>=400) Self->Error=GuildFailure(Json,Code);
        else Self->Error.Reset();
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_GUILD http=%d busy=0"),Code);
        if (!Self->Error.IsEmpty()) Self->Alert(Self->Error);
        Done(Code,Json);
        ++Self->Revision;
    });
    Request->ProcessRequest();
}

void UShadyportGuild::Read(const TSharedPtr<FJsonObject>& Json)
{
    using namespace ShadyportGuild;
    if (!Json.IsValid() || !Json->HasField(TEXT("me"))) return;
    FState Next;
    const auto Me=Json->GetObjectField(TEXT("me"));
    Alias=Field(Me,TEXT("alias"));
    Tag=Field(Me,TEXT("tag"));
    Me->TryGetNumberField(TEXT("role"),Next.Role);
    const TSharedPtr<FJsonObject>* Guild=nullptr;
    if (Json->TryGetObjectField(TEXT("guild"),Guild) && Guild->IsValid())
    {
        Next.bGuild=true;
        Next.GuildId=Field(*Guild,TEXT("id"));
        Next.GuildName=Field(*Guild,TEXT("name"));
        Next.GuildTag=Field(*Guild,TEXT("tag"));
        Next.GuildEmblem=Field(*Guild,TEXT("emblem"));
        for (const auto& Value : (*Guild)->GetArrayField(TEXT("members")))
        {
            const auto M=Value->AsObject();
            FMember Member{Field(M,TEXT("id")),Field(M,TEXT("alias")),Field(M,TEXT("tag")),Field(M,TEXT("squad"))};
            M->TryGetNumberField(TEXT("role"),Member.Role);
            M->TryGetBoolField(TEXT("online"),Member.bOnline);
            Next.Members.Add(Member);
        }
    }
    const TSharedPtr<FJsonObject>* Squad=nullptr;
    if (Json->TryGetObjectField(TEXT("squad"),Squad) && Squad->IsValid())
    {
        Next.bSquad=true;
        Next.SquadId=Field(*Squad,TEXT("id"));
        Next.SquadLeader=Field(*Squad,TEXT("leader"));
        (*Squad)->TryGetNumberField(TEXT("side"),Next.SquadSide);
        (*Squad)->TryGetStringArrayField(TEXT("members"),Next.SquadMembers);
        (*Squad)->TryGetStringArrayField(TEXT("pending"),Next.SquadPending);
        const TSharedPtr<FJsonObject>* Launch=nullptr;
        if ((*Squad)->TryGetObjectField(TEXT("launch"),Launch) && Launch->IsValid())
        {
            Next.bLaunch=true;
            Next.Launch.Address=Field(*Launch,TEXT("address"));
            Next.Launch.Ticket=Field(*Launch,TEXT("ticket"));
            (*Launch)->TryGetNumberField(TEXT("until"),Next.Launch.Until);
        }
    }
    for (const auto& Value : Json->GetArrayField(TEXT("invites")))
    {
        const auto I=Value->AsObject();
        FInvite Invite{Field(I,TEXT("squad")),Field(I,TEXT("from"))};
        I->TryGetNumberField(TEXT("side"),Invite.Side);
        Next.Invites.Add(Invite);
    }
    ReadSocial(Json,Next);
    State=MoveTemp(Next);
    SinceRefresh=0;
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_GUILD state guild=%s members=%d squad=%s size=%d launch=%d invites=%d"),
        *State.GuildTag,State.Members.Num(),*State.SquadId,State.SquadMembers.Num(),int32(State.bLaunch),State.Invites.Num());
}

void UShadyportGuild::FetchKey()
{
    // The first answer of this service fixes the key that the room checks squad tickets with.
    if (!PublicKey.IsEmpty()) return;
    Send(TEXT("GET"),TEXT("/v1/key"),nullptr,[this](int32 Code,const TSharedPtr<FJsonObject>& Json)
    {
        if (Code!=200) return;
        PublicKey=Field(Json,TEXT("ed25519"));
        Save();
    });
}

void UShadyportGuild::Register(const FString& Name)
{
    if (bBusy) return;
    const auto Body=MakeShared<FJsonObject>();
    Body->SetStringField(TEXT("alias"),Name);
    Send(TEXT("POST"),TEXT("/v1/players"),Body,[this](int32 Code,const TSharedPtr<FJsonObject>& Json)
    {
        if (Code!=201) return;
        PlayerId=Field(Json,TEXT("id"));
        Alias=Field(Json,TEXT("alias"));
        Tag=Field(Json,TEXT("tag"));
        Secret=Field(Json,TEXT("secret"));
        bSigningIn=false;
        Save();
        FetchKey();
        bRefreshPending=true; NextBeat=0;
    });
}

void UShadyportGuild::Refresh()
{
    if (!Registered() || bBusy) return;
    SinceRefresh=0;
    Send(TEXT("GET"),TEXT("/v1/me"),nullptr,[this](int32 Code,const TSharedPtr<FJsonObject>& Json)
    {
        if (Code==200) { Read(Json); SyncAlias(); }
        FetchKey();
    });
}

void UShadyportGuild::Post(const FString& Path,const TSharedPtr<FJsonObject>& Body)
{
    if (!Registered() || bBusy) return;
    Send(TEXT("POST"),Path,Body.IsValid() ? Body : MakeShared<FJsonObject>(),[this](int32 Code,const TSharedPtr<FJsonObject>& Json)
    {
        if (Code>=200 && Code<300)
        {
            Read(Json);
            if (Code==202) Alert(TEXT("Membership requested"));
        }
    });
}

void UShadyportGuild::CreateGuild(const FString& Name,const FString& GuildTag,const FString& Emblem,bool bOpen)
{
    const auto Body=MakeShared<FJsonObject>();
    Body->SetBoolField(TEXT("open"),bOpen);
    Body->SetStringField(TEXT("name"),Name);
    Body->SetStringField(TEXT("tag"),GuildTag);
    if (!Emblem.IsEmpty()) Body->SetStringField(TEXT("emblem"),Emblem);
    Post(TEXT("/v1/guilds"),Body);
}

void UShadyportGuild::Browse(const FString& Query)
{
    if (!Registered() || bBusy) return;
    Send(TEXT("GET"),TEXT("/v1/guilds?query=")+FGenericPlatformHttp::UrlEncode(Query.TrimStartAndEnd()),nullptr,
        [this](int32 Code,const TSharedPtr<FJsonObject>& Json)
    {
        if (Code!=200 || !Json.IsValid()) return;
        Found.Reset();
        bSearched=true;
        const TArray<TSharedPtr<FJsonValue>>* List=nullptr;
        if (!Json->TryGetArrayField(TEXT("guilds"),List)) return;
        for (const auto& Value : *List)
        {
            const auto Item=Value->AsObject();
            if (!Item.IsValid() || !SafeId(Field(Item,TEXT("id")))) continue;
            ShadyportGuild::FFound G;
            G.Id=Field(Item,TEXT("id"));
            G.Name=Field(Item,TEXT("name"));
            G.Tag=Field(Item,TEXT("tag"));
            G.Emblem=Field(Item,TEXT("emblem"));
            G.Members=Item->GetIntegerField(TEXT("members"));
            Item->TryGetBoolField(TEXT("open"),G.bOpen);
            Found.Add(G);
        }
    });
}

void UShadyportGuild::JoinGuild(const FString& Id)
{
    if (SafeId(Id)) Post(FString::Printf(TEXT("/v1/guilds/%s/join"),*Id));
}

void UShadyportGuild::LeaveGuild()
{
    if (SafeId(State.GuildId)) Post(FString::Printf(TEXT("/v1/guilds/%s/leave"),*State.GuildId));
}

void UShadyportGuild::CreateSquad(int32 Side)
{
    const auto Body=MakeShared<FJsonObject>();
    Body->SetNumberField(TEXT("side"),FMath::Clamp(Side,0,2));
    Post(TEXT("/v1/squads"),Body);
}

void UShadyportGuild::Invite(const FString& Player)
{
    if (!SafeId(State.SquadId)) return;
    const auto Body=MakeShared<FJsonObject>();
    Body->SetStringField(TEXT("player"),Player);
    Post(FString::Printf(TEXT("/v1/squads/%s/invites"),*State.SquadId),Body);
}

void UShadyportGuild::Accept(const FString& Squad)
{
    if (SafeId(Squad)) Post(FString::Printf(TEXT("/v1/squads/%s/accept"),*Squad));
}

void UShadyportGuild::Decline(const FString& Squad)
{
    if (SafeId(Squad)) Post(FString::Printf(TEXT("/v1/squads/%s/decline"),*Squad));
}

void UShadyportGuild::LeaveSquad()
{
    if (SafeId(State.SquadId)) Post(FString::Printf(TEXT("/v1/squads/%s/leave"),*State.SquadId));
}

void UShadyportGuild::Launch(const FString& Address)
{
    if (!SafeId(State.SquadId)) return;
    const auto Body=MakeShared<FJsonObject>();
    Body->SetStringField(TEXT("address"),Address);
    Post(FString::Printf(TEXT("/v1/squads/%s/launch"),*State.SquadId),Body);
}

void UShadyportGuild::Poll(float Dt,bool bPageOpen)
{
    if (!Registered()) return;
    if (!bPageOpen) return;
    SinceRefresh+=Dt;
    if (SinceRefresh>=5.f && !Retry) Refresh();
}

FString UShadyportGuild::TravelOptions() const
{
    if (!State.bLaunch) return FString();
    // Ticket and ids are base64url and lowercase ids, so they never contain ? or =.
    return FString::Printf(TEXT("?Profile=%d?ShadyportName=%s?Squad=%s?Player=%s"),
        State.SquadSide,*TravelName(),*State.Launch.Ticket,*PlayerId);
}

FString UShadyportGuild::TravelName() const
{
    const auto Valid=[](const FString& Name){ return ShadyportNametags::CleanName(Name,0)==Name; };
    if (const FString Signed=FShadyportBooking::StoredName(); Valid(Signed)) return Signed;
    if (Valid(Alias)) return Alias;
    FString Windows;
    for (TCHAR C : FString(FPlatformProcess::UserName()))
        if (FChar::IsAlnum(C) && C<128) Windows.AppendChar(C);
    return ShadyportNametags::CleanName(Windows,FPlatformProcess::GetCurrentProcessId());
}

void UShadyportGuild::SyncAlias()
{
    // The account follows the name signed on the opening board, once per session: a taken name keeps the old alias.
    static FString Tried;
    const FString Signed=FShadyportBooking::StoredName();
    if (!Registered() || bBusy || Signed==Alias || Signed==Tried || ShadyportNametags::CleanName(Signed,0)!=Signed) return;
    Tried=Signed;
    const auto Body=MakeShared<FJsonObject>();
    Body->SetStringField(TEXT("alias"),Signed);
    Send(TEXT("PATCH"),TEXT("/v1/players/me"),Body,[this](int32 Code,const TSharedPtr<FJsonObject>& Json)
    {
        if (Code!=200) return;
        Read(Json);
        Save();
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_GUILD alias=%s"),*Alias);
    });
}
