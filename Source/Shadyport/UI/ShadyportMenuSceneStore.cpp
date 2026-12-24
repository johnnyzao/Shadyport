#include "ShadyportMenuScene.h"
#include "ShadyportSCView.h"
#include "ShadyportShipyard.h"
#include "../Commerce/ShadyportLocalCommerce.h"
#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Materials/MaterialInstanceDynamic.h"

// The hard case of the STORE page on its bench: lid, papers, foam and the weapon. The page itself is ShadyportStoreCase.
// Tests/store_page.py compares these measures with Assets/Interface/Menu/Basement/Store/pose.json.
namespace MenuStore
{
    using namespace ShadyportStoreCase;

    // Same place as MenuScene::Origin.
    const FVector Room(0,60000,0);
    // Middle of the hinge line, at the height of the bench. The case lies a little turned on it.
    const FVector Bench(215,427,78.3);
    constexpr double Facing=90, Skew=2.2, LidOpen=105;
    const FVector LidHinge(0,0,11.5),TagRest(-26.2,42.5,13.5),StrutFoot(-16,0,11.1),StrutHead(-13.07,0,-1.43);
    // Middle of each weapon in its foam and how long it is there.
    struct FRest { FVector Place; double Long; };
    const FRest Rests[]={{{-19.8,-11.2,8.9},78.12},{{-21.5,-11.2,8.9},80},{{-21.5,-11.2,8.9},42},{{-20,-11.2,8.9},79},{{-20.5,-11.2,8.9},62},{{-21.5,-11.2,8.9},80}};
    static_assert(UE_ARRAY_COUNT(Rests)==ShadyportSC::CosmeticCount);
    const TCHAR* const Parts[]={TEXT("StoreCase"),TEXT("StoreLid"),TEXT("StoreStruts"),
        TEXT("StoreFoam0"),TEXT("StoreFoam1"),TEXT("StoreFoam2"),TEXT("StoreFoam3"),TEXT("StoreFoam4"),TEXT("StoreFoam5"),
        TEXT("StoreOffer0"),TEXT("StoreOffer1"),TEXT("StoreOffer2"),TEXT("StoreRolls"),TEXT("StoreSpikes"),TEXT("StoreBlank"),
        TEXT("StorePrintTabs"),TEXT("StorePrintFinishes"),TEXT("StorePrintOffers"),TEXT("StorePrintWant"),TEXT("StorePrintOrigins"),
        TEXT("StorePrintCollection"),TEXT("StorePrintList"),TEXT("StorePrintTag"),TEXT("StorePrintCard"),TEXT("StorePrintPacks"),TEXT("StorePrintSlip")};
    static_assert(UE_ARRAY_COUNT(Parts)==PartCount);
    // The meshes come from Blender: their X is right and their Y is away.
    const FQuat Mesh(FVector::ZAxisVector,UE_DOUBLE_HALF_PI);
    // Muzzle to the left. In the foam the weapon lies on its side, in the hand it stands.
    constexpr double Reach=125;

    FTransform Table(bool bCase) { return FTransform(FRotator(0,Facing+(bCase ? Skew : 0),0),Room+Bench); }
    bool OnLid(int32 Part) { return Part==PartLid || (Part>=PartTabs && Part<=PartList); }
    // Cords, notes and cards stand higher than the closed lid. They wait lower and rise with it, before the gap shows them.
    FVector Sunk(int32 Part,float Open) { return FVector(0,0,Part<PartOffer ? -2. : -7.)*FMath::Max(0.,1-Open/.16); }
    double Soft(double T) { return FMath::SmoothStep(0.,1.,T); }
}

void AShadyportMenuScene::FindStore(AActor& Item,UStaticMeshComponent& Part)
{
    StorePart.SetNum(MenuStore::PartCount);
    for (int32 I=0;I<MenuStore::PartCount;++I)
    {
        if (!Item.ActorHasTag(MenuStore::Parts[I])) continue;
        StorePart[I]=&Part;
        // All the papers share one material.
        if (!FString(MenuStore::Parts[I]).StartsWith(TEXT("StorePrint"))) continue;
        if (StoreInk) Part.SetMaterial(0,StoreInk);
        else StoreInk=Part.CreateDynamicMaterialInstance(0);
    }
}

void AShadyportMenuScene::StorePaper(UTexture* Picture)
{
    if (!StoreInk || StoreWritten==Picture) return;
    StoreWritten=Picture;
    if (Picture) StoreInk->SetTextureParameterValue(TEXT("Page"),Picture);
    else StoreInk->ClearParameterValues();
}

FVector AShadyportMenuScene::StoreAt(const FVector& Local) const { return MenuStore::Table(false).TransformPosition(Local)-MenuStore::Room; }

// In front of the whole case, or over the tag.
AShadyportMenuScene::FShot AShadyportMenuScene::StoreShot(double Near) const
{
    return {FMath::Lerp(StoreAt({-174,0,120.5}),StoreAt({-88,31,83.5}),Near),FMath::Lerp(StoreAt({-17,0,24}),StoreAt({-28.5,34.5,16.5}),Near),
        FMath::Lerp(41.5,33.,Near)};
}

double AShadyportMenuScene::StoreReach() const { return MenuStore::Reach/FMath::Max(.1f,Store.Zoom); }

// Nothing is touched while the camera is with the character.
void AShadyportMenuScene::MoveStore()
{
    using namespace MenuStore;
    const bool bRests=Store.Fly<=0;
    if ((bRests && bStoreRests) || StorePart.Num()!=PartCount) return;
    bStoreRests=bRests;
    const FTransform Case=Table(true),Turned(Mesh);
    const float Open=bRests ? 0 : Store.Lid;
    const FTransform Lid=FTransform(FQuat(FVector::YAxisVector,FMath::DegreesToRadians(LidOpen*Open)),LidHinge)*Case;
    for (int32 I=0;I<PartCount;++I)
    {
        auto* Part=StorePart[I].Get();
        if (!Part) continue;
        const bool bOn=I<=PartLid || (!bRests && (Store.Parts>>I&1) && (I!=PartStruts || Open>=.12f));
        if (Part->IsVisible()!=bOn) Part->SetVisibility(bOn);
        if (!bOn) continue;
        if (OnLid(I)) Part->SetWorldTransform(Turned*Lid);
        else if (I==PartStruts)
        {
            const FVector Way=Case.InverseTransformPosition(Lid.TransformPosition(StrutHead))-StrutFoot;
            FTransform Rod=Turned*FTransform(FQuat(FVector::YAxisVector,FMath::Atan2(Way.X,Way.Z)),StrutFoot)*Case;
            Rod.SetScale3D(FVector(1,1,Way.Size()/100));
            Part->SetWorldTransform(Rod);
        }
        else if (I==PartTag)
        {
            // It stands up as the lid opens.
            const double Up=FMath::Min(1.,Open*1.6);
            Part->SetWorldTransform(Turned*FTransform(FQuat(FVector::ZAxisVector,FMath::DegreesToRadians(-3.))*
                FQuat(FVector::YAxisVector,FMath::DegreesToRadians(-15.*Up)),TagRest-FVector(0,0,3*(1-Up)))*Case);
        }
        else Part->SetWorldTransform(Turned*(I==PartCase ? Case : FTransform(Sunk(I,Open))*Case));
    }

    // One weapon for the whole page. Leaving lets it go with its paint.
    if (bRests || Store.Weapon<0)
    {
        if (StoreWeapon) StoreWeapon->SetVisibility(false);
        if (bRests && StoreWeapon)
        {
            StoreWeapon->DestroyComponent();
            StoreWeapon=nullptr;
            StorePaint.Reset();
            StoreShown=INDEX_NONE;
        }
        return;
    }
    const int32 Id=Store.Weapon,Shown=Id*2+(Store.bOriginal ? 1 : 0);
    if (!StoreWeapon)
    {
        StoreWeapon=NewObject<UStaticMeshComponent>(this);
        StoreWeapon->SetMobility(EComponentMobility::Movable);
        StoreWeapon->SetupAttachment(RootComponent);
        StoreWeapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        StoreWeapon->bForceMipStreaming=true;
        StoreWeapon->RegisterComponent();
    }
    if (StoreShown!=Shown)
    {
        const int32 Design=ShadyportSCView::DesignFor(Id);
        auto* Shape=Design==INDEX_NONE ? nullptr : LoadObject<UStaticMesh>(nullptr,*Shipyard::Designs[Design].MeshPath());
        StoreWeapon->EmptyOverrideMaterials();
        StoreWeapon->SetStaticMesh(Shape);
        StorePaint.SetNum(ShadyportSC::CosmeticCount);
        if (Shape && !Store.bOriginal)
        {
            if (StorePaint[Id]) StoreWeapon->SetMaterial(0,StorePaint[Id]);
            else
            {
                ShadyportSCView::Finish(*StoreWeapon,Id);
                StorePaint[Id]=StoreWeapon->GetMaterial(0);
            }
        }
        StoreShown=Shown;
    }
    const UStaticMesh* Shape=StoreWeapon->GetStaticMesh();
    if (StoreWeapon->IsVisible()!=(Shape!=nullptr)) StoreWeapon->SetVisibility(Shape!=nullptr);
    if (!Shape) return;
    const FBoxSphereBounds Size=Shape->GetBounds();
    const double Scale=Rests[Id].Long/FMath::Max(1.,2*Size.BoxExtent.X);
    const FTransform Foam=FTransform(FRotationMatrix::MakeFromXZ(FVector(0,-1,0),FVector(1,0,0)).ToQuat(),Rests[Id].Place+Sunk(PartFoam+Id,Open))*Case;
    FTransform Place=Foam;
    if (Store.Hold>0)
    {
        const FTransform Hand=FTransform(FQuat(FVector::ZAxisVector,FMath::DegreesToRadians(-90.-Store.Yaw)),FVector(StoreReach(),0,0))*Camera->GetActorTransform();
        const double Way=Soft(Store.Hold);
        Place.Blend(Foam,Hand,Way);
        // Out of the foam first, then towards the player.
        Place.AddToTranslation(FVector(0,0,9*FMath::Sin(UE_DOUBLE_PI*Way)));
    }
    Place.SetScale3D(FVector(Scale));
    Place.SetTranslation(Place.GetTranslation()-Place.GetRotation().RotateVector(Size.Origin*Scale));
    StoreWeapon->SetWorldTransform(Place);
}

bool AShadyportMenuScene::See(ShadyportStoreCase::FSeen* Seen) const
{
    if (!bShown || !Camera || StorePart.IsEmpty()) return false;
    const FTransform Case=MenuStore::Table(true),Eye(Camera->GetActorTransform());
    const FVector Lens(1,1/Slope,1/Slope);
    for (int32 I=0;I<ShadyportStoreCase::SpotCount;++I)
    {
        const auto& Paper=ShadyportStoreCase::Spots[I];
        Seen[I].Mid=Eye.InverseTransformPositionNoScale(Case.TransformPosition(Paper.Mid))*Lens;
        Seen[I].Right=Eye.InverseTransformVectorNoScale(Case.TransformVector(Paper.Right))*Lens;
        Seen[I].Up=Eye.InverseTransformVectorNoScale(Case.TransformVector(Paper.Up))*Lens;
    }
    return true;
}
