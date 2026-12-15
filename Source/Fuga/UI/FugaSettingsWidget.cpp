#include "FugaSettingsWidget.h"
#include "FugaConnection.h"
#include "FugaGame.h"
#include "FugaHUDViews.h"
#include "FugaSettingsPanel.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Layout/SBox.h"

TSharedRef<SWidget> UFugaSettingsWidget::RebuildWidget() { return SNew(SBox); }

void UFugaSettingsWidget::NativeTick(const FGeometry& Geometry,float DeltaTime)
{
    Super::NativeTick(Geometry,DeltaTime);
    auto* PC=GetOwningPlayer<AFugaPlayerController>();
    if (!PC || !PC->SettingsOpen()) return;
    // The release never reaches the game when the window loses focus during a drag.
    if (PC->Settings().Dragging() && !FSlateApplication::Get().GetPressedMouseButtons().Contains(EKeys::LeftMouseButton))
        PC->SettingsRelease();
    FVector2D Mouse;
    if (!PC->SettingsMouse(Mouse)) return;
    if (Mouse.Equals(LastMouse,.5)) return;
    // Hover follows the pointer like in the main menu (no click).
    if (LastMouse.X>=0) PC->SettingsPoint(Mouse,false);
    LastMouse=Mouse;
}

int32 UFugaSettingsWidget::NativePaint(const FPaintArgs& Args,const FGeometry& Geometry,const FSlateRect& Cull,
    FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool bEnabled) const
{
    Layer=Super::NativePaint(Args,Geometry,Cull,Out,Layer,Style,bEnabled);
    const auto* PC=GetOwningPlayer<AFugaPlayerController>();
    if (!PC || !PC->SettingsOpen()) return Layer;
    const auto Prefs=PC->MatchPrefs();
    const auto* State=GetWorld() ? GetWorld()->GetGameState<AFugaGameState>() : nullptr;
    const FString Status=State && !State->bCity ? FugaHUDCanvas::RoundClock(*State) : FString(TEXT("Baía aberta"));
    Out.PushClip(FSlateClippingZone(Geometry));
    Layer=FugaSettingsPanel::Paint({PC->Settings(),Prefs,PC->PingButtonName(),Status,true},Geometry,Out,Layer);
    Out.PopClip();
    return Layer;
}
