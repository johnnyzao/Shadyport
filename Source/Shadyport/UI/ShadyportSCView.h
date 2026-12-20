#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class APlayerController;
class AShadyportPlayerController;
class UStaticMeshComponent;
class UTexture;

namespace ShadyportSCView
{
    UTexture* Preview(APlayerController& PC,int32 Id,float Yaw,float Zoom,bool bOriginal);
    void Clear();
    void Trial(APlayerController& PC,int32 Id);
    void BeginTrial(AShadyportPlayerController& PC);
    bool Shortcut(AShadyportPlayerController& PC,FKey Key);
    void Dress(UStaticMeshComponent& Part,int32 Design,bool bLocal);
}
