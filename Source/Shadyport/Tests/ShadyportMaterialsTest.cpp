#if !UE_BUILD_SHIPPING
#include "ShadyportContact.h"
#include "ShadyportPanelAudio.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace ShadyportMaterialsTest
{
    void Start(UWorld* World)
    {
        using namespace ShadyportContact;
        auto* Mesh=NewObject<UStaticMeshComponent>(World);
        const FHitResult Hit(nullptr,Mesh,FVector::ZeroVector,FVector::UpVector);
        bool Ok=true;
        struct FCheck { const TCHAR* Name; uint8 Kind; };
        for (const FCheck Check : {FCheck{TEXT("M_brick"),Brick},FCheck{TEXT("M_paving"),Stone},
            FCheck{TEXT("M_timber"),Wood},FCheck{TEXT("M_steel"),Metal},FCheck{TEXT("M_pane"),Glass},
            FCheck{TEXT("M_glass"),Glass},FCheck{TEXT("M_foam"),Unmapped}})
        {
            auto* Material=LoadObject<UMaterialInterface>(nullptr,*(FString(TEXT("/Game/Shadyport/Art/Palette/"))+Check.Name));
            Mesh->SetMaterial(0,Material);
            const uint8 Kind=Surface(Hit,true);
            Ok&=Material && Kind==Check.Kind;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_MATERIAL %s kind=%d expected=%d"),Check.Name,Kind,Check.Kind);
        }
        Ok&=!UShadyportPanelAudio::Play(World,Unmapped,false,false,false);
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_MATERIALS mapping=%s"),Ok ? TEXT("PASS") : TEXT("FAIL"));
        struct FEvent { uint8 Kind; int32 Takes; bool Panel=false,Tyre=false,Lamp=false; };
        constexpr FEvent Events[]={{Metal,2},{Metal,4,true},{Wood,3},{Brick,3},{Stone,3},
            {Glass,4},{Metal,4,true,true},{Glass,4,true,false,true}};
        float At=.5f;
        for (const FEvent Event : Events)
        {
            for (int32 I=0;I<=Event.Takes;++I)
            {
                FTimerHandle Timer;
                World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(World,[World,Event,I]()
                {
                    const bool Vehicle=Event.Panel || (Event.Kind==Glass && I%2!=0);
                    if (!UShadyportPanelAudio::Play(World,Event.Kind,Event.Tyre,Event.Lamp,Vehicle))
                        UE_LOG(LogTemp,Error,TEXT("SHADYPORT_MATERIALS missing sound"));
                }),At,false);
                At+=I==0 ? 1.5f : .19f;
            }
            At+=.49f;
        }
    }
}
#endif
