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
        const TCHAR* Mesh=nullptr; // Imported art in its own folder; the older models keep the Estaleiro path.
        const TCHAR* Shot=nullptr; // Approved single shot take beside the art; otherwise the two Estalo takes.
        float ShotGain=1.f;        // Playback level of that take in the game mix; the asset stays at unity gain.
        const TCHAR* Dry=nullptr;  // Dry fire on a fresh trigger press with an empty magazine; silent when unset.
        const TCHAR* Reload=nullptr; // Approved reload take beside the art; otherwise the Polpa take of its slot.
        const TCHAR* ReloadEmpty=nullptr; // The same from an empty magazine, when it has its own take.
        FString MeshPath() const { return Mesh ? FString(Mesh) : FString(TEXT("/Game/Shadyport/Estaleiro/SM_"))+Asset; }
        // The fixed body and the removable piece of the reload, beside the art or baked into Estaleiro/Recarga.
        FString ReloadPath(const TCHAR* Suffix) const
        {
            return (Mesh ? FString(Mesh) : FString(TEXT("/Game/Shadyport/Estaleiro/Recarga/SM_"))+Asset)+Suffix;
        }
    };
    inline const FDesign Designs[]={
        // Breaker: the pivot is the palm on the grip, so the model needs no centring offset.
        {TEXT("Vaga"),TEXT("Breaker"),TEXT("Graphite and steel"),TEXT("light"),1.f,.17f,22,{0,0,0},{13,-2.9,12.7},
            TEXT("/Game/Shadyport/Equipamento/Armas/Breaker/SM_Breaker"),
            TEXT("/Game/Shadyport/Equipamento/Armas/Breaker/Estaleiro_Breaker_Disparo"),1.41f,
            TEXT("/Game/Shadyport/Equipamento/Armas/Breaker/Estaleiro_Breaker_Vazio")},
        // Ember: the pivot is the palm on the grip, as in the Breaker.
        {TEXT("Brasa"),TEXT("Ember"),TEXT("Blackened steel"),TEXT("coral"),.83f,.15f,17,{0,0,0},{6,-2.5,5},
            TEXT("/Game/Shadyport/Equipamento/Armas/Ember/SM_Ember"),
            TEXT("/Game/Shadyport/Equipamento/Armas/Ember/Estaleiro_Ember_Disparo"),1.f,
            TEXT("/Game/Shadyport/Equipamento/Armas/Ember/Estaleiro_Ember_Vazio")},
        // Brine: the pivot is the palm on the wrist of the stock.
        {TEXT("Salina"),TEXT("Brine"),TEXT("Walnut and steel"),TEXT("foam"),.92f,.19f,24,{0,0,0},{12,-3,2.5},
            TEXT("/Game/Shadyport/Equipamento/Armas/Brine/SM_Brine"),
            TEXT("/Game/Shadyport/Equipamento/Armas/Brine/Estaleiro_Brine_Disparo"),1.f,
            TEXT("/Game/Shadyport/Equipamento/Armas/Brine/Estaleiro_Brine_Vazio")},
        // Crag: the pivot is the palm on the grip, as in the Breaker.
        {TEXT("Falesia"),TEXT("Crag"),TEXT("Olive green"),TEXT("cyan"),1.28f,.27f,39,{0,0,0},{12,-3.3,5},
            TEXT("/Game/Shadyport/Equipamento/Armas/Crag/SM_Crag"),
            TEXT("/Game/Shadyport/Equipamento/Armas/Crag/Estaleiro_Crag_Disparo"),1.f,
            TEXT("/Game/Shadyport/Equipamento/Armas/Crag/Estaleiro_Crag_Vazio")},
        // Dune: the pivot is on the grip axis; one centimetre forward keeps the hand off the magazine.
        {TEXT("Duna"),TEXT("Dune"),TEXT("Wood and steel"),TEXT("ochre"),1.16f,.21f,21,{1,0,0},{7,-4.2,9},
            TEXT("/Game/Shadyport/Equipamento/Armas/Dune/SM_Dune"),
            TEXT("/Game/Shadyport/Equipamento/Armas/Dune/Estaleiro_Dune_Disparo"),1.f,
            TEXT("/Game/Shadyport/Equipamento/Armas/Dune/Estaleiro_Dune_Vazio")},
        // Northwind: the pivot is the palm on the grip, as in the Breaker.
        {TEXT("Norte"),TEXT("Northwind"),TEXT("Light alloy and black"),TEXT("mint"),.72f,.13f,19,{0,0,0},{-1,-2.95,7},
            TEXT("/Game/Shadyport/Equipamento/Armas/Northwind/SM_Northwind"),
            TEXT("/Game/Shadyport/Equipamento/Armas/Northwind/Estaleiro_Northwind_Disparo"),1.f,
            TEXT("/Game/Shadyport/Equipamento/Armas/Northwind/Estaleiro_Northwind_Vazio")},
        // Basalt: the pivot is the palm on the grip, as in the Breaker.
        {TEXT("Basalto"),TEXT("Basalt"),TEXT("Light alloy and black"),TEXT("light"),1.37f,.25f,18,{0,0,0},{6,-3.1,7.5},
            TEXT("/Game/Shadyport/Equipamento/Armas/Basalt/SM_Basalt"),
            TEXT("/Game/Shadyport/Equipamento/Armas/Basalt/Estaleiro_Basalt_Disparo"),1.f,
            TEXT("/Game/Shadyport/Equipamento/Armas/Basalt/Estaleiro_Basalt_Vazio"),
            TEXT("/Game/Shadyport/Equipamento/Armas/Basalt/Estaleiro_Basalt_Recarga"),
            TEXT("/Game/Shadyport/Equipamento/Armas/Basalt/Estaleiro_Basalt_RecargaVazio")},
        // Riptide: the pivot is on the grip axis, just under the trigger guard.
        {TEXT("Corrente"),TEXT("Riptide"),TEXT("Gunmetal and black"),TEXT("cyan"),.78f,.14f,20,{0,0,0},{12,-3.2,6},
            TEXT("/Game/Shadyport/Equipamento/Armas/Riptide/SM_Riptide"),
            TEXT("/Game/Shadyport/Equipamento/Armas/Riptide/Estaleiro_Riptide_Disparo"),.85f,
            TEXT("/Game/Shadyport/Equipamento/Armas/Riptide/Estaleiro_Riptide_Vazio"),
            TEXT("/Game/Shadyport/Equipamento/Armas/Riptide/Estaleiro_Riptide_Recarga")},
        // Anchor: the heavy pistol. The pivot is the palm on the grip, as in the Ember.
        {TEXT("Ancora"),TEXT("Anchor"),TEXT("Brushed steel and rubber"),TEXT("coral"),1.2f,.24f,18,{0,0,0},{7,-2.9,5},
            TEXT("/Game/Shadyport/Equipamento/Armas/Anchor/SM_Anchor"),
            TEXT("/Game/Shadyport/Equipamento/Armas/Anchor/Estaleiro_Anchor_Disparo"),1.35f,
            TEXT("/Game/Shadyport/Equipamento/Armas/Anchor/Estaleiro_Anchor_Vazio"),
            TEXT("/Game/Shadyport/Equipamento/Armas/Anchor/Estaleiro_Anchor_Recarga")}
    };
    inline constexpr int32 Count=UE_ARRAY_COUNT(Designs);
    // The pistols, the Ember and the Anchor, share the second slot, the compact clips and the smaller ammo pool.
    inline constexpr bool IsPistol(int32 Model) { return Model==1 || Model==8; }
    inline const TCHAR* Tags[]={TEXT("No charm"),TEXT("Lighthouse"),TEXT("Tide")};
    // The model's transform relative to the HandGrip_R socket.
    inline FTransform ModelGrip(int32 Model)
    {
        const bool Compact=IsPistol(Model);
        const FRotator Grip=Compact ? FRotator(.97,2.88,-8.1) : FRotator(-16.28,11.49,-12.48);
        const FRotator Rest=Compact ? FRotator(0,0,-1) : FRotator(0,-4,1);
        const FQuat Orientation=Grip.Quaternion().Inverse()*Rest.Quaternion()*FRotator(0,90,0).Quaternion();
        return FTransform(Orientation,Orientation.RotateVector(Designs[Model].Centre));
    }
    // The body holds the Breaker with its palm beside the grip, not sunk into it.
    inline FTransform BodyGrip(int32 Model)
    {
        FTransform Grip=ModelGrip(Model);
        if (Model==0) Grip.AddToTranslation(Grip.GetRotation().RotateVector(FVector(0,-1.65,0)));
        // Ember: measured on the street body, the fingers close round the grip instead of through it.
        if (Model==1) Grip.AddToTranslation(Grip.GetRotation().RotateVector(FVector(.8,-.4,1.6)));
        // Anchor: measured on the street body. The hand sits further back on the deeper grip, with the index on the trigger.
        if (Model==8) Grip.AddToTranslation(Grip.GetRotation().RotateVector(FVector(3.3,0,2.35)));
        // Brine: measured on the street body, with the same turn as the Dune. The butt rests on the shoulder and
        // the hand goes to the stock on its own (StockGrip).
        if (Model==2)
        {
            Grip.AddToTranslation(Grip.GetRotation().RotateVector(FVector(7,-4.5,1.5)));
            Grip.SetRotation(Grip.GetRotation()*FRotator(0,3.8,0).Quaternion());
        }
        // Crag: measured on the street body. The hand closes lower and further back on the grip, the index
        // reaches the trigger and the butt rests on the shoulder.
        if (Model==3) Grip.AddToTranslation(Grip.GetRotation().RotateVector(FVector(4.4,-2.25,3.85)));
        // Dune: measured on the street body. The hand comes down from the receiver to the grip, the forearm
        // clears the stock and the turn cancels the 3.8 degrees the barrel had off the line of aim.
        if (Model==4)
        {
            Grip.AddToTranslation(Grip.GetRotation().RotateVector(FVector(1.4,-1.5,4.1)));
            Grip.SetRotation(Grip.GetRotation()*FRotator(0,3.8,0).Quaternion());
        }
        // Northwind: measured on the street body, with the same turn as the Dune.
        if (Model==5)
        {
            Grip.AddToTranslation(Grip.GetRotation().RotateVector(FVector(2,-1,2.3)));
            Grip.SetRotation(Grip.GetRotation()*FRotator(0,3.8,0).Quaternion());
        }
        // Basalt: measured on the street body, with the same turn as the Dune.
        if (Model==6)
        {
            Grip.AddToTranslation(Grip.GetRotation().RotateVector(FVector(1.7,-1.6,2.8)));
            Grip.SetRotation(Grip.GetRotation()*FRotator(0,3.8,0).Quaternion());
        }
        // Riptide: measured on the street body. The fingers close round the grip instead of through it and the
        // turn cancels the same 3.8 degrees as on the Dune.
        if (Model==7)
        {
            Grip.AddToTranslation(Grip.GetRotation().RotateVector(FVector(.2,-1.1,1.3)));
            Grip.SetRotation(Grip.GetRotation()*FRotator(0,3.8,0).Quaternion());
        }
        return Grip;
    }
    // The Brine has a straight stock instead of a pistol grip: the hand that holds it leans down 25 degrees and
    // closes round the wrist of the stock. False for the models the shared grip already fits.
    inline bool StockGrip(int32 Model,FTransform& Grip)
    {
        if (Model!=2) return false;
        Grip=ModelGrip(Model);
        Grip.AddToTranslation(Grip.GetRotation().RotateVector(FVector(1.75,-4.75,3.5)));
        Grip.SetRotation(Grip.GetRotation()*FRotator(25,3.8,0).Quaternion());
        return true;
    }
    inline void AttachModel(UStaticMeshComponent* Item,int32 Model,bool bBody=false)
    {
        const FTransform Grip=bBody ? BodyGrip(Model) : ModelGrip(Model);
        Item->SetRelativeLocationAndRotation(Grip.GetLocation(),Grip.GetRotation());
    }
    inline void SetTag(UStaticMeshComponent* Part,int32 Model,int32 Style)
    {
        Part->SetRelativeLocation(Designs[Model].Tag);
        Part->SetStaticMesh(!Style ? nullptr : LoadObject<UStaticMesh>(nullptr,Style==1 ?
            TEXT("/Game/Shadyport/Estaleiro/SM_TagFarol") : TEXT("/Game/Shadyport/Estaleiro/SM_TagMare")));
    }
}
