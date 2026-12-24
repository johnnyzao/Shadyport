#if !UE_BUILD_SHIPPING
#include "ShadyportDownTest.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameMode.h"
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportAdminMenu.h"
#include "ShadyportPings.h"
#include "UnrealClient.h"
#include "ShadyportDownRules.h"
#include "ShadyportTradeRules.h"
#include "EngineUtils.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// -ShadyportDownTest on the TestZone: knockdown, bleeding, revive, squad loss, syringe, interruption and finish.
// Runs on the standalone server with the local player and two bots, then quits.
namespace
{
    int32 Step=0, Failures=0, HealthAtRevive=0;
    double Mark=0;
    double Deadline=0;
    TWeakObjectPtr<AShadyportCharacter> Mate, Rival, Lent;

    void Check(bool bOk,const TCHAR* What,const FString& Detail)
    {
        if (!bOk) ++Failures;
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_DOWN_TEST %s %s %s"),bOk ? TEXT("ok") : TEXT("FAIL"),What,*Detail);
    }
    FString State(const AShadyportCharacter& P)
    {
        return FString::Printf(TEXT("hp=%d knocked=%d downhp=%d out=%d use=%d"),P.HP,int32(P.bKnocked),P.DownHP,int32(P.Out()),int32(P.Consuming));
    }
}

bool FShadyportDownTest::Enabled()
{
    static const bool bOn=FParse::Param(FCommandLine::Get(),TEXT("ShadyportDownTest"));
    return bOn;
}

void FShadyportDownTest::Tick(AShadyportGameMode& Mode)
{
    if (Step<0) return;
    UWorld* World=Mode.GetWorld();
    AShadyportCharacter* P=nullptr;
    for (TActorIterator<AShadyportCharacter> It(World);It;++It)
        if (!It->IsBot() && It->IsLocallyControlled()) P=*It;
    if (!P) return;
    auto* PC=Cast<AShadyportPlayerController>(P->GetController());
    auto* PS=P->GetPlayerState<AShadyportPlayerState>();
    const double Now=P->Clock();
    AShadyportCharacter* B=Mate.Get();
    const auto Keep=[&]()
    {
        // The squad mate stays beside the player and nobody else interferes.
        P->ShieldUntil=Now+60;
        if (B && !B->Out())
        {
            B->ShieldUntil=Now+60;
            // Out of the bot's own revive reach while the bleeding is measured; step 2 brings it in.
            B->SetActorLocation(P->GetActorLocation()+P->GetActorRightVector()*(Step<=2 ? 300. : (Step==41 || Step==43) ? 190. : 120.),false,nullptr,ETeleportType::TeleportPhysics);
        }
    };
    const auto Next=[&](double Wait){ ++Step; Mark=Now+Wait; };
    if (Now<Mark) { Keep(); return; }
    switch (Step)
    {
    case 0:
        Mark=Now+4;
        ++Step;
        return;
    case 1:
    {
        for (TActorIterator<AShadyportCharacter> It(World);It;++It)
        {
            if (!It->IsBot() || It->Out() || !It->GetPlayerState<AShadyportPlayerState>()) continue;
            if (!Mate.IsValid()) Mate=*It;
            else if (!Rival.IsValid()) Rival=*It;
        }
        B=Mate.Get();
        if (!B || !Rival.IsValid() || !PS || !PC)
        {
            Check(false,TEXT("setup"),TEXT("needs the player and two bots with a player state"));
            Step=99;
            return;
        }
        B->bBotEast=P->East();
        Rival->bBotEast=!P->East();
        PS->Squad=B->GetPlayerState<AShadyportPlayerState>()->Squad=99;
        Keep();
        P->HP=0;
        Mode.Fall(P);
        Check(P->Downed() && P->DownHP==ShadyportDown::Health,TEXT("knocked_with_mate"),State(*P));
        Next(3);
        return;
    }
    case 2:
        Check(P->Downed() && P->DownHP>=141 && P->DownHP<=144,TEXT("bleeds"),State(*P));
        B->SetActorLocation(P->GetActorLocation()+P->GetActorRightVector()*120.,false,nullptr,ETeleportType::TeleportPhysics);
        P->GiveUpInput(true);
        Check(Mode.SquadInteract(B) && !P->UseStart && P->Rescuer==B && B->Patient==P,TEXT("revive_starts"),State(*P));
        HealthAtRevive=P->DownHP;
        Step=40;
        Mark=Now+1;
        return;
    case 40:
        Check(P->DownHP==HealthAtRevive,TEXT("no_bleed_while_reviving"),State(*P));
        B->ReleaseUse();
        Check(!B->Patient && !P->Rescuer && P->Downed(),TEXT("release_frees_patient"),State(*P));
        Next(1.3);
        Keep();
        return;
    case 41:
        Check(Mode.SquadInteract(B) && FMath::Abs(P->RescueStart-Now)<.05,TEXT("revive_decay_to_zero"),State(*P));
        Next(3);
        return;
    case 42:
        B->ReleaseUse();
        Check(!P->Rescuer && FMath::Abs(P->RescueEnd-Now-3.)<.15,TEXT("revive_release_at_three"),State(*P));
        Next(1);
        Keep();
        return;
    case 43:
        Check(Mode.SquadInteract(B) && P->Rescuer==B && FMath::Abs(Now-P->RescueStart-2.)<.15 &&
            FMath::Abs(P->RescueEnd-Now-3.)<.15,TEXT("revive_resume_3_minus_1"),State(*P));
        Step=3;
        Mark=Now+3.4;
        return;
    case 3:
        Check(!P->bKnocked && P->HP==ShadyportDown::ReviveHealth && !B->Patient,TEXT("revived_50"),State(*P));
        P->Armor=10;
        Step=30;
        Mark=Now+6;
        return;
    case 30:
        // Health and plates only come back through items, however long the runner stays out of a fight.
        Check(P->HP==ShadyportDown::ReviveHealth && P->Armor==10,TEXT("no_passive_recovery"),
            State(*P)+FString::Printf(TEXT(" armor=%d"),P->Armor));
        // Falling out of the map moves a living runner back, it does not heal.
        P->SetActorLocation(P->GetActorLocation()-FVector(0,0,600),false,nullptr,ETeleportType::TeleportPhysics);
        Next(.5);
        return;
    case 31:
        Check(P->GetActorLocation().Z>-180 && P->HP==ShadyportDown::ReviveHealth && P->Armor==10,TEXT("return_keeps_health"),
            State(*P)+FString::Printf(TEXT(" armor=%d z=%.0f"),P->Armor,P->GetActorLocation().Z));
        P->Knock();
        P->DownHP=60;
        P->SetActorLocation(P->GetActorLocation()-FVector(0,0,600),false,nullptr,ETeleportType::TeleportPhysics);
        Next(.5);
        return;
    case 32:
        Check(P->GetActorLocation().Z>-180 && P->Downed() && !P->HP && P->DownHP>50 && P->DownHP<=60,TEXT("return_keeps_knock"),State(*P));
        P->StandUp(ShadyportDown::ReviveHealth);
        Step=3;
        P->HP=0;
        Mode.Fall(P);
        Mode.Eliminate(B);
        Check(P->Downed(),TEXT("last_mate_lost_keeps_knock"),State(*P));
        Mode.LeaveSquad(PS);
        Check(P->Downed(),TEXT("leaving_squad_keeps_knock"),State(*P));
        P->StandUp(ShadyportDown::ReviveHealth);
        P->HP=0;
        Mode.Fall(P);
        Check(!P->SquadId() && !P->CarriesSyringe() && P->Downed(),TEXT("solo_no_syringe_knocks"),State(*P));
        P->DownHP=1;
        Next(.5);
        return;
    case 4:
        if (P->Out() || B->Out()) { Mark=Now+.5; return; }
        PS->Squad=0;
        PC->Wallet.Carry+=ShadyportTrade::Unit(ShadyportTrade::Syringe);
        P->HP=0;
        Mode.Fall(P);
        Check(P->Downed(),TEXT("solo_syringe_knocks"),State(*P));
        P->GiveUpInput(true);
        P->TryPickup();
        Check(!P->UseStart && P->Consuming==ShadyportTrade::Syringe,TEXT("syringe_starts"),State(*P));
        P->ReleaseUse();
        Check(!PC->Applying && !P->Consuming && P->Downed() && P->CarriesSyringe(),TEXT("release_keeps_syringe"),State(*P));
        P->TryPickup();
        Next(3);
        return;
    case 5:
        Check(P->Downed() && P->DownHP==ShadyportDown::Health,TEXT("no_bleed_while_injecting"),State(*P));
        P->ReleaseUse();
        Mark=Now+1;
        Step=50;
        return;
    case 50:
        Check(P->Downed() && !P->Consuming && P->CarriesSyringe() && P->DownHP<ShadyportDown::Health,
            TEXT("syringe_decay_bleeds"),State(*P));
        P->TryPickup();
        Check(P->Consuming==ShadyportTrade::Syringe && FMath::Abs(Now-P->ConsumeStart-2.)<.15 &&
            FMath::Abs(PC->ApplyEnd-Now-2.)<.15,TEXT("syringe_resume_3_minus_1"),State(*P));
        Step=5;
        Next(2.4);
        return;
    case 6:
        Check(!P->bKnocked && P->HP==ShadyportDown::SyringeHealth &&
            !ShadyportTrade::Amount(PC->Wallet.Carry,ShadyportTrade::Syringe),TEXT("syringe_stands_50"),State(*P));
        PC->Wallet.Carry+=ShadyportTrade::Unit(ShadyportTrade::Syringe);
        P->HP=0;
        Mode.Fall(P);
        P->TryPickup();
        Next(1);
        return;
    case 7:
        P->ReleaseUse();
        Mark=Now+1.3;
        Step=51;
        return;
    case 51:
        P->TryPickup();
        Check(P->Consuming==ShadyportTrade::Syringe && FMath::Abs(P->ConsumeStart-Now)<.05,
            TEXT("syringe_decay_to_zero"),State(*P));
        Step=52;
        Mark=Now+.5;
        return;
    case 52:
        Step=7;
        P->DownHP-=10;
        Next(.3);
        return;
    case 8:
        Check(P->Downed() && P->Consuming==ShadyportTrade::Syringe && PC->Applying==ShadyportTrade::Syringe &&
            P->CarriesSyringe() && PC->ApplyEnd==P->ConsumeEnd,
            TEXT("nonlethal_damage_keeps_syringe"),State(*P));
        Check(Mode.SquadInteract(B)==false || !P->Rescuer,TEXT("no_revive_outside_squad"),State(*P));
        Next(.1);
        return;
    case 9:
    {
        P->ShieldUntil=0;
        auto* R=Rival.Get();
        const int32 Before=R->KOs;
        // Somebody else knocked the player, with another weapon: the feed must show that weapon.
        const uint8 KnockWeapon=R->DesignIndex()==4 ? 5 : 4;
        if (B) P->DownCredit=B->KillCredit(*P,false,false,KnockWeapon);
        for (int32 Shot=0;Shot<40 && !P->Out();++Shot)
        {
            const FVector Body=P->GetActorLocation();
            R->HitRunner(P,MakeArrayView(&Body,1));
        }
        Check(P->Out() && R->KOs==Before+1,TEXT("finisher_eliminates"),State(*P));
        const auto* Feed=World->GetGameState<AShadyportGameState>();
        Check(B && Feed && !Feed->Kills.IsEmpty() && Feed->Kills.Last().WeaponId==KnockWeapon,TEXT("feed_credits_knocker"),State(*P));
        PC->Wallet.Carry&=~(uint64(15)<<((ShadyportTrade::Syringe-ShadyportTrade::FirstStock)*4));
        if (auto* MS=B ? B->GetPlayerState<AShadyportPlayerState>() : nullptr) MS->Squad=0;
        Mate.Reset();
        Next(6);
        return;
    }
    case 10:
    {
        // Admin menu, Tests tab: lend a TestZone bot, take two hits, and the bot walks over to revive.
        PS->Squad=0;
        P->ShieldUntil=Now+60;
        const FString Joined=FShadyportAdminMenu::SquadBot(*P);
        for (TActorIterator<AShadyportCharacter> It(World);It;++It)
            if (It->IsBot() && PS->Squad && It->SquadId()==PS->Squad) Lent=*It;
        auto* L=Lent.Get();
        const auto* LS=L ? L->GetPlayerState<AShadyportPlayerState>() : nullptr;
        Check(LS && LS->GuildTag==TEXT("FOZ") && LS->GuildLook>=0 && LS->GetPlayerName()==TEXT("Marujo"),TEXT("admin_squad_bot_joins"),Joined);
        if (!L) { Step=99; return; }
        Check(ShadyportPings::AreAllies(*P,*L) && ShadyportPings::AreAllies(*L,*P),TEXT("admin_squad_bot_is_ally"),TEXT(""));
        // Face the bot for the nametag capture.
        PC->SetControlRotation(FRotator(-4,(L->GetActorLocation()-P->GetActorLocation()).Rotation().Yaw,0));
        Next(2.5);
        return;
    }
    case 11:
    {
        P->ShieldUntil=Now+60;
        FString Shot;
        if (FParse::Value(FCommandLine::Get(),TEXT("DownShot="),Shot)) FScreenshotRequest::RequestScreenshot(Shot,true,false);
        Next(.5);
        return;
    }
    case 12:
    {
        auto* L=Lent.Get();
        if (!L) { Step=99; return; }
        L->SetActorLocation(P->GetActorLocation()+P->GetActorForwardVector()*600.,false,nullptr,ETeleportType::TeleportPhysics);
        auto& Menu=PC->AdminMenu();
        Menu.RefreshCatalog();
        const auto* Vest=Menu.Items.FindByPredicate([](const FShadyportAdminMenu::FEntry& Item)
        {
            return Item.Kind==FShadyportAdminMenu::TestAction && Item.Name==TEXT("Hit vest");
        });
        Check(Vest!=nullptr,TEXT("admin_vest_button"),State(*P));
        if (Vest)
        {
            const int32 HP=P->HP, Armor=P->Armor;
            P->Armor=100;
            for (int32 Expected : {40,0,0})
            {
                Menu.Apply(*PC,*P,*Vest,false);
                Check(P->HP==HP && P->Armor==Expected,TEXT("admin_vest_only"),Menu.Status);
            }
            P->Armor=Armor;
        }
        FShadyportAdminMenu::TakeHit(*P);
        const FString Hit=FShadyportAdminMenu::TakeHit(*P);
        Check(P->Downed(),TEXT("admin_take_hit_knocks"),Hit+TEXT(" ")+State(*P));
        Deadline=Now+18;
        Next(0);
        return;
    }
    case 13:
        P->ShieldUntil=Now+60;
        if (P->Downed() && Now<Deadline) return;
        Check(!P->bKnocked && !P->Out() && P->HP==ShadyportDown::ReviveHealth,TEXT("admin_squad_bot_revives"),State(*P));
        Next(0);
        return;
    case 14:
    {
        const FString Left=FShadyportAdminMenu::SquadBot(*P);
        auto* L=Lent.Get();
        const auto* LS=L ? L->GetPlayerState<AShadyportPlayerState>() : nullptr;
        Check(LS && LS->Squad==0 && LS->GuildTag.IsEmpty() && PS->Squad==0,TEXT("admin_squad_bot_leaves"),Left);
        P->HP=0;
        Mode.Fall(P);
        P->GiveUpInput(true);
        Check(P->UseStart>0 && P->Downed(),TEXT("give_up_started"),State(*P));
        P->GiveUpInput(false);
        Next(ShadyportDown::GiveUpSeconds+.25);
        return;
    }
    case 15:
        Check(!P->UseStart && P->Downed(),TEXT("give_up_cancelled"),State(*P));
        P->GiveUpInput(true);
        Next(ShadyportDown::GiveUpSeconds+.25);
        return;
    case 16:
        Check(P->Out(),TEXT("give_up_eliminated"),State(*P));
        Step=99;
        return;
    default:
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_DOWN_TEST %s failures=%d"),Failures ? TEXT("FAILED") : TEXT("PASSED"),Failures);
        Step=-1;
        if (FParse::Param(FCommandLine::Get(),TEXT("DownExit")))
            UKismetSystemLibrary::QuitGame(World,nullptr,EQuitPreference::Quit,false);
        return;
    }
}
#endif
