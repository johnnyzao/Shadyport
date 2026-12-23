#include "ShadyportMenuScene.h"
#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

// The SHELF page on the right wall: the shot, the objects the player has, the labels on the boards and what is in the hand.
// The page itself is ShadyportShelf. Tests/shelf_page.py compares these measures with
// Assets/Interface/Menu/Basement/Shelf/pose.json. Meshes: X right, Y towards the reader, each around its own middle.
namespace MenuShelf
{
    using namespace ShadyportRecord;

    // Same place as MenuScene::Origin.
    const FVector Base(0,60000,0);
    // Middle of the shelf on the wall, at the floor.
    const FVector Wall(-250,448,0);
    // The picture approved on 2026-12-22.
    const FVector Eye(-250,163,225),Aim(-250,442,131.2);
    constexpr double Angle=40;
    struct FPiece
    {
        ETrophy Which;
        const TCHAR* Tag;
        FVector At;     // from the middle of the shelf
        double Long;    // longest side
        double Tilt;    // how much of its top the hand shows, in degrees
        bool bStands;   // lies on the board and stands in the hand
    };
    const FPiece Trophies[]={
        {Lighthouse,TEXT("ShelfLighthouse"),{-60.0,7.63,154.37},46.87,3,false},
        {OldCamera,TEXT("ShelfCamera"),{-17.65,18.62,141.0},23.49,8,false},
        {RedSails,TEXT("ShelfSails"),{12.96,2.04,174.11},39.15,3,false},
        {Crown,TEXT("ShelfCrown"),{13.0,13.5,145.23},20.64,9,false},
        {Necklace,TEXT("ShelfNecklace"),{42.0,8.58,148.16},24.25,4,false},
        {Statuette,TEXT("ShelfStatuette"),{74.0,13.5,148.1},24.21,8,false},
        {Bottle,TEXT("ShelfBottle"),{-77.0,19.13,103.94},27.89,5,false},
        {Ingot,TEXT("ShelfGold"),{-50.5,22.5,91.85},25.5,22,false},
        {OldCoins,TEXT("ShelfCoins"),{-25.25,23.82,92.22},15.21,24,false},
        {GoldWatch,TEXT("ShelfWatch"),{-2.5,21.53,94.73},13.01,16,false},
        {Violin,TEXT("ShelfViolin"),{39.39,23.61,94.03},59.38,0,true},
        {EvidenceBag,TEXT("ShelfEvidence"),{79.83,6.94,102.09},24.24,3,false}};

    const FPiece* Find(int32 Which)
    {
        for (const FPiece& Piece : Trophies) if (Piece.Which==Which) return &Piece;
        return nullptr;
    }
    double Soft(double T) { return FMath::SmoothStep(0.,1.,T); }
    FTransform Boards() { return FTransform(FRotator(0,180,0),Base+Wall); }
    // The longest side fills the left of the picture: 516 of its 1280 units.
    double Reach(const FPiece& Piece) { return Piece.Long*3.41; }
    // From the camera: X ahead, Y right.
    FVector Hand(const FPiece& Piece) { return Reach(Piece)*FVector(1,-.1456,.012); }
}

void AShadyportMenuScene::FindShelf(AActor& Item,UStaticMeshComponent& Part)
{
    using namespace MenuShelf;
    ShelfPart.SetNum(TrophyCount);
    for (const FPiece& Piece : Trophies) if (Item.ActorHasTag(Piece.Tag)) ShelfPart[Piece.Which]=&Part;
    if (Item.ActorHasTag(TEXT("ShelfLabels"))) { ShelfInk=Part.CreateDynamicMaterialInstance(0); ShelfLabels=&Part; }
}

// The camera steps back past the character's side of the room and turns to the wall.
void AShadyportMenuScene::FilmShelf(FVector& Eye,FVector& Target,double& Angle,double Way) const
{
    if (Way<=0) return;
    const double Stay=1-Way;
    Eye=Eye*(Stay*Stay*Stay)+FVector(-430,40,140)*(3*Stay*Stay*Way)+FVector(-330,95,200)*(3*Stay*Way*Way)+MenuShelf::Eye*(Way*Way*Way);
    Target=FMath::Lerp(Target,MenuShelf::Aim,FMath::SmoothStep(0.,1.,Way*1.12));
    Angle=FMath::Lerp(Angle,MenuShelf::Angle,Way);
}

void AShadyportMenuScene::FocusShelf(const FVector& Eye,FPostProcessSettings& Picture,double Way) const
{
    if (Way<=0) return;
    Picture.DepthOfFieldFocalDistance=FMath::Lerp(double(Picture.DepthOfFieldFocalDistance),FVector::Dist(Eye,MenuShelf::Aim),FMath::Min(1.,Way*1.5));
    Picture.DepthOfFieldFstop=Picture.DepthOfFieldFstop*FMath::Pow(7.,Way);
    // What is in the hand is sharp and the shelf behind it is not.
    if (const auto* Taken=MenuShelf::Find(Shelf.Held))
    {
        const double In=MenuShelf::Soft(Shelf.Hold);
        Picture.DepthOfFieldFocalDistance=FMath::Lerp(double(Picture.DepthOfFieldFocalDistance),MenuShelf::Reach(*Taken),In);
        Picture.DepthOfFieldFstop=FMath::Lerp(double(Picture.DepthOfFieldFstop),4.5,In);
    }
}

// Where the hard lamp of the shelf and the small one are, what they look at and their strength in candelas for each square metre.
void AShadyportMenuScene::LightShelf(FBeam& Hard,FBeam& Small) const
{
    using namespace MenuShelf;
    const double In=ShelfHeld() ? Soft(Shelf.Hold) : 0;
    Hard={{-100,213,255},{-244,438,117},21,6,float(.72*(1-.62*In))};
    Small={{-185,235,262},ShelfAt,17,5,.26f};
    if (In<=0) return;
    const FVector At=Camera->GetActorTransform().TransformPosition(Hand(*Find(Shelf.Held)))-Base;
    Small.Eye=FMath::Lerp(Small.Eye,FVector(-165,150,262),In);
    Small.At=FMath::Lerp(Small.At,At,In);
    Small.Outer=FMath::Lerp(17.f,24.f,float(In));
    Small.Strength=FMath::Lerp(.26f,.8f,float(In));
}

bool AShadyportMenuScene::ShelfHeld() const { return MenuShelf::Find(Shelf.Held)!=nullptr; }

// Nothing is touched while the camera is with the character.
void AShadyportMenuScene::MoveShelf()
{
    using namespace MenuShelf;
    const bool bRests=Shelf.Fly<=0;
    if ((bRests && bShelfRests) || ShelfPart.Num()!=TrophyCount) return;
    const FTransform Place=Boards();
    // The small lamp goes from one object to the other. The places without an object have no lamp of their own.
    if (const auto* Chosen=Find(Shelf.Focus))
    {
        const FVector To=Place.TransformPosition(Chosen->At)-Base;
        ShelfAt=bShelfRests ? To : FMath::VInterpTo(ShelfAt,To,GetWorld()->GetDeltaSeconds(),9.f);
    }
    bShelfRests=bRests;
    for (const FPiece& Piece : Trophies)
    {
        auto* Part=ShelfPart[Piece.Which].Get();
        if (!Part) continue;
        const bool bHand=Shelf.Held==Piece.Which;
        // A new one waits outside the picture until it is in the hand.
        const bool bOn=!bRests && (bHand || ((Shelf.On&~ShelfNew)>>Piece.Which&1));
        if (Part->IsVisible()!=bOn) Part->SetVisibility(bOn);
        if (!bOn) continue;
        const FTransform Rest=FTransform(Piece.At)*Place;
        if (!bHand) { Part->SetWorldTransform(Rest); continue; }
        // Standing up, turned by the player, its top a little towards them, and facing the camera.
        const FQuat Stand=Piece.bStands ? FRotationMatrix::MakeFromXZ(FVector(0,0,1),FVector(0,1,0)).ToQuat() : FQuat::Identity;
        const FQuat Turn=FQuat(FVector::ZAxisVector,UE_DOUBLE_HALF_PI)*FQuat(FVector::XAxisVector,-FMath::DegreesToRadians(Piece.Tilt))*
            FQuat(FVector::ZAxisVector,FMath::DegreesToRadians(double(Shelf.Yaw)))*Stand;
        const double Way=Soft(Shelf.Hold);
        FVector At=Hand(Piece);
        if (Shelf.bGift) At.Z-=Reach(Piece)*.6*(1-Way);
        const FTransform Near=FTransform(Turn,At)*Camera->GetActorTransform();
        FTransform Now=Near;
        if (!Shelf.bGift)
        {
            Now.Blend(Rest,Near,Way);
            // Off the board first, then towards the player.
            Now.AddToTranslation(FVector(0,0,5*FMath::Sin(UE_DOUBLE_PI*Way)));
        }
        Now.SetScale3D(FVector::OneVector);
        Part->SetWorldTransform(Now);
    }
    if (UTexture* Now=ShelfPaper.Get();ShelfInk && ShelfShown!=Now)
    {
        ShelfShown=Now;
        if (Now) ShelfInk->SetTextureParameterValue(TEXT("Page"),Now);
        else ShelfInk->ClearParameterValues();
    }
    if (auto* Labels=ShelfLabels.Get();Labels && Labels->IsVisible()==bRests) Labels->SetVisibility(!bRests);
}
