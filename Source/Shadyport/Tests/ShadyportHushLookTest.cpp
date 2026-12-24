#include "ShadyportStreet.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadyportHushLookTest,"Shadyport.HushLook",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

// Needs -RavenShots=<folder>, which keeps the test away from the profile of the player.
bool FShadyportHushLookTest::RunTest(const FString&)
{
    using namespace ShadyportStreet;
    FString Folder;
    if (!FParse::Value(FCommandLine::Get(),TEXT("RavenShots="),Folder) || !HushTattoosAvailable())
    {
        AddInfo(TEXT("Skipped: no test folder or no private assets"));
        return true;
    }
    auto* World=UWorld::CreateWorld(EWorldType::Editor,false);
    auto* Owner=World->SpawnActor<AActor>();
    auto* Rig=Spawn(*Owner);
    const auto Skin=[Rig]{ return Cast<UMaterialInstanceDynamic>(Rig->GetMaterial(Rig->GetMaterialIndex(TEXT("Hush_Skin")))); };
    const auto Cards=[Rig]() -> UStaticMeshComponent*
    {
        for (USceneComponent* Child : Rig->GetAttachChildren())
            if (Child->ComponentHasTag(TEXT("RavenHair"))) return Cast<UStaticMeshComponent>(Child);
        return nullptr;
    };
    for (int32 I=0;I<=ZoneTattoos;++I)
    {
        FLook Look=Hero(Heroes);
        for (int32 Zone=0;Zone<EZone::Count;++Zone) if (Zone!=EZone::Torso && Zone!=EZone::Back) Look[BodyInk+Zone]=I;
        for (int32 K=0;K<FacePlaces;++K) Look[FaceTattoo+K]=I ? 1+(I*3+K)%FaceTattoos : 0;
        Look[Tips]=I*4;
        Look[Hair]=I*4;
        Look[ShadyportStreet::Eyes]=I;
        Look[Brows]=I;
        FLook Checked=Look,Sent;
        Check(Checked);
        TestTrue(TEXT("valid"),Checked==Look && IsHush(Look));
        TestTrue(TEXT("packet"),Unpack(Pack(Look),Sent) && Sent==Look);
        TestTrue(TEXT("saved"),Save(Look) && Read()==Look && LastLook(Heroes)==Look);
        TestEqual(TEXT("face tattoos"),FaceTattooCount(Look),I ? int32(FacePlaces) : 0);
        Apply(*Rig,Look);
        const auto* Mat=Skin();
        TestEqual(TEXT("skin"),Mat && Mat->Parent ? Mat->Parent->GetName() : FString(),FString(I ? TEXT("M_Hush_SkinInk") : TEXT("M_Hush_Skin")));
        const auto* Hairs=Cards();
        const auto* Dye=Hairs ? Cast<UMaterialInstanceDynamic>(Hairs->GetMaterial(0)) : nullptr;
        TestEqual(TEXT("hair"),Dye && Dye->Parent ? Dye->Parent->GetName() : FString(),FString(I ? TEXT("M_Raven_LocksCalm") : TEXT("M_Raven_Locks")));
        FLinearColor Hands;
        if (I && Mat) TestTrue(TEXT("hands"),Mat->GetVectorParameterValue(FMaterialParameterInfo(TEXT("InkFace")),Hands) && Hands.R==9*I);
    }
    // Everything off again goes back to the two cheap materials.
    Apply(*Rig,Hero(Heroes));
    TestEqual(TEXT("plain skin"),Skin()->Parent->GetName(),FString(TEXT("M_Hush_Skin")));
    TestEqual(TEXT("plain hair"),Cast<UMaterialInstanceDynamic>(Cards()->GetMaterial(0))->Parent->GetName(),FString(TEXT("M_Raven_Locks")));
    // The same face tattoo twice keeps one. The shirt covers the chest, and the man wears no paint.
    FLook Twice=Hero(Heroes);
    Twice[FaceTattoo]=Twice[FaceTattoo+1]=4;
    Twice[BodyInk+EZone::Torso]=2;
    Check(Twice);
    TestTrue(TEXT("rules"),FaceTattooCount(Twice)==1 && !Twice[BodyInk+EZone::Torso]);
    // A look saved with the fourteen colours of before.
    const FString Old=TEXT("[Wardrobe]\nHushCut=2\nHushHair=11\nHushBeard=3\n");
    TestTrue(TEXT("old profile"),FFileHelper::SaveStringToFile(Old,*(Folder/TEXT("Street.ini"))));
    const FLook Was=LastLook(Heroes);
    TestTrue(TEXT("old red stays red"),Was[Hair]==10 && Was[Cut]==2 && Was[Beard]==3 && !Was[Tips]);
    // Raven keeps her rules.
    FLook Hers=Hero(1);
    Hers[BodyInk+EZone::Torso]=3;
    Hers[FaceTattoo]=2;
    Hers[Tips]=5;
    FLook Got;
    TestTrue(TEXT("Raven packet"),Unpack(Pack(Hers),Got) && Got==Hers);
    World->DestroyWorld(false);
    return true;
}
#endif
