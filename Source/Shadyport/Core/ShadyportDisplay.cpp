#include "ShadyportDisplay.h"
#include "ShadyportVideo.h"
#include "ShadyportPerformance.h"
#include "ShadyportSettings.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "UnrealClient.h"
#include "Widgets/SWindow.h"

namespace
{
    constexpr TCHAR BorderlessKey[]=TEXT("BorderlessWindow");
    constexpr TCHAR HeightKey[]=TEXT("ResolutionHeight"); // 0 follows the monitor
    constexpr int32 Heights[]={720,900,1080,1440,1800,2160};
    constexpr int32 TitleBar=40;

    bool bBorderless=true;
    int32 Height=0;
    bool bManaged=false;

    TSharedPtr<SWindow> GameWindow()
    {
        return GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWindow() : nullptr;
    }

    FIntPoint ViewportSize()
    {
        const auto* View=GEngine && GEngine->GameViewport ? GEngine->GameViewport->Viewport : nullptr;
        return View ? View->GetSizeXY() : FIntPoint::ZeroValue;
    }

    // The monitor under the game window, or the primary one before the window exists.
    void Monitor(FIntPoint& Full,FIntPoint& Work)
    {
        FDisplayMetrics Metrics;
        if (FSlateApplication::IsInitialized()) FSlateApplication::Get().GetCachedDisplayMetrics(Metrics);
        else FDisplayMetrics::RebuildDisplayMetrics(Metrics);
        Full=FIntPoint(Metrics.PrimaryDisplayWidth,Metrics.PrimaryDisplayHeight);
        const auto& Area=Metrics.PrimaryDisplayWorkAreaRect;
        Work=FIntPoint(Area.Right-Area.Left,Area.Bottom-Area.Top);
        const auto Window=GameWindow();
        if (!Window) return;
        const FVector2D Centre=FVector2D(Window->GetPositionInScreen())+FVector2D(Window->GetSizeInScreen())*.5;
        for (const FMonitorInfo& Info : Metrics.MonitorInfo)
        {
            const auto& R=Info.DisplayRect;
            if (Centre.X<R.Left || Centre.X>=R.Right || Centre.Y<R.Top || Centre.Y>=R.Bottom) continue;
            Full=FIntPoint(R.Right-R.Left,R.Bottom-R.Top);
            Work=FIntPoint(Info.WorkArea.Right-Info.WorkArea.Left,Info.WorkArea.Bottom-Info.WorkArea.Top);
            return;
        }
    }

    // Ascending sizes with the monitor's proportions. A window must also leave room for its title bar.
    TArray<FIntPoint> Options(bool bFull)
    {
        FIntPoint Full,Work;
        Monitor(Full,Work);
        TArray<FIntPoint> Result;
        for (const int32 Y : Heights)
        {
            const FIntPoint Size(2*FMath::RoundToInt(.5*Y*Full.X/FMath::Max(1,Full.Y)),Y);
            if (bFull ? Y<Full.Y : Size.X<=Work.X && Y+TitleBar<=Work.Y) Result.Add(Size);
        }
        if (bFull) Result.Add(Full);
        else if (Result.IsEmpty()) Result.Add(Full*3/4);
        return Result;
    }

    FIntPoint Chosen(bool bFull)
    {
        const auto Sizes=Options(bFull);
        if (Height<=0) return Sizes.Last();
        FIntPoint Best=Sizes[0];
        for (const FIntPoint& Size : Sizes) if (Size.Y<=Height) Best=Size;
        return Best;
    }

    bool Next(int32 Direction,FIntPoint& Result)
    {
        const int32 Now=ShadyportDisplay::Resolution().Y;
        const auto Sizes=Options(ShadyportDisplay::Borderless());
        if (Direction>0)
        {
            for (const FIntPoint& Size : Sizes) if (Size.Y>Now) { Result=Size; return true; }
        }
        else for (int32 I=Sizes.Num()-1;I>=0;--I) if (Sizes[I].Y<Now) { Result=Sizes[I]; return true; }
        return false;
    }

    // The secondary scale renders exactly like a smaller output and keeps the HUD at native size.
    void RefreshScale()
    {
        if (!bManaged) return;
        static IConsoleVariable* Scale=IConsoleManager::Get().FindConsoleVariable(TEXT("r.SecondaryScreenPercentage.GameViewport"));
        const int32 Shown=ViewportSize().Y;
        if (!Scale || Shown<=0) return;
        const float Percent=ShadyportDisplay::Borderless() ? FMath::Clamp(100.f*Chosen(true).Y/Shown,10.f,100.f) : 100.f;
        if (!FMath::IsNearlyEqual(Scale->GetFloat(),Percent,.01f)) Scale->Set(Percent,ECVF_SetByGameSetting);
    }

    void Apply()
    {
        auto* Settings=GEngine ? GEngine->GetGameUserSettings() : nullptr;
        if (!Settings) return;
        bManaged=true;
        Settings->SetFullscreenMode(bBorderless ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
        Settings->SetScreenResolution(bBorderless ? Options(true).Last() : Chosen(false));
        Settings->ApplyResolutionSettings(false);
        Settings->ConfirmVideoMode();
        // The engine reads these before the module loads, so the next launch opens the right window at once.
        Settings->SaveSettings();
        ShadyportSettings::Commit();
        RefreshScale();
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_DISPLAY borderless=%d chosen=%dx%d"),int32(bBorderless),
            Chosen(bBorderless).X,Chosen(bBorderless).Y);
    }

    void Save()
    {
        if (!GConfig || GGameUserSettingsIni.IsEmpty()) return;
        GConfig->SetBool(ShadyportSettings::Section,BorderlessKey,bBorderless,GGameUserSettingsIni);
        GConfig->SetInt(ShadyportSettings::Section,HeightKey,Height,GGameUserSettingsIni);
        ShadyportSettings::Commit();
    }

    bool WindowFromCommandLine()
    {
        const TCHAR* Line=FCommandLine::Get();
        for (const TCHAR* Switch : {TEXT("windowed"),TEXT("fullscreen"),TEXT("RenderOffScreen")})
            if (FParse::Param(Line,Switch)) return true;
        FString Value;
        for (const TCHAR* Key : {TEXT("ResX="),TEXT("ResY="),TEXT("Res=")})
            if (FParse::Value(Line,Key,Value)) return true;
        return false;
    }
}

// Read from the live window, so Alt+Enter and dragged borders show what is really on screen.
bool ShadyportDisplay::Borderless()
{
    const auto Window=GameWindow();
    return Window ? Window->GetWindowMode()!=EWindowMode::Windowed : bBorderless;
}

FIntPoint ShadyportDisplay::Resolution()
{
    const bool bFull=Borderless();
    const FIntPoint Size=bFull ? FIntPoint::ZeroValue : ViewportSize();
    return Size.Y>0 ? Size : Chosen(bFull);
}

bool ShadyportDisplay::AtLimit(int32 Direction)
{
    FIntPoint Size;
    return !Next(Direction,Size);
}

static bool UseResolution(FIntPoint Size)
{
    bBorderless=ShadyportDisplay::Borderless();
    Height=bBorderless && Size==Options(true).Last() ? 0 : Size.Y;
    Save();
    Apply();
    return true;
}

bool ShadyportDisplay::StepResolution(int32 Direction)
{
    FIntPoint Size;
    return Next(Direction,Size) && UseResolution(Size);
}

void ShadyportDisplay::Range(int32& Index,int32& Last)
{
    const auto Sizes=Options(Borderless());
    const int32 Now=Resolution().Y;
    Last=Sizes.Num()-1;
    Index=0;
    for (int32 I=0;I<=Last;++I) if (Sizes[I].Y<=Now) Index=I;
}

FIntPoint ShadyportDisplay::Choice(int32 Index)
{
    const auto Sizes=Options(Borderless());
    return Sizes[FMath::Clamp(Index,0,Sizes.Num()-1)];
}

bool ShadyportDisplay::SetResolution(int32 Index)
{
    const FIntPoint Size=Choice(Index);
    return Size.Y!=Resolution().Y && UseResolution(Size);
}

void ShadyportDisplay::ToggleBorderless()
{
    bBorderless=!Borderless();
    Save();
    Apply();
}

bool UShadyportDisplay::ShouldCreateSubsystem(UObject* Outer) const
{
    return Super::ShouldCreateSubsystem(Outer) && !GIsEditor && FApp::CanEverRender() && !IsRunningDedicatedServer();
}

void UShadyportDisplay::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    ShadyportSettings::Protect();
    if (GConfig && !GGameUserSettingsIni.IsEmpty())
    {
        GConfig->GetBool(ShadyportSettings::Section,BorderlessKey,bBorderless,GGameUserSettingsIni);
        GConfig->GetInt(ShadyportSettings::Section,HeightKey,Height,GGameUserSettingsIni);
    }
    FViewport::ViewportResizedEvent.AddWeakLambda(this,[](FViewport*,uint32){ RefreshScale(); });
    FCoreUObjectDelegates::PostLoadMapWithWorld.AddWeakLambda(this,[](UWorld*){ RefreshScale(); ShadyportPerformance::Refresh(); });
    if (!WindowFromCommandLine()) Apply();
    ShadyportVideo::Initialize();
    ShadyportPerformance::Refresh();
}

void UShadyportDisplay::Deinitialize()
{
    ShadyportPerformance::Close();
    ShadyportSettings::Commit();
    FViewport::ViewportResizedEvent.RemoveAll(this);
    FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
    Super::Deinitialize();
}
