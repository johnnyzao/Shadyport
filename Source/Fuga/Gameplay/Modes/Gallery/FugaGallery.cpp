#include "FugaGallery.h"
#include "FugaCar.h"
#include "FugaPeople.h"
#include "UnrealClient.h"
#include "TimerManager.h"
#include "FugaMenu.h"
#include "FugaBootBubble.h"
#include "FugaConnection.h"
#include "Engine/GameInstance.h"
#include "FugaLook.h"
#include "FugaRange.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "FugaSfx.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

AFugaGalleryMode::AFugaGalleryMode()
{
    PlayerControllerClass=AFugaGallery::StaticClass();
    DefaultPawnClass=nullptr;
    HUDClass=nullptr;
}

void AFugaGallery::BeginPlay()
{
    Super::BeginPlay();
    // Disconnected headless clients also travel here. Skip the gallery's
    // render resources in a cooked game running with NullRHI.
    if (!IsLocalController() || !FApp::CanEverRender()) return;
    bAutoManageActiveCameraTarget=false;
    Lens=GetWorld()->SpawnActor<ACameraActor>();
    Lens->GetCameraComponent()->bConstrainAspectRatio=false;
    SetViewTarget(Lens);
    Catalog();
    const bool bPractice=UGameplayStatics::GetCurrentLevelName(this,true)==TEXT("Treino");
    if (!bPractice && (FParse::Param(FCommandLine::Get(),TEXT("GalleryTest")) ||
        FParse::Param(FCommandLine::Get(),TEXT("FugaInventory")))) Pavilion();
    MenuArt=LoadObject<UTexture2D>(nullptr, TEXT("/Game/Fuga/Art/Menu/T_Baia.T_Baia"), nullptr, LOAD_NoWarn);
    LookoutArt=LoadObject<UTexture2D>(nullptr, TEXT("/Game/Fuga/Art/Menu/T_Lookout.T_Lookout"), nullptr, LOAD_NoWarn);
    BootBubbleTex=FugaBootBubble::CreateDynamicRGBA(FugaBootBubble::BubbleSize,FugaBootBubble::BubbleSize);
    BootSealLeftTex=FugaBootBubble::BuildSealTexture(false);
    BootSealRightTex=FugaBootBubble::BuildSealTexture(true);
    BootVignetteTex=FugaBootBubble::BuildVignetteTexture();
    if (!bPractice) ClothingArt=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Fuga/Pessoas/Ladrao1024/Cais/T_Cais_UI.T_Cais_UI"));
    if (!bPractice)
    {
        Portraits=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Fuga/Art/Bruma/RostosLadrao.RostosLadrao"),nullptr,LOAD_NoWarn);
        CategoryArt=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Fuga/Art/Bruma/CategoriasBruma.CategoriasBruma"));
    }
    Panel=CreateWidget<UFugaGalleryUI>(this,UFugaGalleryUI::StaticClass());
    Panel->SetIsFocusable(true);
    Panel->AddToViewport();
    if (bPractice)
    {
        if (GetWorld()->URL.HasOption(TEXT("Pista"))) SetupTrack();
        else SetupRange();
        return;
    }
    SwitchView(EGalleryView::Menu);
    auto* Link=GetGameInstance()->GetSubsystem<UFugaConnection>();
    Address=Link->LastAddress;
    BaseProfile=Link->LastProfile;
    if (GetWorld()->URL.HasOption(TEXT("Base")) || !Link->Notice.IsEmpty())
    {
        MenuRow=FugaMenu::Base;
        Action(EKeys::Enter);
    }
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("BahiaMenuTest")))
    {
        FTimerHandle PlayBahia;
        GetWorldTimerManager().SetTimer(PlayBahia,FTimerDelegate::CreateWeakLambda(this,[this](){
            UE_LOG(LogTemp,Display,TEXT("BAHIA_MENU row=%d"),MenuRow);
            Action(EKeys::Enter);
        }),4.f,false);
    }
    int32 GarageTest=0;
    if (bBase && FParse::Value(FCommandLine::Get(),TEXT("FugaGarageTest="),GarageTest))
    {
        FTimerHandle GarageTimer;
        GetWorldTimerManager().SetTimer(GarageTimer,FTimerDelegate::CreateWeakLambda(this,[this,GarageTest]()
        {
            const FKey Down=EKeys::Down, Enter=EKeys::Enter;
            const auto Check=[this](int32 Variant)
            {
                return GarageCar.IsValid() && GarageCarIndex==Variant &&
                    FString(GarageCar->FleetName())==AFugaCar::FleetName(Variant);
            };
            bool OK=Check(1);
            BaseRow=8;
            Action(Enter);
            OK=OK && bGarageMenu;
            Action(Down);
            Action(EKeys::Escape);
            OK=OK && Check(1) && !bGarageMenu;
            for (int32 Variant=2;Variant<=AFugaCar::LastGarageCar && OK;++Variant)
            {
                Action(Enter);
                Action(Down);
                Action(Enter);
                OK=!bGarageMenu && Check(Variant);
            }
            if (GarageTest!=GarageCarIndex)
            {
                Action(Enter);
                for (int32 Step=GarageCarIndex;Step>GarageTest;--Step) Action(EKeys::Up);
                Action(Enter);
                OK=OK && Check(GarageTest);
            }
            UE_LOG(LogTemp,Display,TEXT("FUGA_GARAGE_TEST menu=%d selected=%d"),int32(OK),GarageTest);
            if (!OK) { FPlatformMisc::RequestExit(false); return; }
            BaseRow=3;
            Action(Enter);
        }),1.2f,false);
    }
#endif
    if (bBase && Status.IsEmpty() && !Link->LastSale.IsEmpty())
        Status=MoveTemp(Link->LastSale);
#if !UE_BUILD_SHIPPING
    FString BayProbe;
    if (FParse::Param(FCommandLine::Get(),TEXT("FugaBlockTest")) &&
        FParse::Value(FCommandLine::Get(),TEXT("FugaBayProbe="),BayProbe) && !BayProbe.IsEmpty())
    {
        if (Link->LastProbeCommand.IsEmpty())
        {
            FTimerHandle SelectBlock;
            Link->LastProbeCommand=TEXT("starting");
            GetWorldTimerManager().SetTimer(SelectBlock,FTimerDelegate::CreateWeakLambda(this,[this,BayProbe](){
                MenuRow=0;
                for (int32 I=0;I<FugaMenu::Lab;++I) Action(EKeys::Down);
                FScreenshotRequest::RequestScreenshot(BayProbe+TEXT(".menu.png"),true,false);
                FTimerHandle EnterBlock;
                GetWorldTimerManager().SetTimer(EnterBlock,FTimerDelegate::CreateWeakLambda(this,[this](){
                    Action(EKeys::Enter);
                }),.65f,false);
            }),1.2f,false);
        }
        else UE_LOG(LogTemp,Display,TEXT("FUGA_BLOCK menu_return=1"));
    }
    if (bBase && FParse::Value(FCommandLine::Get(),TEXT("FugaBayProbe="),BayProbe) && !BayProbe.IsEmpty())
    {
        FTimerHandle Capture;
        int32 ProbePort=0;
        if (Link->LastProbeCommand.IsEmpty() && FParse::Value(FCommandLine::Get(),TEXT("FugaBayFirst="),ProbePort)
            && ProbePort>0 && ProbePort<65536)
        {
            Link->LastProbeCommand=TEXT("starting");
            GetWorldTimerManager().SetTimer(Capture,FTimerDelegate::CreateWeakLambda(this,[this,ProbePort](){
                Address=FString::Printf(TEXT("127.0.0.1:%d"),ProbePort);
                int32 FleetTestCar=0;
                if (FParse::Value(FCommandLine::Get(),TEXT("FugaBayGarage="),FleetTestCar))
                    ChooseGarageCar(FleetTestCar);
                Action(EKeys::Enter);
                Action(EKeys::Down);
                Action(EKeys::Down);
                Action(EKeys::Enter);
            }),1.2f,false);
        }
        else GetWorldTimerManager().SetTimer(Capture,FTimerDelegate::CreateWeakLambda(this,[BayProbe](){
            FScreenshotRequest::RequestScreenshot(BayProbe+TEXT(".home.png"),true,false);
        }),1.2f,false);
    }
#endif
#if !UE_BUILD_SHIPPING
    FString SettingsShots;
    if (FParse::Value(FCommandLine::Get(),TEXT("FugaSettingsProbe="),SettingsShots) && !SettingsShots.IsEmpty())
        SettingsProbe(SettingsShots);
#endif
    if (FParse::Param(FCommandLine::Get(),TEXT("FugaWardrobe")))
    {
        MenuRow=FugaMenu::Outfit;
        Action(EKeys::Enter);
        UE_LOG(LogTemp,Display,TEXT("FUGA_WARDROBE ready=%d avatar=%s"),int32(View==EGalleryView::Inspect && bFitting),
            Items.IsValidIndex(Selected) ? *Items[Selected].Name : TEXT("none"));
    }
    else if (FParse::Param(FCommandLine::Get(),TEXT("FugaInventory")))
    {
        Jump(0);
        Browse(0);
#if !UE_BUILD_SHIPPING
        FString Target;
        if (FParse::Value(FCommandLine::Get(),TEXT("FugaInspect="),Target) && !Target.IsEmpty())
        {
            const int32 Id=Items.IndexOfByPredicate([&Target](const FFugaEntry& Entry)
            {
                return Entry.Group && Entry.Path.EndsWith(TEXT("/")+Target);
            });
            if (Items.IsValidIndex(Id))
            {
                Browse(Items[Id].Group);
                Row=Results.IndexOfByKey(Id);
                Inspect(Id,false);
            }
        }
#endif
    }
#if !UE_BUILD_SHIPPING
    if (View==EGalleryView::Inspect)
    {
        FString Capture;
        if (FParse::Value(FCommandLine::Get(),TEXT("FugaInspectCapture="),Capture) && !Capture.IsEmpty())
        {
            FTimerHandle Timer;
            GetWorldTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(this,[Capture]()
            {
                FScreenshotRequest::RequestScreenshot(Capture,true,false);
            }),8.f,false);
        }
    }
#endif
    UpdateCamera(0);
}

void AFugaGallery::SetMenuIdleLimit(bool Enable)
{
    if (Enable==bMenuIdleLimit) return;
    static IConsoleVariable* const Limit=IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"));
    static const FName Tag(TEXT("Fuga.IdleMenu"));
    if (!Limit) return;
    if (Enable)
    {
        // Keep explicit player, project, console and benchmark limits intact.
        if (Limit->GetFloat()!=0.f || (Limit->GetFlags() & ECVF_SetByMask)>ECVF_SetByGameSetting) return;
        Limit->Set(60.f,ECVF_SetByPluginLowPriority,Tag);
    }
    else Limit->Unset(ECVF_SetByPluginLowPriority,Tag);
    bMenuIdleLimit=Enable;
    UE_LOG(LogTemp,Display,TEXT("FUGA_MENU idle=%d limit=%.1f"),int32(Enable),Limit->GetFloat());
}

void AFugaGallery::EndPlay(const EEndPlayReason::Type Reason)
{
    SetMenuIdleLimit(false);
    if (MenuAmbience) { MenuAmbience->Stop(); MenuAmbience=nullptr; }
    Super::EndPlay(Reason);
}

void AFugaGallery::SwitchView(EGalleryView Next)
{
    SetMenuIdleLimit(false);
    View=Next;
    if (View==EGalleryView::Menu)
    {
        MenuOpenedAt=FSlateApplication::Get().GetCurrentTime();
        MenuRow=FugaMenu::Play;
        const bool bAutoSkip=bMenuBootDone || bBase || bReduced ||
            FParse::Param(FCommandLine::Get(),TEXT("FugaBlockTest")) ||
            FParse::Param(FCommandLine::Get(),TEXT("FugaGalleryTest")) ||
            FParse::Param(FCommandLine::Get(),TEXT("FugaTrackTest")) ||
            FParse::Param(FCommandLine::Get(),TEXT("FugaWardrobe")) ||
            FParse::Param(FCommandLine::Get(),TEXT("FugaInventory"));
        MenuBootTime=bAutoSkip ? 10.f : 0.f;
        bMenuBootDone=bAutoSkip;
        if (!MenuAmbience && FugaSfx::CanPlay(GetWorld()))
        {
            FugaSfx::ApplyStoredMaster(GetWorld());
            if (auto* Waves=FugaSfx::Load(TEXT("SFX_Harbour")))
            {
                // Calm, soft coastal harbour ambience on menu entry
                MenuAmbience=UGameplayStatics::SpawnSound2D(this,Waves,.1f);
            }
        }
    }
    else if (MenuAmbience)
    {
        MenuAmbience->Stop();
        MenuAmbience=nullptr;
    }
    SetCursorMode(View==EGalleryView::Menu || View==EGalleryView::Index || bFitting);
}

void AFugaGallery::Browse(int32 Group)
{
    FilterGroup=FMath::Clamp(Group,0,6);
    Query.Reset();
    Filter();
    SwitchView(EGalleryView::Index);
}

void AFugaGallery::SetCursorMode(bool bEnable)
{
    bShowMouseCursor=bEnable;
    Panel->SetVisibility(bShowMouseCursor ? ESlateVisibility::Visible : ESlateVisibility::HitTestInvisible);
    if (bShowMouseCursor)
        SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Panel->TakeWidget()).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    else SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    FlushPressedKeys();
}

void AFugaGallery::Jump(int32 Group)
{
    if (!Group)
    {
        Focus=INDEX_NONE;
        Walk={-1320,0,685};
        Look=FRotator(-18,0,0);
        return;
    }
    int32 Id=Items.IndexOfByPredicate([Group](const FFugaEntry& T){return T.Group==Group;});
    if (Id==INDEX_NONE) return;
    if (Items.IsValidIndex(Focus) && Items[Focus].Group==Group && Items.IsValidIndex(Focus+1) && Items[Focus+1].Group==Group)
        Id=Focus+1;
    const auto& T=Items[Id];
    Walk=T.Base+FVector(T.Group==2 || T.Group==5 ? -630 : T.Group==1 ? -238 : -295,0,0);
    Walk.Z=175;
    Look=(T.Base+FVector(0,0,T.Height*.5)-Walk).Rotation();
    Focus=Id;
}

bool AFugaGallery::InputKey(const FInputKeyEventArgs& Args)
{
    const bool Handled=Super::InputKey(Args);
    const bool bRangeFire=Args.Key==FugaKeys::Get(EFugaAction::Fire);
    const bool bRangeAim=Args.Key==FugaKeys::Get(EFugaAction::Aim);
    if (Panel && View==EGalleryView::Range &&
        (bRangeFire || bRangeAim))
    {
        if (Args.Event==IE_Released)
        {
            if (bRangeFire)
            {
                Range->TriggerDown=false;
            }
            else if (!Range->PerspectiveOptions.bAimToggle) Range->AimDown=false;
        }
        else if (Args.Event==IE_Pressed && !bShowMouseCursor) RangeAction(Args.Key);
        return true;
    }
    if (Panel && (!bShowMouseCursor || View==EGalleryView::Range) && Args.Event==IE_Pressed) Action(Args.Key);
    return Handled;
}

void AFugaGallery::Cycle(int32 Step)
{
    if (!Items.IsValidIndex(Selected) || !Items[Selected].Group) return;
    const auto Group=Items[Selected].Group;
    for (int32 N=1;N<Items.Num();++N)
    {
        const int32 I=(Selected+Step*N+Items.Num())%Items.Num();
        if (Items[I].Group==Group && (!bCompare || I!=Pin)) { Inspect(I,bCompare); return; }
    }
}

void AFugaGallery::Action(FKey K)
{
    if (bSettings && View==EGalleryView::Menu) { SettingsAction(K); return; }
    if (View==EGalleryView::Range) { RangeAction(K); return; }
    if (View==EGalleryView::Track) { TrackAction(K); return; }
    if (bFitting && K!=EKeys::MouseScrollDown && K!=EKeys::MouseScrollUp && K!=EKeys::R && K!=EKeys::F1 && K!=EKeys::SpaceBar)
    {
        Dress(K);
        if (!bFitting && ReturnView==EGalleryView::Menu)
        {
            ClearStage();
            SwitchView(EGalleryView::Menu);
        }
        else if (!bFitting) SetCursorMode(false);
        return;
    }
#if WITH_EDITOR
    // Refresh the pavilion after a Live Coding update without restarting the editor.
    if (K==EKeys::F5 && !bFitting && GetNetMode()==NM_Standalone && !GIsEditor)
    {
        UGameplayStatics::OpenLevel(this,TEXT("/Game/Fuga/Maps/Menu"));
        return;
    }
#endif
    if (K==EKeys::F1)
    {
        bReduced=!bReduced;
        if (bReduced && View==EGalleryView::Inspect)
        {
            if (!bFitting) Inspect(Selected,bCompare);
            else if (!Display.IsEmpty())
                if (auto* Skin=Display[0]->FindComponentByClass<USkeletalMeshComponent>()) Skin->Stop();
        }
        return;
    }
    if (View==EGalleryView::Menu)
    {
        if (bBase) { BaseAction(K); return; }
        if (K==EKeys::Down || K==EKeys::Up)
        {
            MenuRow=(MenuRow+FugaMenu::Count+(K==EKeys::Down ? 1 : -1))%FugaMenu::Count;
            FugaSfx::MenuCue(this,false);
        }
        if (K==EKeys::Enter)
        {
            if (MenuRow!=FugaMenu::Quit) FugaSfx::MenuCue(this,true,MenuRow==FugaMenu::Play);
            if (MenuRow==FugaMenu::Outfit)
            {
                Pin=INDEX_NONE;
                const int32 Id=Items.IndexOfByPredicate([&](const FFugaEntry& Item)
                {
                    return Item.Kind==EExhibit::Person && Item.Path==FugaPeople::MainMesh;
                });
                Inspect(Id,false);
                if (Customizable()) Action(EKeys::V);
            }
            else if (MenuRow==FugaMenu::Settings) OpenSettings();
            else if (MenuRow==FugaMenu::Lab)
            {
                UE_LOG(LogTemp,Display,TEXT("FUGA_BLOCK menu=1"));
                UGameplayStatics::OpenLevel(this,TEXT("/Game/Fuga/Maps/Patio"),true,
                    bReduced ? TEXT("Admin?Parque?Profile=1?Comfort") : TEXT("Admin?Parque?Profile=1"));
            }
            else if (MenuRow==FugaMenu::Play)
            {
                GarageCarIndex=AFugaCar::GarageSelection(GetGameInstance()->GetSubsystem<UFugaConnection>()->LastGarageCar);
                BaseRow=3;
                BaseAction(EKeys::Enter);
            }
            else if (MenuRow==FugaMenu::Base)
            {
                bBase=true;
                BaseRow=BaseProfile;
                Status=Home.Load() ? TEXT("") : TEXT("Não foi possível ler o cofre local.");
                EnterGarage();
                UE_LOG(LogTemp,Display,TEXT("FUGA_BASE credits=%d hauls=%d jobs=%d arrests=%d"),Home.Credits,Home.Hauls,Home.Deliveries,Home.Arrests);
            }
            else UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);
        }
        return;
    }
    if (View==EGalleryView::Index)
    {
        if (K==EKeys::Escape || K==EKeys::Tab) SwitchView(EGalleryView::Hall);
        if (K==EKeys::Left || K==EKeys::Right)
        {
            FilterGroup=(FilterGroup+(K==EKeys::Right ? 1 : 6))%7;
            Filter();
        }
        if (K==EKeys::PageUp) Row=FMath::Max(0,Row-10);
        if (K==EKeys::PageDown) Row=FMath::Max(0,FMath::Min(Results.Num()-1,Row+10));
        if (K==EKeys::BackSpace && !Query.IsEmpty()) { Query.LeftChopInline(1); Filter(); }
        if (K==EKeys::Up || K==EKeys::MouseScrollUp) Row=FMath::Max(Row-1,0);
        if (K==EKeys::Down || K==EKeys::MouseScrollDown) Row=FMath::Max(0,FMath::Min(Row+1,Results.Num()-1));
        if (K==EKeys::F2)
        {
            Query.Reset();
            FilterGroup=3;
            Filter();
            Row=0;
        }
        if ((K==EKeys::Enter || K==EKeys::F2) && Results.IsValidIndex(Row))
        {
            Inspect(Results[Row],false);
            if (FugaPeople::Supports(Items[Selected].Name) && Customizable()) Action(EKeys::V);
        }
        return;
    }
    if (View==EGalleryView::Hall)
    {
        if (K==EKeys::Escape) SwitchView(EGalleryView::Menu);
        if (K==EKeys::Tab) Browse(0);
        const FKey Numbers[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
        for (int32 I=0;I<6;++I) if (K==Numbers[I]) Jump(I);
        if (K==EKeys::E || K==EKeys::LeftMouseButton || K==EKeys::Enter) Inspect(Focus,false);
        if (K==EKeys::C && Focus!=INDEX_NONE)
        {
            if (Pin!=INDEX_NONE && Pin!=Focus) Inspect(Focus,true);
            else Pin=Pin==Focus ? INDEX_NONE : Focus;
        }
        if (K==EKeys::BackSpace) Pin=INDEX_NONE;
        return;
    }

    if (K==EKeys::T && !bCompare && Items.IsValidIndex(Selected) && Items[Selected].Group==1)
    {
        int32 Index=0;
        for (int32 I=0;I<Selected;++I) if (Items[I].Group==1) ++Index;
        EnterRange(Index);
        return;
    }
    if (K==EKeys::V && Customizable()) { Dress(K); SetCursorMode(bFitting); }
    else if (K==EKeys::PageDown || K==EKeys::PageUp) Cycle(K==EKeys::PageDown ? 1 : -1);
    else if (K==EKeys::Escape || K==EKeys::RightMouseButton)
    {
        ClearStage();
        SwitchView(ReturnView);
    }
    else if (K==EKeys::C && Items[Selected].Group)
    {
        if (!bCompare && Pin!=INDEX_NONE && Pin!=Selected) Inspect(Selected,true);
        else
        {
            Pin=bCompare || Pin==Selected ? INDEX_NONE : Selected;
            ClearStage();
            SwitchView(ReturnView);
        }
    }
    else if (K==EKeys::MouseScrollUp || K==EKeys::Up) Zoom=FMath::Max(bFitting ? .135 : .32,Zoom/1.12);
    else if (K==EKeys::MouseScrollDown || K==EKeys::Down) Zoom=FMath::Min(2.6,Zoom*1.12);
    else if (K==EKeys::R) { Zoom=1; Yaw=0; Pitch=12; if (bFitting) FrameWardrobe(); }
    else if (K==EKeys::SpaceBar) Play();
    else if (K==EKeys::S) Cue(false);
    else if (K==EKeys::F) Cue(true);
}

void AFugaGallery::UpdateCamera(float Dt)
{
    auto* Cam=Lens->GetCameraComponent();
    if (View==EGalleryView::Menu)
    {
        if (FPlatformProperties::RequiresCookedData() && !FApp::IsBenchmarking())
        {
            const auto& Slate=FSlateApplication::Get();
            const double LastActivity=FMath::Max(MenuOpenedAt,Slate.GetLastUserInteractionTime());
            SetMenuIdleLimit(Slate.GetCurrentTime()-LastActivity>=12.);
        }
        if (!bReduced) MenuTime+=Dt;
        if (!bMenuBootDone)
        {
            MenuBootTime+=Dt;
            if (BootBubbleTex && MenuBootTime<3.95f)
            {
                FugaBootBubble::RenderBubble(BootBubbleTex,FMath::Clamp(MenuBootTime/3.2f,0.f,1.f),MenuBootTime,bReduced);
            }
            if (MenuBootTime>=4.95f) bMenuBootDone=true;
        }
        const double Orbit=FMath::Sin(MenuTime*.19);
        const FVector Eye(-525+34*Orbit,-124-59*Orbit,161+11*Orbit);
        const FVector Centre(0,-430,93);
        auto Aim=(Centre-Eye).Rotation();
        Aim.Yaw-=13;
        if (bBase && GarageCar.IsValid())
        {
            const FVector CarAt=GarageCar->GetActorLocation();
            const double Frame=FMath::Max(1.,GarageCar->GetComponentsBoundingBox(true).GetSize().Size2D()/570.);
            const FVector GarageEye=CarAt+(Eye-Centre)*Frame+FVector(0,0,85);
            const FVector GarageTarget=CarAt+FVector(0,0,32);
            auto GarageAim=(GarageTarget-GarageEye).Rotation();
            GarageAim.Yaw-=11;
            Cam->SetFieldOfView(61);
            Lens->SetActorLocationAndRotation(GarageEye,GarageAim);
            return;
        }
        Cam->SetFieldOfView(61);
        Lens->SetActorLocationAndRotation(Eye,Aim);
        return;
    }
    if (View==EGalleryView::Index)
    {
        Cam->SetFieldOfView(82);
        Lens->SetActorLocationAndRotation(Walk,Look);
        return;
    }
    float DX,DY;
    GetInputMouseDelta(DX,DY);
    if (bFitting) DX=DY=0;
    const auto Axis=[this](FKey Plus,FKey Minus){ return int(IsInputKeyDown(Plus))-int(IsInputKeyDown(Minus)); };
    if (View==EGalleryView::Hall)
    {
        Cam->SetFieldOfView(82);
        Look.Yaw+=DX*.14;
        Look.Pitch=FMath::Clamp(Look.Pitch+DY*.14,-82.,82.);
        const auto Forward=FRotator(0,Look.Yaw,0).Vector();
        const auto Side=FVector::CrossProduct(FVector::UpVector,Forward);
        const FVector Delta=Forward*Axis(EKeys::W,EKeys::S)+Side*Axis(EKeys::D,EKeys::A)+FVector::UpVector*Axis(EKeys::SpaceBar,EKeys::LeftControl);
        const auto Move=Delta.GetSafeNormal()*Dt*(IsInputKeyDown(EKeys::LeftShift) ? 920 : 425);
        FVector Next=Walk+Move;
        Next.X=FMath::Clamp(Next.X,-1490.,6740.);
        Next.Y=FMath::Clamp(Next.Y,-1320.,1320.);
        Next.Z=FMath::Clamp(Next.Z,95.,735.);
        Focus=INDEX_NONE;
        double Best=.96;
        for (int32 I=0;I<Items.Num();++I)
        {
            const auto& T=Items[I];
            if (!T.Group) continue;
            const FVector Offset=Next-T.Base;
            if (Offset.Z<T.Height+30 && FMath::Abs(Offset.Y)<T.Width*.5+22 &&
                FMath::Abs(Offset.X)<(T.Group==2 ? 267 : T.Group==5 ? 165 : 92)) Next=Walk;
            const FVector To=T.Base+FVector(0,0,T.Height*.5)-Next;
            const double Distance=To.Size();
            const double Score=FVector::DotProduct(Look.Vector(),To.GetSafeNormal())-Distance*.000022;
            if (Score>Best) { Best=Score; Focus=I; }
        }
        if (FMath::Abs(Next.X-2280)<45 && Next.Z>485 && Next.Z<690) Next=Walk;
        Walk=Next;
        Lens->SetActorLocationAndRotation(Walk,Look);
        return;
    }
    Cam->SetFieldOfView(54);
    Yaw+=DX*(bReduced ? .16 : .38)+(bFitting ? 0. : Dt*65*Axis(EKeys::Right,EKeys::Left));
    const bool Portrait=bFitting && bFaceMode && Items.IsValidIndex(Selected) && FugaPeople::Supports(Items[Selected].Name);
    Pitch=FMath::Clamp(Pitch-DY*.2,Portrait ? -14. : 1.,76.);
    for (int32 I=0;I<Display.Num();++I)
    {
        const auto Kind=Items[I==0 && bCompare ? Pin : Selected].Kind;
        const double Angle=Kind==EExhibit::Car ? 137 : Kind==EExhibit::Material ? 28 : 0;
        Display[I]->SetActorRotation(FRotator(0,Angle+Yaw,0));
    }
    const FRotator Rot(-Pitch,0,0);
    int32 W=0,H=0;
    GetViewportSize(W,H);
    const double Aspect=W>0 && H>0 ? double(W)/H : 16./9.;
    const double Frame=bFitting ? FMath::Max(1.,Aspect/(16./9.)) : 1.;
    const double Distance=Radius*Zoom*Frame;
    const double Centre=bFitting ? -Distance*(Portrait ? .185 : .191)/Frame : 0.;
    Lens->SetActorLocationAndRotation(FVector(12000,Centre,Lift)-Rot.Vector()*Distance,Rot);
}

void AFugaGallery::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    if (!Panel || !Lens) return;
    if (View==EGalleryView::Range) RangeTick(Dt);
    else if (View==EGalleryView::Track) TrackTick(Dt);
    else UpdateCamera(Dt);
    // The full-screen panel paints into a fixed SBox. Animation does not change its layout.
    if (const auto Widget=Panel->GetCachedWidget()) Widget->Invalidate(EInvalidateWidgetReason::Paint);
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("WardrobeTest"))) WardrobeTest();
    else if (FParse::Param(FCommandLine::Get(),TEXT("GalleryTest"))) Test();
    if (FParse::Param(FCommandLine::Get(),TEXT("FugaTrackTest")) || FParse::Param(FCommandLine::Get(),TEXT("FugaFleetTest"))) TrackTest();
#endif
}
