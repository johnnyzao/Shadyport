#if !UE_BUILD_SHIPPING
// Knockdown pose review: -ShadyportDownPoseTest -DownShots=<folder> [-DownExit], standalone.
// Knocks the local runner, crawls, is revived by a spawned squad mate, injects the syringe and stands alone, then repeats
// the knock in first person and revives the mate. Writes captures and SHADYPORT_TEST lines to the log.
#include "ShadyportGame.h"
#include "ShadyportBodyMesh.h"
#include "ShadyportConnection.h"
#include "ShadyportDownRules.h"
#include "ShadyportTradeRules.h"
#include "ShadyportSettings.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/HUD.h"

namespace ShadyportDownPoseTest
{
    void Tick(AShadyportCharacter& R)
    {
        static double Origin=-1;
        static int32 Next=0;
        static bool bDone=false;
        static FString Folder;
        static TWeakObjectPtr<ACameraActor> Lens;
        static TWeakObjectPtr<AShadyportCharacter> Mate;
        auto* PC=Cast<APlayerController>(R.GetController());
        UWorld* World=R.GetWorld();
        const double Now=World->GetTimeSeconds();
        if (bDone || !PC || Now<4.) return;
        if (Origin<0)
        {
            Origin=Now;
            FParse::Value(FCommandLine::Get(),TEXT("DownShots="),Folder);
            Lens=World->SpawnActor<ACameraActor>();
            Lens->GetCameraComponent()->SetFieldOfView(55);
            // A cut between framings must not smear the pose.
            Lens->GetCameraComponent()->PostProcessSettings.bOverride_MotionBlurAmount=true;
            Lens->GetCameraComponent()->PostProcessSettings.MotionBlurAmount=0.f;
            Lens->GetCameraComponent()->PostProcessBlendWeight=1.f;
            Lens->GetCameraComponent()->bConstrainAspectRatio=false;
            FActorSpawnParameters Params;
            Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            Mate=World->SpawnActor<AShadyportCharacter>(R.GetClass(),R.GetActorLocation()+R.GetActorRightVector()*400.,R.GetActorRotation(),Params);
            R.PerspectiveOptions.Mode=ShadyportSettings::EPerspectiveMode::Third;
            // Every framing, the player's own camera included, without blur or HUD over the pose.
            for (const TCHAR* Name : {TEXT("r.MotionBlurQuality"),TEXT("r.MotionBlur.Amount"),TEXT("r.MotionBlur.Max")})
                if (IConsoleVariable* Var=IConsoleManager::Get().FindConsoleVariable(Name)) Var->Set(0,ECVF_SetByConsole);
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST down_pose start mate=%d"),Mate.IsValid());
        }
        if (PC->MyHUD && PC->MyHUD->bShowHUD) PC->MyHUD->bShowHUD=false;
        const double T=Now-Origin;
        const FVector Fwd=R.GetActorForwardVector(), Right=R.GetActorRightVector(), Up=FVector::UpVector;
        const FVector Floor=R.GetActorLocation()-Up*R.GetSimpleCollisionHalfHeight();
        // Camera framings around the runner, relative to its own facing.
        enum EView { Front34, Profile, Back, Hands, First, Wide };
        const auto View=[&](EView Kind)
        {
            if (Kind==First) { PC->SetViewTarget(&R); return; }
            FVector Eye, Look=Floor+Up*45.;
            switch (Kind)
            {
            case Front34: Eye=Floor+Fwd*190.-Right*140.+Up*95.; break;
            case Profile: Eye=Floor+Right*-240.+Up*60.; Look=Floor+Up*40.; break;
            case Back: Eye=Floor-Fwd*230.+Right*60.+Up*140.; break;
            case Hands: Eye=Floor+Fwd*95.-Right*80.+Up*75.; Look=Floor+Fwd*15.+Up*22.; break;
            default: Eye=Floor+Fwd*260.-Right*260.+Up*170.; Look=Floor+Right*40.+Up*50.; break;
            }
            Lens->SetActorLocationAndRotation(Eye,(Look-Eye).Rotation());
            PC->SetViewTarget(Lens.Get());
        };
        struct FBeat { double At; int32 Action; EView Kind; const TCHAR* Name; };
        // Actions: 0 shot, 1 knock, 2 crawl forward, 3 crawl left, 4 stop, 5 start revive, 6 syringe,
        // 7 first person, 8 knock mate and revive it, 9 finish, 10 stand after syringe, 11 crawl back.
        static const FBeat Beats[]={
            {.5,0,Front34,TEXT("00_standing")},
            {1.,1,Front34,TEXT("knock")},
            {1.12,0,Front34,TEXT("01_fall_012")},{1.26,0,Front34,TEXT("02_fall_026")},{1.36,0,Front34,TEXT("03_fall_036")},
            {1.5,0,Front34,TEXT("04_fall_050")},{1.7,0,Profile,TEXT("05_fall_070_profile")},
            {2.6,0,Front34,TEXT("06_rest_34")},{3.,0,Profile,TEXT("07_rest_profile")},{3.4,0,Back,TEXT("08_rest_back")},{3.8,0,Hands,TEXT("09_rest_hands")},
            {4.,2,Front34,TEXT("crawl")},
            {5.2,0,Front34,TEXT("10_crawl_34")},{5.45,0,Profile,TEXT("11_crawl_profile_a")},{5.7,0,Profile,TEXT("12_crawl_profile_b")},
            {5.95,0,Back,TEXT("13_crawl_back")},
            {6.3,3,Front34,TEXT("crawl_left")},{7.,0,Front34,TEXT("14_crawl_left")},
            {7.3,11,Front34,TEXT("crawl_back")},{8.,0,Profile,TEXT("15_crawl_backward")},
            {8.3,4,Front34,TEXT("stop")},
            {9.,5,Wide,TEXT("revive")},
            {10.,0,Wide,TEXT("16_revive_wide")},{10.8,0,Front34,TEXT("17_revive_34")},{11.6,0,Profile,TEXT("18_revive_profile")},
            {12.4,0,Hands,TEXT("19_revive_hands")},{13.2,0,Back,TEXT("20_revive_back")},{13.75,0,Hands,TEXT("20b_revive_grip")},
            {14.08,0,Wide,TEXT("21_rise_008")},{14.3,0,Wide,TEXT("22_rise_030")},{14.55,0,Wide,TEXT("23_rise_055")},{15.,0,Wide,TEXT("24_rise_100")},{15.6,0,Wide,TEXT("24b_rise_done")},
            {16.,1,Front34,TEXT("knock")},
            {17.,6,Hands,TEXT("syringe")},
            {17.5,0,Hands,TEXT("25_syringe_draw")},{17.85,0,Hands,TEXT("26_syringe_show")},{18.2,0,Front34,TEXT("27_syringe_windup")},
            {18.42,0,Hands,TEXT("28_syringe_stab")},{19.,0,Profile,TEXT("29_syringe_press")},{19.9,0,Hands,TEXT("30_syringe_out")},
            {20.55,0,Front34,TEXT("31_syringe_toss")},{20.85,0,Front34,TEXT("32_syringe_floor")},
            {21.,10,Front34,TEXT("stand")},{21.3,0,Front34,TEXT("33_syringe_rise")},{22.4,0,Profile,TEXT("33b_alone_rise_mid")},{23.8,0,Front34,TEXT("33c_alone_rise_done")},
            {25.,7,First,TEXT("first")},{25.5,0,First,TEXT("34_first_standing")},
            {26.,1,First,TEXT("knock")},{26.2,0,First,TEXT("35_first_fall")},{27.2,0,First,TEXT("36_first_rest")},
            {27.5,2,First,TEXT("crawl")},{28.3,0,First,TEXT("37_first_crawl")},{28.6,4,First,TEXT("stop")},
            {29.,6,First,TEXT("syringe")},{29.8,0,First,TEXT("38_first_syringe_show")},{30.45,0,First,TEXT("39_first_syringe_stab")},
            {32.5,0,First,TEXT("40_first_syringe_toss")},{33.,10,First,TEXT("stand")},{33.4,0,First,TEXT("41_first_rise")},
            {37.,8,First,TEXT("revive_mate")},{38.5,0,First,TEXT("42_first_reviver")},{38.7,12,Front34,TEXT("third")},
            {39.,0,Front34,TEXT("43_reviver_34")},{39.6,0,Profile,TEXT("44_reviver_profile")},{40.2,0,Hands,TEXT("45_reviver_hands")},{41.6,0,Hands,TEXT("46_reviver_grip")},
            {45.,9,Front34,TEXT("end")}};
        static int32 Move=0;
        if (Move==1) R.AddMovementInput(Fwd,1.f);
        if (Move==2) R.AddMovementInput(-Right,1.f);
        if (Move==3) R.AddMovementInput(-Fwd,1.f);
        auto* Other=Mate.Get();
        if (Other && R.Rescuer==Other)
        {
            // Keep the reviver kneeling beside the shoulder.
            const FVector Spot=R.GetActorLocation()+Right*72.+Fwd*15.+Up*(Other->GetSimpleCollisionHalfHeight()-R.GetSimpleCollisionHalfHeight());
            Other->SetActorLocationAndRotation(Spot,(R.GetActorLocation()-Spot).GetSafeNormal2D().Rotation());
        }
        if (R.Consuming==ShadyportTrade::Seringa && World->GetTimeSeconds()>0. && R.Clock()>=R.ConsumeEnd)
        {
            R.Consuming=0;
            R.StandUp(ShadyportDown::SyringeHealth);
        }
        while (Next<int32(UE_ARRAY_COUNT(Beats)) && T>=Beats[Next].At)
        {
            const FBeat& B=Beats[Next++];
            if (B.Kind!=First) View(B.Kind);
            switch (B.Action)
            {
            case 0:
                if (B.Kind==First) View(First);
                if (!Folder.IsEmpty()) FScreenshotRequest::RequestScreenshot(Folder/FString(B.Name)+TEXT(".png"),false,false);
                {
                    const auto* Body=CastChecked<UShadyportBodyMesh>(R.GetMesh());
                    const FVector Head=R.GetMesh()->GetBoneLocation(TEXT("head"))-Floor;
                    const FVector HandL=R.GetMesh()->GetBoneLocation(TEXT("hand_l"))-Floor;
                    const FVector HandR=R.GetMesh()->GetBoneLocation(TEXT("hand_r"))-Floor;
                    const FVector KneeL=R.GetMesh()->GetBoneLocation(TEXT("calf_l"))-Floor;
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST down_pose shot=%s down=%d crouch=%d head=%.1f handL=%.1f handR=%.1f kneeL=%.1f speed=%.0f revive=%.2f eye=%.1f"),
                        B.Name,int32(R.Downed()),int32(R.bIsCrouched),Head.Z,HandL.Z,HandR.Z,KneeL.Z,R.GetVelocity().Size2D(),
                        Body->ReviveBlend(),float(R.GetPawnViewLocation().Z-Floor.Z));
                }
                break;
            case 1: R.Knock(); break;
            case 2: Move=1; break;
            case 3: Move=2; break;
            case 11: Move=3; break;
            case 4: Move=0; break;
            case 5:
                if (Other)
                {
                    // In reach before the server's revive check runs.
                    const FVector Spot=R.GetActorLocation()+Right*72.+Fwd*15.+Up*(Other->GetSimpleCollisionHalfHeight()-R.GetSimpleCollisionHalfHeight());
                    Other->SetActorLocationAndRotation(Spot,(R.GetActorLocation()-Spot).GetSafeNormal2D().Rotation());
                    R.Rescuer=Other;
                    R.RescueStart=R.Clock();
                    R.RescueEnd=R.Clock()+ShadyportDown::ReviveSeconds;
                    Other->Patient=&R;
                }
                break;
            case 6:
                R.Consuming=ShadyportTrade::Seringa;
                R.ConsumeStart=R.Clock();
                R.ConsumeEnd=R.Clock()+ShadyportDown::SyringeSeconds;
                // The controller keeps the gesture only while it is applying the same item.
                if (auto* Owner=Cast<AShadyportPlayerController>(PC))
                {
                    Owner->Applying=ShadyportTrade::Seringa;
                    Owner->ApplyEnd=R.ConsumeEnd;
                    Owner->HealthAtUse=R.DownHP;
                }
                break;
            case 10:
                if (R.Downed()) { R.Consuming=0; R.StandUp(ShadyportDown::SyringeHealth); }
                break;
            case 12: R.PerspectiveOptions.Mode=ShadyportSettings::EPerspectiveMode::Third; break;
            case 7: R.PerspectiveOptions.Mode=ShadyportSettings::EPerspectiveMode::First; View(First); break;
            case 8:
                if (Other)
                {
                    Other->SetActorLocationAndRotation(R.GetActorLocation()+Fwd*95.,R.GetActorRotation());
                    Other->Knock();
                    Other->Rescuer=&R;
                    Other->RescueStart=R.Clock();
                    Other->RescueEnd=R.Clock()+60.;
                    R.Patient=Other;
                }
                break;
            case 9:
                bDone=true;
                R.Patient=nullptr;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST down_pose done"));
                if (FParse::Param(FCommandLine::Get(),TEXT("DownExit"))) FPlatformMisc::RequestExit(false);
                break;
            default: break;
            }
        }
    }
}
#endif
