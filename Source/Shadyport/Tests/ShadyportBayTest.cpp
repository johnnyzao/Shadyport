#include "ShadyportBayTest.h"
#include "ShadyportMaps.h"
#include "ShadyportCityAudit.h"
#if !UE_BUILD_SHIPPING
#include "ShadyportBay.h"
#include "ShadyportCar.h"
#include "ShadyportCharacter.h"
#include "ShadyportKeys.h"
#include "Engine/GameViewportClient.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "ShadyportGameMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"
#include "TimerManager.h"

namespace
{
    // Standalone test only. Place the fixture once, then use normal player input.
    struct FBayCrossing
    {
        TArray<FVector> Path;
        TWeakObjectPtr<AShadyportCar> Car;
        int32 Next=1;
        double LastProgress=0;
        bool Started=false,Driving=false,W=false,A=false,D=false;

        void Tick(UWorld& World)
        {
            APlayerController* PC=World.GetFirstPlayerController();
            auto* P=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
            if (!P || !World.GetGameViewport()) return;
            const double Now=World.GetTimeSeconds();
            auto Key=[&](FKey K,bool Down){
                PC->InputKey(FInputKeyEventArgs(World.GetGameViewport()->Viewport,
                    FInputDeviceId::CreateFromInternalId(0),K,Down ? IE_Pressed : IE_Released,
                    Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
            };
            auto Hold=[&](FKey K,bool Down,bool& State){
                if (State!=Down) { Key(K,Down); State=Down; }
            };
            if (!Started)
            {
                Started=true;
                LastProgress=Now;
                const FRotator Facing(0,(Path[1]-Path[0]).Rotation().Yaw,0);
                const FVector Side=Driving ? Facing.RotateVector(FVector(0,155,0)) : FVector::ZeroVector;
                P->SetActorLocationAndRotation(Path[0]+Side+FVector(0,0,105),Facing,false,nullptr,ETeleportType::TeleportPhysics);
                PC->SetControlRotation(Facing);
                if (Driving)
                {
                    Car=World.SpawnActor<AShadyportCar>(Path[0]+FVector(0,0,73),Facing);
                    Key(ShadyportKeys::Get(EShadyportAction::Car),true);
                    Key(ShadyportKeys::Get(EShadyportAction::Car),false);
                }
                return;
            }
            const FVector At=Car.IsValid() ? Car->GetActorLocation() : P->GetActorLocation();
            if (Now-LastProgress>10 || At.Z<Path[Next].Z-180 || (Driving && (!Car.IsValid() || Car->Driver!=P)))
            {
                UE_LOG(LogTemp,Error,TEXT("BAY_CROSS FAIL drive=%d next=%d at=%s target=%s"),Driving,Next,*At.ToString(),*Path[Next].ToString());
                World.GetTimerManager().ClearTimer(Timer);
                FPlatformMisc::RequestExit(false);
                return;
            }
            if (FVector::Dist2D(At,Path[Next])<(Driving ? 550. : 120.))
            {
                UE_LOG(LogTemp,Display,TEXT("BAY_CROSS drive=%d point=%d levels=%d at=%s"),Driving,Next,World.GetLevels().Num(),*At.ToString());
                if (Next%6==1 && FApp::CanEverRender())
                {
                    FString Folder;
                    if (FParse::Value(FCommandLine::Get(),TEXT("BayShots="),Folder))
                        FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("%03d.png"),Next),false,false);
                }
                LastProgress=Now;
                if (++Next==Path.Num())
                {
                    UE_LOG(LogTemp,Display,TEXT("BAY_CROSS PASS drive=%d"),Driving);
                    World.GetTimerManager().ClearTimer(Timer);
                    FPlatformMisc::RequestExit(false);
                    return;
                }
            }
            const double Yaw=(Path[Next]-At).Rotation().Yaw;
            if (!Driving) PC->SetControlRotation(FRotator(-6,Yaw,0));
            const double Error=Driving ? FMath::UnwindDegrees(Yaw-Car->GetActorRotation().Yaw) : 0.;
            Hold(EKeys::A,Error < -2.,A);
            Hold(EKeys::D,Error > 2.,D);
            Hold(EKeys::W,!Driving || Car->Speed<1050,W);
        }
        FTimerHandle Timer;
    };
}

void ShadyportBayTest::Run(UWorld& World)
{
    ShadyportCityAudit::Run(World);
    FString Dir;
    if (World.GetNetMode()==NM_Standalone && FParse::Value(FCommandLine::Get(),TEXT("BayCrossing="),Dir))
    {
        TArray<FString> Lines;
        FFileHelper::LoadFileToStringArray(Lines,*Dir);
        auto Test=MakeShared<FBayCrossing>();
        Test->Driving=FParse::Param(FCommandLine::Get(),TEXT("BayDrive"));
        for (const FString& Line:Lines)
        {
            FVector Point;
            if (Point.InitFromString(Line)) Test->Path.Add(Point);
        }
        if (Test->Path.Num()<2) { FPlatformMisc::RequestExit(false); return; }
        World.GetTimerManager().SetTimer(Test->Timer,FTimerDelegate::CreateWeakLambda(&World,
            [&World,Test](){ Test->Tick(World); }),.05f,true,3.f);
        return;
    }
    if (World.GetNetMode()!=NM_Standalone || !FParse::Value(FCommandLine::Get(),TEXT("BayReview="),Dir)) return;
    FTimerHandle Timer;
    World.GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(&World,[&World,Dir](){
        auto* PC=World.GetFirstPlayerController();
        if (!PC || !PC->GetPawn()) { FPlatformMisc::RequestExit(false); return; }
        UE_LOG(LogTemp,Display,TEXT("BAY_PAWN %s"),*PC->GetPawn()->GetActorLocation().ToString());
        FCollisionQueryParams Q(SCENE_QUERY_STAT(BayReview),false,PC->GetPawn());
        for (TActorIterator<AShadyportCar> It(&World);It;++It) Q.AddIgnoredActor(*It);
        auto* GM=World.GetAuthGameMode<AShadyportGameMode>();
        if (!GM) { FPlatformMisc::RequestExit(false); return; }
        int32 Id=0;
        for (const auto& Entry:ShadyportMaps::Entries(&World).Entries)
        {
            auto Ground=[&](FVector P){
                FHitResult Hit;
                if (!World.LineTraceSingleByChannel(Hit,P+FVector(0,0,180),P-FVector(0,0,90),ECC_WorldStatic,Q)
                    || Hit.ImpactNormal.Z<.9) return -9999.;
                return Hit.ImpactPoint.Z;
            };
            const FVector P=Entry.Floor(),Car=P+FVector(0,285,0),Loot=Entry.Loot();
            const double Z=Ground(P),CZ=Ground(Car),LZ=Ground(Loot);
            bool Free=!World.OverlapBlockingTestByChannel(P+FVector(0,0,105),FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeCapsule(44.f,99.f),Q);
            for (int32 V=1;V<=3;++V)
                Free &= !AShadyportCar::IsParkingBlocked(World,V,FVector(Car.X,Car.Y,CZ+73.),Q);
            const bool Cover=World.LineTraceTestByObjectType(P+FVector(0,0,165),Loot+FVector(0,0,145),
                FCollisionObjectQueryParams(ECC_WorldStatic),Q);
            const bool Clear=GM->IsBayClear(P+FVector(0,0,105),PC->GetPawn());
            const bool OK=Free && Clear && Cover && FMath::Abs(Z-P.Z)<35 && FMath::Abs(CZ-P.Z)<35 && FMath::Abs(LZ-Entry.LootGround*100.)<35;
            const int32 Number=ShadyportMaps::Entries(&World).Ids[Id++];
            UE_LOG(LogTemp,Display,TEXT("BAY_CHECK %02d %s floor=%.1f car=%.1f loot=%.1f free=%d clear=%d cover=%d"),Number,OK?TEXT("PASS"):TEXT("FAIL"),Z,CZ,LZ,int32(Free),int32(Clear),int32(Cover));
        }
        const FVector Here=PC->GetPawn()->GetActorLocation();
        // Use the live pawn as a second player relative to a fixed candidate.
        const FVector Candidate=ShadyportMaps::Entries(&World).Entries[ShadyportMaps::Entries(&World).Nearest(Here)].Floor()+FVector(0,0,105);
        const auto Move=[&](FVector Point){
            PC->GetPawn()->SetActorLocation(Point,false,nullptr,ETeleportType::TeleportPhysics);
        };
        Move(Candidate+FVector(3200,0,0));
        const bool Close=!GM->IsBayClear(Candidate,nullptr) && GM->IsBayClear(Candidate,PC->GetPawn());
        int32 Visible=0,Hidden=0,Errors=0;
        for (const auto& Entry:ShadyportMaps::Entries(&World).Entries)
        {
            const FVector Origin=Entry.Floor()+FVector(0,0,105);
            for (int32 Angle=0;Angle<360;Angle+=15)
            {
                const FVector Other=Origin+FRotator(0,Angle,0).Vector()*10000.;
                Move(Other);
                const bool Blocked=World.LineTraceTestByObjectType(Origin+FVector(0,0,60),
                    Other+FVector(0,0,65),FCollisionObjectQueryParams(ECC_WorldStatic),Q);
                if (Blocked) ++Hidden; else ++Visible;
                if (GM->IsBayClear(Origin,nullptr)!=Blocked)
                {
                    ++Errors;
                    UE_LOG(LogTemp,Warning,TEXT("BAY_MISMATCH %s yaw=%d blocked=%d moved_error=%.2f"),
                        Entry.Name,Angle,int32(Blocked),FVector::Dist(PC->GetPawn()->GetActorLocation(),Other));
                }
            }
        }
        Move(Here);
        UE_LOG(LogTemp,Display,TEXT("BAY_SIGHT visible=%d hidden=%d errors=%d"),Visible,Hidden,Errors);
        for (const auto& Entry:ShadyportMaps::Entries(&World).Entries)
            GM->NoteBayConflict(Entry.Floor()-FVector(15000,0,0),Entry.Floor()+FVector(15000,0,0));
        const bool Held=GM->ChoosePlayerStart_Implementation(PC)==nullptr;
        for (auto& Pair:GM->BayQuietUntil) Pair.Value=World.GetTimeSeconds()-1.;
        const bool Resumed=GM->ChoosePlayerStart_Implementation(PC)!=nullptr;
        UE_LOG(LogTemp,Display,TEXT("BAY_GUARD close=%d held=%d resumed=%d"),int32(Close),int32(Held),int32(Resumed));
        if (!FApp::CanEverRender()) { FPlatformMisc::RequestExit(false); return; }
        FScreenshotRequest::RequestScreenshot(Dir/TEXT("entry.png"),true,false);
        FTimerHandle View;
        World.GetTimerManager().SetTimer(View,FTimerDelegate::CreateWeakLambda(PC,[PC,Dir](){
            const bool Full=FParse::Param(FCommandLine::Get(),TEXT("BayChart"));
            const auto& Map=ShadyportMaps::Chart(PC->GetWorld());
            const FVector Centre=Full ?
                FVector(Map.North-Map.Span*184./480.,Map.West+Map.Span*.5,Map.Span*.5+400.) : Full ? FVector(-22000,48000,75400) : FVector(-20500,73000,55400);
            auto* Camera=PC->GetWorld()->SpawnActor<ACameraActor>(Centre,FRotator(-90,0,0));
            Camera->GetCameraComponent()->bConstrainAspectRatio=false;
            Camera->GetCameraComponent()->FieldOfView=90;
            // The chart window is measured across the picture, whatever the project prefers.
            if (Full)
            {
                Camera->GetCameraComponent()->bOverrideAspectRatioAxisConstraint=true;
                Camera->GetCameraComponent()->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
            }
            PC->SetViewTarget(Camera);
            if (auto* HUD=PC->GetHUD()) HUD->bShowHUD=false;
            FTimerHandle Shot;
            PC->GetWorldTimerManager().SetTimer(Shot,FTimerDelegate::CreateWeakLambda(PC,[PC,Dir](){
                FScreenshotRequest::RequestScreenshot(Dir/TEXT("bay.png"),false,false);
                FTimerHandle End;
                PC->GetWorldTimerManager().SetTimer(End,[](){ FPlatformMisc::RequestExit(false); },1.f,false);
            }),2.f,false);
        }),.7f,false);
    }),2.f,false);
}
#endif
