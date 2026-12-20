#if !UE_BUILD_SHIPPING
// Knockdown pose review: -ShadyportDownPoseTest -DownShots=<folder> [-DownExit], standalone.
// Knocks the local runner, crawls, is revived by a spawned squad mate, injects the syringe and stands alone, then repeats
// the knock from the player's own camera and revives the mate. Writes captures and SHADYPORT_TEST lines to the log.
// -DownSyringeOnly makes three injections from matching poses for close, profile and player captures.
// Use -UseFixedTimeStep -FPS=60 and -PoseDrawn -DownSkin=<folder> for frame samples.
// -DownPerf instead measures wall-clock frame intervals with no skin dumps or screenshot readbacks.
#include "ShadyportCharacter.h"
#include "ShadyportBodyMesh.h"
#include "ShadyportDownClip.h"
#include "HAL/FileManager.h"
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

namespace ShadyportPoseSkin
{
    void Dump(AShadyportCharacter&,USkeletalMeshComponent&,const FString&,const TCHAR*,int32,double);
}

namespace ShadyportDownPoseTest
{
    void Tick(AShadyportCharacter& R)
    {
        static double Origin=-1;
        static int32 Next=0;
        static bool bDone=false;
        static FString Folder, SkinFolder;
        static const bool bPerf=FParse::Param(FCommandLine::Get(),TEXT("DownPerf"));
        static const bool bSyringeOnly=bPerf || FParse::Param(FCommandLine::Get(),TEXT("DownSyringeOnly"));
        static int32 Injections=0, SkinSamples=0;
        static double StartAt=-1., PriorFrame=-1.;
        static TArray<double> FrameMs;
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
            FParse::Value(FCommandLine::Get(),TEXT("DownSkin="),SkinFolder);
            if (bPerf) { Folder.Reset(); SkinFolder.Reset(); }
            for (const FString* Path : {&Folder,&SkinFolder})
                if (!Path->IsEmpty()) IFileManager::Get().MakeDirectory(**Path,true);
            if (!SkinFolder.IsEmpty() && IFileManager::Get().FileExists(*(SkinFolder/TEXT("skin.bin"))))
            {
                UE_LOG(LogTemp,Error,TEXT("SHADYPORT_TEST down_pose skin output already exists: %s"),*SkinFolder);
                SkinFolder.Reset();
            }
            Lens=World->SpawnActor<ACameraActor>();
            Lens->GetCameraComponent()->SetFieldOfView(55);
            // A cut between framings must not smear the pose.
            Lens->GetCameraComponent()->PostProcessSettings.bOverride_MotionBlurAmount=true;
            Lens->GetCameraComponent()->PostProcessSettings.MotionBlurAmount=0.f;
            Lens->GetCameraComponent()->PostProcessBlendWeight=1.f;
            Lens->GetCameraComponent()->bConstrainAspectRatio=false;
            FActorSpawnParameters Params;
            Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            if (!bSyringeOnly) Mate=World->SpawnActor<AShadyportCharacter>(R.GetClass(),R.GetActorLocation()+R.GetActorRightVector()*400.,R.GetActorRotation(),Params);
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
        // Own is the player's own (shoulder) camera.
        enum EView { Front34, Profile, Back, Hands, Own, Wide, InjectionClose, InjectionProfile };
        const auto View=[&](EView Kind)
        {
            if (Kind==Own) { PC->SetViewTarget(&R); return; }
            FVector Eye, Look=Floor+Up*45.;
            switch (Kind)
            {
            case Front34: Eye=Floor+Fwd*190.-Right*140.+Up*95.; break;
            case Profile: Eye=Floor+Right*-240.+Up*60.; Look=Floor+Up*40.; break;
            case Back: Eye=Floor-Fwd*230.+Right*60.+Up*140.; break;
            case Hands: Eye=Floor+Fwd*95.-Right*80.+Up*75.; Look=Floor+Fwd*15.+Up*22.; break;
            case InjectionClose:
            {
                // Keep both the gripping hand and the outer thigh in frame.
                const FVector Hand=R.GetMesh()->GetBoneLocation(TEXT("hand_r"));
                const FVector Hip=R.GetMesh()->GetBoneLocation(TEXT("thigh_r"));
                const FVector Knee=R.GetMesh()->GetBoneLocation(TEXT("calf_r"));
                Look=FMath::Lerp(Hand,FMath::Lerp(Hip,Knee,.35),.45);
                Eye=Look+Right*80.+Fwd*24.+Up*44.;
                break;
            }
            case InjectionProfile: Eye=Floor+Right*225.+Up*63.; Look=Floor+Up*37.; break;
            default: Eye=Floor+Fwd*260.-Right*260.+Up*170.; Look=Floor+Right*40.+Up*50.; break;
            }
            Lens->SetActorLocationAndRotation(Eye,(Look-Eye).Rotation());
            PC->SetViewTarget(Lens.Get());
        };
        struct FBeat { double At; int32 Action; EView Kind; const TCHAR* Name; };
        // Actions: 0 shot, 1 knock, 2 crawl forward, 3 crawl left, 4 stop, 5 start revive, 6 syringe,
        // 7 own camera, 8 knock mate and revive it, 9 finish, 10 stand after syringe, 11 crawl back.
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
            {25.,7,Own,TEXT("own")},{25.5,0,Own,TEXT("34_own_standing")},
            {26.,1,Own,TEXT("knock")},{26.2,0,Own,TEXT("35_own_fall")},{27.2,0,Own,TEXT("36_own_rest")},
            {27.5,2,Own,TEXT("crawl")},{28.3,0,Own,TEXT("37_own_crawl")},{28.6,4,Own,TEXT("stop")},
            {29.,6,Own,TEXT("syringe")},{29.8,0,Own,TEXT("38_own_syringe_show")},{30.45,0,Own,TEXT("39_own_syringe_stab")},
            {32.5,0,Own,TEXT("40_own_syringe_toss")},{33.,10,Own,TEXT("stand")},{33.4,0,Own,TEXT("41_own_rise")},
            {37.,8,Own,TEXT("revive_mate")},{38.5,0,Own,TEXT("42_own_reviver")},{38.7,12,Front34,TEXT("third")},
            {39.,0,Front34,TEXT("43_reviver_34")},{39.6,0,Profile,TEXT("44_reviver_profile")},{40.2,0,Hands,TEXT("45_reviver_hands")},{41.6,0,Hands,TEXT("46_reviver_grip")},
            {45.,9,Front34,TEXT("end")}};
        static const FBeat InjectionBeats[]={
            {4.,1,InjectionClose,TEXT("knock")},{5.5,6,InjectionClose,TEXT("syringe")},
            {7.2,0,InjectionClose,TEXT("close_golpe")},{7.7,0,InjectionClose,TEXT("close_embolo")},
            {8.5,0,InjectionClose,TEXT("close_saida")},{9.5,10,InjectionClose,TEXT("stand")},
            {13.,1,InjectionProfile,TEXT("knock")},{14.5,6,InjectionProfile,TEXT("syringe")},
            {16.2,0,InjectionProfile,TEXT("perfil_golpe")},{16.7,0,InjectionProfile,TEXT("perfil_embolo")},
            {17.5,0,InjectionProfile,TEXT("perfil_saida")},{18.5,10,InjectionProfile,TEXT("stand")},
            {22.,1,Own,TEXT("knock")},{23.5,6,Own,TEXT("syringe")},
            {25.2,0,Own,TEXT("jogador_golpe")},{25.7,0,Own,TEXT("jogador_embolo")},
            {26.5,0,Own,TEXT("jogador_saida")},{27.5,10,Own,TEXT("stand")},
            {30.,9,Own,TEXT("end")}};
        const TArrayView<const FBeat> Schedule=bSyringeOnly
            ? MakeArrayView(InjectionBeats) : MakeArrayView(Beats);
        const double WallNow=FPlatformTime::Seconds();
        const double Age=T-StartAt;
        if (StartAt>=0. && Age<=4.+KINDA_SMALL_NUMBER)
        {
            if (bPerf && PriorFrame>=0.) FrameMs.Add((WallNow-PriorFrame)*1000.);
            // The body and props are from the pose evaluated on the previous tick.
            if (!SkinFolder.IsEmpty() && Injections==1 && Age>0.)
            {
                ShadyportPoseSkin::Dump(R,*R.GetMesh(),SkinFolder,TEXT("seringa"),R.DesignIndex(),
                    FMath::Max(0.,Age-double(World->GetDeltaSeconds())));
                ++SkinSamples;
            }
        }
        PriorFrame=WallNow;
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
        while (Next<Schedule.Num() && T+KINDA_SMALL_NUMBER>=Schedule[Next].At)
        {
            const FBeat& B=Schedule[Next++];
            if (B.Kind!=Own) View(B.Kind);
            else if (bSyringeOnly) View(Own);
            switch (B.Action)
            {
            case 0:
                if (bPerf) break;
                if (B.Kind==Own) View(Own);
                if (bSyringeOnly)
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST syringe_capture name=%s age=%.4f"),B.Name,Age);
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
                StartAt=T;
                ++Injections;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST syringe_variant=%s attempt=%d design=%d"),
                    ShadyportDownClip::SyringeClip()==ShadyportDownClip::EClip::SeringaGASP ? TEXT("B") : TEXT("A"),Injections,R.DesignIndex());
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
            case 7: View(Own); break;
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
                if (bPerf && !FrameMs.IsEmpty())
                {
                    double Total=0.;
                    for (double Ms : FrameMs) Total+=Ms;
                    FrameMs.Sort();
                    const double Mean=Total/FrameMs.Num();
                    const auto Percentile=[&](double Fraction)
                    {
                        return FrameMs[FMath::CeilToInt(Fraction*FrameMs.Num())-1];
                    };
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST syringe_perf n=%d fps=%.2f mean_ms=%.3f p50_ms=%.3f p95_ms=%.3f p99_ms=%.3f"),
                        FrameMs.Num(),1000./Mean,Mean,Percentile(.50),Percentile(.95),Percentile(.99));
                }
                if (!SkinFolder.IsEmpty())
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST syringe_skin ticks=%d output=%s"),SkinSamples,*SkinFolder);
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST down_pose done"));
                if (FParse::Param(FCommandLine::Get(),TEXT("DownExit"))) FPlatformMisc::RequestExit(false);
                break;
            default: break;
            }
        }
    }
}
#endif
