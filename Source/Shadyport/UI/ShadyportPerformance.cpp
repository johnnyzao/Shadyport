#include "ShadyportPerformance.h"
#include "ShadyportFonts.h"
#include "ShadyportText.h"
#include "ShadyportVideo.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "RenderTimer.h"
#include "Widgets/SLeafWidget.h"

namespace
{
    using ShadyportPerformance::EMode;
    using ShadyportType::EFace;

    // Above the menus, the shop (500) and the notices.
    constexpr int32 Layer=1000;
    constexpr double Period=.5;     // seconds between two readings, slow enough to read
    constexpr int32 History=1000;   // frames behind the 1% low

    EMode Mode() { return EMode(ShadyportVideo::Statistics()); }

    class SPerformanceLine final : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SPerformanceLine) {}
        SLATE_END_ARGS()

        void Construct(const FArguments&)
        {
            SetVisibility(EVisibility::HitTestInvisible);
            Frames.Reserve(History);
        }

        virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }

        virtual void Tick(const FGeometry&,const double,const float) override
        {
            // The clock of the machine: the engine's delta is clamped and follows fixed steps.
            const double Now=FPlatformTime::Seconds();
            if (Last>0)
            {
                const float Took=float(Now-Last);
                if (Frames.Num()<History) Frames.Add(Took);
                else Frames[Oldest]=Took;
                Oldest=(Oldest+1)%History;
                Game+=FPlatformTime::ToMilliseconds(GGameThreadTime);
                Render+=FPlatformTime::ToMilliseconds(GRenderThreadTime);
                Gpu+=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
                ++Count;
            }
            else Since=Now;
            Last=Now;
            if (Count && Now-Since>=Period) Read(Now);
        }

        virtual int32 OnPaint(const FPaintArgs&,const FGeometry& Geometry,const FSlateRect&,FSlateWindowElementList& Out,
            int32 At,const FWidgetStyle&,bool) const override
        {
            if (Parts.IsEmpty()) return At;
            // Small bare letters against the top edge, in the right corner, over the kill feed.
            const FVector2D Size=Geometry.GetLocalSize();
            const float Unit=FMath::Min(Size.X/1600.f,Size.Y/900.f)*ShadyportVideo::HudScale();
            if (Unit<=0) return At;
            const float Px=11*Unit;
            FSlateFontInfo Font=ShadyportType::Font(EFace::Label,Px*.75f);
            // A thin dark edge on the letters keeps them readable over the sky. There is no plate.
            Font.OutlineSettings=FFontOutlineSettings(1,FLinearColor(0,0,0,.6f));
            const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
            FString Text;
            for (const FPart& Part : Parts)
            {
                if (!Text.IsEmpty()) Text+=TEXT("   ");
                Text+=Part.Value+TEXT(" ")+Part.Name;
            }
            const float Wide=Measure->Measure(Text,Font).X,Tall=Measure->GetMaxCharacterHeight(Font);
            // The capitals start two units under the edge of the screen.
            const float Line=2*Unit+.7f*Px-(Tall+Measure->GetBaseline(Font));
            FSlateDrawElement::MakeText(Out,++At,Geometry.ToPaintGeometry(FVector2f(Wide+4,Tall),
                FSlateLayoutTransform(FVector2f(Size.X-Wide-4*Unit,Line))),Text,Font,ESlateDrawEffect::None,FLinearColor(1,1,1,.85f));
            return At;
        }

    private:
        struct FPart { FString Name,Value; };

        void Add(const TCHAR* Name,const FString& Value) { Parts.Add({ShadyportText::Show(Name),Value}); }

        void Read(double Now)
        {
            const double Frame=(Now-Since)/Count;
            Parts.Reset();
            Add(TEXT("FPS"),FString::FromInt(FMath::RoundToInt32(1/Frame)));
            if (Mode()==EMode::Detailed)
            {
                // Mean of the slowest hundredth of the recent frames, as a rate.
                TArray<float> Slowest=Frames;
                Slowest.Sort(TGreater<float>());
                const int32 Few=FMath::Max(1,Slowest.Num()/100);
                double Sum=0;
                for (int32 I=0;I<Few;++I) Sum+=Slowest[I];
                Add(TEXT("1% low"),FString::FromInt(FMath::RoundToInt32(Few/Sum)));
                const auto Time=[](double Value) { return FString::Printf(TEXT("%.1f ms"),Value); };
                Add(TEXT("Frame"),Time(Frame*1000));
                Add(TEXT("Game"),Time(Game/Count));
                Add(TEXT("Render"),Time(Render/Count));
                // Some drivers give no reading.
                if (Gpu>0) Add(TEXT("GPU"),Time(Gpu/Count));
                Network();
            }
            Game=Render=Gpu=0;
            Count=0;
            Since=Now;
        }

        // Only a player connected to someone else's match has a delay to show.
        void Network()
        {
            const UWorld* World=GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
            if (!World || World->GetNetMode()!=NM_Client) return;
            const auto* PC=World->GetFirstPlayerController();
            if (const auto* State=PC ? PC->GetPlayerState<APlayerState>() : nullptr)
                Add(TEXT("Ping"),FString::Printf(TEXT("%.0f ms"),State->GetPingInMilliseconds()));
            const auto* Driver=World->GetNetDriver();
            if (const UNetConnection* Link=Driver ? Driver->ServerConnection.Get() : nullptr)
                Add(TEXT("Packet loss"),FString::Printf(TEXT("%.1f%%"),100*FMath::Max(
                    Link->GetInLossPercentage().GetAvgLossPercentage(),Link->GetOutLossPercentage().GetAvgLossPercentage())));
        }

        TArray<FPart> Parts;
        TArray<float> Frames;
        int32 Oldest=0,Count=0;
        double Last=0,Since=0,Game=0,Render=0,Gpu=0;
    };

    TSharedPtr<SPerformanceLine> Line;
    TWeakObjectPtr<UGameViewportClient> Screen;
}

void ShadyportPerformance::Close()
{
    if (Line && Screen.IsValid()) Screen->RemoveViewportWidgetContent(Line.ToSharedRef());
    Line.Reset();
    Screen.Reset();
}

void ShadyportPerformance::Refresh()
{
    Close();
    // Switched off, there is no widget and nothing is measured.
    if (Mode()==EMode::Off || !GEngine || !GEngine->GameViewport || !FSlateApplication::IsInitialized()) return;
    Screen=GEngine->GameViewport;
    Line=SNew(SPerformanceLine);
    Screen->AddViewportWidgetContent(Line.ToSharedRef(),Layer);
}
