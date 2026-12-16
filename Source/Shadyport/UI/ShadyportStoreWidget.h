#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ShadyportStoreWidget.generated.h"

// Draws the open shop or administrator page over the match. Input stays with the player controller.
UCLASS()
class UShadyportStoreWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual int32 NativePaint(const FPaintArgs& Args,const FGeometry& Geometry,const FSlateRect& Cull,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool bEnabled) const override;
    virtual void NativeTick(const FGeometry& Geometry,float DeltaTime) override;
};
