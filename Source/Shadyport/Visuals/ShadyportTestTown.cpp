#include "ShadyportTestTown.h"
#include "ShadyportAlpha.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "ShadyportText.h"
#include "ShadyportShipyard.h"

namespace ShadyportTestTownParts
{
    constexpr double Wall=20;

    // Size in cm for a block, scale for a facade module.
    struct FPart
    {
        const TCHAR* Type;
        int32 Shape;
        const TCHAR* Finish;
        bool bSolid;
        FVector At,Size;
        FRotator Angle;
    };
    TConstArrayView<FPart> Blocks()
    {
        static const FPart List[]={
#define CITY_BOX(Type,Shape,Finish,Solid,X,Y,Z,W,D,H,Yaw,Pitch,Roll) {TEXT(#Type),Shape,TEXT(#Finish),Solid!=0,FVector(X,Y,Z),FVector(W,D,H),FRotator(Pitch,Yaw,Roll)},
#include "ShadyportTestTownBuildings.inl"
        };
        return List;
    }
    TConstArrayView<FPart> Modules()
    {
        static const FPart List[]={
#define CITY_KIT(Type,Module,X,Y,Z,W,D,H,Yaw) {TEXT(#Type),0,TEXT(#Module),false,FVector(X,Y,Z),FVector(W,D,H),FRotator(0,Yaw,0)},
#include "ShadyportTestTownBuildings.inl"
        };
        return List;
    }

    struct FBuilder
    {
        AActor& Owner;
        UStaticMesh* Cube;
        TMap<FName,UInstancedStaticMeshComponent*> Solids,Paints;
        TMap<FName,UInstancedStaticMeshComponent*> Props;
        // Modelled buildings, one batch per type. Null while the type has not been imported.
        TMap<FName,UInstancedStaticMeshComponent*> Models;
        // Blocks and facade modules of the city buildings, by district so the engine hides what is out of view.
        TMap<FString,UInstancedStaticMeshComponent*> City;

        // The town uses the finishes of the city maps. Only what the cities lack comes from the palette.
        // Looked up once per colour and use: hundreds of blocks share a handful of materials.
        TMap<FString,FString> Painted;
        const FString& Paint(const FString& Finish,bool bSloped=false,bool bRound=false)
        {
            FString& Path=Painted.FindOrAdd(FString::Printf(TEXT("%s%d%d"),*Finish,bSloped,bRound));
            if (Path.IsEmpty()) Path=FindPaint(Finish,bSloped,bRound);
            return Path;
        }
        static FString FindPaint(const FString& Finish,bool bSloped,bool bRound)
        {
            static const TMap<FString,FString> City={
                {TEXT("paving"),TEXT("biscuit")},{TEXT("road"),TEXT("shale")},{TEXT("foam"),TEXT("cloud")},
                {TEXT("brick"),TEXT("shade")},{TEXT("roof"),TEXT("tile")},{TEXT("red"),TEXT("salmon")},
                {TEXT("ochre"),TEXT("sand")},{TEXT("timber"),TEXT("bark")},{TEXT("slate"),TEXT("garage")}};
            // Textured version of the same colour, once Tools/import_town_surfaces.py has brought it into Unreal.
            const TCHAR* Kind=bSloped ? TEXT("Roof") : Finish==TEXT("road") ? TEXT("Asphalt") : Finish==TEXT("paving") ? TEXT("Paving") :
                Finish==TEXT("brick") ? TEXT("Brick") : TEXT("Wall");
            const auto* Known=City.Find(Finish);
            const FString Colour=Known ? *Known : Finish;
            const FString Rich=FString::Printf(TEXT("/Game/Shadyport/Art/Town/MI_Town_%s_%s"),Kind,*Colour);
            // The textures are laid flat on each face, so round pieces keep the plain colour.
            if (!bRound && FPackageName::DoesPackageExist(Rich)) return Rich+TEXT(".")+FPackageName::GetShortName(Rich);
            const TCHAR* Folder=Colour==TEXT("floor") || Colour==TEXT("steel") ? TEXT("Palette") : TEXT("Clay");
            return FString::Printf(TEXT("/Game/Shadyport/Art/%s/M_%s.M_%s"),Folder,*Colour,*Colour);
        }
        UInstancedStaticMeshComponent* Batch(UStaticMesh* Mesh,const TCHAR* Finish,bool bSolid)
        {
            auto* Parts=NewObject<UInstancedStaticMeshComponent>(&Owner);
            // Static: a movable base would make clients send positions relative to an actor the server cannot name.
            Parts->SetMobility(EComponentMobility::Static);
            Parts->SetupAttachment(Owner.GetRootComponent());
            Parts->SetStaticMesh(Mesh);
            if (Finish)
                if (auto* Material=LoadObject<UMaterialInterface>(nullptr,*Paint(Finish)))
                    Parts->SetMaterial(0,Material);
            Parts->SetCollisionProfileName(bSolid ? TEXT("BlockAll") : TEXT("NoCollision"));
            Parts->SetGenerateOverlapEvents(false);
            Parts->SetCanEverAffectNavigation(false);
            Parts->SetCastShadow(bSolid);
            Parts->RegisterComponent();
            return Parts;
        }
        void Box(FVector Center,FVector Size,const TCHAR* Finish,bool bSolid=true,double Yaw=0)
        {
            auto*& Parts=(bSolid ? Solids : Paints).FindOrAdd(FName(Finish));
            if (!Parts) Parts=Batch(Cube,Finish,bSolid);
            Parts->AddInstance(FTransform(FRotator(0,Yaw,0),Center,Size/100.));
        }
        // Lines over streets over paving, half a centimetre apart, so they never flicker.
        void Ground(double X,double Y,double W,double D,const TCHAR* Finish)
        {
            const FStringView Name(Finish);
            Box({X,Y,Name==TEXTVIEW("foam") ? 2.6 : Name==TEXTVIEW("road") ? 2.1 : 1.6},{W,D,.4},Finish,false);
        }
        void Solid(double X,double Y,double Base,double W,double D,double H,const TCHAR* Finish)
        {
            Box({X,Y,Base+H*.5},{W,D,H},Finish);
        }
        void Room(const TCHAR* Sign,double X,double Y,double W,double D,double H,int32 Door,double Gap,double Back,const TCHAR* Finish,const TCHAR* Trim)
        {
            // One stretch of wall, along the side from A to B and from Low to High.
            const auto Stretch=[&](int32 Side,double A,double B,double Low,double High,const TCHAR* Paint,double Thick=Wall)
            {
                if (B-A<1 || High-Low<1) return;
                const double Sense=Side<2 ? 1. : -1., Mid=(A+B)*.5, Up=(Low+High)*.5;
                if (Side%2==0) Box({X+Sense*(W-Wall)*.5,Y+Mid,Up},{Thick,B-A,High-Low},Paint);
                else Box({X+Mid,Y+Sense*(D-Wall)*.5,Up},{B-A,Thick,High-Low},Paint);
            };
            const double Head=FMath::Min(H-20.,Gap>300. ? 340. : 240.);
            for (int32 Side=0;Side<4;++Side)
            {
                const double Half=(Side%2==0 ? D : W-2*Wall)*.5;
                const double Open=(Side==Door ? Gap : Side==(Door+2)%4 ? Back : 0.)*.5;
                if (Open<=0) { Stretch(Side,-Half,Half,0,H,Finish); continue; }
                Stretch(Side,-Open,Open,Head,H,Finish);
                for (double Hand : {-1.,1.})
                {
                    const double Near=Hand*Open, Far=Hand*Half, Middle=(Near+Far)*.5;
                    const double A=FMath::Min(Near,Far), B=FMath::Max(Near,Far);
                    // A window beside the front door, at a height to lean out and shoot.
                    if (Side!=Door || B-A<260) { Stretch(Side,A,B,0,H,Finish); continue; }
                    const double L=Middle-70, R=Middle+70;
                    Stretch(Side,A,L,0,H,Finish);
                    Stretch(Side,R,B,0,H,Finish);
                    Stretch(Side,L,R,0,110,Finish);
                    Stretch(Side,L,R,215,H,Finish);
                }
            }
            Box({X,Y,H+10},{W,D,20},Trim);
            // Painted band under the roof, without collision, standing 2 cm off each wall.
            for (double S : {-1.,1.})
            {
                Box({X+S*(W*.5+1),Y,H-12},{2,D+4,24},Trim,false);
                Box({X,Y+S*(D*.5+1),H-12},{W+4,2,24},Trim,false);
            }
            if (!*Sign) return;
            const double Sense=Door<2 ? 1. : -1.;
            const FVector Out=Door%2==0 ? FVector(Sense,0,0) : FVector(0,Sense,0);
            auto* Text=NewObject<UTextRenderComponent>(&Owner);
            Text->SetupAttachment(Owner.GetRootComponent());
            // Above the awning, and in front of the stone belt of the building, which stands 11 cm out.
            Text->SetRelativeLocation(FVector(X,Y,Head+112)+Out*((Door%2==0 ? W : D)*.5+13));
            Text->SetRelativeRotation(Out.Rotation());
            Text->SetHorizontalAlignment(EHTA_Center);
            Text->SetVerticalAlignment(EVRTA_TextCenter);
            Text->SetTextRenderColor(FColor(9,24,46));
            Text->SetWorldSize(46);
            Text->RegisterComponent();
            ShadyportText::Sign(*Text,Sign);
        }
        // Same meshes, finishes and viewing distances as the city maps, see Tools/build_porto_gaia.py.
        void CityPart(const FString& Mesh,const TCHAR* Material,const FTransform& Where,bool bSolid,bool bShadow,float Reach)
        {
            constexpr double District=6000;
            const FVector At=Where.GetLocation();
            const FString Key=FString::Printf(TEXT("%s %s %d %d %d %d"),*Mesh,Material,bSolid,bShadow,
                FMath::FloorToInt32(At.X/District),FMath::FloorToInt32(At.Y/District));
            auto** Known=City.Find(Key);
            if (!Known)
            {
                auto* Shape=LoadObject<UStaticMesh>(nullptr,*Mesh);
                Known=&City.Add(Key,Shape ? Batch(Shape,nullptr,bSolid) : nullptr);
                if (auto* Parts=*Known)
                {
                    if (auto* Paint=LoadObject<UMaterialInterface>(nullptr,Material)) Parts->SetMaterial(0,Paint);
                    Parts->SetCastShadow(bShadow);
                    if (Reach>0) Parts->SetCullDistances(int32(Reach*85),int32(Reach*100));
                }
            }
            if (*Known) (*Known)->AddInstance(Where);
        }
        void Building(const TCHAR* Type,double X,double Y,double Yaw)
        {
            const FTransform Base(FRotator(0,Yaw,0),FVector(X,Y,0));
            const FName Key(Type);
            auto** Known=Models.Find(Key);
            if (!Known)
            {
                // Made by Tools/import_town_buildings.py, with its own collision. Until then the blocks below stand in for it.
                const FString Package=FString::Printf(TEXT("/Game/Shadyport/Art/Town/SM_Town_%s"),Type);
                auto* Mesh=FPackageName::DoesPackageExist(Package) ? LoadObject<UStaticMesh>(nullptr,*(Package+TEXT(".SM_Town_")+Type)) : nullptr;
                Known=&Models.Add(Key,Mesh ? Batch(Mesh,nullptr,true) : nullptr);
            }
            if (*Known) { (*Known)->AddInstance(Base); return; }
            const FStringView Wanted(Type);
            for (const auto& Part : Blocks())
            {
                if (Wanted!=Part.Type) continue;
                const FTransform Where=FTransform(Part.Angle,Part.At,Part.Size/100.)*Base;
                const double Large=FMath::Max3(Part.Size.X,Part.Size.Y,Part.Size.Z), Wide=FMath::Max(Part.Size.X,Part.Size.Y);
                const bool bSmall=!Part.bSolid && Large<450;
                const TCHAR* Mesh=Part.Shape==0 ? TEXT("/Engine/BasicShapes/Cube.Cube") :
                    Part.Shape==2 ? TEXT("/Game/Shadyport/Art/Clay/SM_Pebble.SM_Pebble") :
                    Part.bSolid || Wide>1400 ? TEXT("/Engine/BasicShapes/Cylinder.Cylinder") : TEXT("/Game/Shadyport/Art/Clay/SM_Reed.SM_Reed");
                CityPart(Mesh,*Paint(Part.Finish,!FMath::IsNearlyZero(Part.Angle.Pitch),Part.Shape!=0),Where,Part.bSolid,!bSmall,bSmall ? 230.f : 0.f);
            }
            for (const auto& Part : Modules())
            {
                if (Wanted!=Part.Type) continue;
                const FStringView Name(Part.Finish);
                const bool bRoof=Name.StartsWith(TEXTVIEW("Rooftile")) || Name.StartsWith(TEXTVIEW("Clay"));
                const float Reach=bRoof ? 0.f : Name.StartsWith(TEXTVIEW("Window")) ? 185.f : Name.StartsWith(TEXTVIEW("Door")) ? 125.f : 195.f;
                CityPart(FString::Printf(TEXT("/Game/Shadyport/Art/Foz/SM_Street_%s.SM_Street_%s"),Part.Finish,Part.Finish),
                    TEXT("/Game/Shadyport/Art/Foz/M_Street.M_Street"),FTransform(Part.Angle,Part.At,Part.Size)*Base,false,bRoof,Reach);
            }
        }
        UStaticMeshComponent* Single(UStaticMesh* Mesh,const FTransform& Where,bool bSolid,float Reach)
        {
            auto* Piece=NewObject<UStaticMeshComponent>(&Owner);
            Piece->SetMobility(EComponentMobility::Static);
            Piece->SetupAttachment(Owner.GetRootComponent());
            Piece->SetStaticMesh(Mesh);
            Piece->SetRelativeTransform(Where);
            Piece->SetCollisionProfileName(bSolid ? TEXT("BlockAll") : TEXT("NoCollision"));
            Piece->SetGenerateOverlapEvents(false);
            Piece->SetCanEverAffectNavigation(false);
            // The walls and the roof already keep the sun out.
            Piece->SetCastShadow(false);
            Piece->SetCullDistance(Reach);
            Piece->RegisterComponent();
            return Piece;
        }
        // Made by Tools/import_town_interiors.py, with its own collision. Without it the room keeps its bare walls.
        void Interior(const TCHAR* Name,double X,double Y)
        {
            const FString Package=FString::Printf(TEXT("/Game/Shadyport/Art/Town/SM_Room_%s"),Name);
            if (!FPackageName::DoesPackageExist(Package)) return;
            if (auto* Mesh=LoadObject<UStaticMesh>(nullptr,*(Package+TEXT(".SM_Room_")+Name))) Single(Mesh,FTransform(FVector(X,Y,0)),true,6000);
        }
        // Warm and without shadows. It goes out from afar.
        void Lamp(double X,double Y,double Z,float Reach,float Candelas)
        {
            auto* Light=NewObject<UPointLightComponent>(&Owner);
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetupAttachment(Owner.GetRootComponent());
            Light->SetRelativeLocation(FVector(X,Y,Z));
            Light->SetCastShadows(false);
            Light->SetIntensityUnits(ELightUnits::Candelas);
            Light->SetIntensity(Candelas);
            Light->SetLightColor(FLinearColor(1.f,.8f,.55f));
            Light->SetAttenuationRadius(Reach);
            Light->SetSourceRadius(12.f);
            Light->SetSpecularScale(.25f);
            Light->MaxDrawDistance=3500.f;
            Light->MaxDistanceFadeRange=800.f;
            Light->RegisterComponent();
        }
        static UStaticMesh* Weapon(const TCHAR* Id)
        {
            for (const auto& Each : Shipyard::Designs)
                if (FCString::Strcmp(Each.Id,Id)==0) return LoadObject<UStaticMesh>(nullptr,*Each.MeshPath());
            return nullptr;
        }
        // A weapon of the game lying on its side, with the middle of its silhouette at X,Y.
        void Gun(const TCHAR* Id,double X,double Y,double Z,double Yaw,bool bFlip)
        {
            auto* Mesh=Weapon(Id);
            if (!Mesh) return;
            const double Side=bFlip ? -1. : 1.;
            const FQuat Lie=FRotator(0,Yaw,0).Quaternion()*FMatrix(FVector(Side,0,0),FVector(0,0,Side),FVector(0,-1,0),FVector::ZeroVector).ToQuat();
            const FBox Bounds=Mesh->GetBoundingBox();
            const FBox Laid=Bounds.TransformBy(FTransform(Lie));
            const FVector Middle=Lie.RotateVector(Bounds.GetCenter());
            Single(Mesh,FTransform(Lie,FVector(X-Middle.X,Y-Middle.Y,Z-Laid.Min.Z)),false,1800);
        }
        // The same, upright on a wall board: X,Y on its face, Z the middle of the silhouette. Its right side rests on the board.
        void Hung(const TCHAR* Id,double X,double Y,double Z,double Yaw)
        {
            auto* Mesh=Weapon(Id);
            if (!Mesh) return;
            const FRotator Turn(0,Yaw,0);
            const FBox Bounds=Mesh->GetBoundingBox();
            const FVector Middle=Bounds.GetCenter();
            // The dots of the board stand a millimetre out of it.
            const FVector Touch=Turn.RotateVector(FVector(Middle.X,Bounds.Max.Y+.3,Middle.Z));
            Single(Mesh,FTransform(Turn,FVector(X,Y,Z)-Touch),false,1800);
        }
        // The final mesh when it has been imported, with its own collision. Until then a plain block of the same size.
        void Prop(const TCHAR* Asset,double X,double Y,double Yaw,double Width,double Depth,double Height,const TCHAR* Finish)
        {
            const FName Key(Asset);
            auto** Known=Props.Find(Key);
            if (!Known)
            {
                const FString Package=FString::Printf(TEXT("/Game/Shadyport/Environments/Interiors/SM_%s"),Asset);
                auto* Mesh=FPackageName::DoesPackageExist(Package) ? LoadObject<UStaticMesh>(nullptr,*(Package+TEXT(".SM_")+Asset)) : nullptr;
                Known=&Props.Add(Key,Mesh ? Batch(Mesh,nullptr,true) : nullptr);
            }
            if (*Known) { (*Known)->AddInstance(FTransform(FRotator(0,Yaw,0),FVector(X,Y,0))); return; }
            // Lamps are a post at the back of their footprint, not a slab.
            const bool bPost=Height>400;
            const FVector Offset=FRotator(0,Yaw,0).RotateVector(FVector(bPost ? 10-Depth*.5 : 0.,0,0));
            Box(FVector(X,Y,Height*.5)+Offset,{bPost ? 16. : Depth,bPost ? 16. : Width,Height},Finish,true,Yaw);
        }
    };
}

TConstArrayView<ShadyportTestTown::FPiece> ShadyportTestTown::Pieces()
{
    static const FPiece List[]={
#define TOWN_PIECE(Model,X,Y,Base,Yaw) {Model,FVector(X,Y,Base),Yaw},
#include "ShadyportTestTownPlan.inl"
    };
    return List;
}

FTransform ShadyportTestTown::CashTable()
{
#define TOWN_CASH(X,Y,Yaw) return FTransform(FRotator(0,Yaw,0),FVector(X,Y,0));
#include "ShadyportTestTownPlan.inl"
}

void ShadyportTestTown::Build(AActor& Owner)
{
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (!Cube || !Owner.GetRootComponent()) return;
    ShadyportTestTownParts::FBuilder Town{Owner,Cube};
    constexpr double R=ShadyportAlpha::SaleRadius;
    for (const FVector& Point:ShadyportAlpha::SalePoints)
        for (double Side:{-1.,1.})
        {
            Town.Ground(Point.X+Side*(R-5),Point.Y,10,2*R,TEXT("foam"));
            Town.Ground(Point.X,Point.Y+Side*(R-5),2*R-20,10,TEXT("foam"));
        }
#define TOWN_GROUND(X,Y,W,D,Finish) Town.Ground(X,Y,W,D,TEXT(#Finish));
#define TOWN_ROOM(Sign,X,Y,W,D,H,Door,Gap,Back,Finish,Trim) Town.Room(TEXT(Sign),X,Y,W,D,H,Door,Gap,Back,TEXT(#Finish),TEXT(#Trim));
#define TOWN_SOLID(X,Y,Base,W,D,H,Finish) Town.Solid(X,Y,Base,W,D,H,TEXT(#Finish));
#define TOWN_BUILDING(Type,X,Y,Yaw) Town.Building(TEXT(#Type),X,Y,Yaw);
#define TOWN_INTERIOR(Name,X,Y) Town.Interior(TEXT(#Name),X,Y);
#define TOWN_LAMP(X,Y,Z,Reach,Candelas) Town.Lamp(X,Y,Z,Reach,Candelas);
#define TOWN_GUN(Id,X,Y,Z,Yaw,Flip) Town.Gun(TEXT(#Id),X,Y,Z,Yaw,Flip!=0);
#define TOWN_HUNG(Id,X,Y,Z,Yaw) Town.Hung(TEXT(#Id),X,Y,Z,Yaw);
#define TOWN_PROP(Asset,X,Y,Yaw,W,D,H,Finish) Town.Prop(TEXT(#Asset),X,Y,Yaw,W,D,H,TEXT(#Finish));
#include "ShadyportTestTownPlan.inl"
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TESTZONE town solids=%d paints=%d props=%d pieces=%d city=%d"),
        Town.Solids.Num(),Town.Paints.Num(),Town.Props.Num(),Pieces().Num(),Town.City.Num());
}
