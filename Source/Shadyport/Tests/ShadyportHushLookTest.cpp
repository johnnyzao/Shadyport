#include "ShadyportStreet.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Animation/MorphTarget.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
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
        FLook Look=Hero(0);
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
        TestTrue(TEXT("saved"),Save(Look) && Read()==Look && LastLook(0)==Look);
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
    // Every face has its shape in all levels of the mesh, its own beards, and a beard in three times its own colour, or the one of the hair.
    TestTrue(TEXT("faces installed"),HushTypesAvailable());
    for (int32 I=0;I<HushFaceCount;++I)
        for (int32 Kind=1;Kind<Limit(Beard,0) && Kind<=8;++Kind)
        {
            FLook Look=Hero(0);
            Look[Face]=I;
            Look[Beard]=Kind;
            Look[Hair]=I*3;
            Look[BeardColor]=I%2 ? 1+(I*5+Kind)%HushHairColours : 0;
            Apply(*Rig,Look);
            if (Kind==1) TestTrue(TEXT("face saved"),Save(Look) && Read()==Look);
            const FName Shape(*FString::Printf(TEXT("HushFace%02d"),I));
            for (int32 K=1;K<HushFaceCount;++K)
                TestEqual(TEXT("shape"),Rig->GetMorphTarget(FName(*FString::Printf(TEXT("HushFace%02d"),K))),K==I ? 1.f : 0.f);
            const auto* Target=I ? Rig->GetSkeletalMeshAsset()->FindMorphTarget(Shape) : nullptr;
            for (int32 Level=0;I && Level<Rig->GetSkeletalMeshAsset()->GetLODNum();++Level)
                TestTrue(FString::Printf(TEXT("shape %d level %d"),I,Level),Target && Target->HasDataForLOD(Level));
            const UStaticMeshComponent* Hairs=nullptr;
            for (USceneComponent* Child : Rig->GetAttachChildren())
                if (Child->ComponentHasTag(TEXT("HushBeard"))) Hairs=Cast<UStaticMeshComponent>(Child);
            const FString Mesh=Hairs && Hairs->GetStaticMesh() ? Hairs->GetStaticMesh()->GetName() : FString();
            TestTrue(TEXT("beard of the face"),I ? Mesh.EndsWith(FString::FromInt(I)) : !Mesh.IsEmpty() && !FChar::IsDigit(Mesh[Mesh.Len()-1]));
            FLinearColor Dyed;
            if (Hairs) TestTrue(TEXT("beard colour"),Hairs->GetMaterial(0)->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Color")),Dyed) && Dyed.Equals(HushTone(Hair,I%2 ? Look[BeardColor]-1 : Look[Hair])*3.f,.001f));
        }
    // Raven keeps her face far away too. Importing her mesh again would lose it.
    if (const auto* Woman=RavenFacesAvailable() ? LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Shadyport/People/Street/SK_Model_F.SK_Model_F")) : nullptr)
        for (int32 I=1;I<RavenFaceCount;++I)
        {
            const auto* Target=Woman->FindMorphTarget(FName(*FString::Printf(TEXT("RavenFace%02d"),I)));
            for (int32 Level=0;Level<Woman->GetLODNum();++Level)
                TestTrue(FString::Printf(TEXT("Raven shape %d level %d"),I,Level),Target && Target->HasDataForLOD(Level));
        }
    // Everything off again goes back to the two cheap materials.
    Apply(*Rig,Hero(0));
    TestEqual(TEXT("plain skin"),Skin()->Parent->GetName(),FString(TEXT("M_Hush_Skin")));
    TestEqual(TEXT("plain hair"),Cast<UMaterialInstanceDynamic>(Cards()->GetMaterial(0))->Parent->GetName(),FString(TEXT("M_Raven_Locks")));
    // The same face tattoo twice keeps one. The shirt covers the chest, and the man wears no paint.
    FLook Twice=Hero(0);
    Twice[FaceTattoo]=Twice[FaceTattoo+1]=4;
    Twice[BodyInk+EZone::Torso]=2;
    Check(Twice);
    TestTrue(TEXT("rules"),FaceTattooCount(Twice)==1 && !Twice[BodyInk+EZone::Torso]);
    // A look saved with the fourteen colours of before.
    const FString Old=TEXT("[Wardrobe]\nHushCut=2\nHushHair=11\nHushBeard=3\n");
    TestTrue(TEXT("old profile"),FFileHelper::SaveStringToFile(Old,*(Folder/TEXT("Street.ini"))));
    const FLook Was=LastLook(0);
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
