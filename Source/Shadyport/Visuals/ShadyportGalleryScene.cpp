#include "ShadyportGallery.h"
#include "ShadyportPeople.h"
#include "ShadyportLook.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"

// The Vestuário model: the playable character with the saved look, resting on the idle pose.
AActor* AShadyportGallery::Model(const FShadyportEntry& T,FVector Base)
{
    auto* A=GetWorld()->SpawnActor<AActor>();
    auto* Root=NewObject<USceneComponent>(A);
    A->SetRootComponent(Root);
    Root->RegisterComponent();
    A->SetActorLocation(Base);
    auto* Skin=LoadObject<USkeletalMesh>(nullptr,ShadyportPeople::MainMesh);
    if (!Skin) { Status=TEXT("Mesh unavailable"); return A; }
    auto* C=NewObject<USkeletalMeshComponent>(A);
    C->SetupAttachment(Root);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->RegisterComponent();
    C->SetSkeletalMesh(Skin);
    C->SetRelativeRotation(FRotator(0,90,0));
    if (T.Kind==EExhibit::Person) ShadyportLook::Restore(C,T.Name);
    if (auto* Idle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle")))
    {
        C->PlayAnimation(Idle,false);
        C->Stop();
    }
    return A;
}
