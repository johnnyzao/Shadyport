#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Containers/Ticker.h"
#include "ShadyportGuild.generated.h"
class FJsonObject;

// Guilds and squads, kept by the guild service (Services/Guilds, Docs/Guildas.md).
// The identity lives in Saved/Shadyport/Guild.json; its secret never leaves this file except over HTTP(S)
// to the configured service, in the Authorization header.
namespace ShadyportGuild
{
    // Values match ShadyportCity profiles.
    enum ESide : int32 { Thief=0, Police=1, Civil=2 };
    constexpr int32 MaxGuild=50, MaxSquad=3;

    struct FMember { FString Id, Alias, Tag, Squad; int32 Role=0; bool bOnline=false; FString Activity; int32 Size=0,Side=-1; };
    struct FSocial { FString Id,Player,Name,Tag,From; int64 Seen=0; };
    struct FInvite { FString Squad, From; int32 Side=0; };
    // A guild found by the search of the GUILD page.
    struct FFound { FString Id, Name, Tag, Emblem; int32 Members=0; bool bOpen=true; };
    struct FLaunch { FString Address, Ticket; int64 Until=0; };
    struct FState
    {
        bool bOpen=false;
        TArray<FSocial> Incoming,Sent,Requests,Blocked;
        bool bGuild=false, bSquad=false, bLaunch=false;
        int32 Role=0;
        // Emblem: the ShadyportGuildEmblem::Encode code ("CLA1.…"), empty when the guild has none.
        FString GuildId, GuildName, GuildTag, GuildEmblem;
        TArray<FMember> Members;
        FString SquadId, SquadLeader;
        int32 SquadSide=0;
        TArray<FString> SquadMembers, SquadPending;
        FLaunch Launch;
        TArray<FInvite> Invites;
        const FMember* Find(const FString& Id) const { return Members.FindByPredicate([&](const FMember& M){ return M.Id==Id; }); }
    };
}

UCLASS()
class UShadyportGuild : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    // Configuration and identity.
    static FString IdentityFile();
    FString Url, PlayerId, Alias, Tag, PublicKey;
    bool Registered() const { return !Secret.IsEmpty(); }
    void SetUrl(const FString& Next);

    // The last answer of the service. Revision grows on every change so the page can react.
    ShadyportGuild::FState State;
    int32 Revision=0;
    bool bBusy=false, bReached=false;
    FString Error;

    void Register(const FString& Name);
    void Refresh();
    void CreateGuild(const FString& Name,const FString& GuildTag,const FString& Emblem=FString(),bool bOpen=false);
    TArray<ShadyportGuild::FSocial> Recent;
    FString Recovery,Notice;
    int32 Availability=0;
    void EditGuild(const FString& Emblem,bool bOpen);
    void InviteGuild(const FString& Player);
    void ReplyGuild(const FString& Id,bool bAccept);
    void CancelInvite(const FString& Id);
    void ReplyRequest(const FString& Player,bool bAccept);
    void Manage(const FString& Player,const FString& Action);
    void Block(const FString& Player,bool bBlock);
    void GenerateRecovery();
    void Restore(const FString& Code);
    void SetAvailability(int32 Value);
    void Dissolve();
    void FetchLaunch();
    virtual void Deinitialize() override;
    void DrawSocial(const struct FShadyportSocialCanvas& View);
    void Prove(class AShadyportPlayerState* PS,const FString& Challenge);
    void Alert(const FString& Message);
    double AlertUntil=0;
    // Lists up to 20 guilds whose name or tag matches; an empty query lists the biggest ones.
    void Browse(const FString& Query);
    TArray<ShadyportGuild::FFound> Found;
    bool bSearched=false;
    void JoinGuild(const FString& Id);
    void LeaveGuild();
    void CreateSquad(int32 Side);
    void Invite(const FString& Player);
    void Accept(const FString& Squad);
    void Decline(const FString& Squad);
    void LeaveSquad();
    void Launch(const FString& Address);

    // Called from the menu each frame. Polls every 5 s with the page open and every 30 s elsewhere in the menu.
    void Poll(float Dt,bool bPageOpen);

    // Travel options for the squad's visit to the Bay: ?Profile, ?ShadyportName, ?Squad and ?Player.
    FString TravelOptions() const;
    // The name every room shows on the nametag and the kill feed: the one signed on the opening board,
    // then the account alias, then the Windows name. Always 3 to 10 of [A-Za-z0-9_-].
    FString TravelName() const;

private:
    FString Secret,LastLocation,LastRevision,Selected;
    bool bHeartbeat=false,bRefreshPending=true;
    int32 LastProfile=-1,LastSize=-1,Retry=0;
    FString ProofNonce;
    TArray<TPair<FString,FString>> PendingNews;
    TSet<FString> SeenNews;
    double NextSignIn=0;
    bool bSigningIn=false;
    double NextProof=0;
    double NextBeat=0,NextScan=0;
    FTSTicker::FDelegateHandle SocialTicker;
    bool SocialTick(float Dt);
#if !UE_BUILD_SHIPPING
    int32 MenuTestStep=0;
    void TestGuildMenu(class AShadyportGallery& Gallery);
#endif
    void Change(const FString& Verb,const FString& Path,const TSharedPtr<FJsonObject>& Body=nullptr);
    void Remember();
    void ReadSocial(const TSharedPtr<FJsonObject>& Json,ShadyportGuild::FState& Next);
    float SinceRefresh=0;
    void Load();
    void Save() const;
    void Send(const FString& Verb,const FString& Path,const TSharedPtr<class FJsonObject>& Body,
        TFunction<void(int32,const TSharedPtr<FJsonObject>&)> Done,bool bBackground=false);
    void Post(const FString& Path,const TSharedPtr<FJsonObject>& Body=nullptr);
    void Read(const TSharedPtr<FJsonObject>& Json);
    void FetchKey();
    void SyncAlias();
};
