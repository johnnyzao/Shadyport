#pragma once

#include "CoreMinimal.h"
#include "ShadyportGuild.h"
#include "ShadyportGuildEmblem.h"

// What can be chosen on the GUILD page and what each choice asks of the guild service.
// The key cabinet that shows it is ShadyportGuildCabinet.h.
namespace ShadyportGuildPage
{
    enum class ERow : uint8
    {
        Server, Name, Connect, StartRestore,
        StartCreate, GuildName, GuildTag, EmblemShape, EmblemSymbol, EmblemAccent, EmblemColor, GuildOpen, Create, Search, Result,
        GuildInvite, GuildRequest, GuildSent, SquadInvite, Side, NewSquad, Recruit, Enter, InviteSquad,
        Availability, StartSocial, DirectPlayer, InvitePlayer, RecentPlayer,
        StartEdit, SaveEdit, Member, Panel, StartBlocked, BlockedPlayer, Promote, Demote, Kick, Transfer, Block, Unblock,
        StartRecovery, RecoveryCode, GenerateRecovery, RestoreIdentity, Dissolve, LeaveGuild,
        None
    };
    struct FRow { ERow Kind=ERow::None; int32 Index=0; };

    // Hub: the open cabinet. Setup: its door shut, with the service on it. Create and Edit: the cardboard on the door.
    // The others are held in the hand.
    enum class EStep : uint8 { Hub, Create, Setup, Social, Edit, Manage, Blocked, Recovery, Restore };
    inline bool InHand(EStep Step) { return Step==EStep::Social || Step>=EStep::Manage; }
    constexpr int32 MaxResults=20, PanelKeys=20;

    struct FPage
    {
        EStep Step=EStep::Hub;
        bool bOpen=false, bGo=false, bFetchRequested=false, bTried=false, bGuildOpen=false;
        bool bInside=false;     // the service answered since the page opened: the door is open
        bool bBrowsed=false;
        bool bAsked=false;      // the player asked for something and the answer is on its way
        bool bSaving=false;     // the design was sent; the paint goes on when it is accepted
        float Spray=0;          // seconds of paint, then the cardboard comes off
        int32 Focus=0, Panel=0, Side=ShadyportGuild::Thief, Recruit=0, Return=0;
        ERow Confirm=ERow::None;
        FKey Waiting;           // Enter or Delete pressed while the service was busy
        FString Server, Name, GuildName, GuildTag, Search, DirectPlayer, RecoveryCode, SelectedMember, Kept;
        ShadyportGuildEmblem::FDesign Design;
    };

    // Four coats of paint, a pause, and the cardboard falls.
    constexpr float Coat=.21f, Painted=Coat*4+.16f, Fallen=Painted+.62f;

    TArray<FRow> Rows(const UShadyportGuild& Guild,const FPage& Page);
    // Members as they hang: online first, in the order of the service.
    TArray<int32> Order(const UShadyportGuild& Guild);
    int32 Panels(const UShadyportGuild& Guild);
    const ShadyportGuild::FMember* Selected(const UShadyportGuild& Guild,const FPage& Page);
    const ShadyportGuild::FMember* Recruited(const UShadyportGuild& Guild,const FPage& Page);
    FString DefaultName();
    bool IsField(ERow Kind);
    FString* Field(FPage& Page,ERow Kind);
    // Left and Right change it.
    bool Turns(ERow Kind);
    bool Accepts(ERow Kind,TCHAR C,int32 Length);
    TArray<const ShadyportGuild::FMember*> Recruits(const UShadyportGuild& Guild,int32 Side=-1);
    void CycleDesign(FPage& Page,ERow Kind,int32 Direction);
    FString DesignValue(const FPage& Page,ERow Kind);
    FString AvailabilityName(int32 Value);
    FString HostAddress();
}
