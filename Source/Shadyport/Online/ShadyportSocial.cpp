#include "ShadyportGuild.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportGallery.h"
#include "ShadyportText.h"
#include "ShadyportBooking.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace
{
    FString Value(const TSharedPtr<FJsonObject>& Object,const TCHAR* Key)
    {
        FString Result;
        if (Object) Object->TryGetStringField(Key,Result);
        return Result;
    }
    TSharedPtr<FJsonObject> Data(const TCHAR* Key,const FString& Text)
    {
        auto Body=MakeShared<FJsonObject>();
        Body->SetStringField(Key,Text);
        return Body;
    }
    FString GuildPath(const FString& Id) { return TEXT("/v1/guilds/")+Id; }
    FString Activity(const TSharedPtr<FJsonObject>& M)
    {
        const FString Location=Value(M,TEXT("location"));
        int32 Profile=-1,Available=0;
        M->TryGetNumberField(TEXT("profile"),Profile);
        M->TryGetNumberField(TEXT("availability"),Available);
        FString Text=ShadyportText::Show(Location==TEXT("bay") ? TEXT("In the city") : Location==TEXT("base") ? TEXT("At home") :
            Location==TEXT("wardrobe") ? TEXT("Wardrobe") : Location==TEXT("testzone") ? TEXT("TestZone") :
            Location==TEXT("lobby") ? TEXT("Lobby") : Location==TEXT("menu") ? TEXT("In the menu") : TEXT("Online"));
        if (Profile>=0 && (Location==TEXT("bay") || Location==TEXT("testzone")))
            Text+=TEXT(" / ")+ShadyportText::Show(Profile==2 ? TEXT("Civilian") : Profile==1 ? TEXT("Police") : TEXT("Thief"));
        if (Available || Profile<0)
            Text+=TEXT(" / ")+ShadyportText::Show(Available==4 ? TEXT("Do not disturb") : Available==3 ? TEXT("Busy") :
                Available==2 ? TEXT("Ready for patrol") : Available==1 ? TEXT("Ready for loot") : TEXT("Available"));
        return Text;
    }
}

void UShadyportGuild::Alert(const FString& Message)
{
    Notice=ShadyportText::Show(Message);
    AlertUntil=FPlatformTime::Seconds()+6.;
}

void UShadyportGuild::ReadSocial(const TSharedPtr<FJsonObject>& Json,ShadyportGuild::FState& Next)
{
    auto List=[&](const TCHAR* Key,TArray<ShadyportGuild::FSocial>& Out)
    {
        const TArray<TSharedPtr<FJsonValue>>* Items=nullptr;
        if (!Json->TryGetArrayField(Key,Items)) return;
        for (const auto& Item:*Items)
        {
            auto M=Item->AsObject();
            if (M) Out.Add(ShadyportGuild::FSocial{Value(M,TEXT("id")),Value(M,TEXT("player")),
                Value(M,TEXT("name")),Value(M,TEXT("tag")),Value(M,TEXT("from"))});
        }
    };
    List(TEXT("incoming"),Next.Incoming);
    List(TEXT("sent"),Next.Sent);
    List(TEXT("requests"),Next.Requests);
    List(TEXT("blocked"),Next.Blocked);
    const TArray<TSharedPtr<FJsonValue>>* News=nullptr;
    if (Json->TryGetArrayField(TEXT("events"),News))
        for (const auto& Item:*News)
        {
            const auto M=Item->AsObject();
            const FString Id=Value(M,TEXT("id"));
            if (Id.IsEmpty() || SeenNews.Contains(Id)) continue;
            SeenNews.Add(Id);
            const FString Kind=Value(M,TEXT("kind"));
            PendingNews.Emplace(Id,Kind==TEXT("joined") ? TEXT("Your guild invitation was accepted") :
                Kind==TEXT("promoted") ? TEXT("Promoted to officer") : Kind==TEXT("demoted") ? TEXT("Your rank is now member") :
                Kind==TEXT("kicked") ? TEXT("Removed from the guild") : TEXT("You now lead the guild"));
        }
    if (Next.bGuild)
    {
        const auto G=Json->GetObjectField(TEXT("guild"));
        G->TryGetBoolField(TEXT("open"),Next.bOpen);
        const auto& Members=G->GetArrayField(TEXT("members"));
        for (int32 I=0;I<Next.Members.Num();++I)
        {
            auto& Member=Next.Members[I];
            const auto M=Members[I]->AsObject();
            M->TryGetNumberField(TEXT("size"),Member.Size);
            M->TryGetNumberField(TEXT("side"),Member.Side);
            Member.Activity=Member.bOnline ? Activity(M) : ShadyportText::Show(TEXT("Offline"));
            if (Member.bOnline && Member.Size>0)
                Member.Activity+=FString::Printf(TEXT("  %d/3"),Member.Size);
        }
    }
    if (Availability!=4)
    {
        if (Next.Incoming.ContainsByPredicate([&](const auto& I){return !State.Incoming.ContainsByPredicate([&](const auto& Old){return Old.Id==I.Id;});}))
            Alert(TEXT("New guild invitation"));
        else if (Next.Invites.ContainsByPredicate([&](const auto& I){return !State.Invites.ContainsByPredicate([&](const auto& Old){return Old.Squad==I.Squad;});}))
            Alert(TEXT("New squad invitation"));
        else if (Next.Requests.Num()>State.Requests.Num()) Alert(TEXT("New membership request"));
        else if (Next.bLaunch && !State.bLaunch) Alert(TEXT("Your squad is ready"));
        else if (State.bGuild && !Next.bGuild) Alert(TEXT("You left the guild"));
        else if (State.bGuild && Next.Role!=State.Role) Alert(TEXT("Guild rank changed"));
        else if (State.bGuild && Next.Members.Num()>State.Members.Num()) Alert(TEXT("New guild member"));
    }
    if (State.GuildId!=Next.GuildId || State.GuildEmblem!=Next.GuildEmblem) NextProof=0;
    if (Next.SquadId!=State.SquadId || Next.SquadMembers.Num()!=State.SquadMembers.Num()) NextBeat=0;
}

void UShadyportGuild::Change(const FString& Verb,const FString& Path,const TSharedPtr<FJsonObject>& Body)
{
    if (!Registered() || bBusy) return;
    Send(Verb,Path,Body,[this](int32 Code,const auto& Json)
    {
        if (Code<200 || Code>=300) return;
        if (Json && Json->HasField(TEXT("me"))) Read(Json);
        else bRefreshPending=true;
        Alert(TEXT("Guild updated"));
    });
}
void UShadyportGuild::EditGuild(const FString& Emblem,bool bOpen)
{
    auto Body=Data(TEXT("emblem"),Emblem);
    Body->SetBoolField(TEXT("open"),bOpen);
    Change(TEXT("PATCH"),GuildPath(State.GuildId),Body);
}
void UShadyportGuild::InviteGuild(const FString& Player)
{
    Change(TEXT("POST"),GuildPath(State.GuildId)+TEXT("/invites"),Data(TEXT("player"),Player));
}
void UShadyportGuild::ReplyGuild(const FString& Id,bool bAccept)
{
    Change(TEXT("POST"),TEXT("/v1/guild-invites/")+Id+(bAccept ? TEXT("/accept") : TEXT("/decline")));
}
void UShadyportGuild::CancelInvite(const FString& Id) { Change(TEXT("DELETE"),TEXT("/v1/guild-invites/")+Id); }
void UShadyportGuild::ReplyRequest(const FString& Player,bool bAccept)
{
    auto Body=MakeShared<FJsonObject>();
    Body->SetBoolField(TEXT("accept"),bAccept);
    Change(TEXT("POST"),GuildPath(State.GuildId)+TEXT("/requests/")+Player,Body);
}
void UShadyportGuild::Manage(const FString& Player,const FString& Action)
{
    Change(TEXT("POST"),GuildPath(State.GuildId)+TEXT("/members/")+Player,Data(TEXT("action"),Action));
}
void UShadyportGuild::Block(const FString& Player,bool bBlock)
{
    Change(bBlock ? TEXT("PUT") : TEXT("DELETE"),TEXT("/v1/blocks/")+Player);
}
void UShadyportGuild::Dissolve() { Change(TEXT("DELETE"),GuildPath(State.GuildId)); }
void UShadyportGuild::SetAvailability(int32 NewValue)
{
    Availability=FMath::Clamp(NewValue,0,4); Save(); NextBeat=0;
}
void UShadyportGuild::GenerateRecovery()
{
    if (!Registered() || bBusy) return;
    Recovery.Reset();
    Send(TEXT("POST"),TEXT("/v1/identity/recovery"),nullptr,[this](int32 Code,const auto& Json)
    {
        if (Code/100==2) Recovery=Value(Json,TEXT("code"));
    });
}
void UShadyportGuild::Restore(const FString& Code)
{
    if (bBusy) return;
    Send(TEXT("POST"),TEXT("/v1/identity/restore"),Data(TEXT("code"),Code),[this](int32 Status,const auto& Json)
    {
        if (Status/100!=2 || Value(Json,TEXT("secret")).IsEmpty()) return;
        Secret=Value(Json,TEXT("secret")); PlayerId=Value(Json,TEXT("id"));
        Alias=Value(Json,TEXT("alias")); Tag=Value(Json,TEXT("tag"));
        Recent.Reset(); State={}; Recovery.Reset(); LastRevision.Reset(); PendingNews.Reset(); SeenNews.Reset();
        NextBeat=NextProof=0; bHeartbeat=false; bRefreshPending=true;
        Save(); FetchKey();
    });
}
void UShadyportGuild::FetchLaunch()
{
    if (bBusy || !State.bSquad) return;
    Send(TEXT("GET"),TEXT("/v1/squads/")+State.SquadId+TEXT("/ticket"),nullptr,[this](int32 Code,const auto& Json)
    {
        if (Code!=200 || !Json) return;
        State.Launch.Address=Value(Json,TEXT("address"));
        State.Launch.Ticket=Value(Json,TEXT("ticket"));
        Json->TryGetNumberField(TEXT("until"),State.Launch.Until);
        State.bLaunch=!State.Launch.Address.IsEmpty() && !State.Launch.Ticket.IsEmpty();
    });
}

void UShadyportGuild::Deinitialize()
{
    FTSTicker::GetCoreTicker().RemoveTicker(SocialTicker);
    Super::Deinitialize();
}

void UShadyportGuild::Remember()
{
    const auto* GS=GetWorld()->GetGameState<AShadyportGameState>();
    if (!GS) return;
    const int64 Now=FDateTime::UtcNow().ToUnixTimestamp();
    bool Dirty=Recent.RemoveAll([Now](const auto& R){ return R.Seen<Now-604800; })>0;
    for (const APlayerState* Entry:GS->PlayerArray)
    {
        const auto* P=Cast<AShadyportPlayerState>(Entry);
        if (!P || P->IsABot() || P->SocialPlayerId.IsEmpty() || P->SocialPlayerId==PlayerId) continue;
        FString Name,Number;
        if (!P->SocialName.Split(TEXT("#"),&Name,&Number)) continue;
        int32 Index=Recent.IndexOfByPredicate([P](const auto& R){return R.Id==P->SocialPlayerId;});
        if (Index>=0 && Recent[Index].Seen>Now-60) continue;
        if (Index>=0) Recent.RemoveAt(Index);
        Recent.Insert(ShadyportGuild::FSocial{P->SocialPlayerId,P->SocialPlayerId,Name,Number,FString(),Now},0);
        if (Recent.Num()>50) Recent.SetNum(50);
        Dirty=true;
    }
    if (Dirty) Save();
}

void UShadyportGuild::Prove(AShadyportPlayerState* PS,const FString& Challenge)
{
    if (!Registered() || Challenge.Len()!=32) return;
    ProofNonce=Challenge;
    TWeakObjectPtr<AShadyportPlayerState> Target(PS);
    Send(TEXT("POST"),TEXT("/v1/identity/ticket"),Data(TEXT("challenge"),Challenge),
        [Target,Challenge](int32 Code,const auto& Json)
    {
        if (Code==200 && Target.IsValid() && Target->SocialChallenge==Challenge)
            Target->ServerSocialProof(Value(Json,TEXT("ticket")));
    },true);
}

bool UShadyportGuild::SocialTick(float)
{
    auto* World=GetWorld();
    if (!World || !World->HasBegunPlay() || World->GetNetMode()==NM_DedicatedServer) return true;
    auto* PC=World->GetFirstPlayerController();
    if (!PC || !PC->IsLocalController()) return true;
    auto* PS=PC->GetPlayerState<AShadyportPlayerState>();
    const double Now=FPlatformTime::Seconds();
#if !UE_BUILD_SHIPPING
    if (auto* Menu=Cast<AShadyportGallery>(PC); Menu && FParse::Param(FCommandLine::Get(),TEXT("GuildMenuTest")) &&
        FParse::Param(FCommandLine::Get(),TEXT("unattended")) && Url.StartsWith(TEXT("http://127.0.0.1:")) &&
        IdentityFile().Contains(TEXT("/output/")))
        TestGuildMenu(*Menu);
#endif
    if (!Registered())
    {
        if (!bBusy && !bSigningIn && Now>=NextSignIn && !FParse::Param(FCommandLine::Get(),TEXT("unattended")))
        {
            NextSignIn=Now+120;
            if (FShadyportBooking::StoredName().IsEmpty()) return true;
            bSigningIn=true;
            Send(TEXT("GET"),TEXT("/v1/health"),nullptr,[this](int32 Code,const auto&)
            {
                bSigningIn=false;
                if (Code==200 && !Registered() && !bBusy) Register(TravelName());
            },true);
        }
        return true;
    }
    if (!PendingNews.IsEmpty() && Availability!=4 && Now>=AlertUntil && !Retry)
    {
        const auto Event=PendingNews[0];
        PendingNews.RemoveAt(0);
        Alert(Event.Value);
        auto Body=MakeShared<FJsonObject>();
        TArray<TSharedPtr<FJsonValue>> Ids;
        Ids.Add(MakeShared<FJsonValueString>(Event.Key));
        Body->SetArrayField(TEXT("ids"),Ids);
        Send(TEXT("POST"),TEXT("/v1/inbox/ack"),Body,[this,Event](int32 Status,const auto&)
        {
            if (Status!=200) PendingNews.Add(Event);
        },true);
    }
    FString Location=TEXT("menu");
    if (const auto* Gallery=Cast<AShadyportGallery>(PC))
        Location=Gallery->bFitting ? TEXT("wardrobe") : Gallery->bBase ? TEXT("base") : TEXT("menu");
    else if (World->GetMapName().Contains(TEXT("TestZone"))) Location=TEXT("testzone");
    else if (World->GetMapName().Contains(TEXT("PortoGaia")) ||
        World->GetMapName().EndsWith(TEXT("Marina"))) Location=TEXT("bay");
    else if (World->GetMapName().Contains(TEXT("Lobby"))) Location=TEXT("lobby");
    else Location=TEXT("base");
    const int32 Profile=PS && (Location==TEXT("bay") || Location==TEXT("testzone")) ? PS->Profile : -1;
    int32 RoomSize=0;
    if (PS && Profile>=0 && PS->Squad)
        if (const auto* GS=World->GetGameState<AShadyportGameState>())
            for (const APlayerState* Entry:GS->PlayerArray)
                if (const auto* Mate=Cast<AShadyportPlayerState>(Entry); Mate && Mate->Squad==PS->Squad) ++RoomSize;
    if (PS && Profile>=0 && Now>=NextScan) { Remember(); NextScan=Now+3; }
    if (PS && Profile>=0 && !Retry)
    {
        if (!PS->SocialChallenge.IsEmpty() && (ProofNonce!=PS->SocialChallenge || Now>=NextProof))
        {
            Prove(PS,PS->SocialChallenge); NextProof=Now+35;
        }
        else if (PS->SocialChallenge.IsEmpty() && Now>=NextProof)
        {
            PS->ServerSocialChallenge(); NextProof=Now+45;
        }
    }
    if (bRefreshPending && !bBusy && !Retry) { bRefreshPending=false; Refresh(); }
    if (bHeartbeat || (Location==LastLocation && Profile==LastProfile && LastSize==RoomSize && Now<NextBeat)) return true;
    LastLocation=Location; LastProfile=Profile; LastSize=RoomSize;
    auto Body=Data(TEXT("location"),Location);
    Body->SetNumberField(TEXT("availability"),Availability);
    if (Profile>=0)
    {
        Body->SetNumberField(TEXT("profile"),Profile);
        Body->SetNumberField(TEXT("roomSize"),RoomSize);
    }
    bHeartbeat=true;
    Send(TEXT("POST"),TEXT("/v1/presence"),Body,[this](int32 Code,const auto& Json)
    {
        bHeartbeat=false;
        if (Code!=200)
        {
            Retry=FMath::Min(5,Retry+1);
            NextBeat=FPlatformTime::Seconds()+FMath::Min(120,5<<Retry);
            if (Retry==1)
            {
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_SOCIAL offline"));
                Alert(TEXT("The guild service is not answering. Check its address."));
            }
            return;
        }
        Retry=0;
        NextBeat=FPlatformTime::Seconds()+(LastProfile>=0 ? 20 : 15)+FMath::FRandRange(-1.f,1.f);
        const FString Current=Value(Json,TEXT("revision"));
        if (Current!=LastRevision) { LastRevision=Current; bRefreshPending=true; }
    },true);
    return true;
}