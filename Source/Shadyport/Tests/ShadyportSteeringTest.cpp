#include "ShadyportGame.h"

#if WITH_EDITOR
#include "ShadyportCar.h"
#include "ShadyportBlock.h"
#include "ShadyportDrivingPose.h"
#include "ShadyportKeys.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputKeyEventArgs.h"
#include "ShadyportSkinSample.h"
#include "TimerManager.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
namespace ShadyportPoseSkin
{
    void Dump(AShadyportCharacter&,USkeletalMeshComponent&,const FString&,const TCHAR*,int32,double);
}

namespace
{
    // Sample the final skinned vertices, after IK. Distances are in the
    // spinning wheel's own frame, so following only the chassis fails.
    void InspectGrip(AShadyportCharacter& Runner,double Direction)
    {
        auto* Car=Runner.Ride.Get();
        auto* Mesh=Runner.GetMesh();
        if (!Car || Car->Driver!=&Runner || !Mesh) return;
        const auto* Wheel=FindObjectFast<UStaticMeshComponent>(Car,TEXT("SteeringWheel"));
        const auto* Worn=Mesh;
        for (const USceneComponent* Child:Mesh->GetAttachChildren())
            if (const auto* Part=Cast<USkeletalMeshComponent>(Child); Part && Part->ComponentHasTag(TEXT("ShadyportStreet")))
                Worn=Part;
        if (!ShadyportDrivingPose::HasProfile(Car->FleetIndex()) || (!Car->IsMotorcycle() && (!Wheel || !Wheel->GetStaticMesh())))
        {
            UE_LOG(LogTemp,Error,TEXT("STEERING UNSUPPORTED variant=%d profile=%d wheel=%d"),Car->FleetIndex(),int32(ShadyportDrivingPose::HasProfile(Car->FleetIndex())),int32(Wheel && Wheel->GetStaticMesh()));
            return;
        }
        const int32 Model=Car->FleetIndex();
        const auto Fit=ShadyportDrivingPose::Fit(Model);

        TArray<FVector3f> Rest,Points;
        if (!ShadyportSkinSample::Bind(*Worn,Rest))
        {
            UE_LOG(LogTemp,Error,TEXT("STEERING FAIL no CPU skin data"));
            return;
        }
        ShadyportSkinSample::Skin(*Worn,Rest,Points,1);
        const auto Cabin=Worn->GetComponentTransform().GetRelativeTransform(Car->CabinFrame()->GetComponentTransform());
        if (Car->IsMotorcycle())
        {
            static FString Folder;
            static const bool Save=FParse::Value(FCommandLine::Get(),TEXT("RiderSkin="),Folder);
            if (Save && (Runner.IsLocallyControlled() || FParse::Param(FCommandLine::Get(),TEXT("RiderRemoteSkin"))))
                ShadyportPoseSkin::Dump(Runner,*Mesh,Folder,Model==8 ? TEXT("Vento") : TEXT("Faisca"),Model,Runner.GetWorld()->GetTimeSeconds());
            // Approved GLB control sleeve in cm, independent of the IK targets.
            const auto* Bar=Car->RiderBar();
            if (!Bar || !Bar->GetStaticMesh())
            {
                UE_LOG(LogTemp,Error,TEXT("RIDER FAIL missing handlebar model=%d"),Model);
                return;
            }
            const auto Turn=Bar->GetRelativeRotation();
            const FVector Pivot=Bar->GetRelativeLocation();
            double Gaps[2]={100.,100.};
            double Soles[2]={100.,100.};
            for (const auto& Vertex:Points)
            {
                const FVector ShoePoint=Cabin.TransformPosition(FVector(Vertex));
                const int32 FootSide=ShoePoint.Y>0 ? 1 : 0;
                Soles[FootSide]=FMath::Min(Soles[FootSide],ShoePoint.Z+14.);
                const FVector V=Pivot+Turn.UnrotateVector(ShoePoint-Pivot);
                if (V.Z<80. || V.Z>115. || V.X<23. || V.X>65.) continue;
                const FVector BarStart(50.6,25.07,98.24), BarDelta(-7.935,20.01,-.345);
                const FVector LocalPoint(V.X,FMath::Abs(V.Y),V.Z);
                const double U=((LocalPoint-BarStart)|BarDelta)/BarDelta.SizeSquared();
                if (U<.275 || U>.931) continue;
                const double Clearance=FVector::Distance(LocalPoint,BarStart+U*BarDelta)-2.185;
                double& Closest=Gaps[V.Y>0 ? 1 : 0];
                Closest=FMath::Min(Closest,Clearance);
            }
            const bool Contact=FMath::Abs(Gaps[0])<=1.2 && FMath::Abs(Gaps[1])<=1.2;
            UE_LOG(LogTemp,Display,TEXT("RIDER %s model=%d frame=%llu local=%d bank=%.3f pitch=%.3f speed=%.1f rack=%.3f gap=%.3f,%.3f dt=%.5f bar=%.3f lift=%.3f soles=%.2f,%.2f fork=%.3f rear=%.3f air=%d z=%.1f"),
                Contact ? TEXT("PASS") : TEXT("FAIL"),Model,uint64(GFrameCounter),int32(Runner.IsLocallyControlled()),
                Car->RiderBank(),Car->RiderPitch(),Car->Speed,Car->Rack,Gaps[0],Gaps[1],Car->GetWorld()->GetDeltaSeconds(),Turn.Yaw,Car->WheelieAlpha(),Soles[0],Soles[1],Car->WheelStroke(0),Car->WheelStroke(1),int(Car->IsAirborne()),Car->GetActorLocation().Z);
            return;
        }
        const auto Expected=ShadyportDrivingPose::WheelRotation(Model,Direction);
        const auto Local=Worn->GetComponentTransform().GetRelativeTransform(Wheel->GetComponentTransform());
        const double Tilt=FMath::DegreesToRadians(ShadyportDrivingPose::WheelTilt(Model));
        const FVector Axis(FMath::Cos(Tilt),0,FMath::Sin(Tilt));
        const double Radius=ShadyportDrivingPose::Radius(Model);
        double Gap[2]={100.,100.};
        double Pan=100.,Back=100.,Hip=100.;
        for (const auto& Vertex:Points)
        {
            const FVector P=Local.TransformPosition(FVector(Vertex));
            const double Axial=P|Axis;
            const FVector Radial=P-Axis*Axial;
            // Keep the grip sectors above the spokes. Exclude knees and cuffs.
            if (FMath::Abs(P.Y)>Radius*.65 && FMath::Abs(Radial.Z-Radius*.276)<6.)
            {
                const double D=FMath::Sqrt(FMath::Square(Radial.Size()-Radius)+Axial*Axial);
                const int32 Side=P.Y>0 ? 1 : 0;
                Gap[Side]=FMath::Min(Gap[Side],D-Fit.TubeRadius);
            }
            const FVector C=Cabin.TransformPosition(FVector(Vertex))-FVector(Fit.X+7.,Fit.Y,Fit.Z+59.);
            if (FMath::Abs(C.X)<10 && FMath::Abs(C.Y)<14) Pan=FMath::Min(Pan,C.Z+73.+ShadyportDrivingPose::CushionDrop[Model]);
            if (FMath::Abs(C.Y)<13 && C.Z>-55 && C.Z<-25) Back=FMath::Min(Back,C.X+7.);
            if (FMath::Abs(C.Y)<13 && C.Z>-75 && C.Z<-55) Hip=FMath::Min(Hip,C.X+7.);
        }
        const double Error=FMath::RadiansToDegrees(Expected.AngularDistance(Wheel->GetRelativeRotation().Quaternion()));
        const auto Knuckle=[&](FName Name)
        {
            const FVector P=Wheel->GetComponentTransform().InverseTransformPosition(Mesh->GetSocketLocation(Name));
            const double Sign=Name=="middle_01_l" ? -1. : 1.;
            return FVector::Distance(P,FQuat(Axis,FMath::DegreesToRadians(Sign*16.)).RotateVector(FVector(0,Sign*Radius,0)));
        };
        const double Left=Knuckle(TEXT("middle_01_l")),Right=Knuckle(TEXT("middle_01_r"));
        // A one-frame lead can stay below the absolute limit on one hand.
        // On this symmetric rig both knuckles must track the same radius.
        const bool Ok=FMath::Abs(Pan)<=1.2 && Error<.5 && Left<6 && Right<6 &&
            FMath::Abs(Left-Right)<.1 && FMath::Abs(Gap[0])<=1.2 && FMath::Abs(Gap[1])<=1.2;
        UE_LOG(LogTemp,Display,TEXT("STEERING %s model=%d input=%.3f angleError=%.2f knuckles=%.2f,%.2f skinGap=%.2f,%.2f pan=%.2f back=%.2f hip=%.2f speed=%.1f rack=%.3f pos=%.0f,%.0f yaw=%.1f"),
            Ok ? TEXT("PASS") : TEXT("FAIL"),Model,Direction,Error,Left,Right,Gap[0],Gap[1],Pan,Back,Hip,Car->Speed,Car->Rack,Car->GetActorLocation().X,Car->GetActorLocation().Y,Car->GetActorRotation().Yaw);
    }


    // Isolated two-player TestZone sessions only. The client drives through
    // normal input and both peers inspect their own rendered driver.
    void RoadTrial(UWorld* World,const FString& Mode)
    {
        auto* PC=World->GetFirstPlayerController();
        if (!PC || !PC->GetPawn()) return;
        const bool Client=World->GetNetMode()==NM_Client;
        const bool Solo=World->GetNetMode()==NM_Standalone;
        if (!Client && Mode.IsNumeric())
        {
            const int32 Model=FCString::Atoi(*Mode);
            if (Model<0 || Model>AShadyportCar::LastGarageCar) return;
            for (auto It=World->GetPlayerControllerIterator();It;++It)
            {
                auto* Remote=It->Get();
                if (!Remote || (!Solo && Remote->IsLocalController())) continue;
                auto* Driver=Cast<AShadyportCharacter>(Remote->GetPawn());
                if (!Driver) continue;
                static TWeakObjectPtr<AShadyportCar> TestCar;
                const FVector Start=FParse::Param(FCommandLine::Get(),TEXT("RiderRamp")) ?
                    FShadyportBlock::Origin+FVector(400,-4600,73) : FVector(-4660,36000,73);
                if (!TestCar.IsValid()) TestCar=World->SpawnActor<AShadyportCar>(Start,FRotator::ZeroRotator);
                auto* Car=TestCar.Get();
                if (!Car || (Driver->Ride && Driver->Ride!=Car)) return;
                Car->SetGarageHome(Start);
                Car->Park();
                // Park clears Driver, but Seats() checks the pawn's reciprocal Ride.
                // Release the test seat synchronously only for the variant change.
                const bool WasMounted=Driver->Ride==Car;
                if (WasMounted) Driver->Ride=nullptr;
                const bool Selected=Car->SelectFleetCar(Model);
                if (WasMounted) { Driver->Ride=Car; Car->Driver=Driver; }
                if (!Selected) { UE_LOG(LogTemp,Error,TEXT("ROAD selection failed model=%d"),Model); return; }
                Car->SetOwner(Remote);
                if (!Driver->Ride)
                {
                    Driver->SetActorLocation(Start+FVector(0,-220,25));
                    Driver->ServerUseCar(FRotator::ZeroRotator);
                }
                else Car->Driver=Driver;
                Car->ForceNetUpdate();
                if (!Solo) PC->GetPawn()->SetActorLocation(Start+FVector(600,-750,25));
                PC->SetControlRotation(FRotator(0,90,0));
                UE_LOG(LogTemp,Display,TEXT("ROAD staged %d driver=%d"),Model,int32(Car->Driver==Driver));
                return;
            }
            return;
        }
        if (Mode!=TEXT("sample")) return;
        for (TActorIterator<AShadyportCar> It(World);It;++It)
        {
            auto* Driver=It->Driver.Get();
            if (!Driver || Driver->Ride!=*It || Driver->IsLocallyControlled()!=(Client || Solo) || (!Driver->IsPlayerControlled() && !Client)) continue;
            const bool Fast=It->IsMotorcycle() && FParse::Param(FCommandLine::Get(),TEXT("RiderSlalom"));
            const bool Parking=It->IsMotorcycle() && FParse::Param(FCommandLine::Get(),TEXT("RiderParking"));
            const bool Lift=It->IsMotorcycle() && FParse::Param(FCommandLine::Get(),TEXT("RiderWheelie"));
            const bool Ramp=It->IsMotorcycle() && FParse::Param(FCommandLine::Get(),TEXT("RiderRamp"));
            if (Ramp && !Client) It->Speed=3000.f;
            if (Fast && !Client) It->Speed=100.f/.036f;
            const double Start=World->GetTimeSeconds();
            FTimerHandle Handle;
            World->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(Driver,
                [Driver,PC,World,Start,Client,Solo,Fast,Parking,Lift,Ramp]()
                {
                    const double T=World->GetTimeSeconds()-Start;
                    if (Client || Solo)
                    {
                        const auto Key=[PC](EShadyportAction Action,bool Down)
                        {
                            const auto K=ShadyportKeys::Get(Action);
                            if (PC->IsInputKeyDown(K)!=Down)
                                PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
                        };
                        if (Lift)
                        {
                            const bool Tap=FParse::Param(FCommandLine::Get(),TEXT("RiderLiftTap"));
                            Key(EShadyportAction::Run,T>.38 && T<(Tap ? 1.15 : 2.28));
                        }
                        Key(EShadyportAction::Forward,Parking ? T>1.3 && T<1.65 : T<2.8);
                        Key(EShadyportAction::Left,!Ramp && T>(Fast ? .18 : .85) && T<(Fast ? .83 : 1.53));
                        Key(EShadyportAction::Right,!Ramp && T>(Fast ? .83 : 1.65) && T<(Fast ? 1.65 : 2.55));
                        Key(EShadyportAction::Jump,T>=2.8 && T<3.6);
                    }
                    // Park can reset steering between samples, even on the same car.
                    // Compare the actual component against this frame's latched pose.
                    if (!Driver->Ride) return;
                    if (Driver->Ride->IsMotorcycle() || FMath::Abs(Driver->Ride->Speed)>50)
                        InspectGrip(*Driver,Driver->Ride->SteeringPose());
                }),.001f,FTimerManagerTimerParameters{.bLoop=true,.bMaxOncePerFrame=true});
            FTimerHandle End;
            World->GetTimerManager().SetTimer(End,FTimerDelegate::CreateWeakLambda(PC,[World,Handle]() mutable
            {
                World->GetTimerManager().ClearTimer(Handle);
                UE_LOG(LogTemp,Display,TEXT("ROAD done"));
            }),Client ? 4.f : 4.65f,false);
            return;
        }
    }

    void TestSteering(const TArray<FString>& Args,UWorld* World)
    {
        if (World && Args.Num()==2 && Args[0]==TEXT("road") && World->GetMapName().EndsWith(TEXT("TestZone")) &&
            FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) &&
            (World->GetNetMode()==NM_Standalone || World->GetNetMode()==NM_ListenServer || World->GetNetMode()==NM_Client))
        {
            RoadTrial(World,Args[1]);
            return;
        }
        if (!World || World->GetNetMode()!=NM_Standalone || !World->GetMapName().EndsWith(TEXT("TestZone")) ||
            !World->GetGameViewport() || Args.Num()!=1) return;
        auto* PC=World->GetFirstPlayerController();
        auto* Runner=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
        if (!Runner || !Runner->Ride || Runner->Ride->Driver!=Runner || Runner->Ride->Speed!=0) return;
        const int32 Dir=FMath::Clamp(FCString::Atoi(*Args[0]),-1,1);
        const auto Key=ShadyportKeys::Get(Dir<0 ? EShadyportAction::Left : EShadyportAction::Right);
        if (PC->IsInputKeyDown(Key)) return;
        const auto Input=[PC,Key](bool Press)
        {
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key,Press ? IE_Pressed : IE_Released,Press ? 1.f : 0.f));
        };
        if (Dir) Input(true);
        FTimerHandle Sample,Release;
        World->GetTimerManager().SetTimer(Sample,FTimerDelegate::CreateWeakLambda(Runner,
            [Runner,Dir](){ InspectGrip(*Runner,Dir); }),.5f,false);
        if (Dir) World->GetTimerManager().SetTimer(Release,FTimerDelegate::CreateWeakLambda(PC,
            [Input](){ Input(false); }),1.25f,false);
    }

    FAutoConsoleCommandWithWorldAndArgs SteeringTest(TEXT("Shadyport.TestSteering"),
        TEXT("Parked driver in TestZone. Test left (-1), centre (0) or right (1) and release automatically."),
        FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&TestSteering));
}
#endif
