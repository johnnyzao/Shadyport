#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "ShadyportPlayerState.generated.h"

UCLASS()
class AShadyportPlayerState : public APlayerState
{
    GENERATED_BODY()
public:
    UPROPERTY(Replicated) uint8 Profile = 0;
    UPROPERTY(Replicated) uint8 MarketPack = 0;
    // Saved street look of this player, one byte per field of ShadyportStreet::EField.
    UPROPERTY(Replicated) TArray<uint8> Street;
    UFUNCTION(Server,Reliable) void ServerStreet(const TArray<uint8>& Look);
    UPROPERTY(Replicated) bool bWanted = false;
    UPROPERTY(Replicated) bool bEast = false;
    // Team in an Alpha room (ShadyportAlpha::ETeam). Zero outside a room.
    UPROPERTY(Replicated) int32 RoomTeam = 0;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UPROPERTY(Replicated) int32 Knockouts = 0;
    UPROPERTY(Replicated) bool bReturning = false;
    // Squad of up to three on the same side, inside this room (ShadyportSquad.cpp). Zero is solo.
    // Guilds will later fill this id when the squad joins the room together.
    UPROPERTY(Replicated) int32 Squad = 0;
    // Pending invitation: the player id that invited this player, or zero.
    UPROPERTY(Replicated) int32 SquadInviteFrom = 0;
    double SquadInviteUntil = 0, NextLocalInvite = 0;
    // Guild shown on the nametag (UI/ShadyportNametags.cpp): exactly three letters A to Z and the
    // packed emblem of ShadyportGuildEmblem, or an empty tag and -1 without a guild.
    UPROPERTY(Replicated) FString SocialPlayerId;
    UPROPERTY(Replicated) FString SocialName;
    UPROPERTY(Replicated) FString SocialChallenge;
    UFUNCTION(Server,Reliable) void ServerSocialProof(const FString& Ticket);
    UFUNCTION(Server,Reliable) void ServerSocialChallenge();
    FString ExpectedPlayer,PendingSquad,PendingGuild;
    double ChallengeAt=-100,ProofUntil=0,ReservationUntil=0;
    int32 SquadProfile=INDEX_NONE;
    UPROPERTY(Replicated) FString GuildTag;
    UPROPERTY(Replicated) int32 GuildLook = -1;
    UFUNCTION(Server,Reliable) void ServerGuild(const FString& Tag,int32 Look);
    // Server only: tag and emblem came signed in the guild squad ticket. ServerGuild must not replace them.
    bool bGuildSigned = false;
};
