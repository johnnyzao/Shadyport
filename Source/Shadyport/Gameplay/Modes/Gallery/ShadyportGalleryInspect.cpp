#include "ShadyportGallery.h"
#include "ShadyportFitting.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "EngineUtils.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Engine/World.h"

namespace
{
    // A single unlit cyclorama. The studio light is fixed in screen space as the model rotates.
    void FittingRoom(AActor* Owner)
    {
        auto* Wall=NewObject<UStaticMeshComponent>(Owner);
        Wall->SetupAttachment(Owner->GetRootComponent());
        Wall->SetAbsolute(true,true,true);
        // The inside floor sits just above the inspection deck, keeping the
        // screen-space gradient continuous below the horizon.
        Wall->SetWorldLocation({12000,0,2700.15});
        Wall->SetWorldScale3D({54,54,54});
        Wall->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
        Wall->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Haze/M_Studio.M_Studio")));
        Wall->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Wall->SetCastShadow(false);
        Wall->SetReverseCulling(true);
        Wall->RegisterComponent();
    }
}

void AShadyportGallery::SetPortraitLights(bool bEnable)
{
    if (!bEnable)
    {
        for (const auto& Entry : PortraitLights)
            if (auto* Light=Entry.Key.Get()) Light->SetIntensity(Entry.Value);
        PortraitLights.Reset();
        return;
    }
    if (!PortraitLights.IsEmpty()) return;
    // The Menu studio has a hard overhead key and a rear rim. Keep both below the broad fill.
    for (TActorIterator<ADirectionalLight> It(GetWorld());It;++It)
    {
        auto* Light=It->FindComponentByClass<UDirectionalLightComponent>();
        if (!Light || Light->Mobility!=EComponentMobility::Movable) continue;
        PortraitLights.Add(Light,Light->Intensity);
        Light->SetIntensity(Light->Intensity*(Light->CastShadows ? .24f : .42f));
    }
}

void AShadyportGallery::ClearStage()
{
    SetPortraitLights(false);
    for (AActor* A : Display) A->Destroy();
    Display.Reset();
    bFitting=false;
    StreetRig=nullptr;
    StreetFill=nullptr;
    Status.Reset();
    ClipIndex=-1;
}

void AShadyportGallery::OpenWardrobe()
{
    ClearStage();
    auto* A=GetWorld()->SpawnActor<AActor>();
    auto* Root=NewObject<USceneComponent>(A);
    A->SetRootComponent(Root);
    Root->RegisterComponent();
    A->SetActorLocation(FVector(12000,0,0));
    Display.Add(A);
    // A fixed soft fill at eye height keeps the eyes legible under the overhead sun.
    auto* Fill=NewObject<UPointLightComponent>(A);
    StreetFill=Fill;
    Fill->SetupAttachment(Root);
    Fill->SetAbsolute(true,true,false);
    Fill->SetWorldLocation({11888,52,157});
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetCastShadows(false);
    Fill->SetIntensityUnits(ELightUnits::Candelas);
    Fill->SetIntensity(2.25f);
    Fill->SetSourceRadius(26.f);
    Fill->SetAttenuationRadius(345.f);
    Fill->SetLightColor(FLinearColor(.91f,.95f,1.f));
    Fill->SetSpecularScale(.45f);
    Fill->RegisterComponent();
    FittingRoom(A);
    int32 W,H;
    GetViewportSize(W,H);
    const double Aspect=H>0 ? double(W)/H : 1.78;
    // Room for the tallest character with the arms away from the body.
    Radius=182*FMath::Max(Aspect,1.78)*1.79+57;
    bFitting=true;
    StreetSheet=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Shadyport/People/Street/Textures/T_Street_UI.T_Street_UI"),nullptr,LOAD_NoWarn);
#if WITH_EDITOR
    if (!HushPortrait && ShadyportStreet::Fit07FEnabled())
    {
        const FString Photo=FPaths::Combine(FPlatformProcess::UserHomeDir(),TEXT("Humanoit/PrivateAssets/Shadyport/Hush/EliasWard.png"));
        if (FPaths::FileExists(Photo)) HushPortrait=FImageUtils::ImportFileAsTexture2D(Photo);
    }
    if (!RavenPortrait && ShadyportStreet::RavenAvailable())
    {
        const FString Photo=FPaths::Combine(FPlatformProcess::UserHomeDir(),
            TEXT("Humanoit/PrivateAssets/Raven-Fit10-Blender/Fit12/Unreal/Tactical/Optimized/FitLab/EvelynMercer.png"));
        if (FPaths::FileExists(Photo)) RavenPortrait=FImageUtils::ImportFileAsTexture2D(Photo);
    }
#endif
    Street=StreetSaved=ShadyportStreet::Read();
    StreetHistory.Reset();
    StreetPieces=StreetPiecesSaved=StreetFitting::Read();
    OpenStreetSection(0);
    if (ShadyportStreet::Available())
    {
        StreetRig=ShadyportStreet::Spawn(*A);
        ShadyportStreet::Apply(*StreetRig,Street);
        StreetFitting::Dress(*StreetRig,Street,StreetPieces);
        StreetRig->PrestreamTextures(10.f,true);
    }
    else Status=TEXT("The characters are not installed on this PC");
    SwitchView(EGalleryView::Inspect);
}

void AShadyportGallery::Play()
{
    const bool FirstClip=ClipIndex<0;
    if (Clips.Num()) ClipIndex=(ClipIndex+1)%Clips.Num();
    if (FirstClip)
    {
        const int32 Jog=Clips.IndexOfByPredicate([](const FShadyportClip& Clip){return Clip.Path.EndsWith(TEXT("MF_Unarmed_Jog_Fwd"));});
        if (Jog!=INDEX_NONE) ClipIndex=Jog;
    }
    if (ClipIndex<0 || !StreetRig) return;
    if (auto* Clip=LoadObject<UAnimSequence>(nullptr,*Clips[ClipIndex].Path))
    {
        StreetRig->PlayAnimation(Clip,false);
        Status=Clips[ClipIndex].Name;
    }
}
