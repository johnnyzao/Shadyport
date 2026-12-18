// Porte study: draws a weapon slot and jumps on a fixed clock, so the carry can be captured from outside
// (MCP SceneCapture) without a keyboard. Development only, self-registered, started with -ShadyportPorteStudy.
//   -PorteSlot=3      hotbar key to draw (3 is the kit pistol); 0 keeps the weapon in hand (the kit spawns with the Breaker)
//   -PorteJump=4      seconds between jumps (0 = no jumps)
// Pair it with -Gesto11Clip=2 to keep the run clip playing on the spot.
#if !UE_BUILD_SHIPPING
#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace ShadyportPorteStudy
{
    struct FStudy
    {
        double Start=-1., NextJump=0.;
        bool bDrawn=false;
        int32 Jumps=0;

        static void Tap(APlayerController& PC,const FKey& Key,bool bDown)
        {
            UWorld* World=PC.GetWorld();
            if (!World || !World->GetGameViewport() || !World->GetGameViewport()->Viewport) return;
            PC.InputKey(FInputKeyEventArgs(World->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                Key,bDown ? IE_Pressed : IE_Released,bDown ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
        }

        bool Tick(float)
        {
            if (!GEngine) return true;
            for (const FWorldContext& Context : GEngine->GetWorldContexts())
            {
                UWorld* World=Context.World();
                if (!World || !World->IsGameWorld()) continue;
                APlayerController* PC=World->GetFirstPlayerController();
                ACharacter* Runner=PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
                if (!Runner || !Runner->GetCharacterMovement()) continue;
                const double Now=World->GetTimeSeconds();
                if (Start<0.)
                {
                    if (!Runner->GetCharacterMovement()->IsMovingOnGround()) return true;
                    Start=Now;
                }
                int32 Slot=3;
                FParse::Value(FCommandLine::Get(),TEXT("PorteSlot="),Slot);
                static const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
                const FKey Key=Keys[FMath::Clamp(Slot,1,5)-1];
                if (!bDrawn && Now-Start>3.)
                {
                    if (Slot>0)
                    {
                        Tap(*PC,Key,true);
                        Tap(*PC,Key,false);
                    }
                    bDrawn=true;
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PORTE drawn slot=%d at=%.2f"),Slot,Now);
                    double Every=4.;
                    FParse::Value(FCommandLine::Get(),TEXT("PorteJump="),Every);
                    NextJump=Every>0. ? Now+Every+2. : -1.;
                }
                if (bDrawn && NextJump>0. && Now>=NextJump)
                {
                    Tap(*PC,EKeys::SpaceBar,true);
                    Tap(*PC,EKeys::SpaceBar,false);
                    double Every=4.;
                    FParse::Value(FCommandLine::Get(),TEXT("PorteJump="),Every);
                    NextJump=Now+Every;
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PORTE jump=%d at=%.2f"),++Jumps,Now);
                }
                return true;
            }
            return true;
        }
    };

    struct FRegister
    {
        FRegister()
        {
            FCoreDelegates::OnPostEngineInit.AddLambda([]()
            {
                if (!FParse::Param(FCommandLine::Get(),TEXT("ShadyportPorteStudy"))) return;
                static FStudy Study;
                FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateRaw(&Study,&FStudy::Tick));
            });
        }
    };
    static FRegister Register;
}
#endif
