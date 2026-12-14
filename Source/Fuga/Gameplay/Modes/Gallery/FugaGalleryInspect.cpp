#include "FugaGallery.h"
#include "FugaSfx.h"
#include "FugaGame.h"
#include "FugaLook.h"
#include "FugaPeople.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Components/PointLightComponent.h"
#include "FugaCar.h"
#include "Animation/AnimSequence.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"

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
    if (IsValid(Sound)) Sound->Stop();
    if (IsValid(Effect)) Effect->DestroyComponent();
    Sound=nullptr;
    Effect=nullptr;
    Image=nullptr;
    for (AActor* A : Display) A->Destroy();
    Display.Reset();
    bFitting=false;
    Status.Reset();
    ClipIndex=-1;
    bCompare=false;
}

void AFugaGallery::Inspect(int32 Id,bool bPair)
{
    if (!Items.IsValidIndex(Id)) return;
    if (View!=EGalleryView::Inspect) ReturnView=View;
    ClearStage();
    Selected=Id;
    const auto& T=Items[Id];
    bCompare=bPair && Items.IsValidIndex(Pin) && Pin!=Id;
    Zoom=1;
    Pitch=12;
    Yaw=0;
    Lift=55;
    Radius=350;
    if (T.Kind==EExhibit::Texture)
    {
        Image=LoadObject<UTexture2D>(nullptr,*T.Path);
        if (!Image) Status=TEXT("Textura indisponível");
    }
    else if (T.Kind==EExhibit::Info) Status=TEXT("Sem pré-visualização");
    else if (T.Kind!=EExhibit::Sound && T.Kind!=EExhibit::Effect)
    {
        // Both models stay at native scale. Share a ground plane, camera and centre depth.
        double Span=0, Heights=0;
        for (int32 I=0;I<(bCompare ? 2 : 1);++I)
        {
            const auto& Item=Items[bCompare && !I ? Pin : Id];
            auto* A=Model(Item,FVector(12000,0,0),true);
            Display.Add(A);
            if (!bCompare && FugaPeople::Supports(Item.Name))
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
            const double Width=Item.Kind==EExhibit::Car ? 545. : FMath::Max(20.,2*Half.Size2D());
            Span=FMath::Max(Span,Width);
            Heights=FMath::Max(Heights,Item.Height>0 && Item.Kind!=EExhibit::Prop ? Item.Height : 2*Half.Z);
        }
        if (bCompare)
        {
            Display[0]->AddActorWorldOffset({0,-Span*.55,0});
            Display[1]->AddActorWorldOffset({0, Span*.55,0});
        }
        int32 W,H;
        GetViewportSize(W,H);
        const double Aspect=H>0 ? double(W)/H : 1.78;
        Lift=Heights*.5;
        Radius=FMath::Max(Span*(bCompare ? 2.66 : 1.35),Heights*FMath::Max(Aspect,1.78)*1.79+Span*.38);
    }
    if (Customizable())
    {
        if (FugaPeople::Supports(T.Name) && !Display.IsEmpty()) FittingRoom(Display[0]);
        SavedOutfit = FugaLook::Read(T.Name);
        Outfit = SavedOutfit;
        EquippedAvatar = FugaLook::Active();
    }
    SwitchView(EGalleryView::Inspect);
}

void AFugaGallery::Play()
{
    const auto& T=Items[Selected];
    if (T.Kind==EExhibit::Effect || T.Kind==EExhibit::Sound) { Cue(T.Kind==EExhibit::Effect); return; }
    if (bReduced) { Status=TEXT("F1   Desativa o movimento reduzido para animar"); return; }
    const bool FirstClip=ClipIndex<0;
    if (Clips.Num()) ClipIndex=(ClipIndex+1)%Clips.Num();
    if (FirstClip && FugaPeople::Supports(T.Name))
    {
        const int32 Jog=Clips.IndexOfByPredicate([&](int32 I){return Items[I].Path.EndsWith(TEXT("MF_Unarmed_Jog_Fwd"));});
        if (Jog!=INDEX_NONE) ClipIndex=Jog;
    }
    for (AActor* A : Display)
    {
        if (auto* Car=Cast<AFugaCar>(A)) Car->bOpen=!Car->bOpen;
        else if (auto* Plate=Cast<AFugaPlate>(A))
        {
            bool Down=false;
            for (int32 I=0;I<3;++I) Plate->RegisterHit(Down);
        }
        else if (auto* Skin=A->FindComponentByClass<USkeletalMeshComponent>())
        {
            const auto& Entry=Items[bCompare && A==Display[0].Get() ? Pin : Selected];
            if (Entry.Kind!=EExhibit::Clip && (Entry.Kind!=EExhibit::Person || ClipIndex<0)) continue;
            const auto& Motion=Entry.Kind==EExhibit::Clip ? Entry : Items[Clips[ClipIndex]];
            if (auto* Clip=LoadObject<UAnimSequence>(nullptr,*Motion.Path))
            {
                Skin->PlayAnimation(Clip,false);
                Status=Motion.Name;
            }
        }
    }
}

void AFugaGallery::Cue(bool bFx)
{
    const auto& T=Items[Selected];
    if (bFx)
    {
        if (T.Kind!=EExhibit::Prop && T.Kind!=EExhibit::Plate && T.Kind!=EExhibit::Effect) return;
        if (bReduced) { Status=TEXT("F1   Clarões desativados"); return; }
        if (IsValid(Effect)) Effect->DestroyComponent();
        auto* FX=LoadObject<UNiagaraSystem>(nullptr,T.Kind==EExhibit::Effect ? *T.Path : TEXT("/Game/Fuga/Effects/NS_Ricochet"));
        if (FX && FApp::CanEverRender())
            Effect=UNiagaraFunctionLibrary::SpawnSystemAtLocation(this,FX,{12000-FMath::Min(40.,Radius*.18),0,Lift},
                FRotator(42,0,0),FVector(.42),true,true,ENCPoolMethod::None,false);
        return;
    }
    if (T.Kind!=EExhibit::Sound && T.Audio.IsEmpty()) return;
    if (IsValid(Sound) && Sound->IsPlaying()) { Sound->Stop(); Status.Reset(); return; }
    const FString Path=T.Kind==EExhibit::Sound ? T.Path : TEXT("/Game/Fuga/Audio/")+T.Audio;
    auto* Wave=LoadObject<USoundBase>(nullptr,*Path);
    FugaSfx::Route(Wave);
    Sound=Wave ? UGameplayStatics::SpawnSound2D(this,Wave,.55f) : nullptr;
    Status=Sound ? FString() : TEXT("Áudio indisponível");
}
