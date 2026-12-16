#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ShadyportSettingsWidget.generated.h"

// Draws the shared Definições panel over the match. Input stays with the player
// controller, so the widget never takes focus or mouse hits.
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
    FVector2D LastMouse=FVector2D(-1,-1);
};
