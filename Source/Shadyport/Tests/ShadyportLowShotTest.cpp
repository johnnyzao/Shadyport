#include "ShadyportGameState.h"
#include "ShadyportGameMode.h"
#include "ShadyportCharacter.h"

#if !UE_BUILD_SHIPPING
#include "ShadyportBodyMesh.h"
#include "ShadyportShoulderCover.h"
#include "ShadyportCar.h"
#include "ShadyportContact.h"
#include "ShadyportFpsRules.h"
#include "ShadyportLocomotion.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"

// Third-person shots beside a car: the eyes must clear the car, standing or crouched.
struct FShadyportLowShotTest
{
    static void Run(UWorld* World)
    {
        if (!World || World->GetNetMode()!=NM_Standalone || !World->GetAuthGameMode<AShadyportGameMode>() ||
            !World->GetMapName().EndsWith(TEXT("TestZone"))) return;

        auto* GS=World->GetGameState<AShadyportGameState>();
        TGuardValue<bool> Training(GS->bCity,false);
        TGuardValue<double> Started(GS->StartSeconds,-1);
        const FVector Garage(6000,0,12000);
        const double Ground=Garage.Z-73;
        auto* Car=World->SpawnActor<AShadyportCar>(Garage,FRotator::ZeroRotator);
        bool bPassed=Car!=nullptr;
        for (const bool bLow:{false,true})
        {
            auto* Runner=World->SpawnActor<AShadyportCharacter>(Garage-FVector(0,900,0),FRotator(0,90,0));
            if (!Car || !Runner) { bPassed=false; break; }
            Runner->BotNumber=1;
            Runner->StartLife(Runner->GetActorLocation(),FRotator(0,90,0));
            Runner->PrimaryDesign=0;
            Runner->bCompact=false;
            // Without a controller the runner has no movement mode, and cannot crouch.
            Runner->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
            Runner->Charge=Runner->Capacity();
            Runner->SelectDesign(Runner->DesignIndex(),true);
            const bool Stowed=Runner->bHolstered;
            Runner->SelectDesign(Runner->DesignIndex(),true);
            const double Delay=Runner->EquipUntil-Runner->Clock();
            const int32 Loaded=Runner->Ammo();
            Runner->ResolveAttempt(FRotator::ZeroRotator,1,0,1);
            const bool Blocked=Runner->Ammo()==Loaded;
            Runner->EquipUntil=Runner->Clock();
            Runner->ResolveAttempt(FRotator::ZeroRotator,1,0,1);
            const bool Ready=Runner->Ammo()==Loaded-1;
            const bool Redraw=Stowed && !Runner->bHolstered && FMath::IsNearlyEqual(Delay,.15,.0001) && Blocked && Ready;
            bPassed&=Redraw;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_REDRAW %s delay=%.3f blocked=%d ready=%d"),
                Redraw ? TEXT("PASS") : TEXT("FAIL"),Delay,int(Blocked),int(Ready));
            if (bLow && (!Runner->SetLowHeight(ShadyportLocomotion::CrouchHalfHeight) || Runner->LowEyeHeight()>30.f))
            {
                bPassed=false;
                UE_LOG(LogTemp,Error,TEXT("SHADYPORT_LOWSHOT FAIL crouch"));
            }
            // Settle the crouch blend that sets the height of the shoulder camera.
            auto* Pose=CastChecked<UShadyportBodyMesh>(Runner->GetMesh());
            Pose->UpdateLocomotion(bLow,0,0,FVector::ZeroVector,2.f);
            Pose->RefreshBoneTransforms();
            if (!FMath::IsNearlyEqual(Pose->ShoulderHeight(),bLow ? 139.f : 160.f,.1f)) bPassed=false;
            const double Half=Runner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

            bool CheckedBlocked=false,CheckedOpen=false;
            int32 Raised=0;
            Runner->bBotEast=false;
            // Returns whether the car took the shot, with the panes under the reticle already broken.
            // Seen: the reticle was on the car. Side: the line from the body to the same aim point meets it,
            // as with a pillar beside an open window. This must intercept the shot.
            const auto Shoot=[&](const FRotator& View,float Aim,bool& bSeen,bool& bSide,bool& bFired,float Side=1.f)
            {
                Car->RepairInPlace();
                Runner->Charge=Runner->Capacity();
                Runner->ServerReady=Runner->EquipUntil=Runner->ReloadUntil=0;
                const FVector Eye=Runner->GetActorLocation()+FVector(0,0,Runner->LowEyeHeight());
                Runner->Eyes->SetRelativeLocation(FVector(0,0,Runner->LowEyeHeight()));
                const FVector Lens=Runner->ShoulderCamera(Eye,View,Aim,Side);
                const FVector Way=ShadyportFps::SampleDirection(View,Runner->DesignIndex(),0,0,0);
                // Bots have a 45 m range. A longer ray changes the parallax at panel edges.
                const FVector End=Lens+Way*(4500.+FVector::DotProduct(Eye-Lens,Way));
                FHitResult Sight;
                uint8 Kind=0;
                uint64 Address=0;
                ShadyportContact::Resolve(World,Lens,End,FCollisionQueryParams(SCENE_QUERY_STAT(LowShotTest),false,Runner),Sight,Kind,Address);
                for (int32 Pane=0;Pane<8 && Sight.GetActor()==Car && Kind==ShadyportContact::Glass && Car->BreakPane(Address);++Pane)
                {
                    Sight=FHitResult();
                    ShadyportContact::Resolve(World,Lens,End,FCollisionQueryParams(SCENE_QUERY_STAT(LowShotTest),false,Runner),Sight,Kind,Address);
                }
                const auto Broken=Car->BrokenPanes;
                bSeen=Sight.GetActor()==Car;
                const FVector Seen=Sight.bBlockingHit ? FVector(Sight.ImpactPoint) : End;
                FHitResult Body;
                // The body covers the shot from the gun line, not from the eyes.
                const FVector Gun=ShadyportShoulderCover::Gun(Eye,Lens,FRotationMatrix(View).GetUnitAxis(EAxis::Y));
                ShadyportContact::Resolve(World,Gun,Seen,
                    FCollisionQueryParams(SCENE_QUERY_STAT(LowShotTest),false,Runner),Body,Kind,Address);
                bSide=Body.GetActor()==Car;
                // Crouched, the exposed head clears a bonnet that only covers the eyes.
                if (bSide && bLow)
                {
                    FCollisionQueryParams Geometry(SCENE_QUERY_STAT(LowShotOver),false,Runner);
                    FVector Top;
                    if (ShadyportShoulderCover::Over(*World,*Runner,Gun,Seen,Geometry,Top)) { bSide=false; ++Raised; }
                }
                // Confirm damage with a real opponent on the camera ray, then remove
                // them so the remaining fleet sweep still measures vehicle contacts.
                AShadyportCharacter* Opponent=nullptr;
                if (!bSeen && !Sight.bBlockingHit && (!CheckedBlocked || !CheckedOpen))
                {
                    const FVector Position=Lens+Way*1100.;
                    FHitResult NearCover;
                    ShadyportContact::Resolve(World,Gun,Position,
                        FCollisionQueryParams(SCENE_QUERY_STAT(LowShotTarget),false,Runner),NearCover,Kind,Address);
                    if ((bSide && !CheckedBlocked && NearCover.GetActor()==Car && Kind!=ShadyportContact::Glass) ||
                        (!bSide && !CheckedOpen && !NearCover.bBlockingHit))
                    {
                        Opponent=World->SpawnActor<AShadyportCharacter>(Position,FRotator::ZeroRotator);
                        if (Opponent)
                        {
                            Opponent->BotNumber=2;
                            Opponent->bBotEast=true;
                            Opponent->StartLife(Position,FRotator(0,-90,0));
                            Opponent->Armor=0;
                            Opponent->ShieldUntil=0;
                        }
                    }
                }
                const int32 Before=Runner->Ammo();
                Runner->ResolveAttempt(View,1,Aim,Side);
                bFired=Runner->Ammo()<Before;
                if (Opponent)
                {
                    if (bFired)
                    {
                        const bool Correct=bSide ? Opponent->HP==100 && !Car->Pits.IsEmpty() : Opponent->HP<100;
                        bPassed&=Correct;
                        (bSide ? CheckedBlocked : CheckedOpen)=true;
                        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOWSHOT_TARGET %s low=%d side=%.0f blocked=%d hp=%d"),
                            Correct ? TEXT("PASS") : TEXT("FAIL"),int(bLow),Side,int(bSide),int(Opponent->HP));
                    }
                    Opponent->Destroy();
                }
                return !Car->Pits.IsEmpty() || Car->BrokenPanes!=Broken;
            };

            for (float Side:{-1.f,1.f})
            {
            CheckedBlocked=CheckedOpen=false;
            for (int32 Model:AShadyportCar::GarageCars)
            {
                if (!Car->SelectFleetCar(Model)) { bPassed=false; continue; }
                int32 Clear=0,Beside=0,Mismatch=0,On=0,Lost=0,Unfired=0;
                Raised=0;
                for (const double Gap:{170.,220.,300.})
                for (const float Aim:{0.f,1.f})
                for (const double Yaw:{60.,75.,90.,105.,120.})
                for (double Pitch=-24;Pitch<=30;Pitch+=1)
                {
                    Runner->SetActorLocation(FVector(Garage.X,Garage.Y-Gap,Ground+Half));
                    bool bSeen=false,bSide=false,bFired=false;
                    const bool bHit=Shoot(FRotator(Pitch,Yaw,0),Aim,bSeen,bSide,bFired,Side);
                    if (!bFired) { ++Unfired; continue; }
                    if (bSeen) { ++On; Lost+=!bHit; }
                    else { ++Clear; Beside+=bSide; Mismatch+=(bHit!=bSide); }
                }
                const bool bOk=Clear>Beside && (Beside>0 || (bLow && Raised>0)) && On>0 && !Mismatch && !Lost;
                bPassed&=bOk;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOWSHOT_MODEL %s low=%d side=%.0f model=%d clear=%d beside=%d mismatch=%d on=%d lost=%d unfired=%d raised=%d"),
                    bOk ? TEXT("PASS") : TEXT("FAIL"),int(bLow),Side,Model,Clear,Beside,Mismatch,On,Lost,Unfired,Raised);
            }

            bPassed&=CheckedBlocked && CheckedOpen;
            }

            // Scenery still covers the body, even with the reticle clear.
            Car->SelectFleetCar(AShadyportCar::ProxityVariant); // tall enough for the fixed aim below
            const FVector Post(Garage.X,Garage.Y-300,Ground);
            Runner->SetActorLocation(Post+FVector(0,0,Half));
            const auto Block=[&](const FVector& Centre,const FVector& Extent)
            {
                auto* Holder=World->SpawnActor<AActor>();
                auto* Box=NewObject<UBoxComponent>(Holder);
                Holder->SetRootComponent(Box);
                Box->InitBoxExtent(Extent);
                Box->SetWorldLocation(Centre);
                Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                Box->SetCollisionResponseToAllChannels(ECR_Ignore);
                Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
                Box->RegisterComponent();
                return Holder;
            };
            // The camera sees past the kiosk before the body is exposed.
            // The shot only opens once the gun line clears the corner. A body part that
            // sticks out before that can be hit, but never shoots round the wall.
            constexpr double GunSide=ShadyportShoulderCover::GunSide;
            for (float Side : {-1.f,1.f})
            {
                const FVector Eye=Runner->ShotOrigin();
                const FVector Lens=Runner->ShoulderCamera(Eye,FRotator::ZeroRotator,1.f,Side);
                const FVector Hip=Runner->ShoulderCamera(Eye,FRotator::ZeroRotator,0.f,Side);
                const FVector Position=Lens+FVector(3000,0,0);
                auto* Enemy=World->SpawnActor<AShadyportCharacter>(Position,FRotator::ZeroRotator);
                if (!Enemy) { bPassed=false; continue; }
                Enemy->BotNumber=2;
                Enemy->bBotEast=true;
                Enemy->StartLife(Position,FRotator(0,180,0));
                Enemy->Armor=0;
                Enemy->ShieldUntil=0;
                const double Lateral=(Lens.Y-Eye.Y)*Side;
                Enemy->PrimaryDesign=0;
                Enemy->bCompact=false;
                bool Ok=FMath::IsNearlyEqual(Lateral,64.,.1) && FMath::IsNearlyEqual((Hip.Y-Eye.Y)*Side,62.,.1);
                for (double Edge : {70.,50.,36.,GunSide+10.,GunSide-2.,-10.})
                {
                    auto* Wall=Block(Eye+FVector(405,(Edge-100)*Side,0),FVector(5,100,180));
                    const FCollisionQueryParams Query(SCENE_QUERY_STAT(PeekTest),false,Runner);
                    FHitResult Sight;
                    World->LineTraceSingleByChannel(Sight,Lens,Position,ECC_Visibility,Query);
                    const bool LensBlocked=Sight.GetActor()==Wall;
                    Runner->Charge=Runner->Capacity();
                    Runner->ServerReady=Runner->EquipUntil=Runner->ReloadUntil=0;
                    const int32 Before=Runner->Ammo();
                    Runner->HP=Enemy->HP=100;
                    Runner->Armor=Enemy->Armor=0;
                    Runner->ShieldUntil=Enemy->ShieldUntil=0;
                    // Freeze the input, then move the opponent completely off the ray.
                    // Check both empty space and an actual backstop beyond the opponent.
                    if (Edge>0.)
                    for (bool Backstop : {false,true})
                    {
                        auto* Panel=Backstop ? Block(Eye+FVector(4000,0,0),FVector(5,150,180)) : nullptr;
                        const FVector End=Eye+FVector(4500,64*Side,Position.Z-Eye.Z);
                        const auto Sample=[&](ShadyportShoulderCover::FPath& Path,FHitResult& Hit)
                        {
                            uint8 Material=0;
                            uint64 Address=0;
                            return ShadyportShoulderCover::ResolveView(*World,*Runner,Eye,Lens,FVector::RightVector,
                                End,Query,Hit,Material,Address,Path);
                        };
                        ShadyportShoulderCover::FPath With,Without;
                        FHitResult First,Second;
                        const bool A=Sample(With,First);
                        Enemy->SetActorLocation(Position+FVector(0,500,0));
                        const bool B=Sample(Without,Second);
                        Enemy->SetActorLocation(Position);
                        const bool Open=Edge<=GunSide;
                        const bool Same=A && B && With.Origin.Equals(Without.Origin,.001) &&
                            With.Goal.Equals(Without.Goal,.001) &&
                            FMath::IsNearlyEqual((With.Origin.Y-Eye.Y)*Side,GunSide,.01) &&
                            (Open ? First.GetActor()==Enemy &&
                                (Panel ? Second.GetActor()==Panel : !Second.bBlockingHit) &&
                                !World->LineTraceTestByChannel(With.Origin,
                                    First.ImpactPoint-(First.ImpactPoint-With.Origin).GetSafeNormal()*2.,ECC_Visibility,Query) :
                                First.GetActor()==Wall && Second.GetActor()==Wall &&
                                First.ImpactPoint.Equals(Second.ImpactPoint,.01));
                        Ok&=Same;
                        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_FIXED_RAY %s low=%d side=%.0f edge=%.0f panel=%d open=%d"),
                            Same ? TEXT("PASS") : TEXT("FAIL"),int(bLow),Side,Edge,int(Backstop),int(Open));
                        if (Panel) Panel->Destroy();
                    }
                    Runner->ResolveAttempt(FRotator::ZeroRotator,1,1,Side);
                    Enemy->Charge=Enemy->Capacity();
                    Enemy->ServerReady=Enemy->EquipUntil=Enemy->ReloadUntil=0;
                    const int32 ReturnAmmo=Enemy->Ammo();
                    const FVector Exposed=Runner->GetActorLocation()+FVector(0,39.*Side,0);
                    Enemy->ResolveAttempt((Exposed-Enemy->ShotOrigin()).Rotation(),0,0);
                    const bool Expected=Edge<=GunSide,Exposes=Edge<=36.;
                    const bool Correct=Runner->Ammo()<Before && Enemy->Ammo()<ReturnAmmo && LensBlocked==(Edge==70.) &&
                        (Enemy->HP<100)==Expected && (Runner->HP<100)==Exposes;
                    if (Expected)
                    {
                        // One straight segment, from the barrel in the open or from the
                        // shot line at the barrel's depth when the corner hides the barrel.
                        const FVector Origin=ShadyportShoulderCover::Gun(Eye,Lens,FVector::RightVector);
                        FCollisionQueryParams Geometry=Query;
                        Geometry.AddIgnoredActor(Enemy);
                        bool Trail=true,WasBlocked=false;
                        for (double Across : {GunSide,-30.})
                        {
                            const FVector Barrel=Eye+FVector(80,Across*Side,-5);
                            const bool Hidden=World->LineTraceTestByChannel(Barrel,Position,ECC_Visibility,Geometry);
                            const FVector From=ShadyportShoulderCover::TrailStart(*World,*Runner,Barrel,Position,Origin);
                            WasBlocked|=Hidden;
                            Trail&=From.Equals(Barrel)!=Hidden &&
                                !World->LineTraceTestByChannel(From,Position,ECC_Visibility,Geometry);
                        }
                        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PEEK_TRAIL %s low=%d side=%.0f edge=%.0f adjusted=%d"),
                            Trail ? TEXT("PASS") : TEXT("FAIL"),int(bLow),Side,Edge,int(WasBlocked));
                        Ok&=Trail;
                    }
                    Ok&=Correct;
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PEEK %s low=%d side=%.0f offset=%.1f edge=%.0f wall=%d hp=%d return_hp=%d"),
                        Ok ? TEXT("PASS") : TEXT("FAIL"),int(bLow),Side,Lateral,Edge,int(LensBlocked),int(Enemy->HP),int(Runner->HP));
                    Wall->Destroy();
                }
                bPassed&=Ok;
                Enemy->Destroy();
            }
            const FRotator Down(bLow ? -7 : -12,90,0);
            bool bSeen=false,bSide=false,bFired=false;
            const bool bOpen=Shoot(Down,0,bSeen,bSide,bFired) && bSeen;
            // A corner in front of the body, beside the line of the lens.
            auto* Corner=Block(Post+FVector(0,80,150),FVector(45,5,150));
            const bool bCorner=!Shoot(Down,0,bSeen,bSide,bFired) && bSeen && bFired;
            Corner->Destroy();
            bool bCeiling=true;
            if (bLow)
            {
                // A wall that only covers the eyes leaves the head exposed: the shot clears it,
                // unless a ceiling closes the space above the head. A taller wall covers the head too.
                const FVector Top=ShadyportShoulderCover::Crown(*Runner);
                auto* Low=Block(Post+FVector(0,80,54),FVector(45,5,54));
                const bool bOver=Shoot(Down,0,bSeen,bSide,bFired) && bSeen && bFired;
                auto* Slab=Block(Post+FVector(0,0,(Top.Z-Ground)*.5+(Runner->ShotOrigin().Z-Ground)*.5),FVector(40,40,3));
                const bool bShut=!Shoot(Down,0,bSeen,bSide,bFired) && bSeen && bFired;
                Slab->Destroy();
                Low->Destroy();
                const double Tall=Top.Z-Ground+12.;
                auto* High=Block(Post+FVector(0,80,Tall*.5),FVector(45,5,Tall*.5));
                const bool bCovered=!Shoot(Down,0,bSeen,bSide,bFired) && bSeen && bFired;
                High->Destroy();

                // Both directions over the low wall: the crouched shooter hits, and an opponent
                // aiming at the exposed head hits back. Behind the tall wall neither can.
                bool bDuel=true;
                const FVector Spot=Post+FVector(0,1500,96);
                // Keep the parked car out of the line between the two players.
                const FTransform Parked=Car->GetActorTransform();
                Car->SetActorLocation(Garage-FVector(0,0,6000),false,nullptr,ETeleportType::TeleportPhysics);
                for (const bool bTall : {false,true})
                {
                    auto* Cover=bTall ? Block(Post+FVector(0,80,Tall*.5),FVector(45,5,Tall*.5)) : Block(Post+FVector(0,80,54),FVector(45,5,54));
                    auto* Enemy=World->SpawnActor<AShadyportCharacter>(Spot,FRotator(0,-90,0));
                    if (!Enemy) { bDuel=false; Cover->Destroy(); break; }
                    Enemy->BotNumber=2;
                    Enemy->bBotEast=true;
                    Enemy->StartLife(Spot,FRotator(0,-90,0));
                    Enemy->PrimaryDesign=0;
                    Enemy->bCompact=false;
                    Enemy->Armor=Runner->Armor=0;
                    Enemy->ShieldUntil=Runner->ShieldUntil=0;
                    Enemy->HP=Runner->HP=100;
                    Runner->Charge=Runner->Capacity();
                    Runner->ServerReady=Runner->EquipUntil=Runner->ReloadUntil=0;
                    const FVector Lens=Runner->ShoulderCamera(Runner->ShotOrigin(),FRotator(0,90,0),1.f,1.f);
                    Runner->ResolveAttempt((Spot+FVector(0,0,20)-Lens).Rotation(),1,1,1);
                    Enemy->Charge=Enemy->Capacity();
                    Enemy->ServerReady=Enemy->EquipUntil=Enemy->ReloadUntil=0;
                    Enemy->ResolveAttempt((ShadyportShoulderCover::Crown(*Runner)-Enemy->ShotOrigin()).Rotation(),0,0);
                    const bool Ok=(Enemy->HP<100)!=bTall && (Runner->HP<100)!=bTall;
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOWSHOT_DUEL %s tall=%d hp=%d return_hp=%d"),
                        Ok ? TEXT("PASS") : TEXT("FAIL"),int(bTall),int(Enemy->HP),int(Runner->HP));
                    bDuel&=Ok;
                    Enemy->Destroy();
                    Cover->Destroy();
                }
                Car->SetActorTransform(Parked,false,nullptr,ETeleportType::TeleportPhysics);
                Runner->HP=100;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOWSHOT_OVER crown=%.1f eye=%.1f over=%d shut=%d covered=%d duel=%d"),
                    Top.Z-Ground,Runner->ShotOrigin().Z-Ground,int(bOver),int(bShut),int(bCovered),int(bDuel));
                bCeiling=bOver && bShut && bCovered && bDuel;
            }
            bPassed&=bOpen && bCorner && bCeiling;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOWSHOT_COVER %s low=%d open=%d corner=%d ceiling=%d"),
                bOpen && bCorner && bCeiling ? TEXT("PASS") : TEXT("FAIL"),int(bLow),int(bOpen),int(bCorner),int(bCeiling));
            Runner->Destroy();
        }
        if (Car) Car->Destroy();
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LOWSHOT %s"),bPassed ? TEXT("PASS") : TEXT("FAIL"));
    }
};

namespace
{
    FAutoConsoleCommandWithWorld LowShotTest(TEXT("Shadyport.TestLowShot"),TEXT("Check third-person shots over a car, standing and crouched."),
        FConsoleCommandWithWorldDelegate::CreateStatic(&FShadyportLowShotTest::Run));
}
#endif
