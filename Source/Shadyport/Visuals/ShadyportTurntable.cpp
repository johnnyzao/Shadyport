#include "ShadyportTurntable.h"

#include "ShadyportBlock.h"
#include "ShadyportCar.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportDrumCanvas.h"
#include "ShadyportFleetMeshes.h"
#include "ShadyportGameState.h"
#include "ShadyportKeys.h"
#include "ShadyportStore.h"

#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/PackageName.h"
#include "UnrealClient.h"

namespace
{
    constexpr float CarReach=4500.f;      // the car is neither built nor drawn beyond this
    constexpr double DiscTop=9.;           // height of the disc
    constexpr float IdleTurn=14.f;         // degrees per second
}

AShadyportTurntable::AShadyportTurntable()
{
    PrimaryActorTick.bCanEverTick=true;
    auto* Origin=CreateDefaultSubobject<USceneComponent>(TEXT("Origin"));
    SetRootComponent(Origin);
    Plate=CreateDefaultSubobject<USceneComponent>(TEXT("Plate"));
    Plate->SetupAttachment(Origin);
    Disc=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Disc"));
    Disc->SetupAttachment(Plate);
    Disc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Disc->SetCastShadow(false);
    Disc->LDMaxDrawDistance=CarReach;
    // Stops shots only. The ropes of the room keep people out.
    Hull=CreateDefaultSubobject<UBoxComponent>(TEXT("Hull"));
    Hull->SetupAttachment(Plate);
    Hull->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Hull->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
    Hull->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
    Hull->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Hull->SetGenerateOverlapEvents(false);
    Hull->SetCanEverAffectNavigation(false);
    // The only lamp of the town with a shadow, and only for whoever is inside the shop.
    Lamp=CreateDefaultSubobject<USpotLightComponent>(TEXT("Lamp"));
    Lamp->SetupAttachment(Origin);
    Lamp->SetRelativeLocation(FVector(0,0,340));
    Lamp->SetRelativeRotation(FRotator(-90,0,0));
    Lamp->SetIntensityUnits(ELightUnits::Candelas);
    Lamp->SetIntensity(60.f);
    Lamp->SetLightColor(FLinearColor(1.f,.95f,.88f));
    Lamp->SetInnerConeAngle(30.f);
    Lamp->SetOuterConeAngle(62.f);
    Lamp->SetAttenuationRadius(700.f);
    Lamp->SetSourceRadius(60.f);
    Lamp->MaxDrawDistance=1500.f;
    Lamp->MaxDistanceFadeRange=300.f;
    // Beside the kiosk, over the ropes.
    Eye=CreateDefaultSubobject<UCameraComponent>(TEXT("Eye"));
    Eye->SetupAttachment(Origin);
    const FVector From(-420,230,185);
    Eye->SetRelativeLocation(From);
    Eye->SetRelativeRotation((FVector(0,0,62)-From).Rotation());
    Eye->SetFieldOfView(72.f);
}

void AShadyportTurntable::Tick(float Dt)
{
    Super::Tick(Dt);
    auto* World=GetWorld();
    auto* PC=World ? Cast<AShadyportPlayerController>(World->GetFirstPlayerController()) : nullptr;
    const auto* State=World ? World->GetGameState<AShadyportGameState>() : nullptr;
    if (!PC || !PC->IsLocalController() || !State || !State->Block) return;
    auto& Shop=State->Block->Shop;
    Watch(*PC,Shop);
    if (Shop.View==FShadyportBlockShop::EView::Cars || Shop.View==FShadyportBlockShop::EView::Showroom) Shop.Shown=Shop.Row;
    const bool bNear=PC->GetPawn() && FVector::DistSquared(PC->GetPawn()->GetActorLocation(),GetActorLocation())<FMath::Square(CarReach);
    SetActorTickInterval(bNear || bWatched ? 0.f : .5f);
    if (!bNear && !bWatched) return;
    if (!Disc->GetStaticMesh() && FPackageName::DoesPackageExist(TEXT("/Game/Shadyport/Art/Town/SM_Room_Disc")))
        Disc->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Art/Town/SM_Room_Disc.SM_Room_Disc")));
    if (Shop.Shown>=0 && Shop.Shown<AShadyportCar::GarageCount) Park(AShadyportCar::GarageCars[Shop.Shown]);
    if (Coat!=Shop.ShownCoat)
    {
        Coat=Shop.ShownCoat;
        for (const auto& Piece:Pieces) AShadyportCar::PaintPiece(Piece,Coat);
    }
    Turn(*PC,Shop,Dt);
}

void AShadyportTurntable::Watch(AShadyportPlayerController& PC,FShadyportBlockShop& Shop)
{
    using EView=FShadyportBlockShop::EView;
    const auto* Runner=Cast<AShadyportCharacter>(PC.GetPawn());
    if (Shop.View==EView::Showroom && (!Runner || !FShadyportBlockShop::Available(*Runner) || !Shop.AtCars(*Runner)))
        Shop.SetView(PC,EView::Closed);
    const bool bOpen=Shop.View==EView::Showroom;
    if (bOpen==bWatched) return;
    bWatched=bOpen;
    if (bOpen) PC.SetViewTargetWithBlend(this,.35f,VTBlend_Cubic);
    else if (PC.GetViewTarget()==this && PC.GetPawn()) PC.SetViewTargetWithBlend(PC.GetPawn(),.3f,VTBlend_Cubic);
}

void AShadyportTurntable::Park(int32 Variant)
{
    // The meshes are prepared in the background. The previous car stays until the next one is ready.
    if (Variant==Parked || !ShadyportFleetMeshes::PrepareGarageCar(Variant)) return;
    Parked=Variant;
    for (const auto& Piece:Pieces) if (Piece) Piece->DestroyComponent();
    Pieces.Reset();
    Coat=INDEX_NONE;
    const bool bShown=AShadyportCar::Display(Variant,*Plate,Pieces);
    for (const auto& Piece:Pieces)
    {
        Piece->AddRelativeLocation(FVector(0,0,DiscTop));
        Piece->SetCullDistance(CarReach);
    }
    const FVector Extent=AShadyportCar::FleetExtent(Variant);
    // The extent is measured from the pivot, 73 cm above the floor.
    const double High=73.+Extent.Z;
    Hull->SetBoxExtent(FVector(Extent.X,Extent.Y,High*.5));
    Hull->SetRelativeLocation(FVector(0,0,DiscTop+High*.5));
    Hull->SetCollisionEnabled(bShown ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

void AShadyportTurntable::Turn(AShadyportPlayerController& PC,FShadyportBlockShop& Shop,float Dt)
{
    // The controller swallows the keys while a shop is open, so the button is read from the window.
    const auto* Player=PC.GetLocalPlayer();
    const auto* Window=Player && Player->ViewportClient ? Player->ViewportClient->Viewport : nullptr;
    if (!bWatched || !Window || !Window->KeyState(EKeys::LeftMouseButton)) Shop.bTurning=false;
    if (!Shop.bTurning)
    {
        Held.Reset();
        Rest=FMath::Max(0.f,Rest-Dt);
        if (Rest<=0) Plate->AddLocalRotation(FRotator(0,IdleTurn*Dt,0));
        return;
    }
    const double X=ShadyportStore::Pointer(PC).X;
    if (Held.IsSet()) Plate->AddLocalRotation(FRotator(0,(Held.GetValue()-X)*.4,0));
    Held=X;
    Rest=2.5f;
}

namespace ShadyportTurntable
{
    namespace
    {
        constexpr float BarX=320,BarY=600,BarW=640,BarH=60,Mid=BarY+BarH*.5f;
        constexpr float ArrowW=44,NameX=BarX+8+ArrowW,NameW=200,NextX=NameX+NameW;
        constexpr float CoatX=NextX+ArrowW+34,CoatStep=34;
        constexpr float BuyW=136,BuyX=BarX+BarW-BuyW-12;
        bool In(FVector2D P,float X,float Y,float W,float H) { return P.X>=X && P.Y>=Y && P.X<X+W && P.Y<Y+H; }
        // The motorcycles have a single colour.
        bool Painted(int32 Row) { return Row>=0 && Row<AShadyportCar::GarageCount && AShadyportCar::IsFourWheeled(AShadyportCar::GarageCars[Row]); }
    }

    FHit Under(FVector2D Pt,int32 Row)
    {
        if (!In(Pt,BarX,BarY,BarW,BarH)) return {};
        if (In(Pt,BarX+8,BarY,ArrowW,BarH)) return {EZone::Previous};
        if (In(Pt,NextX,BarY,ArrowW,BarH)) return {EZone::Next};
        if (In(Pt,BuyX,BarY,BuyW,BarH)) return {EZone::Buy};
        const int32 Coat=FMath::FloorToInt32((Pt.X-CoatX+CoatStep*.5)/CoatStep);
        if (Painted(Row) && AShadyportCar::Coats().IsValidIndex(Coat)) return {EZone::Coat,Coat};
        return {EZone::Bar};
    }

    void Draw(const ShadyportHUDCanvas::FClay& Board,const AShadyportPlayerController& PC,const FShadyportBlockShop& Shop)
    {
        using namespace ShadyportHUDCanvas;
        FDrum B{{Board}};
        B.Scale=FMath::Min(B.Canvas.SizeX/1280.f,B.Canvas.SizeY/720.f);
        if (B.Scale<=0 || Shop.Row<0 || Shop.Row>=AShadyportCar::GarageCount) return;
        // The frame of the menus is centred on the screen, whatever its shape.
        const float X0=(B.Canvas.SizeX/B.Scale-1280)*.5f,Y0=(B.Canvas.SizeY/B.Scale-720)*.5f;
        const auto Over=Under(ShadyportStore::Pointer(PC),Shop.Row);
        B.Panel(X0+BarX,Y0+BarY,BarW,BarH,Night.CopyWithNewOpacity(.92f),8);
        const auto Arrow=[&](float X,float Side,bool bOver)
        {
            const FLinearColor Tone=bOver ? Sand : Paper;
            B.Line(X0+X-4*Side,Y0+Mid-9,X0+X+5*Side,Y0+Mid,Tone,3);
            B.Line(X0+X+5*Side,Y0+Mid,X0+X-4*Side,Y0+Mid+9,Tone,3);
        };
        Arrow(BarX+8+ArrowW*.5f,-1,Over.Zone==EZone::Previous);
        Arrow(NextX+ArrowW*.5f,1,Over.Zone==EZone::Next);
        B.Say(AShadyportCar::FleetName(AShadyportCar::GarageCars[Shop.Row]),X0+NameX+NameW*.5f,Y0+Mid,20,Paper,NameW-8,1);
        if (Painted(Shop.Row))
            for (int32 I=0;I<AShadyportCar::Coats().Num();++I)
            {
                const float X=X0+CoatX+CoatStep*I;
                const bool bOn=I==Shop.ShownCoat,bOver=Over.Zone==EZone::Coat && Over.Coat==I;
                B.Panel(X-13,Y0+Mid-13,26,26,bOn ? Sand : bOver ? Paper : Steel,13);
                B.Panel(X-10.5f,Y0+Mid-10.5f,21,21,FLinearColor::FromSRGBColor(AShadyportCar::Coats()[I].Swatch),10.5f);
            }
        const float Push=Over.Zone==EZone::Buy ? 4.f : 0.f;
        B.Round(X0+BuyX+Push,Y0+BarY+10,BuyW,BarH-20);
        B.Say(TEXT("Buy"),X0+BuyX+Push+BuyW*.42f,Y0+Mid,19,Night,0,1);
        const float Next=B.Key(X0+BarX,Y0+686,ShadyportKeys::Name(EShadyportAction::Use),TEXT("Close"),14);
        B.Say(TEXT("Drag to rotate"),Next,Y0+686,14,Paper);
    }
}
