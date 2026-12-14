#include "FugaGallery.h"
#include "FugaLook.h"
#include "FugaPeople.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Components/PointLightComponent.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"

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
        Wall->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Fuga/Art/Bruma/M_Estudio.M_Estudio")));
        Wall->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Wall->SetCastShadow(false);
        Wall->SetReverseCulling(true);
        Wall->RegisterComponent();
    }
}

void AFugaGallery::ClearStage()
{
    for (AActor* A : Display) A->Destroy();
    Display.Reset();
    bFitting=false;
    Status.Reset();
    ClipIndex=-1;
}

void AFugaGallery::Inspect(int32 Id)
{
    if (!Items.IsValidIndex(Id)) return;
    if (View!=EGalleryView::Inspect) ReturnView=View;
    ClearStage();
    Selected=Id;
    const auto& T=Items[Id];
    Zoom=1;
    Pitch=12;
    Yaw=0;
    // Native scale on the inspection deck, framed by its bounds.
    auto* A=Model(T,FVector(12000,0,0));
    Display.Add(A);
    if (T.Kind==EExhibit::Person)
    {
        // A fixed soft fill at eye height keeps the eyes legible under the overhead sun.
        auto* Fill=NewObject<UPointLightComponent>(A);
        Fill->SetupAttachment(A->GetRootComponent());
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
        if (auto* Skin=A->FindComponentByClass<USkeletalMeshComponent>())
            Skin->PrestreamTextures(8.f,true);
    }
    FVector Origin,Half;
    A->GetActorBounds(false,Origin,Half);
    const double Span=FMath::Max(20.,2*Half.Size2D());
    const double Heights=T.Height>0 ? T.Height : 2*Half.Z;
    int32 W,H;
    GetViewportSize(W,H);
    const double Aspect=H>0 ? double(W)/H : 1.78;
    Lift=Heights*.5;
    Radius=FMath::Max(Span*1.35,Heights*FMath::Max(Aspect,1.78)*1.79+Span*.38);
    if (Customizable())
    {
        if (FugaPeople::Supports(T.Name)) FittingRoom(A);
        SavedOutfit = FugaLook::Read(T.Name);
        Outfit = SavedOutfit;
        EquippedAvatar = FugaLook::Active();
    }
    SwitchView(EGalleryView::Inspect);
}

void AFugaGallery::Play()
{
    if (bReduced) { Status=TEXT("F1   Desativa o movimento reduzido para animar"); return; }
    const bool FirstClip=ClipIndex<0;
    if (Clips.Num()) ClipIndex=(ClipIndex+1)%Clips.Num();
    if (FirstClip)
    {
        const int32 Jog=Clips.IndexOfByPredicate([&](int32 I){return Items[I].Path.EndsWith(TEXT("MF_Unarmed_Jog_Fwd"));});
        if (Jog!=INDEX_NONE) ClipIndex=Jog;
    }
    if (ClipIndex<0) return;
    for (AActor* A : Display)
        if (auto* Skin=A->FindComponentByClass<USkeletalMeshComponent>())
            if (auto* Clip=LoadObject<UAnimSequence>(nullptr,*Items[Clips[ClipIndex]].Path))
            {
                Skin->PlayAnimation(Clip,false);
                Status=Items[Clips[ClipIndex]].Name;
            }
}
