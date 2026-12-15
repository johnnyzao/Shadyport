#include "FugaGame.h"

#if !UE_BUILD_SHIPPING
#include "FugaCar.h"
#include "FugaContact.h"
#include "FugaShot.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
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
        GS->StartSeconds=SavedStart;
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
        UE_LOG(LogTemp,Display,TEXT("FUGA_DAMAGE %s checks=%d/154"),Passed==154 && BodyOnly && ThroughVest && Clearance ? TEXT("PASS") : TEXT("FAIL"),Passed);
        // Drive the same server path as regular play, away from level geometry.
        const FVector Garage=Centre+FVector(2500,0,0);
        auto* Car=World->SpawnActor<AFugaCar>(Garage,FRotator::ZeroRotator);
        bool Door=false, Through=false, Restored=false;
        if (Car)
        {
            GS->StartSeconds=-1;
            for (int32 Model=AFugaCar::LastGarageCar;Model>=0;--Model)
            {
                if (!Car->SelectFleetCar(Model)) { UE_LOG(LogTemp,Error,TEXT("FUGA_GLASS_MODEL FAIL select=%d"),Model); continue; }
                Target->Ride=Car;
                const FVector Head=Target->SeatedHead();
                const FVector From=Head-FVector(0,400,0);
                FHitResult First,Second;
                uint8 Surface=0;
                uint64 Anchor=0;
                FugaShot::Resolve(World,From,Head,FCollisionQueryParams::DefaultQueryParam,First,Surface,Anchor);
                const bool Pane=First.GetActor()==Car && Surface==FugaContact::Glass && Car->BreakPane(Anchor);
                Car->UpdateBodyDamage(0.f);
                FugaShot::Resolve(World,From,Head,FCollisionQueryParams::DefaultQueryParam,Second,Surface,Anchor);
                const bool Clear=Second.GetActor()==Target && FugaShot::IsHead(Second);
                UE_LOG(LogTemp,Display,TEXT("FUGA_GLASS_MODEL %s model=%d bit=%d first=%s second=%s"),
                    Pane && Clear ? TEXT("PASS") : TEXT("FAIL"),Model,int(Car->BrokenPanes),
                    *(First.ImpactPoint-Garage).ToString(),*(Second.ImpactPoint-Garage).ToString());
                Target->Ride=nullptr;
                FHitResult RepairedHit;
                const bool Repaired=Car->RepairInPlace() && !Car->BrokenPanes && Car->Pits.IsEmpty();
                if (!Repaired || !Car->PanelContact(From,Head,RepairedHit,Anchor,Surface) || Surface!=FugaContact::Glass)
                    UE_LOG(LogTemp,Error,TEXT("FUGA_GLASS_MODEL FAIL restore=%d"),Model);
            }
            Target->Ride=Car;
            Car->Driver=Target;
            Target->HP=1;
            Target->Armor=0;
            Target->ShieldUntil=0;
            Source->BotNumber=1;
            Source->bBotEast=false;
            Source->PrimaryDesign=0;
            Source->bCompact=false;
            Source->AimBot=FVector::RightVector;
            const auto Fire=[&](double Height)
            {
                Source->SetActorLocation(Garage+FVector(-22,-400,Height-Source->LowEyeHeight()));
                Source->Charge=Source->Capacity();
                Source->ServerReady=Source->EquipUntil=Source->ReloadUntil=0;
                Source->ServerAttempt_Implementation();
            };
            Fire(-8.);
            Door=Target->HP==1 && Car->BrokenPanes==0 && !Car->Pits.IsEmpty();
            const auto* Before=Car->PanelMesh();
            Fire(35.);
            Car->UpdateBodyDamage(0.f);
            if (FApp::CanEverRender())
            {
                const auto* After=Car->PanelMesh();
                const int32 Slot=Before ? Before->GetMaterialIndex(TEXT("CabinGlass")) : INDEX_NONE;
                const auto* Tint=Slot==INDEX_NONE ? nullptr : Before->GetMaterial(Slot);
                const bool Rendered=Tint && Tint->GetBlendMode()==BLEND_Translucent &&
                    After && After!=Before && After->GetNumTriangles(0)<Before->GetNumTriangles(0);
                UE_LOG(LogTemp,Display,TEXT("FUGA_GLASS_RENDER %s slot=%d before=%d after=%d"),
                    Rendered ? TEXT("PASS") : TEXT("FAIL"),Slot,Before ? Before->GetNumTriangles(0) : 0,
                    After ? After->GetNumTriangles(0) : 0);
            }
            // Former track checks on the GT's atlas islands, frame and roof.
            const auto CheckSurface=[&](FVector Begin,FVector End,uint8 Expected)
            {
                FHitResult Contact;
                uint8 Surface=0;
                uint64 Anchor=0;
                return Car->PanelContact(Garage+Begin,Garage+End,Contact,Anchor,Surface) && Surface==Expected;
            };
            const bool Intact=CheckSurface({-22,310,37},{-22,0,37},FugaContact::Glass) &&
                CheckSurface({65,0,180},{65,0,0},FugaContact::Glass) &&
                CheckSurface({-114,0,180},{-114,0,0},FugaContact::Glass) &&
                CheckSurface({-38,0,180},{-38,0,0},FugaContact::Metal) &&
                CheckSurface({-22,-310,48},{-22,0,48},FugaContact::Metal) &&
                !CheckSurface({-22,-310,37},{-22,0,37},FugaContact::Glass);
            Through=Intact && Car->BrokenPanes==4 && Target->Out() && !Target->Ride && !Car->Driver;
            FHitResult Face;
            uint8 Kind=0;
            uint64 Address=0;
            Restored=Car->RepairInPlace() && !Car->BrokenPanes &&
                Car->PanelContact(Garage+FVector(-22,-300,35),Garage+FVector(-22,0,35),Face,Address,Kind) &&
                Kind==FugaContact::Glass;
            GS->StartSeconds=SavedStart;
            Car->Destroy();
        }
        UE_LOG(LogTemp,Display,TEXT("FUGA_GLASS %s door=%d through=%d repair=%d"),
            Door && Through && Restored ? TEXT("PASS") : TEXT("FAIL"),int(Door),int(Through),int(Restored));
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
