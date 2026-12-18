#include "ShadyportBahiaTest.h"
#if !UE_BUILD_SHIPPING
#include "ShadyportBahia.h"
#include "ShadyportCar.h"
#include "ShadyportGameMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"
#include "TimerManager.h"

void ShadyportBahiaTest::Run(UWorld& World)
{
    FString Dir;
    if (World.GetNetMode()!=NM_Standalone || !FParse::Value(FCommandLine::Get(),TEXT("BahiaReview="),Dir)) return;
    FTimerHandle Timer;
    World.GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(&World,[&World,Dir](){
        auto* PC=World.GetFirstPlayerController();
        if (!PC || !PC->GetPawn()) { FPlatformMisc::RequestExit(false); return; }
        UE_LOG(LogTemp,Display,TEXT("BAHIA_PAWN %s"),*PC->GetPawn()->GetActorLocation().ToString());
        FCollisionQueryParams Q(SCENE_QUERY_STAT(BahiaReview),false,PC->GetPawn());
        for (TActorIterator<AShadyportCar> It(&World);It;++It) Q.AddIgnoredActor(*It);
        auto* GM=World.GetAuthGameMode<AShadyportGameMode>();
        if (!GM) { FPlatformMisc::RequestExit(false); return; }
        int32 Id=0;
        for (const auto& Entry:ShadyportBahia::Entries)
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
            const bool Clear=GM->IsBahiaClear(P+FVector(0,0,105),PC->GetPawn());
            const bool OK=Free && Clear && Cover && FMath::Abs(Z-P.Z)<35 && FMath::Abs(CZ-P.Z)<35 && FMath::Abs(LZ-Entry.LootGround*100.)<35;
            const int32 Number=ShadyportBahia::EntryIds[Id++];
            UE_LOG(LogTemp,Display,TEXT("BAHIA_CHECK %02d %s floor=%.1f car=%.1f loot=%.1f free=%d clear=%d cover=%d"),Number,OK?TEXT("PASS"):TEXT("FAIL"),Z,CZ,LZ,int32(Free),int32(Clear),int32(Cover));
        }
        const FVector Here=PC->GetPawn()->GetActorLocation();
        // Use the live pawn as a second player relative to a fixed candidate.
        const FVector Candidate=ShadyportBahia::Nearest(Here).Floor()+FVector(0,0,105);
        const auto Move=[&](FVector Point){
            PC->GetPawn()->SetActorLocation(Point,false,nullptr,ETeleportType::TeleportPhysics);
        };
        Move(Candidate+FVector(3200,0,0));
        const bool Close=!GM->IsBahiaClear(Candidate,nullptr) && GM->IsBahiaClear(Candidate,PC->GetPawn());
        int32 Visible=0,Hidden=0,Errors=0;
        for (const auto& Entry:ShadyportBahia::Entries)
        {
            const FVector Origin=Entry.Floor()+FVector(0,0,105);
            for (int32 Angle=0;Angle<360;Angle+=15)
            {
                const FVector Other=Origin+FRotator(0,Angle,0).Vector()*10000.;
                Move(Other);
                const bool Blocked=World.LineTraceTestByObjectType(Origin+FVector(0,0,60),
                    Other+FVector(0,0,65),FCollisionObjectQueryParams(ECC_WorldStatic),Q);
                if (Blocked) ++Hidden; else ++Visible;
                if (GM->IsBahiaClear(Origin,nullptr)!=Blocked)
                {
                    ++Errors;
                    UE_LOG(LogTemp,Warning,TEXT("BAHIA_MISMATCH %s yaw=%d blocked=%d moved_error=%.2f"),
                        Entry.Name,Angle,int32(Blocked),FVector::Dist(PC->GetPawn()->GetActorLocation(),Other));
                }
            }
        }
        Move(Here);
        UE_LOG(LogTemp,Display,TEXT("BAHIA_SIGHT visible=%d hidden=%d errors=%d"),Visible,Hidden,Errors);
        for (const auto& Entry:ShadyportBahia::Entries)
            GM->NoteBahiaConflict(Entry.Floor()-FVector(15000,0,0),Entry.Floor()+FVector(15000,0,0));
        const bool Held=GM->ChoosePlayerStart_Implementation(PC)==nullptr;
        for (auto& Pair:GM->BahiaQuietUntil) Pair.Value=World.GetTimeSeconds()-1.;
        const bool Resumed=GM->ChoosePlayerStart_Implementation(PC)!=nullptr;
        UE_LOG(LogTemp,Display,TEXT("BAHIA_GUARD close=%d held=%d resumed=%d"),int32(Close),int32(Held),int32(Resumed));
        if (!FApp::CanEverRender()) { FPlatformMisc::RequestExit(false); return; }
        FScreenshotRequest::RequestScreenshot(Dir/TEXT("entrada.png"),true,false);
        FTimerHandle View;
        World.GetTimerManager().SetTimer(View,FTimerDelegate::CreateWeakLambda(PC,[PC,Dir](){
            const bool Full=FParse::Param(FCommandLine::Get(),TEXT("BahiaChart"));
            const FVector Centre=Full ? FVector(-22000,48000,75400) : FVector(-20500,73000,55400);
            auto* Camera=PC->GetWorld()->SpawnActor<ACameraActor>(Centre,FRotator(-90,0,0));
            Camera->GetCameraComponent()->bConstrainAspectRatio=false;
            Camera->GetCameraComponent()->FieldOfView=90;
            PC->SetViewTarget(Camera);
            if (auto* HUD=PC->GetHUD()) HUD->bShowHUD=false;
            FTimerHandle Shot;
            PC->GetWorldTimerManager().SetTimer(Shot,FTimerDelegate::CreateWeakLambda(PC,[PC,Dir](){
                FScreenshotRequest::RequestScreenshot(Dir/TEXT("bahia.png"),false,false);
                FTimerHandle End;
                PC->GetWorldTimerManager().SetTimer(End,[](){ FPlatformMisc::RequestExit(false); },1.f,false);
            }),2.f,false);
        }),.7f,false);
    }),2.f,false);
}
#endif
