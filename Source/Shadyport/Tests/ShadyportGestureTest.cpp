#if !UE_BUILD_SHIPPING
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportKeys.h"
#include "ShadyportBodyMesh.h"
#include "ShadyportShipyard.h"
#include "Engine/World.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "Engine/GameViewportClient.h"

namespace ShadyportGestureTest
{
    // Standalone TestZone?Admin?Parque -ShadyportGestureTest [-GestureShots=...]
    void Tick(AShadyportCharacter& P,const FShadyportGesture10& G,UStaticMeshComponent& Item,UStaticMesh* Expected)
    {
        static int32 Step=-1,Seen=0,Errors=0;
        static double Start=-1;
        static bool Hidden=false,Moving=false,Photo=false,Done=false;
        if (Done) return;
        auto* PC=Cast<AShadyportPlayerController>(P.GetController());
        if (!PC) return;
        const double Now=P.GetWorld()->GetTimeSeconds();
        if (Start<0) Start=Now;
        if (Step<0 && Now-Start<2.) return;
        constexpr int32 Route[]={0,-1,0,1,-1,1,2,3,4,5,6,7,8,1,0};
        static int32 InMotion=0;
        if (Step>=0)
        {
            const int32 Target=Route[Step];
            static double Peak=-1000.,Raised=-1000.;
            static bool Held=false;
            const double Age=Now-Start;
            const bool AimTrial=Step==5 || Step==12;
            const bool WantAim=AimTrial && Age>=(Step==5 ? .25 : 1.15) && Age<1.53;
            if (Held!=WantAim)
            {
                P.PerspectiveOptions.bAimToggle=false;
                PC->InputKey(FInputKeyEventArgs(P.GetWorld()->GetGameViewport()->Viewport,
                    FInputDeviceId::CreateFromInternalId(0),ShadyportKeys::Get(EShadyportAction::Aim),
                    WantAim ? IE_Pressed : IE_Released,WantAim ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
                Held=WantAim;
            }
            const double Height=P.GetMesh()->GetSocketLocation(TEXT("hand_r")).Z-
                P.GetMesh()->GetSocketLocation(TEXT("pelvis")).Z;
            if (Held) Raised=FMath::Max(Raised,Height);
            if (!AimTrial && G.Visible() && Age>.05) Peak=FMath::Max(Peak,Height);
            if (Age>=1.95)
            {
                UE_LOG(LogTemp,Display,TEXT("GESTURE10 height step=%d peak=%.1f aim=%.1f end=%.1f"),Step,Peak,Raised,Height);
                if (Peak>40. || (AimTrial && Raised<35.) || (Target>=0 && Height>10.)) ++Errors;
                Peak=Raised=-1000.;
            }
            if (Step>=6 && Step<=9)
            {
                P.AddMovementInput(P.GetActorForwardVector(),Step<8 ? 1.f : -1.f);
                if (G.Moving && P.GetVelocity().Size2D()>85.) ++InMotion;
            }
            Moving|=G.Moving;
            Hidden|=!Item.IsVisible();
            if (Item.IsVisible() && (Item.GetStaticMesh()!=Expected || !G.Visible())) ++Errors;
            if (G.Moving && G.Visible() && G.Model==Target && G.Sample()>10 && !Photo)
            {
                FString Folder;
                if (Step<=3 && FParse::Value(FCommandLine::Get(),TEXT("GestureShots="),Folder))
                    FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("Pose%d.png"),Step),false,false);
                Photo=true;
            }
            if (Now-Start<1.95) return;
            // A switch turns at the holster and swaps the model there, so only putting the weapon away must hide it.
            if (Step>0 && (!Moving || (Target<0 && !Hidden))) ++Errors;
            if (G.Active() || G.Model!=Target || Item.IsVisible()!=(Target>=0)) ++Errors;
            if (Target>=0 && G.Model==Target) Seen|=1<<Target;
            UE_LOG(LogTemp,Display,TEXT("GESTURE10 step=%d target=%d model=%d moving=%d hidden=%d errors=%d"),
                Step,Target,G.Model,Moving,Hidden,Errors);
        }
        if (++Step==UE_ARRAY_COUNT(Route))
        {
            Done=true;
            UE_LOG(LogTemp,Display,TEXT("GESTURE10 moving samples=%d"),InMotion);
            if (InMotion<10) ++Errors;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST %s Gesture10 mask=%d errors=%d"),
                !Errors && Seen==(1<<Shipyard::Count)-1 ? TEXT("PASS") : TEXT("FAIL"),Seen,Errors);
            return;
        }
        Start=Now;
        Moving=Hidden=Photo=false;
        const int32 Next=Route[Step];
        if (Next<0 || (P.bHolstered && P.DesignIndex()==Next))
        {
            const FKey Key=P.bCompact ? EKeys::Two : EKeys::One;
            for (const auto Event : {IE_Pressed,IE_Released})
                PC->InputKey(FInputKeyEventArgs(P.GetWorld()->GetGameViewport()->Viewport,
                    FInputDeviceId::CreateFromInternalId(0),Key,Event,Event==IE_Pressed ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
        }
        else if (!PC->EquipTestZoneItem(P,Next)) P.SelectDesign(Next);
    }
}
#endif
