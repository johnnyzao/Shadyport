#pragma once

#include "CoreMinimal.h"
#include "ShadyportGuild.h"
#include "ShadyportGuildEmblem.h"

namespace ShadyportGuildPage
{
    enum class ERow : uint8
    {
        Server, Name, Connect, StartRestore,
        StartCreate, StartFind, GuildName, GuildTag, EmblemShape, EmblemSymbol, EmblemAccent, EmblemColor,
        GuildOpen, Create, Search, Result, Cancel,
        GuildInvite, GuildRequest, GuildSent, SquadInvite, Side, NewSquad, Recruit, Enter, LeaveSquad,
        Availability, StartSocial, DirectPlayer, InvitePlayer, RecentPlayer,
        StartEdit, SaveEdit, StartMembers, Member, StartBlocked, BlockedPlayer, Promote, Demote, Kick, Transfer, Block, Unblock,
        StartRecovery, RecoveryCode, GenerateRecovery, RestoreIdentity, Dissolve, LeaveGuild,
        Back
    };
    struct FRow { ERow Kind=ERow::Back; int32 Index=0; };

    enum class EStep : uint8 { Hub, Create, Find, Setup, Social, Edit, Members, Manage, Blocked, Recovery, Restore };
    constexpr int32 MaxResults=20;
    constexpr int32 VisibleRows=8;

    struct FPage
    {
        EStep Step=EStep::Hub;
        bool bOpen=false, bGo=false, bFetchRequested=false, bConfirmLeave=false, bConfirmDissolve=false, bConfirmManage=false, bTried=false;
        bool bGuildOpen=false;
        int32 Focus=0, Scroll=0, Side=ShadyportGuild::Thief, Recruit=0, Member=0;
        ERow ConfirmAction=ERow::Back;
        FString Server, Name, GuildName, GuildTag, Search, DirectPlayer, RecoveryCode, SelectedMember;
        ShadyportGuildEmblem::FDesign Design;
    };

    constexpr float Top=200, Step=47, Height=40, Width=474;
    inline float RowTop(int32 Row) { return Top+Row*Step; }

    TArray<FRow> Rows(const UShadyportGuild& Guild,const FPage& Page);
    FString DefaultName();
    bool IsField(ERow Kind);
    FString* Field(FPage& Page,ERow Kind);
    bool Accepts(ERow Kind,TCHAR C,int32 Length);
    TArray<const ShadyportGuild::FMember*> Recruits(const UShadyportGuild& Guild,int32 Side=-1);
    void CycleDesign(FPage& Page,ERow Kind,int32 Direction);
    FString DesignValue(const FPage& Page,ERow Kind);
    FString AvailabilityName(int32 Value);
    FString HostAddress();
}
