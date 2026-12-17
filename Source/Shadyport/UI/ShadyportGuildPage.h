#pragma once

#include "CoreMinimal.h"
#include "ShadyportGuild.h"

// Guild page of the main menu. The rows follow the state of the guild service; see Docs/Guildas.md.
namespace ShadyportGuildPage
{
    enum class ERow : uint8
    {
        Server, Name, Connect,
        StartCreate, StartFind, GuildName, GuildTag, Create, Search, Result, Cancel,
        Invite, Side, NewSquad, Recruit, Enter, LeaveSquad, LeaveGuild,
        Back
    };
    struct FRow { ERow Kind=ERow::Back; int32 Index=0; };

    // Without a guild the page starts on a choice, like the clubs of other games: create one or find one.
    // Setup appears only when the automatic sign-in fails (service unreachable or name refused).
    enum class EStep : uint8 { Hub, Create, Find, Setup };
    constexpr int32 MaxResults=6;

    struct FPage
    {
        EStep Step=EStep::Hub;
        bool bOpen=false, bGo=false, bConfirmLeave=false, bTried=false;
        int32 Focus=0, Side=ShadyportGuild::Thief, Recruit=0;
        FString Server, Name, GuildName, GuildTag, Search;
    };

    constexpr float Top=200, Step=47, Height=40, Width=474;
    inline float RowTop(int32 Row) { return Top+Row*Step; }

    TArray<FRow> Rows(const UShadyportGuild& Guild,const FPage& Page);
    // The first sign-in uses the Windows user name, cleaned to the rule of player names.
    FString DefaultName();
    bool IsField(ERow Kind);
    FString* Field(FPage& Page,ERow Kind);
    bool Accepts(ERow Kind,TCHAR C,int32 Length);
    // Guild members that can be invited to the squad: free, not this player, online first.
    TArray<const ShadyportGuild::FMember*> Recruits(const UShadyportGuild& Guild);
    // The address that the other two use to reach this player's room.
    FString HostAddress();
}
