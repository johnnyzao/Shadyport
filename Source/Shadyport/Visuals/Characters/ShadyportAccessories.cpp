#include "ShadyportAccessories.h"
#include "ShadyportShipyard.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportFpsRules.h"
#include "ShadyportSettings.h"
#include "Misc/ConfigCacheIni.h"

namespace ShadyportAccessories
{
    static_assert(Shipyard::Count==Models);
    static constexpr const TCHAR* Section=TEXT("Shadyport.Shipyard");
    static constexpr const TCHAR* Names[Rows][Columns]={
        {TEXT("Original"),TEXT("Buoy"),TEXT("Lighthouse Keeper"),TEXT("Astrolabe")},
        {TEXT("Original"),TEXT("Dockside Wrap"),TEXT("Double Stow"),TEXT("Sunset")},
        {TEXT("Original"),TEXT("Seashell"),TEXT("Backwash"),TEXT("Low Mist")}};
    static constexpr const TCHAR* Art[Rows][Columns-1]={
        {TEXT("Buoy"),TEXT("LighthouseKeeper"),TEXT("Astrolabe")},
        {TEXT("DocksideWrap"),TEXT("DoubleStow"),TEXT("Sunset")},
        {TEXT("Seashell"),TEXT("Backwash"),TEXT("LowMist")}};
    const TCHAR* Name(int32 Row,int32 Column) { return Names[Row][Column]; }

    // Read-only compatibility with accessory selections saved before model IDs and the English section name.
    static constexpr const TCHAR* PreviousSection=TEXT("Shadyport.Estaleiro");
    static constexpr const TCHAR* PreviousKeys[]={TEXT("Vaga"),TEXT("Brasa"),TEXT("Salina"),
        TEXT("Falesia"),TEXT("Duna"),TEXT("Norte"),TEXT("Basalto"),TEXT("Corrente"),TEXT("Ancora")};
    uint64 Load()
    {
        if (!GConfig || GGameUserSettingsIni.IsEmpty()) return 0;
        uint64 Value=0;
        for (int32 I=0;I<Models;++I)
        {
            int32 Entry=0;
            const auto& Design=Shipyard::Designs[I];
            if ((GConfig->GetInt(Section,Design.Id,Entry,GGameUserSettingsIni) ||
                 GConfig->GetInt(PreviousSection,Design.Id,Entry,GGameUserSettingsIni) ||
                 (I<UE_ARRAY_COUNT(PreviousKeys) && GConfig->GetInt(PreviousSection,PreviousKeys[I],Entry,GGameUserSettingsIni))) && Entry>=0 && Entry<=63)
                Value|=uint64(Entry)<<(I*6);
        }
        return Value;
    }
    void Save(uint64 Selection)
    {
        if (!GConfig || GGameUserSettingsIni.IsEmpty()) return;
        for (int32 I=0;I<Models;++I)
            GConfig->SetInt(Section,Shipyard::Designs[I].Id,Kit(Selection,I),GGameUserSettingsIni);
        ShadyportSettings::Commit();
    }

    // Display meshes have no sockets. These art offsets are in the local space of each
    // approved mesh, shared by all camera views. The pivots of the MK4-A, the PX9-S, the AWX, the MX7 and the Desert Hawk are the palm on the grip.
    struct FLayout { double Crown, BaseX, BaseZ, TipZ, Scale, Recess; };
    static constexpr FLayout Layout[Models]={
        {10.8,18.,-7.1,13.4,.40,3.2}, {7,1.6,-9,6.4,.31,1.25}, {15.,-14.,-11.,3.45,.38,.6},
        {16.,16.1,-1.,9.,.38,8.1}, {6,18.3,-7.1,6.1,.41,1.8}, {-2.5,2.,-12.2,6.5,.36,4.8}, {11.,20.,-11.6,10.8,.38,4.},
        {11.,11.5,-7.5,10.9,.38,4.3}, {2.9,0,-6.5,7.1,.36,.5}};
    static FVector DetailScale(int32 Model,int32 Option)
    {
        // Some of the original silhouettes have sculpted detail in the same space.
        // Fit a coloured outer shell to those profiles without editing the source art.
        if (Model==3) return Option==3 ? FVector(.68,1.26,.70) : FVector(.69,1.52,.68);
        if (Model==0 || Model==2 || Model==4 || Model==5 || Model==6 || Model==7) return FVector(.55,.53,.53);
        return FVector(Layout[Model].Scale);
    }
    float Top(int32 Model,uint8 Bits,float Base)
    {
        constexpr float Heights[]={0.f,12.29f,14.98f,13.69f};
        const int32 Option=Pick(Bits,0);
        return Base+FMath::Max(0.f,float(DetailScale(Model,Option).Z)*Heights[Option]*.86f-float(Layout[Model].Recess));
    }

    FVector Muzzle(const UStaticMeshComponent& Display,int32 Model)
    {
        const UStaticMesh* Original=Display.GetStaticMesh();
        if (!Original || Model<0 || Model>=Models) return Display.GetComponentLocation();
        // A fitted muzzle piece extends the barrel. Its pivot already sits on the bore line.
        for (const USceneComponent* Child:Display.GetAttachChildren())
            if (const auto* Part=Cast<UStaticMeshComponent>(Child); Part && Part->ComponentHasTag(TEXT("ShadyportStyle2")))
                if (const UStaticMesh* Piece=Part->GetStaticMesh())
                {
                    const FBox Tip=Piece->GetBoundingBox();
                    return Part->GetComponentTransform().TransformPosition(FVector(Tip.Max.X,Tip.GetCenter().Y,Tip.GetCenter().Z));
                }
        // The approved meshes point along +X with the bore at the muzzle-piece height.
        return Display.GetComponentTransform().TransformPosition(
            FVector(Original->GetBoundingBox().Max.X,0,Layout[Model].TipZ));
    }

    FVector Port(const UStaticMeshComponent& Display,int32 Model)
    {
        if (Model<0 || Model>=Models) return Display.GetComponentLocation();
        return Display.GetComponentTransform().TransformPosition(FVector(Layout[Model].Crown,2.5,Layout[Model].TipZ));
    }

    bool Apply(UStaticMeshComponent* Parent,int32 Model,uint8 Bits)
    {
        if (!Parent || Model<0 || Model>=Models) return false;
        const auto& L=Layout[Model];
        const UStaticMesh* Original=Parent->GetStaticMesh();
        if (!Original) Bits=0;
        for (int32 Row=0;Row<Rows;++Row)
        {
            const FName Id(*FString::Printf(TEXT("ShadyportStyle%d"),Row));
            UStaticMeshComponent* Part=nullptr;
            for (USceneComponent* Child:Parent->GetAttachChildren())
                if (Child && Child->ComponentHasTag(Id)) { Part=Cast<UStaticMeshComponent>(Child); break; }
            const int32 Option=Pick(Bits,Row);
            if (!Option)
            {
                if (Part) Part->SetStaticMesh(nullptr);
                continue;
            }
            const FString Path=FString(TEXT("/Game/Shadyport/Shipyard/Accessories/SM_"))+Art[Row][Option-1];
            auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
            if (!Mesh) { UE_LOG(LogTemp,Error,TEXT("SHADYPORT_STYLE missing %s"),*Path); return false; }
            if (!Part)
            {
                Part=NewObject<UStaticMeshComponent>(Parent->GetOwner());
                Part->ComponentTags.Add(Id);
                Part->SetupAttachment(Parent);
                Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Part->SetGenerateOverlapEvents(false);
                Part->SetCanEverAffectNavigation(false);
                Part->SetCastShadow(false);
                Part->RegisterComponent();
            }
            const FBox Box=Original->GetBoundingBox();
            const FVector Size=Row==0 ? DetailScale(Model,Option) : FVector(L.Scale);
            const auto Extent=Mesh->GetBoundingBox().GetExtent()*Size;
            FVector Location;
            if (Row==0) Location=FVector(L.Crown,0,Box.Max.Z+Extent.Z*.72-L.Recess);
            else if (Row==1) Location=FVector(L.BaseX,0,L.BaseZ);
            else Location=FVector(Box.Max.X+Extent.X*.72,0,L.TipZ);
            Part->SetStaticMesh(Mesh);
            const FQuat Rotation=Row==0 ? FRotator(0,90,0).Quaternion() : FQuat::Identity;
            Part->SetRelativeTransform(FTransform(Rotation,Location,Size));
            Part->SetVisibility(Parent->IsVisible());
        }
        return true;
    }
}

uint8 AShadyportCharacter::ActiveKit() const { return ShadyportAccessories::Kit(AccessorySet,DesignIndex()); }
int32 AShadyportCharacter::Capacity() const
{
    // The magazine is the maximum: accessories change its looks only.
    return ShadyportFps::Magazine(DesignIndex());
}
int32 AShadyportCharacter::Reserve() const
{
    const auto* PC=Cast<AShadyportPlayerController>(GetController());
    return PC && PC->FieldReady() ? PC->FieldReserve(DesignIndex()) : Capacity();
}

void AShadyportCharacter::ServerAccessorySet_Implementation(uint64 Selection)
{
    if (bKitLocked || (Selection&~ShadyportAccessories::Mask) || IsBot()) return;
    bKitLocked=true;
    AccessorySet=Selection;
    ForceNetUpdate();
}
