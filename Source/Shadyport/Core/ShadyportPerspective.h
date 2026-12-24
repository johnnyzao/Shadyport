#pragma once

#include "CoreMinimal.h"

class AActor;
class UWorld;

namespace ShadyportPerspective
{
    // Which shoulder the third-person lens sits over: +1 right, -1 left, blended in between.
    struct FShoulder
    {
        float Side() const { return FMath::SmoothStep(0.f,1.f,.5f*(Blend+1.f))*2.f-1.f; }
        float Target() const { return Wanted; }
        // Preferred is the side the player chose (+1 right, -1 left).
        void Update(float Dt,float Preferred);
        void Restore(float Preferred);

    private:
        float Blend=1.f,Wanted=1.f;
    };

    // Scope view of the AWX (19 Dec 2026): past this much of the aim, the lens leaves the shoulder for the head.
    // Its height follows the held weapon, not the low eye: crouched, the eye drops below the barrel.
    inline constexpr float ScopeAt=.9f, ScopeFov=30.f;
    inline constexpr float ScopeZoomFovs[]={30.f,18.f,10.f};
    inline constexpr int32 ScopeZoomLevels=UE_ARRAY_COUNT(ScopeZoomFovs);
    inline float ScopeZoomFov(int32 Level)
    {
        return ScopeZoomFovs[FMath::Clamp(Level,0,ScopeZoomLevels-1)];
    }
    inline bool IsSniper(int32 Design) { return Design==3; }
    inline bool Scoped(int32 Design,float ShoulderAim) { return IsSniper(Design) && ShoulderAim>=ScopeAt; }
    // 0 as the eye reaches the glass, 1 once the zoom has settled.
    inline float ScopeBlend(float ShoulderAim) { return FMath::Clamp((ShoulderAim-ScopeAt)/(1.f-ScopeAt),0.f,1.f); }

    FVector Place(UWorld& World,const AActor* Ignore,const FVector& Eye,const FRotator& Look,
        float ShoulderAim,FRotator& OutLook,float ShoulderHeightOffset=0.f,float Side=1.f,bool bScope=false);
    FVector Focus(UWorld& World,const AActor* Ignore,const FVector& Camera,const FRotator& Look);
}
