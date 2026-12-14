#include "FugaGame.h"

#if !UE_BUILD_SHIPPING
#include "Components/CapsuleComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

struct FFugaDamageTest
{
    using HitZone=FugaRules::HitZone;
    static_assert(FugaRules::BodyZoneAt(.62,.55)==HitZone::Arms);
    static_assert(FugaRules::BodyZoneAt(-.15,.54)==HitZone::Torso);
    static_assert(FugaRules::BodyZoneAt(.61,-.55)==HitZone::Arms);
    static_assert(FugaRules::BodyZoneAt(-.16,.55)==HitZone::Legs);

    static void TestDamageZones(UWorld* World)
    {
        if (!World || World->GetNetMode()!=NM_Standalone || !World->GetAuthGameMode<AFugaGameMode>() ||
            !FParse::Param(FCommandLine::Get(),TEXT("FugaTraining"))) return;

        const FVector Centre(0,0,12000);
        const FRotator Facing(0,90,0);
        auto* Source=World->SpawnActor<AFugaCharacter>(Centre+FVector(500,0,0),Facing);
        auto* Target=World->SpawnActor<AFugaCharacter>(Centre,Facing);
        if (!Source || !Target)
        {
            if (Source) Source->Destroy();
            if (Target) Target->Destroy();
            UE_LOG(LogTemp,Error,TEXT("FUGA_DAMAGE FAIL spawn"));
            return;
        }
        Target->BotNumber=1;
        Target->bBotEast=true;
        Target->StartLife(Centre,Facing);
        // Independent expected HP deltas in documentation order, with both arms.
        constexpr int Expected[][5]={
            {93,31,25,25,22},{60,24,19,19,17},{18,12,10,10,8},{150,90,72,72,63},
            {90,30,24,24,21},{44,20,16,16,14},{36,22,18,18,15}
        };
        int Passed=0;
        for (const float Half : {92.f,FugaLocomotion::CrouchHalfHeight})
        {
            Target->GetCapsuleComponent()->SetCapsuleHalfHeight(Half);
            const FVector Points[]={{0,0,.8*Half},{0,0,0},{0,-30,0},{0,30,0},{0,0,-.5*Half}};
            for (int Bot=0;Bot<2;++Bot)
            for (int Profile=0;Profile<7;++Profile)
            {
                Source->bCompact=Profile==1;
                Source->PrimaryDesign=Profile==1 ? 0 : Profile;
                Source->BotNumber=Bot;
                for (int Index=0;Index<5;++Index)
                {
                    Target->HP=200; // Measure the full 150 before checking the normal HP cap.
                    FHitResult Hit;
                    const FVector End=Centre+Facing.RotateVector(Points[Index]);
                    World->LineTraceSingleByChannel(Hit,End+Facing.Vector()*150,End,ECC_Visibility);
                    const FVector Point=Hit.ImpactPoint;
                    if (Hit.GetActor()==Target) Source->HitRunner(Target,MakeArrayView(&Point,1));
                    const int Applied=200-Target->HP;
                    if (Applied==Expected[Profile][Index] && (Source->IsBot() ||
                        (Source->Feedback.Damage==Applied && Source->Feedback.Head==(Index==0)))) ++Passed;
                    else UE_LOG(LogTemp,Error,TEXT("FUGA_DAMAGE half=%.0f profile=%d point=%d applied=%d feedback=%d"),
                        Half,Profile,Index,Applied,Source->Feedback.Damage);
                }
            }
        }
        // Exercise the real server dispatch at fixed geometry, including all fan samples.
        auto* GS=World->GetGameState<AFugaGameState>();
        const double SavedStart=GS->StartSeconds;
        GS->StartSeconds=-1;
        Target->GetCapsuleComponent()->SetCapsuleHalfHeight(92);
        Source->SetActorLocationAndRotation(Centre-Facing.Vector()*82,Facing);
        Source->AimBot=Facing.Vector();
        Source->BotNumber=1;
        Source->PrimaryDesign=0;
        Source->ServerReady=0;
        Source->ShieldUntil=Source->Clock()+10;
        const int Initial=Source->Ammo();
        Source->bPressPending=true;
        Source->BurstLeft=2;
        Source->ServerAttempt_Implementation();
        const bool Close=Source->bTucked && !Source->bPressPending && !Source->BurstLeft &&
            Source->Ammo()==Initial && Source->ShieldUntil>Source->Clock() && !Source->ServerReady;
        Source->SetActorLocation(Centre-Facing.Vector()*98);
        Source->UpdateClearance(Facing);
        const bool Held=Source->bTucked;
        Source->UpdateClearance(FRotator::ZeroRotator);
        const bool Turned=!Source->bTucked;
        Source->SetActorLocation(Centre-Facing.Vector()*300);
        auto* Wall=NewObject<UBoxComponent>(Target);
        Wall->InitBoxExtent(FVector(100,3,150));
        Wall->SetWorldLocation(Source->GetActorLocation()+Facing.Vector()*49);
        Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Wall->SetCollisionResponseToAllChannels(ECR_Block);
        Wall->RegisterComponent();
        Source->ServerAttempt_Implementation();
        const bool AtWall=Source->bTucked && Source->Ammo()==Initial && !Source->ServerReady;
        Wall->DestroyComponent();
        Source->UpdateClearance(Facing);
        const bool Clearance=Close && Held && Turned && AtWall && !Source->bTucked;
        UE_LOG(LogTemp,Display,TEXT("FUGA_CLEARANCE %s player=%d held=%d turn=%d wall=%d clear=%d"),
            Clearance ? TEXT("PASS") : TEXT("FAIL"),Close,Held,Turned,AtWall,!Source->bTucked);
        // Clear of the proximity threshold while retaining all seven torso contacts.
        Source->SetActorLocationAndRotation(Centre-Facing.Vector()*100-FVector(0,0,68),Facing);
        for (const int Profile : {2,6})
        {
            Target->HP=100;
            Source->PrimaryDesign=Profile;
            Source->ServerReady=0;
            Source->ServerAttempt_Implementation();
            if (Target->HP==(Profile==2 ? 16 : 34)) ++Passed;
            else UE_LOG(LogTemp,Error,TEXT("FUGA_DAMAGE fan=%d hp=%d"),Profile,Target->HP);
        }
        Source->BotNumber=0;
        Target->HP=100;
        const FVector Mixed[]={Centre,Centre+FVector(0,0,75),Centre-FVector(0,0,40)};
        Source->HitRunner(Target,Mixed);
        if (Target->HP==27 && Source->Feedback.Damage==73 && Source->Feedback.Head) ++Passed;
        for (uint8 Model=1;Model<=Facetas::Count;++Model)
        {
            Source->Facet=Model;
            for (const auto Action : {Facetas::EClip::Left,Facetas::EClip::Right,Facetas::EClip::Inspect})
            {
                Target->HP=100;
                Source->FacetEvent.Begin(Model,Action,Source->Clock()-0.35);
                Source->FacetTick();
                Source->FacetTick(); // No duplicate damage on the next tick.
                const int ExpectedHP=Action==Facetas::EClip::Left ? 65 : Action==Facetas::EClip::Right ? 35 : 100;
                if (Target->HP==ExpectedHP && !Source->Feedback.Head) ++Passed;
                else UE_LOG(LogTemp,Error,TEXT("FUGA_DAMAGE facet=%d action=%d hp=%d"),Model,int(Action),Target->HP);
            }
        }
        GS->StartSeconds=SavedStart;
        Source->Facet=0;
        // Distance falloff measured from the shooter to each contact.
        struct FRange { int Profile; double Metres; bool Head; int Expected; };
        constexpr FRange Ranges[]={{0,15,true,93},{0,40,true,72},{0,100,true,51},{0,100,false,17},{3,100,true,131},{2,30,false,2}};
        for (const FRange& R : Ranges)
        {
            Source->PrimaryDesign=R.Profile;
            Source->BotNumber=0;
            Source->SetActorLocation(Centre-Facing.Vector()*R.Metres*100.);
            Target->HP=200;
            const FVector Contact=R.Head ? Centre+FVector(0,0,75) : Centre;
            Source->HitRunner(Target,MakeArrayView(&Contact,1));
            const int Applied=200-Target->HP;
            if (Applied==R.Expected && Source->Feedback.Damage==Applied && Source->Feedback.Head==R.Head) ++Passed;
            else UE_LOG(LogTemp,Error,TEXT("FUGA_DAMAGE range profile=%d metres=%.0f applied=%d expected=%d"),R.Profile,R.Metres,Applied,R.Expected);
        }
        Source->SetActorLocation(Centre+FVector(500,0,0));
        Source->PrimaryDesign=3;
        // Explicit server masks take precedence over the height fallback.
        const FVector High=Centre+FVector(0,0,75);
        Target->HP=100;
        Target->Armor=100;
        Source->HitRunner(Target,MakeArrayView(&High,1),0);
        const bool BodyOnly=Target->HP==100 && Target->Armor==10 &&
            Source->Feedback.Damage==90 && !Source->Feedback.Head;
        Target->HP=100;
        Target->Armor=100;
        Source->HitRunner(Target,MakeArrayView(&Centre,1),1);
        const bool ThroughVest=Target->HP==50 && Target->Armor==0 &&
            Source->Feedback.Damage==150 && Source->Feedback.Head;
        UE_LOG(LogTemp,Display,TEXT("FUGA_VEST_ZONES %s"),BodyOnly && ThroughVest ? TEXT("PASS") : TEXT("FAIL"));
        Target->Armor=0;
        Target->HP=7;
        Target->ShieldUntil=Target->Clock()+10;
        Source->HitRunner(Target,MakeArrayView(&Centre,1));
        if (Target->HP==7) ++Passed;
        Target->ShieldUntil=0;
        Target->bBotEast=false;
        Source->HitRunner(Target,MakeArrayView(&Centre,1));
        if (Target->HP==7) ++Passed;
        Target->bBotEast=true;
        Source->BotNumber=0;
        Source->HitRunner(Target,MakeArrayView(&Centre,1));
        if (Target->HP==0 && Target->Out() && Source->Feedback.Damage==7 && Source->KOs==1) ++Passed;
        Target->StartLife(Centre,Facing);
        Source->HitRunner(Target,MakeArrayView(&Centre,1));
        if (Target->HP<100 && Target->ShieldUntil==0) ++Passed;
        Source->StartLife(Centre+FVector(500,0,0),Facing);
        if (FMath::IsNearlyEqual(Source->ShieldUntil-Source->Clock(),2.5,0.001)) ++Passed;
        UE_LOG(LogTemp,Display,TEXT("FUGA_DAMAGE %s checks=%d/163"),Passed==163 && BodyOnly && ThroughVest && Clearance ? TEXT("PASS") : TEXT("FAIL"),Passed);
        Target->Destroy();
        Source->Destroy();
    }
};
namespace
{
    FAutoConsoleCommandWithWorld DamageZoneTest(TEXT("Fuga.TestDamageZones"),TEXT("Check training HP deltas."),
        FConsoleCommandWithWorldDelegate::CreateStatic(&FFugaDamageTest::TestDamageZones));
}
#endif
