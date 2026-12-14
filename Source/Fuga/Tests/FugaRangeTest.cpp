#include "FugaGallery.h"
#if !UE_BUILD_SHIPPING
#include "FugaEstaleiro.h"
#include "FugaAccessories.h"
#include "FugaKeys.h"
#include "FugaRange.h"
#include "FugaSfx.h"
#include "FugaWeaponAudio.h"
#include "FugaContact.h"
#include "EngineUtils.h"
#include "Audio.h"
#include "AudioDevice.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

void AFugaGallery::RangeTest(float Dt)
{
    using FugaSettings::EPerspectiveMode;
    auto& R=*Range;
    static int32 Step=0;
    static double Next=1.5;
    const double Now=GetWorld()->GetTimeSeconds();
    if (Step<0 || Now<Next || Dt<=0) return;
    Next=Now+.35;
    static FString Folder;
    static bool Recording=false;
    static int32 StartLoaded=0,StartReserve=0;
    static double StartTime=0;
    auto Finish=[&](bool Ok)
    {
        UE_LOG(LogTemp,Display,TEXT("FUGA_RANGE_TEST %s step=%d model=%d attempts=%d plates=%d loaded=%d reserve=%d aim=%.3f sampled_fps=%.2f frames=%d"),
            Ok ? TEXT("PASS") : TEXT("FAIL"),Step,R.Index+1,R.Attempts,R.Plates,R.Supply().Loaded,R.Supply().Reserve,
            R.Aim,R.FrameSeconds>0 ? R.Frames/R.FrameSeconds : 0.,R.Frames);
        Step=-1;
        FPlatformMisc::RequestExit(false);
    };
    auto Capture=[&](const FString& File)
    {
        if (!Folder.IsEmpty()) FScreenshotRequest::RequestScreenshot(Folder/File,true,false);
    };
    auto Input=[this](FKey Key,bool Down)
    {
        InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
            Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    auto Press=[&](FKey Key){ Input(Key,true); Input(Key,false); };
    auto Scenario=[&](int32 Id)
    {
        for (int32 I=0;I<4;++I)
        {
            Press(EKeys::F6);
            if (R.Fixture==Id) break;
        }
    };
    if (FParse::Param(FCommandLine::Get(),TEXT("FugaRangePerspective")))
    {
        const auto* Camera=Lens->GetCameraComponent();
        if (!Step)
        {
            FParse::Value(FCommandLine::Get(),TEXT("GalleryShots="),Folder);
            bReduced=false;
            R.Muted=true;
            auto Options=R.PerspectiveOptions;
            Options.ToggleView(false);
            if (Options.Mode!=EPerspectiveMode::Automatic || !Options.WantsFirstPerson(false) ||
                !Options.WantsFirstPerson(true) || Options.WantsFirstPerson(false)) return Finish(false);
            Options.ToggleView(true);
            if (Options.Mode!=EPerspectiveMode::Automatic || Options.WantsFirstPerson(true) ||
                Options.WantsFirstPerson(false) || !Options.WantsFirstPerson(true)) return Finish(false);
        }
        constexpr int32 Stages=5;
        if (Step<Estaleiro::Count*Stages)
        {
            const int32 Index=Step/Stages;
            switch (Step%Stages)
            {
            case 0:
                Press(Estaleiro::Keys[Index]);
                if (Index==1) Capture(TEXT("troca-terceira.png"));
                break;
            case 1:
            {
                if (R.Index!=Index || !R.bThirdPersonVisible || !R.Hand->IsHidden() ||
                    !FMath::IsNearlyEqual(Camera->FieldOfView,R.BaseFov,.2f)) return Finish(false);
                if (!Index) Capture(TEXT("perspetiva-ombro.png"));
                const int32 Attempts=R.Attempts;
                Press(EKeys::LeftMouseButton);
                if (R.Attempts!=Attempts+1) return Finish(false);
                break;
            }
            case 2:
                if (!R.bThirdPersonVisible || R.Aim>.01f ||
                    !FMath::IsNearlyEqual(Camera->FieldOfView,R.BaseFov,.2f)) return Finish(false);
                Input(EKeys::RightMouseButton,true);
                break;
            case 3:
            {
                const float Expected=R.BaseFov-Estaleiro::Designs[Index].Zoom-FugaAccessories::Zoom(R.ActiveKit());
                if (R.bThirdPersonVisible || R.Hand->IsHidden() || R.ScopeAim()<.98f ||
                    !FMath::IsNearlyEqual(Camera->FieldOfView,Expected,.4f) ||
                    !Lens->GetActorLocation().Equals(Walk,1.) || !Lens->GetActorRotation().Equals(Look,.1)) return Finish(false);
                Capture(FString::Printf(TEXT("perspetiva-primeira-%d.png"),Index+1));
                Input(EKeys::RightMouseButton,false);
                break;
            }
            case 4:
                if (!R.bThirdPersonVisible || R.Aim>.01f ||
                    !FMath::IsNearlyEqual(Camera->FieldOfView,R.BaseFov,.3f)) return Finish(false);
                UE_LOG(LogTemp,Display,TEXT("FUGA_RANGE_PERSPECTIVE model=%d direct=1 ads=1 restored=1"),Index+1);
                break;
            }
        }
        else if (Step==Estaleiro::Count*Stages)
        {
            R.PerspectiveOptions.bAimToggle=true;
            Press(EKeys::RightMouseButton);
        }
        else if (Step==Estaleiro::Count*Stages+1)
        {
            if (R.bThirdPersonVisible || R.ScopeAim()<.98f) return Finish(false);
            Press(EKeys::RightMouseButton);
        }
        else if (Step==Estaleiro::Count*Stages+2)
        {
            if (!R.bThirdPersonVisible || R.Aim>.01f) return Finish(false);
            R.PerspectiveOptions.Mode=EPerspectiveMode::Third;
            R.PerspectiveOptions.bAimToggle=false;
            Input(EKeys::RightMouseButton,true);
        }
        else if (Step==Estaleiro::Count*Stages+3)
        {
            const bool bShoulder=R.bThirdPersonVisible && R.ScopeAim()==0.f &&
                FMath::IsNearlyEqual(Camera->FieldOfView,R.BaseFov-10.f,.4f);
            if (!bShoulder) return Finish(false);
            Input(EKeys::RightMouseButton,false);
            Press(FugaKeys::Get(EFugaAction::Perspective));
        }
        else if (Step==Estaleiro::Count*Stages+4)
        {
            if (R.PerspectiveOptions.Mode!=EPerspectiveMode::Third || R.bThirdPersonVisible ||
                !FMath::IsNearlyEqual(Camera->FieldOfView,R.BaseFov,.3f)) return Finish(false);
            Input(EKeys::RightMouseButton,true);
        }
        else if (Step==Estaleiro::Count*Stages+5)
        {
            if (R.bThirdPersonVisible || R.ScopeAim()<.98f) return Finish(false);
            Input(EKeys::RightMouseButton,false);
        }
        else if (Step==Estaleiro::Count*Stages+6)
        {
            if (R.bThirdPersonVisible || R.Aim>.01f) return Finish(false);
            Press(Estaleiro::Keys[0]);
        }
        else if (Step==Estaleiro::Count*Stages+7)
        {
            R.Supply().Loaded=R.Capacity(0)-1;
            Press(FugaKeys::Get(EFugaAction::Reload));
            Next=Now+.18;
        }
        else if (Step==Estaleiro::Count*Stages+8)
        {
            if (R.bThirdPersonVisible || R.ReloadStop<=R.Time) return Finish(false);
            Capture(TEXT("recarga-primeira.png"));
        }
        else if (Step==Estaleiro::Count*Stages+9)
        {
            Press(FugaKeys::Get(EFugaAction::Perspective));
            Next=Now+.2;
        }
        else if (Step==Estaleiro::Count*Stages+10)
        {
            if (!R.bThirdPersonVisible || R.ReloadStop<=R.Time) return Finish(false);
            Capture(TEXT("recarga-terceira.png"));
            Next=Now+R.ReloadStop-R.Time+.15;
        }
        else
        {
            return Finish(R.PerspectiveOptions.Mode==EPerspectiveMode::Third && R.bThirdPersonVisible &&
                FMath::IsNearlyEqual(Camera->FieldOfView,R.BaseFov,.3f));
        }
        ++Step;
        return;
    }
    if (R.PerspectiveOptions.Mode!=EPerspectiveMode::First)
    {
        R.PerspectiveOptions.Mode=EPerspectiveMode::First;
        R.Perspective.Restore(true);
        RangePose();
    }
#if WITH_EDITOR
    if (FParse::Param(FCommandLine::Get(),TEXT("FugaBakeReload")))
    {
        extern bool BakeFugaReloadMeshes();
        return Finish(BakeFugaReloadMeshes());
    }
#endif
    if (FParse::Param(FCommandLine::Get(),TEXT("FugaSeriesTest")))
    {
        if (!Step)
        {
            FParse::Value(FCommandLine::Get(),TEXT("GalleryShots="),Folder);
            // Confirmations in a match also include eliminations without a head hit.
            FFugaHitFeedback Check;
            Check.Show(1,10,false,true);
            Check.Show(4,10,true,false);
            if (Check.Count!=1 || Check.EliminationAt!=1) return Finish(false);
            Check.Show(6,10,false,true);
            if (Check.Count!=2) return Finish(false);
            Check.Show(11.01,10,false,true);
            if (Check.Count!=1) return Finish(false);
            Check.Reset();
            if (Check.Count || Check.Sheet()) return Finish(false);
            if (!R.Zones) Press(EKeys::N);
            Scenario(0);
            Walk.X=244.;
            RangePose();
        }
        else if (Step<=16)
        {
            const int32 Count=(Step+1)/2;
            const int32 Level=FMath::Min(Count,6);
            if (Step%2)
            {
                Press(EKeys::LeftMouseButton);
                if (R.Feedback.Count!=Count || R.Feedback.Level()!=Level || !R.Feedback.Sheet())
                    return Finish(false);
                Next=Now+.31;
            }
            else
            {
                const FString Expected=FString::Printf(TEXT("Series13_%d"),Level);
                const FString Cue=Count==1 && FParse::Param(FCommandLine::Get(),TEXT("FugaFirstKill"))
                    ? TEXT("Series13_First") : Expected;
                const auto* Voice=R.Feedback.Voice.Get();
                if (R.Feedback.Sheet()->GetName()!=Expected || !Voice || !Voice->IsPlaying() ||
                    !Voice->Sound || Voice->Sound->GetName()!=Cue) return Finish(false);
                UE_LOG(LogTemp,Display,TEXT("FUGA_SERIES %d %s %s"),Count,*Cue,*R.Feedback.Caption());
                if (Count==1 || Count==3 || Count==6 || Count==8)
                    Capture(FString::Printf(TEXT("Series%d.png"),Count));
                Next=Now+1.75;
            }
        }
        else
        {
            RangeReset();
            return Finish(!R.Feedback.Count && !R.Feedback.Sheet());
        }
        ++Step;
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("FugaMareTest")))
    {
        if (!Step)
        {
            FParse::Value(FCommandLine::Get(),TEXT("GalleryShots="),Folder);
            if (!MareSheet || !BrumaPoints || !FugaSfx::Load(TEXT("Elimination"))) return Finish(false);
            if (!R.Zones) Press(EKeys::N);
            Scenario(0);
            Walk.X=244.;
            RangePose();
        }
        else if (Step==1 || Step==5)
        {
            const bool Head=Step==1;
            Press(EKeys::LeftMouseButton);
            if (R.Feedback.HitAt!=R.Time || R.Feedback.Head!=Head ||
                R.Feedback.Damage!=(Head ? 48 : 24) || (R.Feedback.EliminationAt==R.Time)!=Head)
                return Finish(false);
            Next=Now+.06;
        }
        else if (Step==2) { Capture(TEXT("head.png")); Next=Now+.31; }
        else if (Step==3) { Capture(TEXT("drain.png")); Next=Now+1.1; }
        else if (Step==4)
        {
            Look=(FVector(470,0,125)-Walk).Rotation();
            RangePose();
        }
        else if (Step==6) Capture(TEXT("body.png"));
        else return Finish(R.HeadHits==1 && R.BodyHits==1);
        ++Step;
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("FugaEcosReel")))
    {
        // One deterministic pass per contact. Camera and starting stock are fixtures.
        // Fire, selection, the zone toggle and reload all go through the input handler.
        static int32 ModelId=0,ContactId=0,Frame=-3;
        static const TCHAR* Names[]={TEXT("head"),TEXT("body"),TEXT("air"),TEXT("wall"),
            TEXT("metal"),TEXT("glass"),TEXT("wood"),TEXT("reload")};
        if (!Step)
        {
            FParse::Value(FCommandLine::Get(),TEXT("GalleryShots="),Folder);
            if (!R.Zones) Press(EKeys::N);
            if (!R.Zones || !R.Dummy.IsValid()) return Finish(false);
            for (int32 Set=0;Set<5;++Set)
            {
                if (R.SoundSet!=Set || R.Study!=0) return Finish(false);
                for (int32 Take=0;Take<2;++Take)
                {
                    for (int32 SoundSlot=0;SoundSlot<Estaleiro::Count;++SoundSlot)
                        for (const TCHAR* Type:{TEXT("shot"),TEXT("reload")})
                            if (!FugaSfx::Load(*FString::Printf(TEXT("Lambda%d_%s%d_%d"),Set,Type,SoundSlot,Take))) return Finish(false);
                    for (const TCHAR* Type:{TEXT("head"),TEXT("body"),TEXT("wall"),TEXT("metal"),TEXT("glass"),TEXT("wood")})
                        if (!FugaSfx::Load(*FString::Printf(TEXT("Lambda%d_%s_%d"),Set,Type,Take))) return Finish(false);
                }
                Press(EKeys::V);
            }
            if (R.SoundSet!=0) return Finish(false);
            UE_LOG(LogTemp,Display,TEXT("FUGA_LAMBDA sounds=200 styles=5 cycle=ok"));
        }
        if (ModelId==Estaleiro::Count) return Finish(true);
        Next=Now;
        const bool Reload=ContactId==7;
        if (Frame==-3)
        {
            Press(Estaleiro::Keys[ModelId]);
            Scenario(0);
            R.Supply().Loaded=Reload ? R.Capacity(ModelId)-1 : 1;
            R.NoticeUntil=0;
            R.ReloadPose=0;
            Walk.X=ContactId<=1 ? 244. : 0.;
            if (ContactId==1) Look=(FVector(470,0,125)-Walk).Rotation();
            if (ContactId==2) Look=FRotator(29,0,0);
            if (ContactId>=3 && !Reload)
                {
                    Walk.X=125.;
                    Look=(FVector(590.+(ContactId-3)*226.,931.,144)-Walk).Rotation();
                }
            RangePose();
        }
        if (!Frame)
        {
            if (Reload)
            {
                Press(EKeys::R);
                if (R.ReloadStop<=R.Time) return Finish(false);
            }
            else
            {
                Press(EKeys::LeftMouseButton);
                if (R.Attempts!=1 || R.Supply().Loaded || R.HeadHits!=(ContactId==0) ||
                    R.BodyHits!=(ContactId==1) || R.Hits!=(ContactId<2))
                {
                    FHitResult Hit;
                    GetWorld()->LineTraceSingleByChannel(Hit,Walk,Walk+Look.Vector()*4500.,ECC_Visibility);
                    UE_LOG(LogTemp,Error,TEXT("FUGA_ECOS contact=%d head=%d body=%d zone=%d hit=%s component=%s at=%s"),
                        ContactId,R.HeadHits,R.BodyHits,int32(R.Zones),*GetNameSafe(Hit.GetActor()),
                        *GetNameSafe(Hit.GetComponent()),*Hit.ImpactPoint.ToString());
                    return Finish(false);
                }
                if (ContactId>=3)
                {
                    FHitResult H;
                    if (!GetWorld()->LineTraceSingleByChannel(H,Walk,Walk+Look.Vector()*4500.,ECC_Visibility) ||
                        FugaContact::Surface(H)!=ContactId-3)
                    {
                        UE_LOG(LogTemp,Error,TEXT("FUGA_ECOS surface=%d expected=%d at=%s"),
                            int32(FugaContact::Surface(H)),ContactId-3,*H.ImpactPoint.ToString());
                        return Finish(false);
                    }
                }
            }
        }
        if (Frame>=0)
        {
            const int32 Count=Reload ? FMath::CeilToInt(R.Profile().ReloadSeconds*24.f)+4 : 11;
            if (Reload && Frame==Count/2)
            {
                const auto* Mesh=Display[0]->FindComponentByClass<UStaticMeshComponent>();
                if (!Mesh || !Mesh->bHiddenInGame) return Finish(false);
            }
            Capture(FString::Printf(TEXT("%d-%s-%02d.png"),ModelId,*FString(Names[ContactId]),Frame));
            if (Frame+1==Count)
            {
                if (Reload && (R.ReloadStop || R.Supply().Loaded!=R.Capacity(ModelId))) return Finish(false);
                UE_LOG(LogTemp,Display,TEXT("FUGA_ECOS model=%d clip=%s frames=%d head=%d body=%d"),
                    ModelId,Names[ContactId],Count,R.HeadHits,R.BodyHits);
                if (++ContactId==UE_ARRAY_COUNT(Names)) { ++ModelId; ContactId=0; }
                Frame=-4;
            }
        }
        ++Frame;
        ++Step;
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("FugaKitTest")))
    {
        if (!Step)
        {
            FString PrivateDir;
            if (!FParse::Value(FCommandLine::Get(),TEXT("UserDir="),PrivateDir) || PrivateDir.IsEmpty()) return Finish(false);
            FParse::Value(FCommandLine::Get(),TEXT("GalleryShots="),Folder);
        }
        if (Step==42) return Finish(R.AccessorySet==0 && FugaAccessories::Load()==0);
        const int32 ModelId=Step/6;
        const auto ClickKit=[&](double X,double Y)
        {
            const auto& Geo=Panel->GetCachedGeometry();
            const FVector2D Size=Geo.GetLocalSize();
            const double Scale=FMath::Min(Size.X/1280.,Size.Y/720.);
            const auto At=Geo.LocalToAbsolute(Size*.5+(FVector2D(X,Y)-FVector2D(640,360))*Scale);
            const TSet<FKey> Buttons{EKeys::LeftMouseButton};
            const FPointerEvent Event(0,At,At,Buttons,EKeys::LeftMouseButton,0.f,FModifierKeysState());
            Panel->NativeOnMouseButtonDown(Geo,Event);
        };
        switch (Step%6)
        {
        case 0:
            Press(Estaleiro::Keys[ModelId]);
            if (R.Index!=ModelId || R.ActiveKit()) return Finish(false);
            Press(EKeys::Tab);
            ClickKit(620,460);
            if (!R.EditingKit || !R.Paused) return Finish(false);
            break;
        case 1:
        {
            StartLoaded=R.Supply().Loaded;
            StartReserve=R.Supply().Reserve;
            auto* Parent=R.Tag.IsValid() ? R.Tag->GetAttachParent() : nullptr;
            if (!Parent) return Finish(false);
            for (int32 Family=0;Family<3;++Family)
            {
                for (int32 Tier=1;Tier<=3;++Tier)
                {
                    ClickKit(419+204*Tier,240+102*Family);
                    if (FugaAccessories::Pick(R.ActiveKit(),Family)!=Tier || FugaAccessories::Load()!=R.AccessorySet)
                        return Finish(false);
                    bool Found=false;
                    for (USceneComponent* Child:Parent->GetAttachChildren())
                        if (auto* Part=Cast<UStaticMeshComponent>(Child); Part && Part->ComponentHasTag(
                            FName(*FString::Printf(TEXT("FugaStyle%d"),Family))))
                            Found=Part->GetStaticMesh() && Part->GetNumMaterials()>0 && Part->IsVisible() &&
                                Part->GetCollisionEnabled()==ECollisionEnabled::NoCollision;
                    if (!Found) return Finish(false);
                }
            }
            if (R.ActiveKit()!=63 || R.Supply().Loaded!=StartLoaded || R.Capacity(ModelId)<=StartLoaded ||
                FugaAccessories::Gain(R.ActiveKit())>=1 || FugaAccessories::Zoom(R.ActiveKit())<=0) return Finish(false);
            if (!ModelId) Capture(TEXT("acessorios.png"));
            break;
        }
        case 2:
            ClickKit(992,607);
            if (R.Paused || R.EditingKit) return Finish(false);
            break;
        case 3:
            Capture(FString::Printf(TEXT("equipado-%d.png"),ModelId+1));
            Press(EKeys::R);
            if (!R.ReloadStop) return Finish(false);
            Next=Now+3.;
            break;
        case 4:
            if (R.Supply().Loaded!=R.Capacity(ModelId) || R.Supply().Loaded+R.Supply().Reserve!=StartLoaded+StartReserve)
                return Finish(false);
            Input(EKeys::RightMouseButton,true);
            break;
        case 5:
            if (R.Aim<.95f || FMath::Abs(Lens->GetCameraComponent()->FieldOfView-
                (R.BaseFov-Estaleiro::Designs[ModelId].Zoom-5))>1.f) return Finish(false);
            Input(EKeys::RightMouseButton,false);
            Press(EKeys::K);
            if (!R.EditingKit || R.KitColumn!=3) return Finish(false);
            Press(EKeys::Left);
            Press(EKeys::Enter);
            if (FugaAccessories::Pick(R.ActiveKit(),0)!=2) return Finish(false);
            Press(EKeys::BackSpace);
            Press(EKeys::Escape);
            if (R.ActiveKit() || R.Paused || R.Supply().Loaded!=StartLoaded || R.Supply().Reserve!=StartReserve)
                return Finish(false);
            UE_LOG(LogTemp,Display,TEXT("FUGA_RANGE_STYLE ok=%d options=9 restored=1"),ModelId+1);
            break;
        }
        ++Step;
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("FugaFacetTest")))
    {
        if (R.FacetItems.Num()!=Facetas::Count || R.Attempts || R.Aim || R.ReloadStop ||
            R.Supply().Loaded!=R.Profile().Capacity || R.TriggerDown) return Finish(false);
        if (!Step)
        {
            FParse::Value(FCommandLine::Get(),TEXT("GalleryShots="),Folder);
            FParse::Value(FCommandLine::Get(),TEXT("RangeFov="),R.BaseFov);
            if (!Facetas::SoundBankReady()) return Finish(false);
            for (int32 I=0;I<4;++I)
            {
                FVector P;
                const auto Kind=Facetas::Trace(this,{-164.+I*122.,420.,156.},FVector::RightVector,P);
                if (int32(Kind)!=I) return Finish(false);
            }
            FVector Air;
            if (Facetas::Trace(this,Walk,FVector::UpVector,Air)!=Facetas::ETouch::Air) return Finish(false);
            UE_LOG(LogTemp,Display,TEXT("FUGA_FACETAS waves=20 surfaces=4 air=1"));
            R.Muted=!FParse::Param(FCommandLine::Get(),TEXT("FacetSound"));
            bReduced=false;
        }
        Next=Now+.115;
        if (FParse::Param(FCommandLine::Get(),TEXT("FacetSound")))
        {
            // Real-time mixer test, never used for fixed-time screenshots.
            auto Device=GetWorld()->GetAudioDevice();
            if (!Device.IsValid()) return Finish(false);
            if (!Step) Device->StartRecording(nullptr,28.f);
            if (Step<12)
            {
                const int32 Index=Step/4;
                const auto& Design=Facetas::Designs[Index];
                const int32 Phase=Step%4;
                const FKey Buttons[]={Facetas::Keys[Index],EKeys::F,EKeys::LeftMouseButton,EKeys::RightMouseButton};
                const auto Expected=Facetas::EClip(Phase);
                Press(Buttons[Phase]);
                if (!R.Facet.Ready() || R.Facet.Index!=Index || R.Facet.Clip!=Expected || !R.Facet.Sound.Voice.IsValid())
                    return Finish(false);
                Next=Now+Design.Duration(Expected)+.14;
            }
            else if (Step<16)
            {
                const int32 Sample=Step-12;
                Walk=FVector(-164.+Sample*122.,420.,156.);
                Look=FRotator(0,90,0);
                Press(Sample%2 ? EKeys::RightMouseButton : EKeys::LeftMouseButton);
                if (!R.Facet.Gesture.Pending) return Finish(false);
                Next=Now+.87;
            }
            else if (Step==16)
            {
                if (R.Facet.Gesture.Pending) return Finish(false);
                // The same Visibility query used for a character in the Baía.
                auto* Dummy=GetWorld()->SpawnActor<ACharacter>(Walk+FVector(105.,0,-34.),FRotator::ZeroRotator);
                if (!Dummy) return Finish(false);
                Dummy->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
                FVector Point;
                const auto Kind=Facetas::Trace(this,Walk,FVector::ForwardVector,Point);
                Dummy->Destroy();
                if (Kind!=Facetas::ETouch::Body) return Finish(false);
                Facetas::ImpactSound(this,Kind,0,Point,true);
                Next=Now+.65;
            }
            else
            {
                float Channels=0,Rate=0,Peak=0;
                const auto& Mix=Device->StopRecording(nullptr,Channels,Rate);
                TArray<int16> Samples;
                Samples.Reserve(Mix.Num());
                for (float V:Mix)
                {
                    Peak=FMath::Max(Peak,FMath::Abs(V));
                    Samples.Add(int16(FMath::Clamp(V,-1.f,1.f)*32767.f));
                }
                if (Peak<.001f || Peak>=1.f || Channels<1 || Rate<=0 || Samples.Num()<Rate*Channels*14) return Finish(false);
                TArray<uint8> Wave;
                SerializeWaveFile(Wave,reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*2,int32(Channels),int32(Rate));
                UE_LOG(LogTemp,Display,TEXT("FUGA_FACETAS mix samples=%d peak=%.4f body=1"),Samples.Num(),Peak);
                return Finish(FFileHelper::SaveArrayToFile(Wave,*(Folder/TEXT("Facetas.wav"))));
            }
            ++Step;
            return;
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("FacetReel")))
        {
            // Fixed sample times keep review footage independent of GPU/readback time.
            constexpr int32 Rate=24, Length=150, LeftAt=111, RightAt=126;
            if (Step==Length*Facetas::Count) return Finish(true);
            const int32 Id=Step/Length, Frame=Step%Length;
            if (!Frame) Press(Facetas::Keys[Id]);
            if (R.Facet.Index!=Id || !R.Facet.Ready()) return Finish(false);
            if (Frame==Rate || Frame==LeftAt || Frame==RightAt)
            {
                R.Facet.Started=R.Time-4;
                Press(Frame==Rate ? EKeys::F : Frame==LeftAt ? EKeys::LeftMouseButton : EKeys::RightMouseButton);
            }
            Next=Now;
            const double Sample=Step/double(Rate);
            const int32 Cut=Frame>=RightAt ? RightAt : Frame>=LeftAt ? LeftAt : Frame>=Rate ? Rate : 0;
            R.Facet.Started=(Id*Length+Cut)/double(Rate);
            R.Facet.Pose(Sample,0,0,0,0,0,false,R.BaseFov);
            Capture(FString::Printf(TEXT("reel-%04d.png"),Step));
            ++Step;
            return;
        }
        const int32 Id=Step/10, Frame=Step%10;
        if (R.Paused) Press(EKeys::Escape);
        if (Id==Facetas::Count)
        {
            if (Step==30)
            {
                Press(EKeys::MouseScrollDown);
                if (R.Facet.Index!=0) return Finish(false);
                Press(EKeys::Q);
                ++Step;
                return;
            }
            return Finish(!R.Facet.Showing() && R.Index==0 && R.Hand.IsValid() && !R.Hand->IsHidden());
        }
        const auto& F=Facetas::Designs[Id];
        if (!Frame) Press(Facetas::Keys[Id]);
        if (Id!=R.Facet.Index || !R.Facet.Ready() || !R.Hand->IsHidden()) return Finish(false);
        if (Frame==2 || Frame==6 || Frame==7)
        {
            R.Facet.Started=R.Time-4;
            if (Frame==7) Press(EKeys::F1);
            Press(Frame==6 ? EKeys::LeftMouseButton : Frame==2 ? EKeys::F : EKeys::RightMouseButton);
            if (R.Facet.Clip!=(Frame==6 ? Facetas::EClip::Left : Frame==7 ? Facetas::EClip::Right : Facetas::EClip::Inspect)) return Finish(false);
            Press(EKeys::R);
        }
        if (Frame==8)
        {
            if (!bReduced) return Finish(false);
            Press(EKeys::F1);
            R.Run=R.Settle=1;
            R.Motion=1.5;
        }
        if (Frame==9) { R.Run=R.Settle=0; Press(EKeys::Escape); }
        const double Sample[]={.38*F.Draw,1.,.22*F.Inspect,.43*F.Inspect,.67*F.Inspect,F.Inspect,
            .37*F.Duration(Facetas::EClip::Left),.42*F.Duration(Facetas::EClip::Right),4.,4.};
        R.Facet.Started=R.Time-Sample[Frame];
        RangePose();
        Capture(FString::Printf(TEXT("faceta-%d-%d.png"),Id,Frame));
        if (Frame==9) Next=Now+.3;
        ++Step;
        return;
    }
    if (R.Models.Num()!=Estaleiro::Count || GetNetMode()!=NM_Standalone || GetPawn() || Display.Num()!=2 ||
        !R.Hand.IsValid() || !R.Hand->FindComponentByClass<USkeletalMeshComponent>()) return Finish(false);
    if (Step==0)
    {
        FParse::Value(FCommandLine::Get(),TEXT("GalleryShots="),Folder);
        FParse::Value(FCommandLine::Get(),TEXT("RangeFov="),R.BaseFov);
        if (R.Index!=0) return Finish(false);
        // Look across the real bay, fire through InputKey and verify the first visible face.
        static int32 Sample=0;
        if (!Sample)
        {
            Press(EKeys::E);
            if (R.Paused || bShowMouseCursor || R.Current()!=0) return Finish(false);
        }
        TActorIterator<AFugaContactFX> It(GetWorld());
        if (!It) return Finish(false);
        if (Sample<4)
        {
            const FVector Target(620.+Sample*226.,931.,176.);
            const FRotator ViewAngle=(Target-Walk).Rotation();
            if (!Look.Equals(ViewAngle,.05)) { Look=ViewAngle; Next=Now+.15; return; }
            Press(EKeys::LeftMouseButton);
            UE_LOG(LogTemp,Display,TEXT("FUGA_RANGE surface=%d point=%s marks=%d chips=%d"),
                It->LastKind,*It->LastPoint.ToString(),It->MarkCount(),It->ChipCount());
            if (It->LastKind!=Sample || FVector::Dist(It->LastPoint,Target)>1. || It->MarkCount()!=Sample+1 ||
                R.Hits || R.Plates || R.Chain || It->ChipCount()<3) return Finish(false);
            Capture(FString::Printf(TEXT("finish-%d.png"),Sample));
            ++Sample;
            return;
        }
        Scenario(0);
        if (It->MarkCount() || It->ChipCount()) return Finish(false);
        R.FrameSeconds=0;
        R.Frames=0;
        Press(EKeys::R);
        if (R.ReloadStop || R.Attempts) return Finish(false);
        Press(EKeys::Escape);
    }
    else if (Step==1)
    {
        if (!R.Paused || !bShowMouseCursor) return Finish(false);
        Capture(TEXT("range-menu.png"));
    }
    else if (Step==2)
    {
        Press(EKeys::Escape);
        Press(EKeys::M);
        if (!R.Moving || R.Paused) return Finish(false);
        Press(EKeys::M);
        Press(EKeys::H);
        Press(EKeys::B);
        if (!R.Blind || !R.Muted || R.Moving) return Finish(false);
        Scenario(0);
        Press(EKeys::Escape);
        Capture(TEXT("blind-menu.png"));
    }
    else if (Step==3 || Step==6)
    {
        if (Step==3) Press(EKeys::Escape);
        StartTime=Now;
        Input(EKeys::LeftMouseButton,true);
        R.HoldUntil=R.Time+1.;
        Next=Now+.07;
    }
    else if (Step==4 || Step==7)
    {
        if (R.Hits!=1 || R.Plates!=(Step==4 ? 1 : 3)) return Finish(false);
        Capture(Step==4 ? TEXT("blind-1.png") : TEXT("blind-3.png"));
        Next=StartTime+1.;
    }
    else if (Step==5 || Step==8)
    {
        Input(EKeys::LeftMouseButton,false);
        UE_LOG(LogTemp,Display,TEXT("FUGA_RANGE_COMPARE model=%d held=%.3f attempts=%d plates=%d muted=%d blind=%d"),
            R.Index+1,Now-StartTime,R.Attempts,R.Plates,R.Muted,R.Blind);
        if (Step==5)
        {
            if (R.Attempts!=7 || R.Hits<2) return Finish(false);
            Scenario(0);
            Press(EKeys::Three);
        }
        else
        {
            if (R.Attempts!=1 || R.Plates!=3) return Finish(false);
            Press(EKeys::B);
            Press(EKeys::H);
            Press(EKeys::One);
            if (!Folder.IsEmpty() && FParse::Param(FCommandLine::Get(),TEXT("AudioMixer")))
            {
                auto Device=GetWorld()->GetAudioDevice();
                if (!Device.IsValid()) return Finish(false);
                Device->StartRecording(nullptr,90.f);
                Recording=true;
            }
        }
    }
    else if (Step<9+7*14)
    {
        const int32 Index=(Step-9)/14, Stage=(Step-9)%14;
        const auto& Profile=FugaRangePlay::Profiles[Index];
        const auto& Stock=R.Supply();
        const int32 Capacity=Profile.Capacity;
        if (Stage!=9 && Index!=R.Index) return Finish(false);
        auto Shot=[&](const TCHAR* Label){ Capture(FString::Printf(TEXT("model-%d-%s.png"),Index+1,Label)); };
        switch (Stage)
        {
        case 0:
        {
            const auto* Mesh=Display[0]->FindComponentByClass<UStaticMeshComponent>();
            if (!Mesh || !Mesh->GetStaticMesh() || !Mesh->GetStaticMesh()->GetPathName().StartsWith(Estaleiro::Designs[Index].MeshPath()) ||
                Mesh->GetAttachSocketName()!=TEXT("HandGrip_R") || !FugaSfx::Load(Estaleiro::Designs[Index].Asset)) return Finish(false);
            Scenario(0);
            R.NoticeUntil=0;
            Press(EKeys::J);
            if (!R.Tag->GetStaticMesh()) return Finish(false);
            break;
        }
        case 1:
            Shot(TEXT("rest"));
            Input(EKeys::RightMouseButton,true);
            break;
        case 2:
        {
            if (R.Aim<.98f || FMath::Abs(Lens->GetCameraComponent()->FieldOfView-(R.BaseFov-Estaleiro::Designs[Index].Zoom))>.3f) return Finish(false);
            int32 W=0,H=0;
            GetViewportSize(W,H);
            FVector2D Projected;
            if (!ProjectWorldLocationToScreen(R.Tiles[2]->GetActorLocation(),Projected,true) ||
                (Projected-FVector2D(W*.5,H*.5)).Size()>1.) return Finish(false);
            const auto* Mesh=Display[0]->FindComponentByClass<UStaticMeshComponent>();
            const auto Relative=Mesh->GetComponentTransform().GetRelativeTransform(Lens->GetActorTransform());
            const auto Bounds=Mesh->GetStaticMesh()->GetBoundingBox().TransformBy(Relative);
            UE_LOG(LogTemp,Display,TEXT("FUGA_RANGE_ADS model=%d view=%dx%d fov=%.2f lateral=%.2f clearance=%.2f"),
                Index+1,W,H,Lens->GetCameraComponent()->FieldOfView,Relative.GetLocation().Y,-Bounds.Max.Z);
            if (FMath::Abs(Relative.GetLocation().Y)>.65 || Bounds.Max.Z>=0) return Finish(false);
            Shot(TEXT("ads"));
            Input(EKeys::RightMouseButton,false);
            Press(EKeys::J);
            if (R.Pendant!=2 || !R.Tag->GetStaticMesh()) return Finish(false);
            break;
        }
        case 3:
            if (R.Aim>.02f) return Finish(false);
            Press(EKeys::J);
            if (R.Tag->GetStaticMesh()) return Finish(false);
            Input(EKeys::LeftMouseButton,true);
            if (R.Attempts!=1 || Stock.Loaded!=Capacity-1) return Finish(false);
            Next=Now+.065;
            break;
        case 4:
            if (!R.Attempts || !R.Hits || R.TrailCursor<1 || R.Pulse<=0) return Finish(false);
            Shot(TEXT("action"));
            Next=Now+.55;
            break;
        case 5:
        {
            Input(EKeys::LeftMouseButton,false);
            const int32 MinEvents[]={4,1,1,1,3,6,1};
            const int32 MaxEvents[]={6,1,1,1,3,9,1};
            if (R.Attempts<MinEvents[Index] || R.Attempts>MaxEvents[Index] || Stock.Loaded!=Capacity-R.Attempts) return Finish(false);
            UE_LOG(LogTemp,Display,TEXT("FUGA_RANGE_ACTION model=%d count=%d hits=%d"),Index+1,R.Attempts,R.Hits);
            StartLoaded=Stock.Loaded;
            StartReserve=Stock.Reserve;
            Press(EKeys::R);
            const double End=R.ReloadStop;
            Press(EKeys::R);
            if (End<=R.Time || End!=R.ReloadStop || Stock.Loaded!=StartLoaded || !R.Attempts) return Finish(false);
            Next=Now+(End-R.Time)*.5;
            break;
        }
        case 6:
            if (!R.ReloadCue || Stock.Loaded!=StartLoaded) return Finish(false);
            if (!R.Study && R.SoundSet==0 && !R.Muted && FugaSfx::CanPlay(GetWorld()) &&
                (!R.HandlingSound.IsValid() || GetNameSafe(R.HandlingSound->GetSound())!=FugaWeaponAudio::PolpaReloads[Index]))
                return Finish(false);
            Shot(TEXT("reload"));
            Next=Now+(R.ReloadStop-R.Time)+.12;
            break;
        case 7:
            if (Stock.Loaded!=Capacity || Stock.Loaded+Stock.Reserve!=StartLoaded+StartReserve || R.ReloadStop) return Finish(false);
            Scenario(1);
            Press(EKeys::R);
            Press(EKeys::Escape);
            if (!R.Paused || R.ReloadStop || Stock.Loaded!=Capacity/2) return Finish(false);
            Press(EKeys::Escape);
            Press(EKeys::R);
            Input(EKeys::RightMouseButton,true);
            if (R.ReloadStop || Stock.Loaded!=Capacity/2) return Finish(false);
            break;
        case 8:
            if (R.Aim<.97f) return Finish(false);
            Input(EKeys::RightMouseButton,false);
            Press(EKeys::R);
            Press(EKeys::MouseScrollDown);
            if (R.ReloadStop || R.Index==Index) return Finish(false);
            break;
        case 9:
            Press(Estaleiro::Keys[Index]);
            if (R.Index!=Index || R.Supply().Loaded!=Capacity/2 || R.Supply().Reserve!=Capacity*3) return Finish(false);
            break;
        case 10:
            Scenario(2);
            Press(EKeys::LeftMouseButton);
            if (Stock.Loaded || R.Attempts || R.ReloadStop) return Finish(false);
            Press(EKeys::R);
            if (!R.ReloadStop || Stock.Loaded) return Finish(false);
            Next=Now+Profile.ReloadSeconds*(Profile.Reload==FugaRangePlay::EReload::Step ? Capacity : 1)+Profile.EmptyDelay+.14;
            break;
        case 11:
            if (R.ReloadStop || Stock.Loaded!=Capacity || Stock.Reserve!=Capacity*2) return Finish(false);
            Scenario(3);
            Press(EKeys::R);
            if (R.ReloadStop || Stock.Loaded!=Capacity/2 || Stock.Reserve) return Finish(false);
            Scenario(0);
            Input(EKeys::W,true);
            Input(EKeys::LeftShift,true);
            break;
        case 12:
        {
            static int32 Movement=0;
            const auto* Piece=Display[0]->FindComponentByClass<UStaticMeshComponent>();
            if (!Piece || Piece->GetComponentTransform().ContainsNaN() ||
                Piece->GetAttachSocketName()!=TEXT("HandGrip_R")) return Finish(false);
            switch (Movement++)
            {
            case 0:
                if (R.Run<.7f) return Finish(false);
                Shot(TEXT("run"));
                Input(EKeys::LeftControl,true);
                Next=Now+.22;
                return;
            case 1:
                if (R.Slide<.8f || R.Duck<.85f || R.SlideEnd<=R.Time || Walk.Z>140) return Finish(false);
                Shot(TEXT("slide"));
                Input(EKeys::W,false);
                Input(EKeys::LeftShift,false);
                Input(EKeys::RightMouseButton,true);
                Next=Now+.6;
                return;
            case 2:
                if (R.Duck<.97f || R.Slide>.12f || R.Aim<.93f) return Finish(false);
                Shot(TEXT("crouch-ads"));
                Input(EKeys::RightMouseButton,false);
                Press(EKeys::F1);
                Input(EKeys::A,true);
                return;
            case 3:
                if (!bReduced || R.Lean>-.8f || R.Duck<.98f || R.Aim>.04f) return Finish(false);
                Shot(TEXT("crouch"));
                Input(EKeys::A,false);
                Input(EKeys::LeftControl,false);
                Press(EKeys::F1);
                return;
            case 4:
                if (Walk.Z<175 || R.Duck>.02f || R.Run>.01f || bReduced) return Finish(false);
                if (Index==2)
                {
                    Scenario(1);
                    R.Down[2]=R.FallLength[2]=1;
                    Press(EKeys::R);
                    if (!R.ReloadStop) return Finish(false);
                    const int32 Before=R.TrailCursor;
                    Press(EKeys::LeftMouseButton);
                    if (R.ReloadStop || R.Attempts!=1 || R.Hits!=1 || R.Plates!=2 ||
                        R.TrailCursor-Before!=7 || Stock.Loaded!=Capacity/2-1 ||
                        !R.Down[1] || !R.Down[3] || R.Down[0] || R.Down[4]) return Finish(false);
                    UE_LOG(LogTemp,Display,TEXT("FUGA_RANGE_FAN empty_center=1 side_hits=2 trails=7 cost=1"));
                }
                Scenario(0);
                Press(EKeys::LeftMouseButton);
                Movement=0;
                break;
            }
            break;
        }
        case 13:
        {
            const int32 Clicks[]={1,1,1,1,3,1,1};
            struct FAccuracySample
            {
                int32 Posture=INDEX_NONE;
                int32 Checked=0, Trail=0;
                double StartedAt=0., Deviation=0.;
            };
            static FAccuracySample Sample;
            const auto& Pattern=FugaFps::Patterns[Index];
            const bool Repeat=Pattern.Trigger==FugaFps::ETrigger::Repeat;
            const bool Burst=Pattern.Trigger==FugaFps::ETrigger::Burst;
            const int32 Events=Burst ? 3 : 2;
            auto BeginSample=[&](int32 Posture)
            {
                Scenario(0);
                Sample={Posture,0,R.TrailCursor,R.Time,0.};
                if (Posture==1) Input(EKeys::LeftControl,true);
                if (Posture==2)
                {
                    Input(EKeys::RightMouseButton,true);
                    Input(EKeys::LeftShift,true);
                }
                if (Posture>=2) Input(EKeys::A,true);
                Next=Now+.25;
            };
            if (Sample.Posture==INDEX_NONE)
            {
                if (R.Attempts!=Clicks[Index] || Stock.Loaded!=Capacity-Clicks[Index]) return Finish(false);
                UE_LOG(LogTemp,Display,TEXT("FUGA_RANGE_CLICK model=%d events=%d"),Index+1,R.Attempts);
                BeginSample(0);
                return;
            }

            const bool Moving=Sample.Posture>=2;
            const bool Aimed=Sample.Posture==2;
            const bool Crouched=Sample.Posture==1;
            const bool Walking=Sample.Posture==3;
            if (R.Time-Sample.StartedAt>3. ||
                (Moving ? Walk.Y>-12. || Walk.Y<=-459. : FMath::Abs(Walk.Y)>.01) ||
                (Aimed ? R.Aim<.97f || R.Run>.05f : R.Aim>.03f) ||
                (Crouched ? R.Duck<.96f : R.Duck>.05f)) return Finish(false);

            const int32 Pending=R.Attempts-Sample.Checked;
            if (Pending<0 || Pending>1 || R.TrailCursor-Sample.Trail!=Pending*Pattern.Samples) return Finish(false);
            auto CheckShot=[&]()
            {
                const FVector End=R.Trails[Sample.Trail%UE_ARRAY_COUNT(R.Trails)].End;
                const double Delta=((End-Walk).GetSafeNormal()-Look.Vector()).Size();
                Sample.Deviation=FMath::Max(Sample.Deviation,Delta);
                Sample.Trail=R.TrailCursor;
                ++Sample.Checked;
                if (Walking ? Delta>1.e-4 : Delta<1.e-5) return true;
                UE_LOG(LogTemp,Error,TEXT("FUGA_RANGE_ACCURACY model=%d posture=%d shot=%d delta=%.7f"),
                    Index+1,Sample.Posture,Sample.Checked,Delta);
                return false;
            };
            if (Pending && !CheckShot()) return Finish(false);
            if (Sample.Checked<Events)
            {
                if (!Sample.Checked || (!Repeat && !Burst && R.Time>=Stock.ReadyAt))
                {
                    if (Repeat) Input(EKeys::LeftMouseButton,true);
                    else Press(EKeys::LeftMouseButton);
                    if (R.Attempts!=Sample.Checked+1 || R.TrailCursor-Sample.Trail!=Pattern.Samples ||
                        !CheckShot()) return Finish(false);
                }
                Next=Now;
                return;
            }

            Input(EKeys::LeftMouseButton,false);
            if (Stock.Loaded!=Capacity-Events) return Finish(false);
            if (Crouched) Input(EKeys::LeftControl,false);
            if (Aimed)
            {
                Input(EKeys::RightMouseButton,false);
                Input(EKeys::LeftShift,false);
            }
            if (Moving) Input(EKeys::A,false);
            const TCHAR* Postures[]={TEXT("standing"),TEXT("crouch"),TEXT("slow-aim"),TEXT("walk")};
            UE_LOG(LogTemp,Display,TEXT("FUGA_RANGE_ACCURACY model=%d posture=%s events=%d max_delta=%.7f"),
                Index+1,Postures[Sample.Posture],Sample.Checked,Sample.Deviation);
            if (!Walking)
            {
                BeginSample(Sample.Posture+1);
                return;
            }
            Sample=FAccuracySample{};
            UE_LOG(LogTemp,Display,TEXT("FUGA_RANGE_MODEL ok=%d reload=partial,empty,full,interrupt,noreserve ads=return tag=cycle move=run,slide,crouch-ads,comfort,stand"),Index+1);
            if (Index<6) Press(EKeys::MouseScrollDown);
            else { Press(EKeys::One); Scenario(0); }
            Next=Now+.5;
            break;
        }
        }
    }
    else if (Step==107)
    {
        Press(EKeys::F1);
        if (Recording) Press(EKeys::H); // Leave the confirmation cue out of the comparison mix.
        Press(EKeys::LeftMouseButton);
        TActorIterator<AFugaContactFX> It(GetWorld());
        if (!bReduced || !R.Attempts || !It || It->ChipCount()!=2 || It->MarkCount()) return Finish(false);
        for (const auto& Trail:R.Trails) if (Trail.Left>0) return Finish(false);
        Press(EKeys::F1);
    }
    else if (Recording)
    {
        const int32 StudyStep=Step-108;
        // Cut the actual master mix at the boundary of each listening exercise.
        // Keep the isolated action clear of both the equip and the repeated input.
        static FString Take;
        static TArray<int16> AllSamples;
        if (StudyStep%5==0)
        {
            auto Device=GetWorld()->GetAudioDevice();
            if (!Device.IsValid()) return Finish(false);
            float Channels=0,Rate=0,Peak=0;
            const auto& Mix=Device->StopRecording(nullptr,Channels,Rate);
            const int32 First=AllSamples.Num();
            AllSamples.Reserve(First+Mix.Num());
            for (float V:Mix)
            {
                Peak=FMath::Max(Peak,FMath::Abs(V));
                AllSamples.Add(int16(FMath::Clamp(V,-1.f,1.f)*32767.f));
            }
            if (Mix.IsEmpty() || Peak<.001f || Peak>=1.f || Channels<1 || Rate<=0) return Finish(false);
            auto Save=[&](const FString& File,int32 Offset)
            {
                TArray<uint8> Wave;
                SerializeWaveFile(Wave,reinterpret_cast<const uint8*>(AllSamples.GetData()+Offset),
                    (AllSamples.Num()-Offset)*2,int32(Channels),int32(Rate));
                return FFileHelper::SaveArrayToFile(Wave,*(Folder/File));
            };
            if (Take.IsEmpty()) Take=TEXT("models.wav");
            if (!Save(Take,First)) return Finish(false);
            UE_LOG(LogTemp,Display,TEXT("FUGA_RANGE_TEST mix samples=%d peak=%.3f file=%s"),Mix.Num(),Peak,*Take);
            if (StudyStep==60) return Finish(Save(TEXT("range.wav"),0));
            Device->StartRecording(nullptr,6.f);
        }
        const int32 Run=StudyStep/5;
        switch (StudyStep%5)
        {
            case 0:
                if (Run%3==0 && Run) Press(EKeys::F9);
                if (Run) Press(EKeys::F8);
                Scenario(0);
                Press(Run<6 ? EKeys::One : EKeys::Three);
                Take=FString::Printf(TEXT("%s-%s-%s.wav"),Estaleiro::Designs[R.Index].Asset,
                    R.Study==0 ? TEXT("Ref") : R.Study==1 ? TEXT("A") : TEXT("B"),
                    R.Exterior ? TEXT("Out") : TEXT("In"));
                if (R.Study)
                {
                    if (!R.StudyAvailable) return Finish(false);
                    for (const TCHAR* Cue:{TEXT("Shot1"),TEXT("Shot2"),TEXT("Shot3"),TEXT("Reload"),TEXT("Equip")})
                    {
                        const FString Stem=FString::Printf(TEXT("Estaleiro_%s_%s_%s_%s"),R.Study==1 ? TEXT("A") : TEXT("B"),
                            Estaleiro::Designs[R.Index].Asset,R.Exterior ? TEXT("Out") : TEXT("In"),Cue);
                        if (!FugaSfx::Load(*Stem)) return Finish(false);
                    }
                }
                UE_LOG(LogTemp,Display,TEXT("FUGA_RANGE_AB model=%d study=%d exterior=%d t=%.2f"),R.Index+1,R.Study,R.Exterior,Now);
                Next=Now+.85;
                break;
            case 1:
                Press(EKeys::L);
                Next=Now+1.7;
                break;
            case 2:
                Input(EKeys::LeftMouseButton,true);
                Next=Now+.52;
                break;
            case 3:
                Input(EKeys::LeftMouseButton,false);
                Press(EKeys::R);
                Next=Now+1.65;
                break;
            case 4:
                if (R.ReloadStop || R.Supply().Loaded!=R.Profile().Capacity) return Finish(false);
                Press(EKeys::Two);
                break;
        }
    }
    else if (Step==108)
    {
        Press(EKeys::F7);
        Next=Now+5.25;
    }
    else return Finish(R.ReplayStep==INDEX_NONE && !R.ReloadStop && R.Attempts==7 && R.Supply().Loaded==12 && R.Supply().Reserve==29);
    ++Step;
}
#endif
