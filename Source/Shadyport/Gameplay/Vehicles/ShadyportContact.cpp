#include "ShadyportContact.h"
#include "ShadyportPitting.h"
#include "Algo/Count.h"
#include "ShadyportCar.h"
#include "ShadyportGame.h"
#include "ShadyportScenery.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"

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
            if (Actor->ActorHasTag("Metal") || Actor->IsA<AShadyportPlate>() || Actor->IsA<AShadyportCar>()) return Metal;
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
            const bool Window=Shape=="SM_Rua_Janela0" || Shape=="SM_Rua_Janela1" || Shape=="SM_Rua_Janela2" ||
                              Shape=="SM_Rua_Janela3" || Shape=="SM_Rua_Janela4";
            const bool Door=Shape=="SM_Rua_Porta0" || Shape=="SM_Rua_Porta1" || Shape=="SM_Rua_Porta2";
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
                // below follow the pane, bars and shutter in Tools/foz_pecas.py.
                if (Window)
                {
                    Face(FBox(FVector(-74,8.35,0),FVector(74,8.5,191)),Stone);
                    Face(FBox(FVector(-62.5,14.6,10),FVector(62.5,14.75,179)),Glass);
                    Face(FBox(FVector(-3.25,18.65,10),FVector(3.25,18.8,179)),Wood);
                    Face(FBox(FVector(-64,18.85,132),FVector(64,19,140)),Wood);
                    Face(FBox(FVector(-82,-4,-6),FVector(82,31,6)),Stone);
                    if (Shape=="SM_Rua_Janela3")
                        Face(FBox(FVector(-64,26.85,10),FVector(64,27,180)),Wood);
                    else if (Shape=="SM_Rua_Janela0" || Shape=="SM_Rua_Janela2")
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
    void Show(UWorld* World,const FVector& Point,const FVector& Normal,uint8 Kind,bool Fixed)
    {
        if (auto* Fx=Pool(World)) Fx->PlayContact(Point,Normal,Kind,Fixed);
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
    constexpr int32 MaxMarks=24,MaxChips=64;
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
    auto* Bevel=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Art/Barro/SM_Bevel"));
    auto* Soap=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Art/Barro/SM_Soap"));
    for (const auto& Style:Finishes)
        for (const TCHAR* Key:{Style.Chip,Style.Edge,Style.Core})
        {
            const TCHAR* Folder=FCString::Strcmp(Key,TEXT("light"))==0 ? TEXT("Palette") : TEXT("Barro");
            Paint.Add(LoadObject<UMaterialInterface>(nullptr,
                *FString::Printf(TEXT("/Game/Shadyport/Art/%s/M_%s"),Folder,Key)));
        }
    auto Make=[this](UStaticMesh* Mesh)
    {
        auto* Piece=NewObject<UStaticMeshComponent>(this);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetCanEverAffectNavigation(false);
        Piece->SetCastShadow(false);
        Piece->SetStaticMesh(Mesh);
        Piece->SetVisibility(false);
        Piece->RegisterComponent();
        return Piece;
    };
    Flight.SetNum(MaxChips);
    Prints.SetNum(MaxMarks);
    for (int32 I=0;I<MaxChips;++I) Chips.Add(Make(Bevel));
    for (int32 I=0;I<MaxMarks*2;++I) Marks.Add(Make(Soap));
}

void AShadyportContactFX::ResetPool()
{
    for (auto& State:Flight) State.Life=0;
    for (auto& State:Prints) State.Left=0;
    for (auto& Mesh:Chips) Mesh->SetVisibility(false);
    for (auto& Mesh:Marks) Mesh->SetVisibility(false);
    NextChip=NextPrint=0;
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
    // A small irregular two-tone impression on immobile faces only.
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
        Mesh->SetWorldTransform(FTransform(R,C.Origin+C.Velocity*T-FVector(0,0,490*T*T),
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
int32 AShadyportContactFX::MarkCount() const { return Algo::CountIf(Prints,[](const FMark& M){return M.Left>0;}); }
int32 AShadyportContactFX::ChipCount() const { return Algo::CountIf(Flight,[](const FChip& C){return C.Life>0;}); }
#endif
