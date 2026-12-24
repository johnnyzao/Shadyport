#include "ShadyportChatComponent.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "ShadyportCity.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"

namespace
{
    constexpr uint8 Global = 0, Squad = 1, Guild = 2;
    constexpr uint8 Neutral = 0, Squadmate = 1, Guildmate = 2, Enemy = 3;
    constexpr int32 HistoryLimit = 100;
    constexpr double SendInterval = 0.6;

    const AShadyportPlayerState* Participant(const APlayerController* PC)
    {
        const auto* PS = PC ? PC->GetPlayerState<AShadyportPlayerState>() : nullptr;
        return PS && !PS->bReturning && !PS->IsOnlyASpectator() ? PS : nullptr;
    }

    bool CanDeliver(uint8 Channel, bool bSameSquad, bool bSameGuild)
    {
        return Channel == Global || (Channel == Squad && bSameSquad) || (Channel == Guild && bSameGuild);
    }

    uint8 RelationFor(bool bOwnMessage, bool bSameSquad, bool bSameGuild, bool bEnemy)
    {
        if (bOwnMessage) return Neutral;
        if (bSameSquad) return Squadmate;
        if (bSameGuild) return Guildmate;
        return bEnemy ? Enemy : Neutral;
    }

    FString CleanMessage(const FString& Text)
    {
        FString Clean;
        Clean.Reserve(Text.Len());
        for (const TCHAR Char : Text)
        {
            if (Char == '\r' || Char == '\n' || Char == '\t') Clean.AppendChar(' ');
            else if (Char >= 32 && !(Char >= 0x7f && Char <= 0x9f) &&
                     Char != 0x061c && Char != 0x200e && Char != 0x200f &&
                     !(Char >= 0x2028 && Char <= 0x202e) && !(Char >= 0x2066 && Char <= 0x2069))
            {
                Clean.AppendChar(Char);
            }
        }
        Clean.TrimStartAndEndInline();
        return Clean;
    }
}

UShadyportChatComponent::UShadyportChatComponent()
{
    SetIsReplicatedByDefault(true);
}

void UShadyportChatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(UShadyportChatComponent, bGuildAvailable, COND_OwnerOnly);
}

void UShadyportChatComponent::SetVerifiedGuild(const FString& GuildId)
{
    if (!GetOwner() || !GetOwner()->HasAuthority()) return;
    VerifiedGuild = GuildId;
    bGuildAvailable = !VerifiedGuild.IsEmpty();
    OnChanged.Broadcast();
}

void UShadyportChatComponent::OnRep_GuildAvailable()
{
    OnChanged.Broadcast();
}

bool UShadyportChatComponent::CanUse(uint8 Channel) const
{
    const auto* PS = Participant(Cast<APlayerController>(GetOwner()));
    const auto* State = GetWorld() ? GetWorld()->GetGameState<AShadyportGameState>() : nullptr;
    return PS && State && State->bCity && CanDeliver(Channel, PS->Squad > 0, bGuildAvailable);
}

void UShadyportChatComponent::Send(uint8 Channel, const FString& Text)
{
    if (CanUse(Channel) && Text.Len() <= MaxMessageLength && !CleanMessage(Text).IsEmpty())
    {
        ServerSend(Channel, Text);
    }
}

void UShadyportChatComponent::ServerSend_Implementation(uint8 Channel, const FString& Text)
{
    if (!CanUse(Channel) || Text.Len() > MaxMessageLength) return;
    const double Now = FPlatformTime::Seconds();
    if (LastSent >= 0 && Now - LastSent < SendInterval) return;

    const FString Clean = CleanMessage(Text);
    if (Clean.IsEmpty()) return;
    LastSent = Now;

    UWorld* World = GetWorld();
    const auto* Author = Participant(Cast<APlayerController>(GetOwner()));
    const auto* State = World->GetGameState<AShadyportGameState>();
    for (auto It = World->GetPlayerControllerIterator(); It; ++It)
    {
        const auto* PC = It->Get();
        const auto* Recipient = Participant(PC);
        auto* Chat = PC ? PC->FindComponentByClass<UShadyportChatComponent>() : nullptr;
        if (!Recipient || !Chat) continue;

        const bool bSameSquad = Author->Squad > 0 && Author->Squad == Recipient->Squad;
        const bool bSameGuild = !VerifiedGuild.IsEmpty() && VerifiedGuild == Chat->VerifiedGuild;
        if (!CanDeliver(Channel, bSameSquad, bSameGuild)) continue;

        const bool bEnemy = State->bAlpha
            ? Author->RoomTeam != Recipient->RoomTeam
            : Author->Profile != ShadyportCity::Civil && Recipient->Profile != ShadyportCity::Civil &&
                Author->Profile != Recipient->Profile;
        Chat->ClientReceive(Channel, RelationFor(Author == Recipient, bSameSquad, bSameGuild, bEnemy),
                            Author->GetPlayerName(), Clean);
    }
}

void UShadyportChatComponent::ClientReceive_Implementation(uint8 Channel, uint8 Relation,
                                                           const FString& Author, const FString& Text)
{
    const FDateTime Now = FDateTime::Now();
    const FString Time = FString::Printf(TEXT("%02d:%02d"), Now.GetHour(), Now.GetMinute());
    if (Lines.Num() >= HistoryLimit) Lines.RemoveAt(0, Lines.Num() - HistoryLimit + 1);
    Lines.Add({Author, Text, Time, Channel, Relation});
    OnChanged.Broadcast();
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadyportChatPrivacyTest, "Shadyport.Chat.PrivateChannels",
                                 EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FShadyportChatPrivacyTest::RunTest(const FString& Parameters)
{
    TestTrue(TEXT("Global reaches a player without group membership"), CanDeliver(Global, false, false));
    TestTrue(TEXT("A squadmate outside the guild receives squad chat"), CanDeliver(Squad, true, false));
    TestFalse(TEXT("A guildmate outside the squad never receives squad chat"), CanDeliver(Squad, false, true));
    TestTrue(TEXT("A guildmate outside the squad receives guild chat"), CanDeliver(Guild, false, true));
    TestFalse(TEXT("A squadmate outside the guild never receives guild chat"), CanDeliver(Guild, true, false));
    TestFalse(TEXT("No private channel access without membership"), CanDeliver(Squad, false, false) || CanDeliver(Guild, false, false));
    TestFalse(TEXT("Reject unknown channels"), CanDeliver(3, true, true));
    TestEqual(TEXT("Squad colour takes precedence over guild colour"), RelationFor(false, true, true, false), Squadmate);
    TestEqual(TEXT("Own messages have neutral colour"), RelationFor(true, true, true, false), Neutral);
    TestEqual(TEXT("Single-line chat strips outer whitespace"), CleanMessage(TEXT("  Hello\nchat  ")), FString(TEXT("Hello chat")));
    return true;
}
#endif
