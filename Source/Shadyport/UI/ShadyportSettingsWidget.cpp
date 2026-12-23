#include "ShadyportSettingsWidget.h"
#include "ShadyportMaps.h"
#include "ShadyportConnection.h"
#include "ShadyportGameState.h"
#include "ShadyportHUDViews.h"
#include "ShadyportSettingsPanel.h"
#include "ShadyportText.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Layout/SBox.h"

TSharedRef<SWidget> UShadyportSettingsWidget::RebuildWidget() { return SNew(SBox); }

void UShadyportSettingsWidget::NativeTick(const FGeometry& Geometry,float DeltaTime)
{
    Super::NativeTick(Geometry,DeltaTime);
    auto* PC=GetOwningPlayer<AShadyportPlayerController>();
    if (!PC) return;
    if (!Screen.Tick(PC->SettingsOpen(),PC->Settings(),PC->MatchPrefs(),DeltaTime))
    {
        RemoveFromParent();
        return;
    }
    if (!PC->SettingsOpen())
    {
        LastMouse=FVector2D(-1,-1);
        return;
    }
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

int32 UShadyportSettingsWidget::NativePaint(const FPaintArgs& Args,const FGeometry& Geometry,const FSlateRect& Cull,
    FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool bEnabled) const
{
    Layer=Super::NativePaint(Args,Geometry,Cull,Out,Layer,Style,bEnabled);
    const auto* PC=GetOwningPlayer<AShadyportPlayerController>();
    if (!PC) return Layer;
    const auto Prefs=PC->MatchPrefs();
    const auto* State=GetWorld() ? GetWorld()->GetGameState<AShadyportGameState>() : nullptr;
    const FString Status=State && State->Block ? FString(TEXT("TESTZONE")) :
        ShadyportText::Show(TEXT("Open city"));
    Out.PushClip(FSlateClippingZone(Geometry));
    Layer=ShadyportSettingsWall::Draw(Screen,PC->Settings(),Prefs,Status,TEXT("Back to match"),Geometry,Out,Layer);
    Out.PopClip();
    return Layer;
}
