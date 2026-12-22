#include "ShadyportContact.h"
#include "ShadyportBulletMarks.h"
#include "ShadyportPitting.h"
#include "Algo/Count.h"
#include "ShadyportCar.h"
#include "ShadyportScenery.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture2D.h"

namespace ShadyportContact
{
    namespace
    {
        uint8 Finish(const UPrimitiveComponent* Mesh,bool AudioDetail)
        {
            const auto* Mat=Mesh ? Mesh->GetMaterial(0) : nullptr;
            const FName Key=Mat ? Mat->GetFName() : NAME_None;
            if (Key=="M_steel" || Key=="M_garage") return Metal;
            if (Key=="M_glass" || Key=="M_pane") return Glass;
            if (Key=="M_timber" || Key=="M_bark") return Wood;
            if (!AudioDetail || Key=="M_paving" || Key=="M_stone" || Key=="M_rock" || Key=="M_granite") return Stone;
            if (Key=="M_brick") return Brick;
            return Unmapped;
        }

        AShadyportContactFX* Pool(UWorld* World,bool Create=true)
        {
            if (!World || !FApp::CanEverRender() || World->GetNetMode()==NM_DedicatedServer) return nullptr;
            TActorIterator<AShadyportContactFX> It(World);
            if (It) return *It;
            return Create ? World->SpawnActor<AShadyportContactFX>() : nullptr;
        }
    }

    uint8 Surface(const FHitResult& Hit,bool AudioDetail)
    {
        const auto* Actor=Hit.GetActor();
        if (Actor)
        {
            if (Actor->ActorHasTag("Metal") || Actor->IsA<AShadyportCar>()) return Metal;
            if (Actor->ActorHasTag("Glass")) return Glass;
            if (Actor->ActorHasTag("Wood")) return Wood;
            if (AudioDetail && Actor->ActorHasTag("Brick")) return Brick;
            if (AudioDetail && Actor->ActorHasTag("Stone")) return Stone;
        }
        return Finish(Hit.GetComponent(),AudioDetail);
    }

    void Dress(UWorld* World,FHitResult& Hit,uint8& Kind,bool AudioDetail)
    {
        // The clay façades are non-blocking HISM batches. Only query the last
        // short stretch against their local boxes, never the entire avenue.
        if (!Hit.GetActor()) return;
        const bool Block=Hit.GetActor()->ActorHasTag("ShadyportBlockScene");
        if (!Block && !Hit.GetActor()->ActorHasTag("ShadyportGenerated")) return;
        const FVector End=Hit.ImpactPoint;
        const FVector Start=End+(Hit.TraceStart-End).GetClampedToMaxSize(145.);
        const FBox Search=FBox(Start.ComponentMin(End),Start.ComponentMax(End)).ExpandBy(1.);
        float First=1.f;
        auto Test=[&](const UInstancedStaticMeshComponent* Pieces)
        {
            if (!Pieces || !Pieces->GetStaticMesh() || (!Block && !Pieces->Bounds.GetBox().Intersect(Search))) return;
            const FName Shape=Pieces->GetStaticMesh()->GetFName();
            if (Shape=="SM_Pebble" || Shape=="SM_Reed") return;
            const FBox Box=Pieces->GetStaticMesh()->GetBoundingBox();
            const bool Window=Shape=="SM_Street_Window0" || Shape=="SM_Street_Window1" || Shape=="SM_Street_Window2" ||
                              Shape=="SM_Street_Window3" || Shape=="SM_Street_Window4";
            const bool Door=Shape=="SM_Street_Door0" || Shape=="SM_Street_Door1" || Shape=="SM_Street_Door2";
            for (int32 I:Pieces->GetInstancesOverlappingBox(Search,true))
            {
                FTransform Pose;
                if (!Pieces->GetInstanceTransform(I,Pose,true)) continue;
                const FVector A=Pose.InverseTransformPosition(Start),B=Pose.InverseTransformPosition(End);
                auto Face=[&](const FBox& Bounds,uint8 Material)
                {
                    FVector Local,Axis;
                    float T;
                    if (!FMath::LineExtentBoxIntersection(Bounds,A,B,FVector::ZeroVector,Local,Axis,T) || T<=0 || T>=First) return;
                    const FVector Normal=Pose.TransformVectorNoScale(Axis);
                    if (Normal.Dot(Start-End)<=0) return;
                    First=T;
                    Hit.ImpactPoint=Pose.TransformPosition(Local);
                    Hit.ImpactNormal=Normal;
                    Kind=Material;
                };
                // Foz street kits share one palette material. The local +Y faces
                // below follow the pane, bars and shutter in Tools/foz_parts.py.
                if (Window)
                {
                    Face(FBox(FVector(-74,8.35,0),FVector(74,8.5,191)),Stone);
                    Face(FBox(FVector(-62.5,14.6,10),FVector(62.5,14.75,179)),Glass);
                    Face(FBox(FVector(-3.25,18.65,10),FVector(3.25,18.8,179)),Wood);
                    Face(FBox(FVector(-64,18.85,132),FVector(64,19,140)),Wood);
                    Face(FBox(FVector(-82,-4,-6),FVector(82,31,6)),Stone);
                    if (Shape=="SM_Street_Window3")
                        Face(FBox(FVector(-64,26.85,10),FVector(64,27,180)),Wood);
                    else if (Shape=="SM_Street_Window0" || Shape=="SM_Street_Window2")
                        for (double Side:{-1.,1.})
                            Face(FBox(FVector(Side*89.-23.,11.,11.),FVector(Side*89.+23.,45.,177.)),Wood);
                }
                else if (Door)
                {
                    Face(FBox(FVector(-82,11.35,0),FVector(82,11.5,277)),Stone);
                    Face(FBox(FVector(-69.5,20.45,0),FVector(69.5,20.6,261)),Wood);
                    Face(FBox(FVector(-56.5,24.35,203),FVector(56.5,24.5,242)),Glass);
                    Face(FBox(FVector(41,19.5,100),FVector(51,32.5,116)),Metal);
                    Face(FBox(FVector(-91.5,-14,272),FVector(91.5,50,286)),Stone);
                }
                else Face(Box,Finish(Pieces,AudioDetail));
            }
        };
        if (Block)
        {
            TInlineComponentArray<UInstancedStaticMeshComponent*> Decoration(Hit.GetActor());
            for (const auto* Batch:Decoration) Test(Batch);
        }
        else
            for (TActorIterator<AShadyportScenery> It(World);It;++It)
                if (!It->IsHidden()) Test(It->Pieces.Get());
    }

    void Prepare(UWorld* World) { Pool(World); }
    void Clear(UWorld* World) { if (auto* Fx=Pool(World,false)) Fx->ResetPool(); }
    void ShowCar(UWorld* World,const FVector& Point,const FVector& Normal,uint8 Kind,float Strength)
    {
        if (auto* Fx=Pool(World)) Fx->PlayContact(Point,Normal,Kind,Kind==Glass,FMath::Clamp(Strength,0.f,1.f));
    }
    void BurstTyre(UWorld* World,const FVector& Hub,const FVector& Side,const FVector& Velocity,float Radius)
    {
        if (auto* Fx=Pool(World)) Fx->PlayBurst(Hub,Side,Velocity,Radius);
    }
    void DragTyre(UWorld* World,const FVector& Ground,const FVector& Side,const FVector& Velocity)
    {
        if (auto* Fx=Pool(World)) Fx->PlayDrag(Ground,Side,Velocity);
    }
    void Show(UWorld* World,const FVector& Point,const FVector& Normal,uint8 Kind)
    {
        if (auto* Fx=Pool(World)) Fx->PlayContact(Point,Normal,Kind,false);
    }
    bool Keeps(const AActor* Actor)
    {
        return Actor && (Actor->ActorHasTag("ShadyportGenerated") || Actor->ActorHasTag("ShadyportBlockScene"));
    }
    void ShatterGlass(UWorld* World,const FVector& Point,const FVector& Normal,float Strength,const FVector& Carry)
    {
        if (auto* Fx=Pool(World)) Fx->PlayShatter(Point,Normal,FMath::Clamp(Strength,0.f,1.f),Carry);
    }
}

namespace
{
    struct FFinishStyle
    {
        const TCHAR* Chip;
        const TCHAR* Edge;
        const TCHAR* Core;
        FVector Dimensions;
        FVector2D Print;
        float Speed;
        float Life;
        int32 Count;
    };
    constexpr int32 MaxMarks=24,MaxChips=64,MaxTyrePieces=96,MaxGlassPieces=160;
    const FFinishStyle Finishes[]={
        {TEXT("biscuit"),TEXT("sand"),TEXT("shale"),{5.8,4.1,3.8},{13,11},216,.36f,10},
        {TEXT("light"),TEXT("sky"),TEXT("ink"),{16,1.3,1.3},{16,5.3},510,.24f,13},
        {TEXT("sky"),TEXT("cloud"),TEXT("wave"),{8.8,3.6,.9},{12,12},336,.39f,11},
        {TEXT("oat"),TEXT("bark"),TEXT("sand"),{10.8,2.4,1.3},{6,20},268,.34f,9}
    };
    static_assert(UE_ARRAY_COUNT(Finishes)==ShadyportContact::Count);
}

AShadyportContactFX::AShadyportContactFX()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    SetActorEnableCollision(false);
}

void AShadyportContactFX::BeginPlay()
{
    Super::BeginPlay();
    auto* Bevel=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Art/Clay/SM_Bevel"));
    auto* Soap=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Art/Clay/SM_Soap"));
    for (const auto& Style:Finishes)
        for (const TCHAR* Key:{Style.Chip,Style.Edge,Style.Core})
        {
            const TCHAR* Folder=FCString::Strcmp(Key,TEXT("light"))==0 ? TEXT("Palette") : TEXT("Clay");
            Paint.Add(LoadObject<UMaterialInterface>(nullptr,
                *FString::Printf(TEXT("/Game/Shadyport/Art/%s/M_%s"),Folder,Key)));
        }
    Flight.SetNum(MaxChips);
    Prints.SetNum(MaxMarks);
    for (int32 I=0;I<MaxChips;++I) Chips.Add(MakePiece(Bevel));
    for (int32 I=0;I<MaxMarks*2;++I) Marks.Add(MakePiece(Soap));
}

UStaticMeshComponent* AShadyportContactFX::MakePiece(UStaticMesh* Mesh)
{
    auto* Piece=NewObject<UStaticMeshComponent>(this);
    Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Piece->SetCanEverAffectNavigation(false);
    Piece->SetCastShadow(false);
    Piece->SetStaticMesh(Mesh);
    Piece->SetVisibility(false);
    Piece->RegisterComponent();
    return Piece;
}

namespace
{
    enum ETyreColour : int32 { Rubber, Dust, Spark, Ember };
}

void AShadyportContactFX::PrepareTyres()
{
    if (!TyrePaint.IsEmpty()) return;
    for (const TCHAR* Path:{TEXT("/Game/Shadyport/Art/Palette/M_rubber"),TEXT("/Game/Shadyport/Art/Clay/M_sand"),
                            TEXT("/Game/Shadyport/Art/Palette/M_light"),TEXT("/Game/Shadyport/Art/Palette/M_amber")})
        TyrePaint.Add(LoadObject<UMaterialInterface>(nullptr,Path));
    for (int32 I=0;I<MaxTyrePieces;++I) Chips.Add(MakePiece(Chips[0]->GetStaticMesh()));
    Flight.SetNum(MaxChips+MaxTyrePieces);
}

void AShadyportContactFX::Fling(int32 Colour,const FChip& Piece)
{
    const int32 Slot=MaxChips+NextTyre;
    NextTyre=(NextTyre+1)%MaxTyrePieces;
    Flight[Slot]=Piece;
    // Dust uses the rounded clay of the impact prints.
    Chips[Slot]->SetStaticMesh(Colour==Dust ? Marks[1]->GetStaticMesh() : Chips[0]->GetStaticMesh());
    Chips[Slot]->SetMaterial(0,TyrePaint[Colour]);
    SetActorTickEnabled(true);
}

void AShadyportContactFX::PlayBurst(const FVector& Hub,const FVector& Side,const FVector& Velocity,float Radius)
{
    if (Chips.IsEmpty()) return;
    PrepareTyres();
    FRandomStream Dice(int32(Hub.X)+int32(Hub.Y)*31+NextTyre);
    const float Floor=float(Hub.Z)-Radius+1.5f;
    const FVector Ahead=FVector::CrossProduct(Side,FVector::UpVector);
    constexpr int32 Strips=22;
    for (int32 I=0;I<Strips;++I)
    {
        // Pieces leave the tread all around the wheel and carry part of the car's speed.
        const float Turn=2.f*PI*(I+Dice.FRand())/Strips;
        const FVector Out=Ahead*FMath::Cos(Turn)+FVector(0,0,FMath::Sin(Turn));
        const FVector Origin=Hub+Out*Radius*.8f+Side*Dice.FRandRange(2.f,12.f);
        const FVector Kick=Out*Dice.FRandRange(110.f,290.f)+Side*Dice.FRandRange(90.f,240.f)+FVector(0,0,Dice.FRandRange(60.f,230.f));
        const float Scale=Radius/39.f*Dice.FRandRange(.7f,1.2f);
        Fling(Rubber,{Origin,Kick+Velocity*Dice.FRandRange(.25f,.6f),FVector(17.,6.5,1.8)*Scale,
            0,float(Dice.FRandRange(.7f,1.5f)),float(Dice.FRandRange(-620.f,620.f)),false,Floor});
    }
    // The air leaves low and outwards, taking the dust of the road with it.
    for (int32 I=0;I<12;++I)
    {
        const FVector Out=(Side*Dice.FRandRange(.5f,1.f)+Ahead*Dice.FRandRange(-1.f,1.f)+FVector(0,0,Dice.FRandRange(.05f,.45f))).GetSafeNormal();
        Fling(Dust,{Hub+Side*10.f-FVector(0,0,Radius*.75f),Out*Dice.FRandRange(150.f,330.f)+Velocity*.3f,
            FVector(1.,1.,.8)*Dice.FRandRange(8.f,19.f),0,float(Dice.FRandRange(.35f,.6f)),float(Dice.FRandRange(-120.f,120.f)),false,Floor});
    }
}

void AShadyportContactFX::PlayDrag(const FVector& Ground,const FVector& Side,const FVector& Velocity)
{
    if (Chips.IsEmpty()) return;
    PrepareTyres();
    FRandomStream Dice(int32(Ground.X)+int32(Ground.Y)*31+NextTyre);
    const float Pace=float(Velocity.Size());
    // Pieces keep part of the speed of the car, so they trail it instead of vanishing behind.
    const FVector Spread(Dice.FRandRange(-1.f,1.f),Dice.FRandRange(-1.f,1.f),0);
    Fling(Dice.FRand()<.6f ? Ember : Spark,{Ground+FVector(0,0,2)+Spread*5.f,
            Velocity*Dice.FRandRange(.35f,.8f)+Side*Dice.FRandRange(30.f,230.f)+Spread*60.f+FVector(0,0,Dice.FRandRange(60.f,150.f)+Pace*.06f),
            FVector(Dice.FRandRange(10.f,24.f),1.5,1.5),0,float(Dice.FRandRange(.22f,.48f)),0,true,float(Ground.Z)});
}

namespace
{
    // Shared by every world; the pieces that wear them keep the materials alive.
    TWeakObjectPtr<UMaterialInterface> GlassPaint[3];
    int32 NextGlass=0;
}

bool AShadyportContactFX::PrepareGlass()
{
    PrepareTyres();
    if (Flight.Num()<MaxChips+MaxTyrePieces+MaxGlassPieces)
    {
        for (int32 I=0;I<MaxGlassPieces;++I) Chips.Add(MakePiece(Chips[0]->GetStaticMesh()));
        Flight.SetNum(MaxChips+MaxTyrePieces+MaxGlassPieces);
    }
    if (GlassPaint[0].IsValid() && GlassPaint[1].IsValid() && GlassPaint[2].IsValid()) return true;
    auto* Pass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent"));
    auto* White=LoadObject<UTexture2D>(nullptr,TEXT("/Engine/EngineResources/WhiteSquareTexture"));
    if (!Pass || !White) return false;
    // Pale pane, bright glint, and the matte sky clay of the impact chips.
    const FLinearColor Tints[]={FLinearColor(.55f,.74f,.84f,.5f),FLinearColor(.88f,.96f,1.f,.86f)};
    for (int32 I=0;I<2;++I)
    {
        auto* Shard=UMaterialInstanceDynamic::Create(Pass,GetTransientPackage());
        Shard->SetTextureParameterValue(TEXT("SlateUI"),White);
        Shard->SetVectorParameterValue(TEXT("BackColor"),FLinearColor::Transparent);
        Shard->SetVectorParameterValue(TEXT("TintColorAndOpacity"),Tints[I]);
        GlassPaint[I]=Shard;
    }
    GlassPaint[2]=Paint.IsValidIndex(ShadyportContact::Glass*3) ? Paint[ShadyportContact::Glass*3].Get() : GlassPaint[0].Get();
    return true;
}

void AShadyportContactFX::PlayShatter(const FVector& Point,const FVector& Normal,float Strength,const FVector& Carry)
{
    if (Chips.IsEmpty() || !PrepareGlass()) return;
    const FVector Face=Normal.GetSafeNormal();
    if (Face.IsZero()) return;
    FRandomStream Dice(int32(Point.X)*7+int32(Point.Y)*31+int32(Point.Z)*127+NextGlass);
    // Splinters settle on the scenery below, never on a car that may drive away.
    float Floor=float(Point.Z)-260.f;
    FHitResult Ground;
    if (GetWorld()->LineTraceSingleByObjectType(Ground,Point,Point-FVector(0,0,900),
            FCollisionObjectQueryParams(ECC_WorldStatic)))
        Floor=float(Ground.ImpactPoint.Z)+.4f;
    const int32 Pieces=FMath::RoundToInt(12.f+44.f*Strength);
    for (int32 N=0;N<Pieces;++N)
    {
        const int32 Slot=MaxChips+MaxTyrePieces+NextGlass;
        NextGlass=(NextGlass+1)%MaxGlassPieces;
        const FVector Tangent=FVector::VectorPlaneProject(Dice.VRand(),Face).GetSafeNormal();
        // Most leave towards the blow, some fall through the pane.
        const double Through=Dice.FRand()<.3f ? -Dice.FRandRange(.2f,.7f) : Dice.FRandRange(.25f,1.1f);
        const FVector Out=(Face*Through+Tangent*Dice.FRandRange(.25f,1.f)+FVector(0,0,Dice.FRandRange(.05f,.55f))).GetSafeNormal();
        const float Speed=Dice.FRandRange(90.f,330.f)*(.65f+.75f*Strength);
        const float Grain=Dice.FRand()<.22f ? Dice.FRandRange(1.f,1.6f) : Dice.FRandRange(.45f,1.f);
        FChip Piece;
        Piece.Origin=Point+Face*1.5+Tangent*Dice.FRandRange(0.f,6.f+10.f*Strength);
        Piece.Velocity=Out*Speed+Carry*Dice.FRandRange(.4f,.85f);
        Piece.Size=FVector(Dice.FRandRange(2.4f,5.2f),Dice.FRandRange(1.2f,3.1f),.32)*Grain;
        Piece.Life=Dice.FRandRange(.75f,1.45f);
        Piece.Spin=Dice.FRandRange(-760.f,760.f);
        Piece.Floor=Floor;
        Flight[Slot]=Piece;
        const float Pick=Dice.FRand();
        Chips[Slot]->SetMaterial(0,GlassPaint[Pick<.55f ? 0 : Pick<.82f ? 1 : 2].Get());
    }
    SetActorTickEnabled(true);
}

void AShadyportContactFX::ResetPool()
{
    for (auto& State:Flight) State.Life=0;
    for (auto& State:Prints) State.Left=0;
    for (auto& Mesh:Chips) Mesh->SetVisibility(false);
    for (auto& Mesh:Marks) Mesh->SetVisibility(false);
    NextChip=NextPrint=0;
    ShadyportBulletMarks::Clear(GetWorld());
    SetActorTickEnabled(false);
}

void AShadyportContactFX::PlayContact(FVector Point,FVector Normal,uint8 Kind,bool Fixed,float CarStrength)
{
    if (Kind>=ShadyportContact::Count || Chips.IsEmpty() || !Normal.Normalize()) return;
    const auto& Style=Finishes[Kind];
    const bool Car=CarStrength>=0;
    const float Scale=Car ? .85f+CarStrength*1.35f : 1.f;
    FRandomStream Dice(int32(Point.X)+int32(Point.Y)*31+int32(Point.Z)*127+NextChip);
#if !UE_BUILD_SHIPPING
    LastPoint=Point;
    LastKind=Kind;
#endif
    // The star a car leaves on glass. Shots leave their own marks in ShadyportBulletMarks.
    if (Fixed)
    {
        const int32 Slot=NextPrint;
        NextPrint=(NextPrint+1)%MaxMarks;
        const double Roll=(Kind==ShadyportContact::Glass ? 45. : 0.)+Dice.FRandRange(-17.f,17.f);
        const FQuat Frame=FRotationMatrix::MakeFromX(Normal).ToQuat();
        const FVector Size=FVector(.42,Style.Print.X,Style.Print.Y)*Dice.FRandRange(.88f,1.12f);
        auto& Print=Prints[Slot];
        const bool Glazed=Kind==ShadyportContact::Glass;
        const double CrackSize=Car ? 1.8+CarStrength*1.45 : 1.;
        auto* Outer=Marks[Slot*2].Get();
        auto* Crack=Glazed ? FShadyportPitting::CrackMesh() : nullptr;
        Outer->SetStaticMesh(Crack ? Crack : Marks[Slot*2+1]->GetStaticMesh().Get());
        Outer->EmptyOverrideMaterials();
        Print={Size*.01,Size*FVector(.01,.0064,.0056),5.f};
        for (int32 I=0;I<2;++I)
        {
            auto* Mesh=Marks[Slot*2+I].Get();
            if (Crack && !I)
            {
                const auto Aligned=FRotationMatrix::MakeFromZ(Normal).ToQuat();
                Print.Outer=FVector(CrackSize);
                Mesh->SetWorldTransform(FTransform(Aligned*FQuat(FVector::UpVector,FMath::DegreesToRadians(Roll)),
                    Point+Normal*.23,Print.Outer));
                Mesh->SetVisibility(true);
                Print.Inner=FVector(.003,.017,.017)*CrackSize;
                continue;
            }
            Mesh->SetMaterial(0,Paint[Kind*3+1+I]);
            Mesh->SetWorldTransform(FTransform(Frame*FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Roll+I*12.)),
                Point+Normal*(.28+I*.29+Slot*.006),I ? Print.Inner : Print.Outer));
            Mesh->SetVisibility(true);
        }
    }
    const int32 Pieces=FMath::RoundToInt(Style.Count*Scale);
    for (int32 N=0;N<Pieces;++N)
    {
        const int32 Slot=NextChip;
        NextChip=(NextChip+1)%MaxChips;
        const FVector Tangent=FVector::VectorPlaneProject(Dice.VRand(),Normal);
        // The bumper makes a broader contact patch than a single point on a panel.
        const FVector Across=FVector::CrossProduct(Normal,FVector::UpVector);
        const FVector Spread=Car ? Across*Dice.FRandRange(-32.f,32.f)*CarStrength : FVector::ZeroVector;
        const FVector Out=(Tangent+Normal*Dice.FRandRange(.23f,.84f)+FVector(0,0,Car ? .62 : .32)).GetSafeNormal();
        const float Speed=Style.Speed*Dice.FRandRange(.53f,1.16f)*Scale;
        const float Life=Style.Life*Dice.FRandRange(.8f,1.2f);
        Flight[Slot]={Point+Normal*3+Spread,Out*Speed,Style.Dimensions*(Scale*Dice.FRandRange(.67f,1.2f)),
            0,Life,float(Dice.FRandRange(-380.f,380.f)),Kind==ShadyportContact::Metal};
        Chips[Slot]->SetMaterial(0,Paint[Kind*3+(Car ? N%3 : (N%3==2 ? 1 : 0))]);
    }
    // Every blow on glass throws splinters, not only the one that breaks the pane.
    if (Kind==ShadyportContact::Glass) PlayShatter(Point,Normal,Car ? CarStrength : .35f);
    SetActorTickEnabled(true);
}

void AShadyportContactFX::Tick(float Dt)
{
    Super::Tick(Dt);
    bool Active=false;
    for (int32 I=0;I<Flight.Num();++I)
    {
        auto& C=Flight[I];
        if (C.Life<=0) continue;
        auto* Mesh=Chips[I].Get();
        const float T=C.Age;
        if (T>=C.Life) { Mesh->SetVisibility(false); C.Life=0; continue; }
        const FVector V=C.Velocity-FVector(0,0,980*T);
        FRotator R=V.Rotation();
        if (!C.Streak) R+=FRotator(C.Spin*T,0,C.Spin*T*2);
        FVector At=C.Origin+C.Velocity*T-FVector(0,0,490*T*T);
        if (At.Z<C.Floor)
        {
            // Come to rest where the piece met the ground.
            const double Fall=(C.Velocity.Z+FMath::Sqrt(FMath::Max(0.,C.Velocity.Z*C.Velocity.Z+1960.*(C.Origin.Z-C.Floor))))/980.;
            At=C.Origin+C.Velocity*Fall;
            At.Z=C.Floor;
            R=FRotator(0,C.Spin*float(Fall)*2.f,0);
        }
        Mesh->SetWorldTransform(FTransform(R,At,
            C.Size*(.01*FMath::Square(1-FMath::Square(T/C.Life)))));
        if (!Mesh->IsVisible()) Mesh->SetVisibility(true);
        C.Age+=FMath::Min(Dt,.065f);
        Active=true;
    }
    for (int32 I=0;I<Prints.Num();++I)
    {
        auto& Print=Prints[I];
        if (Print.Left<=0) continue;
        Print.Left-=Dt;
        if (Print.Left<=0)
        {
            Marks[I*2]->SetVisibility(false);
            Marks[I*2+1]->SetVisibility(false);
            continue;
        }
        if (Print.Left<.55f)
        {
            const FVector Shrink(1,Print.Left/.55f,Print.Left/.55f);
            Marks[I*2]->SetWorldScale3D(Print.Outer*Shrink);
            Marks[I*2+1]->SetWorldScale3D(Print.Inner*Shrink);
        }
        Active=true;
    }
    if (!Active) SetActorTickEnabled(false);
}

#if !UE_BUILD_SHIPPING
int32 AShadyportContactFX::MarkCount() const
{
    return Algo::CountIf(Prints,[](const FMark& M){return M.Left>0;})+ShadyportBulletMarks::Count(GetWorld());
}
int32 AShadyportContactFX::ChipCount() const { return Algo::CountIf(Flight,[](const FChip& C){return C.Life>0;}); }
#endif
