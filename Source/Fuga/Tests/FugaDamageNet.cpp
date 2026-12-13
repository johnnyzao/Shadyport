#include "FugaDamageNet.h"
#include "FugaGame.h"

#if !UE_BUILD_SHIPPING
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
    struct FDamageCase
    {
        int Model,Zone,Loss;
        int Life=100;
        bool Close=false;
        bool Shield=false;
        int Range=0;
        bool Third=false;
        int Lateral=0;
        int Pitch=0;
    };
    TArray<FDamageCase> DamageCases()
    {
        TArray<FDamageCase> Out;
        constexpr int Values[][5]={{93,31,25,25,22},{60,24,19,19,17},{18,12,10,10,8},
            {100,90,72,72,63},{90,30,24,24,21},{44,20,16,16,14},{36,22,18,18,15}};
        for (int Model=0;Model<7;++Model)
            for (int Zone=0;Zone<5;++Zone) Out.Add(FDamageCase{Model,Zone,Values[Model][Zone]});
        Out.Add(FDamageCase{2,1,84,100,true});
        Out.Add(FDamageCase{6,1,66,100,true});
        for (int Model=7;Model<10;++Model)
        {
            Out.Add(FDamageCase{Model,0,35,100,true});
            Out.Add(FDamageCase{Model,1,65,100,true});
        }
        Out.Add(FDamageCase{0,1,0,100,false,true});
        Out.Add(FDamageCase{7,0,0,100,true,true});
        Out.Add(FDamageCase{0,1,7,7});
        Out.Add(FDamageCase{6,1,41,41,true});
        Out.Add(FDamageCase{8,1,17,17,true});
        for (int Range : {500,4400,4600,8000,12000})
            for (bool Third : {false,true})
                Out.Add(FDamageCase{0,0,93,100,false,false,Range,Third});
        for (int Pitch : {-12,12})
            Out.Add(FDamageCase{0,0,93,100,false,false,4600,true,0,Pitch});
        for (int Side : {-32,32})
            Out.Add(FDamageCase{0,0,0,100,false,false,4600,true,Side});
        return Out;
    }

    uint64 DigitFrame=0;
    double DrawnHit=-10;
    int Displayed=0,Place=1;
}

bool FFugaDamageNet::Enabled()
{
    static const bool Active=FParse::Param(FCommandLine::Get(),TEXT("FugaDamageNet")) &&
        FParse::Param(FCommandLine::Get(),TEXT("FugaTraining"));
    return Active;
}

// Capture the digit tiles submitted by the real HUD, units first. Ignore icons.
void FFugaDamageNet::ObserveTile(bool Mare,int Tile,double HitAt)
{
    const int Digit=Tile-(Mare ? 48 : 52);
    if (Digit<0 || Digit>9) return;
    if (DigitFrame!=GFrameCounter) { DigitFrame=GFrameCounter; Displayed=0; Place=1; }
    DrawnHit=HitAt;
    Displayed+=Digit*Place;
    Place*=10;
}

void FFugaDamageNet::Tick(AFugaCharacter& Runner)
{
    UWorld* World=Runner.GetWorld();
    const bool Server=World->GetNetMode()==NM_DedicatedServer;
    if (!Server && (World->GetNetMode()!=NM_Client || !Runner.IsLocallyControlled())) return;
    const auto* PS=Runner.GetPlayerState<AFugaPlayerState>();
    const auto* GS=World->GetGameState<AFugaGameState>();
    if (!PS || PS->Seat<0 || !GS || GS->Elapsed()<0 || !Runner.GetController()) return;
    const bool Victim=PS->bEast;
    if (Server && Victim) return;
    static const auto Cases=DamageCases();
    static int Index=0,Phase=0,Before=0;
    static double Since=0,PreviousHit=0;
    static uint64 StartFrame=0;
    if (!Cases.IsValidIndex(Index)) return;
    const auto& C=Cases[Index];
    const int Facet=C.Model>=7 ? C.Model-6 : 0;
    const double Now=World->GetTimeSeconds();
    static const FString Dir=[]()
    {
        FString Log;
        FParse::Value(FCommandLine::Get(),TEXT("abslog="),Log);
        FPaths::NormalizeFilename(Log);
        return FPaths::GetPath(Log);
    }();
    if (!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("damage-net-"))) return;
    // Files carry only synchronization signals. HP, confirmations and input use Unreal networking.
    const auto Path=[&](const TCHAR* Name){ return Dir/FString::Printf(TEXT("%02d-%s"),Index,Name); };
    const auto Has=[&](const TCHAR* Name){ return FPaths::FileExists(Path(Name)); };
    const auto Signal=[&](const TCHAR* Name){ FFileHelper::SaveStringToFile(TEXT("1"),*Path(Name)); };
    const auto* Role=Server ? TEXT("server") : Victim ? TEXT("victim") : TEXT("attacker");
    if (Phase && Now-Since>12.)
    {
        UE_LOG(LogTemp,Error,TEXT("FUGA_NET FAIL role=%s case=%d phase=%d hp=%d model=%d facet=%d display=%d pos=%s"),
            Role,Index,Phase,Runner.HP,Runner.DesignIndex(),Runner.Facet,Displayed,*Runner.GetActorLocation().ToString());
        Index=-1;
        return;
    }
    const FVector Origin(-12000,-11500,5000);
    const double Side[]={0,0,-30,30,0}, Height[]={74,0,0,0,-45};
    const FRotator Look(C.Pitch,0,0);
    const FVector Shoulder=C.Third ? Look.RotateVector(FVector(-257,82,21)) : FVector::ZeroVector;
    const FVector End=C.Range ? Origin+FVector(0,C.Lateral,68-74)+Shoulder+Look.Vector()*(C.Range+(C.Third ? 257 : 0)) :
        Origin+FVector(C.Close ? 90 : 1700,Facet ? 0 : Side[C.Zone],68-(Facet ? 0 : Height[C.Zone]));
    if (Server)
    {
        AFugaCharacter* Target=nullptr;
        for (TActorIterator<AFugaCharacter> It(World);It;++It)
            if (It->GetController() && !It->IsBot() && It->East()) { Target=*It; break; }
        if (!Target) return;
        if (!Phase)
        {
            if (Target->Out()) { Target->StartLife(End,FRotator::ZeroRotator); return; }
            if (Target->bRagdoll) return;
            for (auto* P : {&Runner,Target})
            {
                P->GetCharacterMovement()->StopMovementImmediately();
                P->GetCharacterMovement()->DisableMovement();
                P->GetController()->SetControlRotation(FRotator::ZeroRotator);
                P->SetActorLocationAndRotation(P==Target ? End : Origin,FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
                P->ShieldUntil=0;
                P->ForceNetUpdate();
            }
            Runner.Facet=Facet;
            Runner.bCompact=C.Model==1;
            Runner.PrimaryDesign=Facet || Runner.bCompact ? 0 : C.Model;
            Runner.Charge=Runner.SpareCharge=10;
            Runner.ReloadUntil=Runner.EquipUntil=Runner.ServerReady=0;
            Runner.FacetEvent={};
            Target->HP=C.Life;
            Target->HealAt=Target->Clock()+15;
            if (C.Shield) Target->ShieldUntil=Target->Clock()+15;
            Before=Target->HP;
            Signal(TEXT("setup"));
            Since=Now;
            Phase=1;
            return;
        }
        if (!Has(TEXT("seen")) || !Has(TEXT("drawn"))) return;
        const int Loss=Before-Target->HP;
        UE_LOG(LogTemp,Display,TEXT("FUGA_NET %s role=server case=%d value=%d model=%d zone=%d"),
            Loss==C.Loss ? TEXT("OK") : TEXT("FAIL"),Index,Loss,C.Model,C.Zone);
        Signal(TEXT("next"));
    }
    else
    {
        Runner.GetController()->SetControlRotation(FRotator::ZeroRotator);
        if (!Phase)
        {
            if (!Has(TEXT("setup"))) return;
            Since=Now;
            Phase=1;
        }
        if (Phase==1)
        {
            if (!Runner.OnFootNow() || !Runner.GetActorLocation().Equals(Victim ? End : Origin,2.)) return;
            if (Victim)
            {
                if (Runner.HP!=C.Life) return;
                Before=Runner.HP;
                Signal(TEXT("ready"));
            }
            else
            {
                if (Runner.Facet!=Facet || (!Facet && Runner.DesignIndex()!=C.Model) || !Has(TEXT("ready"))) return;
                PreviousHit=Runner.Feedback.HitAt;
                StartFrame=GFrameCounter;
                if (Facet) Runner.ServerFacetGesture(Facet,uint8(C.Zone ? Facetas::EClip::Right : Facetas::EClip::Left));
                else Runner.ServerViewAttempt(Look,C.Third ? 255 : 0,0,false);
                Signal(TEXT("sent"));
            }
            Since=Now;
            Phase=2;
            return;
        }
        if (Phase==2)
        {
            if (!Has(TEXT("sent"))) { Since=Now; return; }
            if (!C.Loss && Now-Since<1.3) return;
            if (C.Loss && (Victim ? Runner.HP==Before : Runner.Feedback.HitAt==PreviousHit || DigitFrame<=StartFrame || DrawnHit!=Runner.Feedback.HitAt)) return;
            const int Value=Victim ? Before-Runner.HP : Runner.Feedback.HitAt==PreviousHit ? 0 : Displayed;
            const bool Ok=Value==C.Loss && (Victim || !C.Loss || Runner.Feedback.Damage==Value);
            UE_LOG(LogTemp,Display,TEXT("FUGA_NET %s role=%s case=%d value=%d before=%d hp=%d"),
                Ok ? TEXT("OK") : TEXT("FAIL"),Role,Index,Value,Before,Runner.HP);
            Signal(Victim ? TEXT("seen") : TEXT("drawn"));
            Phase=3;
        }
        if (!Has(TEXT("next"))) return;
    }
    Phase=0;
    if (++Index==Cases.Num()) UE_LOG(LogTemp,Display,TEXT("FUGA_NET DONE role=%s count=%d"),Role,Index);
}
#endif
