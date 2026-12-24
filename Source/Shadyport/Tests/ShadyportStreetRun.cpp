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
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Algo/Accumulate.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/PawnMovementComponent.h"
#include "ShadyportRavenPaint.h"
#include "ShadyportRavenScars.h"

// Hush with the cut of -StreetCut=N, the beard of -StreetBeard=N, the mark of -StreetScar=N
// and the colours of -StreetSkin=N and -StreetHair=N.
static ShadyportStreet::FLook TestHush()
{
    auto Look=ShadyportStreet::Hero(ShadyportStreet::Heroes);
    FParse::Value(FCommandLine::Get(),TEXT("StreetCut="),Look[ShadyportStreet::Cut]);
    FParse::Value(FCommandLine::Get(),TEXT("StreetBeard="),Look[ShadyportStreet::Beard]);
    FParse::Value(FCommandLine::Get(),TEXT("StreetScar="),Look[ShadyportStreet::Mark]);
    FParse::Value(FCommandLine::Get(),TEXT("StreetSkin="),Look[ShadyportStreet::Skin]);
    FParse::Value(FCommandLine::Get(),TEXT("StreetHair="),Look[ShadyportStreet::Hair]);
    ShadyportStreet::Check(Look);
    return Look;
}

// -StreetCut=N measures Hush with that cut against the same crowd bald.
// Standalone render load only. Each subject has its own animated driver and the match outfit path.
static void MeasureRavenCrowd(AShadyportCharacter& Runner,const FString& Folder)
{
    using namespace ShadyportStreet;
    static constexpr int32 Plan[]={0,1,-1,4,-4,8,-8,16,-16,-16,16,-8,8,-4,4,-1,1,0};
    static constexpr int32 Block=210;
    static int32 Frame=0;
    static TWeakObjectPtr<ACameraActor> Camera;
    static TArray<TWeakObjectPtr<AActor>> Subjects;
    static TArray<double> Times;
    static double Last=0;
    static FVector Origin;
    auto* World=Runner.GetWorld();
    auto* PC=Cast<APlayerController>(Runner.GetController());
    if (!PC || World->GetTimeSeconds()<4 || Frame>=Block*int32(UE_ARRAY_COUNT(Plan))) return;
    if (!Camera.IsValid())
    {
        Origin=Runner.GetActorLocation()-FVector(0,0,Runner.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
        Camera=World->SpawnActor<ACameraActor>();
        Camera->GetCameraComponent()->SetFieldOfView(94);
        Camera->GetCameraComponent()->bConstrainAspectRatio=false;
        Camera->SetActorLocationAndRotation(Origin+FVector(95,0,315),FRotator(-22,0,0));
    }
    PC->SetViewTarget(Camera.Get());
    const int32 Index=Frame/Block, At=Frame%Block, Mode=Plan[Index], N=FMath::Abs(Mode);
    const double Now=FPlatformTime::Seconds();
    if (At==0)
    {
        Times.Reset();
        for (auto& Subject : Subjects) if (Subject.IsValid()) Subject->Destroy();
        Subjects.Reset();
        auto* Idle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle"));
        auto Look=RavenScars::Select(RavenPaint::Select(Hero(1),2),3);
        Look[Face]=5;
        Look[HideArm]=Look[HideHeart]=0;
        Look[HideHair]=int32(Mode>=0);
        static const bool bHush=HushAvailable() && FCString::Strifind(FCommandLine::Get(),TEXT("-StreetCut="))!=nullptr;
        if (bHush)
        {
            Look=TestHush();
            if (Mode>=0) Look[Cut]=0;
        }
        for (int32 I=0;I<N;++I)
        {
            auto* Subject=World->SpawnActor<AActor>();
            Subjects.Add(Subject);
            auto* Rig=NewObject<USkeletalMeshComponent>(Subject);
            Subject->SetRootComponent(Rig);
            Rig->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Rig->SetSkeletalMesh(Runner.GetMesh()->GetSkeletalMeshAsset());
            Rig->RegisterComponent();
            const int32 Row=I/4;
            const double Side=N==1 ? 0. : (I%4-1.5)*153.+(Row%2 ? 40. : -20.);
            Subject->SetActorLocationAndRotation(Origin+FVector(470+Row*153,Side,0),FRotator(0,90,0));
            Rig->PlayAnimation(Idle,true);
            Rig->SetPosition(.119f*I,false);
            Wear(*Rig,Look);
        }
    }
    if (At>=80 && At<200) Times.Add(1000.*(Now-Last));
    Last=Now;
    if (At==200)
    {
        int32 Bodies=0,Hair=0,Visible=0;
        for (auto& Subject : Subjects)
        {
            if (!Subject.IsValid()) continue;
            for (auto* C : Subject->GetComponents())
            {
                if (C->ComponentHasTag(TEXT("RavenHair"))) ++Hair;
                auto* Rig=Cast<USkeletalMeshComponent>(C);
                if (Rig && (GetNameSafe(Rig->GetSkeletalMeshAsset())==HushMeshName ||
                    (GetNameSafe(Rig->GetSkeletalMeshAsset())==RavenMeshName && Rig->GetMorphTarget(TEXT("RavenFace05"))>.99f)))
                {
                    ++Bodies;
                    if (Rig->WasRecentlyRendered(.5f)) ++Visible;
                }
            }
        }
        Times.Sort();
        UE_LOG(LogTemp,Display,TEXT("RAVEN_CROWD block=%d n=%d bodies=%d visible=%d hair=%d valid=%d fps=%.2f median=%.3f p95=%.3f"),
            Index,N,Bodies,Visible,Hair,int32(Bodies==N && Visible==N && Hair==(Mode<0 ? N : 0) && RavenPaint::Installed() && RavenScars::Installed()),
            120000./Algo::Accumulate(Times,0.),(Times[59]+Times[60])*.5,Times[113]);
        FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("crowd-%02d.png"),Index),false,false);
    }
    if (++Frame==Block*int32(UE_ARRAY_COUNT(Plan))) FPlatformMisc::RequestExit(false);
}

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
                if (!Worn || !GetNameSafe(Worn->GetSkeletalMeshAsset()).StartsWith(ShadyportStreet::HushMeshName)) continue;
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
        // -StreetJump films only a running jump, then a standing one, from the side.
        static const bool bJump=FParse::Param(FCommandLine::Get(),TEXT("StreetJump"));
        if (bJump)
        {
            static int32 At=0;
            if (Now<4) return;
            PC->SetControlRotation(FRotator(0,200,0));
            const double Side=FMath::DegreesToRadians(Runner.GetActorRotation().Yaw+65.);
            const FVector From=Body+FVector(FMath::Cos(Side),FMath::Sin(Side),.1)*430.;
            Lens->SetActorLocationAndRotation(From,(Body-FVector(0,0,25)-From).Rotation());
            if (At==0)
                if (auto* PS=Runner.GetPlayerState<AShadyportPlayerState>()) PS->Street=ShadyportStreet::Pack(TestHush());
            if (At>30 && At<85) Runner.AddMovementInput(Runner.GetActorForwardVector());
            if (At==60 || At==130) Runner.Jump();
            if (At==62 || At==132)
            {
                if (!Runner.GetMovementComponent()->IsFalling()) ++Failures;
                Runner.StopJumping();
            }
            if (((At>=48 && At<=96) || (At>=126 && At<=162)) && At%4==0)
                FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("jump-%03d.png"),At),false,false);
            if (++At==175)
            {
                UE_LOG(LogTemp,Display,TEXT("STREET_RUN jump %s failures=%d"),Failures ? TEXT("FAIL") : TEXT("PASS"),Failures);
                FPlatformMisc::RequestExit(false);
            }
            return;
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
                    const bool Trial=Who==0 && ShadyportStreet::HushAvailable();
                    PS->Street=ShadyportStreet::Pack(Trial ? TestHush() : ShadyportStreet::Hero(Who));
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
    static FString CrowdFolder;
    static const bool bCrowd=FParse::Value(FCommandLine::Get(),TEXT("RavenCrowd="),CrowdFolder);
    if (bCrowd) { MeasureRavenCrowd(Runner,CrowdFolder); return; }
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
