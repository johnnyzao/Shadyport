#include "ShadyportWardrobeSet.h"
#include "ShadyportMenuScene.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "ImageUtils.h"
#include "Kismet/KismetMathLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MeshDescription.h"
#include "Misc/Paths.h"
#include "StaticMeshAttributes.h"

namespace WardrobeSet
{
    constexpr double Face=410;                      // front of the wall
    // Menu units. A photograph with its white border, and its place in the picture.
    constexpr double Wide=103,Tall=128.8;
    // X, Y, lean and turn of the tape, four in a row.
    constexpr double Pins[AShadyportWardrobeSet::Photos][4]={
        {202.4,246.8,1.21,-9.8},{316.4,245.2,-3.54,.2},{427.0,244.7,-3.44,-9.4},{542.3,242.2,-3.01,-6.3},
        {204.1,382.8,.62,-2.4},{318.9,388.7,2.87,-4.8},{427.9,388.3,-1.53,7.2},{541.0,385.3,1.11,-2.9},
        {203.6,530.2,-3.52,-6.7},{317.2,527.7,-1.49,2.0},{429.1,528.5,2.36,4.6},{541.6,527.0,-.84,-5.2}};
    constexpr double Hung[AShadyportWardrobeSet::Boards]={-1.6,1.3,-1.1};
    const FLinearColor Paper(.55f,.52f,.45f),Tape(.42f,.34f,.16f);

    // Seen from the camera, leaning to the right by Lean degrees.
    FQuat Against(double Lean)
    {
        const double A=FMath::DegreesToRadians(Lean);
        return FRotationMatrix::MakeFromXZ(FVector::ForwardVector,FVector(0,FMath::Sin(A),FMath::Cos(A))).ToQuat();
    }

    // One square centimetre facing the camera, with the picture the right way up.
    UStaticMesh* MakeSheet()
    {
        FMeshDescription Description;
        FStaticMeshAttributes Attributes(Description);
        Attributes.Register();
        Attributes.GetVertexInstanceUVs().SetNumChannels(1);
        const FName Slot(TEXT("Picture"));
        const FPolygonGroupID Group=Description.CreatePolygonGroup();
        Attributes.GetPolygonGroupMaterialSlotNames()[Group]=Slot;
        FVertexInstanceID Corner[4];
        for (int32 I=0;I<4;++I)
        {
            const FVector2f UV(I==1 || I==2 ? 1 : 0,I>1 ? 1 : 0);
            const FVertexID Vertex=Description.CreateVertex();
            Attributes.GetVertexPositions()[Vertex]=FVector3f(0,UV.X-.5f,.5f-UV.Y);
            Corner[I]=Description.CreateVertexInstance(Vertex);
            Attributes.GetVertexInstanceNormals()[Corner[I]]=FVector3f(-1,0,0);
            Attributes.GetVertexInstanceTangents()[Corner[I]]=FVector3f(0,1,0);
            Attributes.GetVertexInstanceBinormalSigns()[Corner[I]]=1.f;
            Attributes.GetVertexInstanceColors()[Corner[I]]=FVector4f(1,1,1,1);
            Attributes.GetVertexInstanceUVs().Set(Corner[I],0,UV);
        }
        Description.CreateTriangle(Group,{Corner[0],Corner[2],Corner[1]});
        Description.CreateTriangle(Group,{Corner[0],Corner[3],Corner[2]});
        auto* Mesh=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
        Mesh->GetStaticMaterials().Emplace_GetRef(nullptr,Slot).UVChannelData=FMeshUVChannelInfo(1.f);
        UStaticMesh::FBuildMeshDescriptionsParams Params;
        Params.bMarkPackageDirty=false;
        Params.bCommitMeshDescription=false;
        Params.bFastBuild=true;
        return Mesh->BuildFromMeshDescriptions({&Description},Params) ? Mesh : nullptr;
    }
}

// Far from the studio, the opening and the basement, which share the Menu map.
const FVector AShadyportWardrobeSet::Origin(0,75000,0);
const FVector AShadyportWardrobeSet::Mark(320,0,0);

AShadyportWardrobeSet::AShadyportWardrobeSet()
{
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Set"));
    Table=CreateDefaultSubobject<USceneComponent>(TEXT("Stand"));
    Table->SetupAttachment(RootComponent);
    Table->SetRelativeLocation(Mark);
    Rack=CreateDefaultSubobject<USceneComponent>(TEXT("Lamps"));
    Rack->SetupAttachment(RootComponent);
}

void AShadyportWardrobeSet::Seat(double Side)
{
    Table->SetRelativeLocation(Mark+FVector(0,Side,0));
}

void AShadyportWardrobeSet::Lead(double Side,bool bCut)
{
    Led=Side;
    if (bCut) Rack->SetRelativeLocation(FVector(0,Side,0));
}

void AShadyportWardrobeSet::BeginPlay()
{
    Super::BeginPlay();
    SetActorLocation(Origin);
    Walls();
    Pin();
}

void AShadyportWardrobeSet::EndPlay(const EEndPlayReason::Type Reason)
{
    for (const auto& Part : Dimmed) if (Part.IsValid()) Part->SetVisibility(true);
    Dimmed.Reset();
    if (Borrowed.IsValid())
    {
        auto* Cam=Borrowed->GetCameraComponent();
        Cam->PostProcessSettings=Before;
        Cam->bOverrideAspectRatioAxisConstraint=bBeforeAxis;
        Cam->SetAspectRatioAxisConstraint(BeforeAxis);
    }
    Super::EndPlay(Reason);
}

UStaticMeshComponent* AShadyportWardrobeSet::Piece(UStaticMesh* Mesh,const FTransform& Place,UMaterialInterface* Finish,USceneComponent* Parent)
{
    auto* Part=NewObject<UStaticMeshComponent>(this);
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetupAttachment(Parent ? Parent : RootComponent.Get());
    Part->SetStaticMesh(Mesh);
    if (Finish) Part->SetMaterial(0,Finish);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetRelativeTransform(Place);
    Part->bForceMipStreaming=true;
    Part->RegisterComponent();
    return Part;
}

void AShadyportWardrobeSet::Walls()
{
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Concrete=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Environments/Studies/KnollPolyHaven/M_Knoll_Concrete_PH.M_Knoll_Concrete_PH"));
    // Slabs of 1.2 m, like the basement of the menu: one big cube stretches the concrete.
    for (int32 J=-5;J<=4;++J)
    {
        for (int32 K=0;K<3;++K)
            Piece(Cube,FTransform(FRotator(0,(J+K)&1 ? 180 : 0,0),FVector(WardrobeSet::Face+10,J*120,60+K*120),FVector(.2,1.194,1.194)),Concrete);
        for (int32 I=0;I<5;++I)
            Piece(Cube,FTransform(FRotator(0,((I*3+J)&3)*90,0),FVector(350-I*120,J*120,-5),FVector(1.194,1.194,.1)),Concrete);
    }
}

// Empty places. Hang puts the photographs and the palettes of a section in them.
void AShadyportWardrobeSet::Pin()
{
    using namespace WardrobeSet;
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Matte=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    // The pictures carry their own light, worked out from the lamps. The chosen one can then stand out from the others.
    auto* Glossy=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Opaque.Widget3DPassThrough_Opaque"));
    auto* Outline=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Masked.Widget3DPassThrough_Masked"));
    Sheet=MakeSheet();
    auto* Sticky=UMaterialInstanceDynamic::Create(Matte,this);
    Sticky->SetVectorParameterValue(TEXT("Color"),Tape);
    const auto Hook=[this](FSheet& Item)
    {
        auto* Part=NewObject<USceneComponent>(this);
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetupAttachment(RootComponent);
        Part->RegisterComponent();
        Part->SetVisibility(false,true);
        Item.Hook=Part;
        return Part;
    };
    const auto Picture=[this](UMaterialInterface* Base)
    {
        auto* Made=UMaterialInstanceDynamic::Create(Base,this);
        Made->SetVectorParameterValue(TEXT("BackColor"),FLinearColor::Transparent);
        Made->SetScalarParameterValue(TEXT("OpacityFromTexture"),1);
        return Made;
    };
    for (int32 I=0;I<Photos;++I)
    {
        FSheet& Photo=Wall.AddDefaulted_GetRef();
        auto* Parent=Hook(Photo);
        Photo.Size=FVector2D(Wide,Tall);
        auto* Border=UMaterialInstanceDynamic::Create(Matte,this);
        Border->SetVectorParameterValue(TEXT("Color"),Paper);
        Photo.Paper=Border;
        Piece(Cube,FTransform(FQuat::Identity,FVector::ZeroVector,FVector(.002,Wide*.01,Tall*.01)),Border,Parent);
        const FQuat Tilt(FVector::ForwardVector,FMath::DegreesToRadians(-Pins[I][3]));
        Piece(Cube,FTransform(Tilt,FVector(-.4,0,Tall*.5),FVector(.001,.296,.101)),Sticky,Parent);
        if (!Sheet || !Glossy) continue;
        auto* Made=Picture(Glossy);
        Photo.Picture=Made;
        auto* Image=Piece(Sheet,FTransform(FQuat::Identity,FVector(-.2,0,11),FVector(1,Wide-9.3,Tall-31.2)),Made,Parent);
        Image->SetCastShadow(false);
        Photo.Image=Image;
    }
    for (int32 I=0;I<Boards;++I)
    {
        FSheet& Board=Palettes.AddDefaulted_GetRef();
        auto* Parent=Hook(Board);
        if (!Sheet || !Outline) continue;
        auto* Made=Picture(Outline);
        auto* Paint=Picture(Outline);
        Board.Picture=Made;
        Board.Paint=Paint;
        Board.Image=Piece(Sheet,FTransform::Identity,Made,Parent);
        auto* Tip=Piece(Sheet,FTransform::Identity,Paint,Parent);
        Tip->SetCastShadow(false);
        Board.Tip=Tip;
    }
}

UTexture2D* AShadyportWardrobeSet::Print(const FString& File)
{
    if (const auto* Known=Prints.Find(File)) return *Known;
    const FString Path=FPaths::ProjectContentDir()/TEXT("Shadyport/People/Street/Photos")/File;
    return Prints.Add(File,FPaths::FileExists(Path) ? FImageUtils::ImportFileAsTexture2D(Path) : nullptr);
}

// Off is the distance to the wall. The size on screen is the same from any shot.
void AShadyportWardrobeSet::Place(FSheet& Item,FVector2D At,double Lean,const FShot& Shot,double Off)
{
    const FRotationMatrix Way(UKismetMathLibrary::FindLookAtRotation(Shot.Eye,Shot.Aim));
    const double Spread=FMath::Tan(FMath::DegreesToRadians(Shot.Angle*.5))/640;
    const FVector Ray=Way.GetScaledAxis(EAxis::X)+Way.GetScaledAxis(EAxis::Y)*((At.X-640)*Spread)+Way.GetScaledAxis(EAxis::Z)*((360-At.Y)*Spread);
    const double Reach=(WardrobeSet::Face-Off-Shot.Eye.X)/Ray.X;
    const FQuat Tilt=WardrobeSet::Against(Lean);
    Item.At=Shot.Eye+Ray*Reach;
    Item.Right=Tilt.GetRightVector();
    Item.Up=Tilt.GetUpVector();
    Item.Scale=Reach*Spread;
    if (auto* Hook=Item.Hook.Get()) Hook->SetRelativeTransform(FTransform(Tilt,Item.At,FVector(1,Item.Scale,Item.Scale)));
}

void AShadyportWardrobeSet::Hang(const TArray<FString>& Files,const TArray<FBoard>& Shown,const FShot& Shot)
{
    using namespace WardrobeSet;
    bool bNew=false;
    const auto Show=[&](FSheet& Item,bool bShow,const FString& File)
    {
        const bool bOther=Item.File!=File;
        bNew|=bShow && (bOther || !Item.bShown);
        Item.bShown=bShow;
        Item.File=File;
        if (!bShow) if (auto* Hook=Item.Hook.Get()) Hook->SetVisibility(false,true);
        return bShow && bOther;
    };
    for (int32 I=0;I<Wall.Num();++I)
    {
        FSheet& Photo=Wall[I];
        const bool bShow=Files.IsValidIndex(I);
        if (Show(Photo,bShow,bShow ? Files[I] : FString()))
            if (auto* Picture=Photo.Picture.Get())
                if (auto* Found=Print(Files[I]+TEXT(".jpg"))) Picture->SetTextureParameterValue(TEXT("SlateUI"),Found);
        if (bShow) Place(Photo,FVector2D(Pins[I][0],Pins[I][1]),Pins[I][2],Shot,.8);
    }
    for (int32 I=0;I<Palettes.Num();++I)
    {
        FSheet& Board=Palettes[I];
        const bool bShow=Shown.IsValidIndex(I);
        const bool bOther=Show(Board,bShow,bShow ? Shown[I].File : FString());
        if (!bShow) continue;
        const FBoard& Made=Shown[I];
        Board.Size=Made.Size;
        Board.Colour=Made.Paint;
        if (bOther && Board.Picture.IsValid())
        {
            Board.Picture->SetTextureParameterValue(TEXT("SlateUI"),Print(Made.File+TEXT(".png")));
            Board.Paint->SetTextureParameterValue(TEXT("SlateUI"),Print(Made.Dab+TEXT(".png")));
        }
        const FVector Flat(1,Made.Size.X,Made.Size.Y);
        if (auto* Image=Board.Image.Get()) Image->SetRelativeScale3D(Flat);
        if (auto* Tip=Board.Tip.Get()) Tip->SetRelativeTransform(FTransform(FQuat::Identity,FVector(-.15,0,0),Flat));
        Place(Board,Made.At,Hung[I],Shot,1.6);
    }
    bStale=true;
    if (bNew) Pop=0;
}

void AShadyportWardrobeSet::Lamps(ELightUnits Units)
{
    const auto Set=[this,Units](ULocalLightComponent* Lamp,const FVector& At,const FVector& Target,FLinearColor Tone,float Power,float Reach)
    {
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetupAttachment(Rack);
        Lamp->SetRelativeLocationAndRotation(At,UKismetMathLibrary::FindLookAtRotation(At,Target));
        Lamp->SetIntensityUnits(Units);
        Lamp->SetIntensity(Power);
        Lamp->SetLightColor(Tone);
        Lamp->SetAttenuationRadius(Reach);
        Lamp->RegisterComponent();
    };
    const auto Box=[&](const FVector& At,const FVector& Target,FLinearColor Tone,float Power,float Width,float Height)
    {
        auto* Lamp=NewObject<URectLightComponent>(this);
        Lamp->SetSourceWidth(Width);
        Lamp->SetSourceHeight(Height);
        Set(Lamp,At,Target,Tone,Power,700);
        return Lamp;
    };
    // The same light on the face as in the menu: one hard side key, half the face in shadow, and a cold rim.
    const auto* Key=Box(Mark+FVector(-125,-135,235),Mark+FVector(0,0,135),FLinearColor(1,.93f,.86f),1460,60,60);
    Box(Mark+FVector(35,140,240),Mark+FVector(0,0,150),FLinearColor(.55f,.74f,1),1700,40,120);
    Box(FVector(240,-135,290),FVector(WardrobeSet::Face,-127,150),FLinearColor(1,.86f,.68f),620,30,30);
    // Faint fill of the room, without shadows.
    for (const auto& [At,Tone,Power] : {TTuple<FVector,FLinearColor,float>{FVector(150,-40,12),FLinearColor(.60f,.74f,.95f),90.f},
        TTuple<FVector,FLinearColor,float>{FVector(330,190,60),FLinearColor(.45f,.66f,1),70.f}})
    {
        auto* Fill=NewObject<UPointLightComponent>(this);
        Fill->SetCastShadows(false);
        Fill->SetSourceRadius(60);
        Fill->SetSoftSourceRadius(90);
        Fill->SetSpecularScale(0);
        Set(Fill,At,At+FVector::ForwardVector,Tone,Power,520);
    }
    // About 270 lux of the two lamps reach the photographs. A matte print gives back that light over pi.
    Glow=270.f/UE_PI*Key->ComputeLightBrightness()/(Key->Intensity*10000.f);
    bStale=true;
}

void AShadyportWardrobeSet::Dim()
{
    for (TActorIterator<AActor> It(GetWorld());It;++It)
    {
        if (*It==this) continue;
        It->ForEachComponent<USceneComponent>(false,[this](USceneComponent* Part)
        {
            if (Part->IsVisible() && (Part->IsA<ULightComponentBase>() || Part->IsA<UExponentialHeightFogComponent>() ||
                Part->IsA<USkyAtmosphereComponent>() || Part->IsA<UVolumetricCloudComponent>()))
            {
                Part->SetVisibility(false);
                Dimmed.Add(Part);
            }
        });
    }
}

void AShadyportWardrobeSet::Frame(const FShot& Shot,float Seconds)
{
    const bool bCut=Seconds<=0;
    if (!bCut && Shot.Eye.Equals(To.Eye) && Shot.Aim.Equals(To.Aim) && Shot.Angle==To.Angle) return;
    From=bCut ? Shot : Now;
    To=Shot;
    Travel=bCut ? 1 : 0;
    Length=FMath::Max(.01f,Seconds);
    if (bCut) Now=Shot;
}

void AShadyportWardrobeSet::Light(uint32 Chosen,int32 Hovered,bool bEven)
{
    if (!bGraded || (!bStale && Lit==Chosen && Over==Hovered)) return;
    bStale=false;
    Lit=Chosen;
    Over=Hovered;
    for (int32 I=0;I<Wall.Num();++I)
    {
        const float Part=!Chosen || bEven ? (I==Hovered ? 1.12f : 1.f) : (Chosen>>I)&1 ? 1.12f : I==Hovered ? .85f : .55f;
        if (auto* Picture=Wall[I].Picture.Get())
        {
            const float Power=Glow*Part;
            Picture->SetVectorParameterValue(TEXT("TintColorAndOpacity"),FLinearColor(Power,Power,Power,1));
        }
        if (auto* Paper=Wall[I].Paper.Get()) Paper->SetVectorParameterValue(TEXT("Color"),(WardrobeSet::Paper*Part).CopyWithNewOpacity(1));
    }
    // The paint has to be judged as it is: the palettes always hang in the full light.
    for (const FSheet& Board : Palettes)
    {
        if (auto* Picture=Board.Picture.Get()) Picture->SetVectorParameterValue(TEXT("TintColorAndOpacity"),FLinearColor(Glow,Glow,Glow,1));
        if (auto* Paint=Board.Paint.Get()) Paint->SetVectorParameterValue(TEXT("TintColorAndOpacity"),(Board.Colour*(Glow*1.2f)).CopyWithNewOpacity(1));
    }
}

void AShadyportWardrobeSet::Advance(float Dt,ACameraActor& Lens,const AShadyportMenuScene* Basement,FVector2D Window,double Yaw)
{
    const float Step=FMath::Min(Dt,.1f);
    auto* Cam=Lens.GetCameraComponent();
    if (!Borrowed.IsValid())
    {
        Borrowed=&Lens;
        Before=Cam->PostProcessSettings;
        bBeforeAxis=Cam->bOverrideAspectRatioAxisConstraint;
        BeforeAxis=Cam->AspectRatioAxisConstraint;
    }
    if (!bGraded)
    {
        // The basement may still be loading when the game opens straight in the Wardrobe.
        ELightUnits Units=ELightUnits::Candelas;
        const auto* Grade=Basement ? Basement->Studio(Units) : nullptr;
        Wait+=Step;
        if (Grade) Cam->PostProcessSettings=*Grade;
        // Without the basement the character still needs light.
        if (Grade || Wait>8)
        {
            Lamps(Units);
            bGraded=true;
            Light(0,INDEX_NONE);
        }
    }
    if (bGraded) Clock+=Step;
    Turn=FMath::Lerp(Turn,Yaw,1-FMath::Exp(-14*Step));
    Table->SetRelativeRotation(FRotator(0,Turn,0));
    if (const double Side=Rack->GetRelativeLocation().Y; Side!=Led)
        Rack->SetRelativeLocation(FVector(0,FMath::IsNearlyEqual(Side,Led,.05) ? Led : FMath::Lerp(Side,Led,1-FMath::Exp(-7*Step)),0));

    // Each sheet is slapped on the wall a moment after the one before it.
    if (Pop<2)
    {
        Pop+=Step;
        int32 Order=0;
        for (TArray<FSheet>* List : {&Wall,&Palettes})
            for (const FSheet& Item : *List)
            {
                auto* Hook=Item.Hook.Get();
                if (!Item.bShown || !Hook) continue;
                const float Way=(Pop-.02f*Order++)/.14f;
                if (Way>0 && !Hook->IsVisible())
                {
                    Hook->SetVisibility(true,true);
                    // Without the picture the paper keeps its name.
                    if (auto* Image=Item.Image.Get(); Image && Item.Paper.IsValid()) Image->SetVisibility(Prints.FindRef(Item.File+TEXT(".jpg"))!=nullptr);
                }
                const double Near=Item.Scale*(1+.16*FMath::Square(1-FMath::Clamp(Way,0.f,1.f)));
                Hook->SetRelativeScale3D(FVector(1,Near,Near));
            }
    }

    Travel=FMath::Min(1.f,Travel+Step/Length);
    // Between sections the camera starts and stops slowly. The wheel answers at once.
    const double Way=Length<.5f ? 1-FMath::Pow(1.-Travel,3.) : FMath::InterpEaseInOut(0.,1.,double(Travel),2.2);
    Now.Eye=FMath::Lerp(From.Eye,To.Eye,Way);
    Now.Aim=FMath::Lerp(From.Aim,To.Aim,Way);
    Now.Angle=FMath::Lerp(From.Angle,To.Angle,Way);
    Lens.SetActorLocationAndRotation(Origin+Now.Eye,UKismetMathLibrary::FindLookAtRotation(Now.Eye,Now.Aim));
    // The layout keeps 16:9. A wider window shows more of the wall.
    const double Wide=Window.X>0 && Window.Y>0 ? FMath::Max(1.,Window.X/Window.Y/(16./9.)) : 1.;
    Slope=FMath::Tan(FMath::DegreesToRadians(Now.Angle*.5));
    Cam->bOverrideAspectRatioAxisConstraint=true;
    Cam->SetAspectRatioAxisConstraint(EAspectRatioAxisConstraint::AspectRatio_MaintainXFOV);
    Cam->SetFieldOfView(FMath::RadiansToDegrees(2*FMath::Atan(Slope*Wide)));
    Cam->PostProcessSettings.bOverride_DepthOfFieldFocalDistance=true;
    Cam->PostProcessSettings.bOverride_DepthOfFieldFstop=true;
    Cam->PostProcessSettings.DepthOfFieldFocalDistance=FMath::Max(40.,Mark.X-Now.Eye.X);
    // The names and faces on the wall stay legible behind the character.
    // A longer lens would blur them, so it closes its iris.
    Cam->PostProcessSettings.DepthOfFieldFstop=5.6f*float(FMath::Max(1.,.283/(Slope*Slope)));
}

bool AShadyportWardrobeSet::Project(const FVector& Local,FVector2D& At) const
{
    const FVector Way=FTransform(UKismetMathLibrary::FindLookAtRotation(Now.Eye,Now.Aim),Now.Eye).InverseTransformPositionNoScale(Local);
    if (Way.X<1) return false;
    At=FVector2D(640+640*Way.Y/Way.X/Slope,360-640*Way.Z/Way.X/Slope);
    return true;
}

bool AShadyportWardrobeSet::Edges(const FSheet& Item,FVector2D (&At)[4]) const
{
    if (!Item.bShown) return false;
    const FVector Side=Item.Right*(Item.Size.X*.5*Item.Scale),Top=Item.Up*(Item.Size.Y*.5*Item.Scale);
    return Project(Item.At-Side+Top,At[0]) && Project(Item.At+Side+Top,At[1]) && Project(Item.At+Side-Top,At[2]) && Project(Item.At-Side-Top,At[3]);
}

bool AShadyportWardrobeSet::Corners(int32 Photo,FVector2D (&At)[4]) const
{
    return Wall.IsValidIndex(Photo) && Edges(Wall[Photo],At);
}

bool AShadyportWardrobeSet::Spot(int32 Board,FVector2D Local,FVector2D& At) const
{
    if (!Palettes.IsValidIndex(Board) || !Palettes[Board].bShown) return false;
    const FSheet& Item=Palettes[Board];
    return Project(Item.At+Item.Right*((Local.X-Item.Size.X*.5)*Item.Scale)+Item.Up*((Item.Size.Y*.5-Local.Y)*Item.Scale),At);
}

int32 AShadyportWardrobeSet::PhotoAt(FVector2D At) const
{
    // The last ones lie over the first where two corners meet.
    for (int32 I=Photos-1;I>=0;--I)
    {
        FVector2D C[4];
        if (!Corners(I,C)) continue;
        bool bIn=true;
        for (int32 K=0;K<4 && bIn;++K) bIn=FVector2D::CrossProduct(C[(K+1)%4]-C[K],At-C[K])>=0;
        if (bIn) return I;
    }
    return INDEX_NONE;
}
