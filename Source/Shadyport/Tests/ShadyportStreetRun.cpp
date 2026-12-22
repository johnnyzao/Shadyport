#if !UE_BUILD_SHIPPING
#include "ShadyportPlayerState.h"
#include "ShadyportCharacter.h"
#include "ShadyportCar.h"
#include "ShadyportStreet.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "UnrealClient.h"

// -StreetRun=<folder> in a solo TestZone?Admin?Parque?Kit: pictures of the four street characters
// standing, crouched, driving and fallen, with the frame time beside the empty frame.
struct FShadyportStreetRun
{
    static void Tick(AShadyportCharacter& Runner)
    {
        static FString Folder;
        static const bool bActive=FParse::Value(FCommandLine::Get(),TEXT("StreetRun="),Folder);
        if (!bActive || !Runner.IsLocallyControlled() || Runner.GetNetMode()!=NM_Standalone) return;
        auto* PC=Cast<APlayerController>(Runner.GetController());
        auto* World=Runner.GetWorld();
        static int32 Step=0, Frames=0, Failures=0;
        static double Next=4, Spent=0;
        static TWeakObjectPtr<ACameraActor> Lens;
        static TWeakObjectPtr<AShadyportCar> Car;
        if (!PC || Step<0) return;
        Spent+=FApp::GetDeltaTime();
        ++Frames;
        const double Now=World->GetTimeSeconds();
        if (!Lens.IsValid())
        {
            Lens=World->SpawnActor<ACameraActor>();
            Lens->GetCameraComponent()->SetFieldOfView(38);
            Lens->GetCameraComponent()->bConstrainAspectRatio=false;
        }
        PC->SetViewTarget(Lens.Get());
        const auto Body=Runner.GetMesh()->GetBoneLocation(TEXT("spine_03"));
        const bool bSeat=Step%10==6 || Step%10==7;
        const double Way=FMath::DegreesToRadians(Runner.GetActorRotation().Yaw+(Step%10==2 || Step%10==3 ? 205. : bSeat ? 70. : 28.));
        const FVector Eye=Body+FVector(FMath::Cos(Way),FMath::Sin(Way),.16)*(bSeat ? 520. : 470.);
        Lens->SetActorLocationAndRotation(Eye,(Body-FVector(0,0,bSeat || Step%10>7 ? 0 : 22)-Eye).Rotation());
        // Face the sun.
        if (Step%10<5) PC->SetControlRotation(FRotator(0,200,0));
        if (Step>=3 && Step<=5 && FParse::Param(FCommandLine::Get(),TEXT("HushFitProbe")))
        {
            for (USceneComponent* Child : Runner.GetMesh()->GetAttachChildren())
            {
                auto* Worn=Cast<USkeletalMeshComponent>(Child);
                if (!Worn || !GetNameSafe(Worn->GetSkeletalMeshAsset()).StartsWith(TEXT("SK_Hush"))) continue;
                TArray<FMatrix44f> Bones;
                Worn->GetCurrentRefToLocalMatrices(Bones,0);
                if (Bones.IsEmpty()) continue;
                FString Line;
                for (int32 I=0;I<Bones.Num();++I)
                {
                    Line+=Worn->GetBoneName(I).ToString();
                    for (int32 R=0;R<4;++R)
                        for (int32 C=0;C<3;++C) Line+=FString::Printf(TEXT(" %.8g"),Bones[I].M[R][C]);
                    Line+=TEXT("\n");
                }
                FFileHelper::SaveStringToFile(Line,*(Folder/FString::Printf(TEXT("pose-%d-%04d.txt"),Step,Frames)),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            }
        }
        if (Now<Next) return;
        Next=Now+1.2;
        const int32 Who=Step/10;
        const auto Shot=[&](const TCHAR* Name)
        {
            UE_LOG(LogTemp,Display,TEXT("STREET_RUN hero=%d %s ms=%.2f"),Who,Name,Frames ? 1000.*Spent/Frames : 0.);
            FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("run%d-%s.png"),Who,Name),false,false);
        };
        const auto Fail=[&](const TCHAR* What)
        {
            ++Failures;
            UE_LOG(LogTemp,Display,TEXT("STREET_RUN hero=%d missing %s step=%d"),Who,What,Step-1);
        };
        switch (Step++%10)
        {
            case 0:
                if (Who==ShadyportStreet::Heroes)
                {
                    UE_LOG(LogTemp,Display,TEXT("STREET_RUN %s failures=%d"),Failures ? TEXT("FAIL") : TEXT("PASS"),Failures);
                    Step=-1;
                    FPlatformMisc::RequestExit(false);
                    return;
                }
                if (auto* PS=Runner.GetPlayerState<AShadyportPlayerState>())
                {
                    const bool Trial=Who==0 && ShadyportStreet::Fit07FEnabled();
                    PS->Street=ShadyportStreet::Pack(ShadyportStreet::Hero(Trial ? ShadyportStreet::Heroes : Who));
                }
                break;
            case 1: Shot(TEXT("front")); break;
            case 2: break;
            case 3: Shot(TEXT("back")); Runner.Crouch(); break;
            case 4: Shot(TEXT("crouch")); Runner.UnCrouch(); break;
            case 5:
                Car=World->SpawnActor<AShadyportCar>(Runner.GetActorLocation()+FVector(0,700,0),FRotator::ZeroRotator);
                if (Car.IsValid()) { Runner.RideSeat=0; Runner.Ride=Car.Get(); Car->Driver=&Runner; }
                else Fail(TEXT("car"));
                break;
            case 6: break;
            case 7:
                Shot(TEXT("car"));
                if (Car.IsValid()) Runner.Dismount(false,FRotator::ZeroRotator);
                break;
            case 8:
                if (Car.IsValid()) Car->Destroy();
                // The first hit only knocks the character down.
                Runner.UtilityDamage(400,&Runner,Runner.GetActorLocation()+FVector(100,0,0));
                if (Runner.Downed()) Runner.UtilityDamage(400,&Runner,Runner.GetActorLocation()+FVector(100,0,0));
                if (!Runner.Out()) Fail(TEXT("not down"));
                break;
            case 9: Shot(TEXT("fall")); Next=Now+7; break;
        }
        Frames=0;
        Spent=0;
        for (USceneComponent* Child : Runner.GetMesh()->GetAttachChildren())
            if (auto* Part=Cast<USkeletalMeshComponent>(Child); Part && Part->ComponentHasTag(ShadyportStreet::WornTag) && Part->bOwnerNoSee!=Runner.GetMesh()->bOwnerNoSee) Fail(*GetNameSafe(Part->GetSkeletalMeshAsset()));
    }
};
void ShadyportStreetRunTick(AShadyportCharacter& Runner)
{
    static const bool bActive=FCString::Strifind(FCommandLine::Get(),TEXT("-StreetRun="))!=nullptr;
    static TWeakObjectPtr<AShadyportCharacter> Armed;
    if (!bActive || Armed.Get()==&Runner) return;
    Armed=&Runner;
    // The rig rests inside a car, so the test keeps its own tick.
    static TFunction<void()> Loop=[]
    {
        if (!Armed.IsValid()) return;
        FShadyportStreetRun::Tick(*Armed);
        Armed->GetWorldTimerManager().SetTimerForNextTick([]{ Loop(); });
    };
    Loop();
}
#endif
