#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ShadyportGuild.generated.h"

// Guilds and squads, kept by the guild service (Services/Guilds, Docs/Guildas.md).
// The identity lives in Saved/Shadyport/Guild.json; its secret never leaves this file except over HTTP(S)
// to the configured service, in the Authorization header.
namespace ShadyportGuild
{
    // Squads only take thieves or police; the values match ShadyportCity profiles.
    enum ESide : int32 { Thief=0, Police=1 };
    constexpr int32 MaxGuild=50, MaxSquad=3;

    struct FMember { FString Id, Alias, Tag, Squad; int32 Role=0; bool bOnline=false; };
    struct FInvite { FString Squad, From; int32 Side=0; };
    // A guild found by the search of the GUILD page.
    struct FFound { FString Id, Name, Tag, Emblem; int32 Members=0; bool bOpen=true; };
    struct FLaunch { FString Address, Ticket; int64 Until=0; };
    struct FState
    {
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
    void CreateGuild(const FString& Name,const FString& GuildTag,const FString& Emblem=FString());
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
    FString Secret;
    float SinceRefresh=0;
    void Load();
    void Save() const;
    void Send(const FString& Verb,const FString& Path,const TSharedPtr<class FJsonObject>& Body,
        TFunction<void(int32,const TSharedPtr<FJsonObject>&)> Done);
    void Post(const FString& Path,const TSharedPtr<FJsonObject>& Body=nullptr);
    void Read(const TSharedPtr<FJsonObject>& Json);
    void FetchKey();
    void SyncAlias();
};
