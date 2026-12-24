#include "ShadyportGallery.h"
#include "ShadyportFitting.h"
#include "ShadyportMenuScene.h"
#include "ShadyportWardrobeSet.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"

void AShadyportGallery::ClearStage()
{
    for (AActor* A : Display) A->Destroy();
    Display.Reset();
    bFitting=false;
    StreetRig=nullptr;
    StreetOther=nullptr;
    bStreetPair=false;
    StreetCut=-1;
    WardrobeSet=nullptr;
    StreetHover=INDEX_NONE;
    Status.Reset();
    ClipIndex=-1;
}

void AShadyportGallery::OpenWardrobe()
{
    ClearStage();
    // The colour of the picture and the lamps follow the basement of the menu.
    if (!Basement) Basement=GetWorld()->SpawnActor<AShadyportMenuScene>();
    WardrobeSet=GetWorld()->SpawnActor<AShadyportWardrobeSet>();
    Display.Add(WardrobeSet);
    bFitting=true;
    Street=ShadyportStreet::Read();
    StreetHistory.Reset();
    StreetPieces=StreetFitting::Read();
    OpenStreetSection(0);
    AimStreet(0);
    if (ShadyportStreet::Available())
    {
        StreetRig=ShadyportStreet::Spawn(*WardrobeSet);
        StreetRig->AttachToComponent(WardrobeSet->Stand(),FAttachmentTransformRules::KeepRelativeTransform);
        ShadyportStreet::Apply(*StreetRig,Street);
        StreetFitting::Dress(*StreetRig,Street,StreetPieces);
        StreetRig->PrestreamTextures(10.f,true);
        // Two characters on this PC: the page opens with both, to choose one.
        if (ShadyportStreet::HushAvailable() && ShadyportStreet::RavenAvailable())
        {
            StreetOther=ShadyportStreet::Spawn(*WardrobeSet);
            StreetOther->AttachToComponent(WardrobeSet->GetRootComponent(),FAttachmentTransformRules::KeepRelativeTransform);
            StreetOtherLook=ShadyportStreet::LastLook(Street[ShadyportStreet::Sex]==1 ? ShadyportStreet::Heroes : 1);
            ShadyportStreet::Apply(*StreetOther,StreetOtherLook);
            StreetFitting::Dress(*StreetOther,StreetOtherLook,0);
            StreetOther->PrestreamTextures(10.f,true);
            PairStreet();
            AimStreet(0);
            StreetCut=-1;
        }
    }
    else Status=TEXT("The characters are not installed on this PC");
    SwitchView(EGalleryView::Inspect);
    // After the basement gave back the sun and the sky of the studio.
    WardrobeSet->Dim();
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
