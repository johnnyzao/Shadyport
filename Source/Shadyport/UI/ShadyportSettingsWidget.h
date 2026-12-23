#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ShadyportSettingsWall.h"
#include "ShadyportSettingsWidget.generated.h"

// The electrical panel of Settings over the match. Input stays with the player controller, so the widget never takes focus
// or mouse hits. After closing it stays until its door has shut, and then removes itself.
UCLASS()
class UShadyportSettingsWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual int32 NativePaint(const FPaintArgs& Args,const FGeometry& Geometry,const FSlateRect& Cull,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool bEnabled) const override;
    virtual void NativeTick(const FGeometry& Geometry,float DeltaTime) override;
private:
    ShadyportSettingsWall::FScreen Screen;
    FVector2D LastMouse=FVector2D(-1,-1);
};
