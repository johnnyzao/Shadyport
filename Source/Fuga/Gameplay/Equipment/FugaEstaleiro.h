#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

// Shared art direction for the gallery, training room and both character views.
// The two game slots retain their existing rules, regardless of the model skin.
namespace Estaleiro
{
    struct FDesign
    {
        const TCHAR *Asset, *Name, *Finish, *Trail;
        float Motion, Recovery, Zoom;
        FVector Centre, Tag;
        FString MeshPath() const { return FString(TEXT("/Game/Fuga/Estaleiro/SM_"))+Asset; }
    };
    inline const FDesign Designs[]={
        {TEXT("Vaga"),TEXT("Vaga"),TEXT("Grafite e aço"),TEXT("light"),1.f,.17f,22,{18,0,4},{-5,-3.3,6}},
        {TEXT("Brasa"),TEXT("Brasa"),TEXT("Carvão e nogueira"),TEXT("coral"),.83f,.15f,17,{15,0,3},{-10,-2.5,4}},
        {TEXT("Salina"),TEXT("Salina"),TEXT("Areia e basalto"),TEXT("foam"),.92f,.19f,24,{1,0,5},{-11,-3.6,3}},
        {TEXT("Falesia"),TEXT("Falésia"),TEXT("Nogueira e aço"),TEXT("cyan"),1.28f,.27f,39,{22,0,6},{-10,-3.3,0}},
        {TEXT("Duna"),TEXT("Duna"),TEXT("Verde-oliva"),TEXT("ochre"),1.16f,.21f,21,{18,0,4},{-10,-4.2,5}},
        {TEXT("Norte"),TEXT("Norte"),TEXT("Azul-petróleo"),TEXT("mint"),.72f,.13f,19,{5,0,1},{-6,-2.9,6}},
        {TEXT("Basalto"),TEXT("Basalto"),TEXT("Óxido e madeira"),TEXT("light"),1.37f,.25f,18,{18,0,5},{-10,-3.2,1}}
    };
    inline constexpr int32 Count=UE_ARRAY_COUNT(Designs);
    inline const TCHAR* Tags[]={TEXT("Sem pendente"),TEXT("Farol"),TEXT("Maré")};
    inline const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven};
    static_assert(UE_ARRAY_COUNT(Keys)==Count);
    // The model's transform relative to the HandGrip_R socket.
    inline FTransform ModelGrip(int32 Model)
    {
        const bool Compact=Model==1;
        const FRotator Grip=Compact ? FRotator(.97,2.88,-8.1) : FRotator(-16.28,11.49,-12.48);
        const FRotator Rest=Compact ? FRotator(0,0,-1) : FRotator(0,-4,1);
        const FQuat Orientation=Grip.Quaternion().Inverse()*Rest.Quaternion()*FRotator(0,90,0).Quaternion();
        return FTransform(Orientation,Orientation.RotateVector(Designs[Model].Centre));
    }
    inline void AttachModel(UStaticMeshComponent* Item,int32 Model)
    {
        const FTransform Grip=ModelGrip(Model);
        Item->SetRelativeLocationAndRotation(Grip.GetLocation(),Grip.GetRotation());
    }
    inline void SetTag(UStaticMeshComponent* Part,int32 Model,int32 Style)
    {
        Part->SetRelativeLocation(Designs[Model].Tag);
        Part->SetStaticMesh(!Style ? nullptr : LoadObject<UStaticMesh>(nullptr,Style==1 ?
            TEXT("/Game/Fuga/Estaleiro/SM_TagFarol") : TEXT("/Game/Fuga/Estaleiro/SM_TagMare")));
    }

    // Broken rings leave the centre clear. This overlay only changes presentation.
    template<class Stroke> void Lens(int32 Model,float Alpha,Stroke Line)
    {
        if (Alpha<.02f) return;
        const float Radius=Model==3 ? 136.f : 34.f+Model*2;
        for(int32 I=0;I<64;++I)
        {
            if (Model!=3 && I%16<4) continue;
            const float A=I*PI/32, B=(I+1)*PI/32;
            Line(Radius*FMath::Cos(A),Radius*FMath::Sin(A),Radius*FMath::Cos(B),Radius*FMath::Sin(B),
                Model==3 ? 6.f : 2.f,FLinearColor(.009f,.018f,.021f,.84f*Alpha));
        }
        for(const int32 Sign:{-1,1})
        {
            float Edge=Radius*Sign;
            const auto C=FLinearColor(.86f,.97f,.87f,.95f*Alpha);
            Line(Edge*.72f,0,Edge,0,1.5f,C);
            Line(0,Edge*.72f,0,Edge,1.5f,C);
        }
    }
}
