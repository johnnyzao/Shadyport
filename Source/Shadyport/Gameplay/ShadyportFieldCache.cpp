#include "ShadyportFieldCache.h"
#include "Heists/HeistCatalog.h"
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "ShadyportSfx.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"

AShadyportFieldCache::AShadyportFieldCache()
{
    bReplicates=true;
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    SetNetCullDistanceSquared(FMath::Square(6000.f));
    Mesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Recipiente"));
    SetRootComponent(Mesh);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Palette/M_timber.M_timber")));
}

void AShadyportFieldCache::BeginPlay()
{
    Super::BeginPlay();
    OnRep_Kind();
    OnRep_Furniture();
}

void AShadyportFieldCache::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AShadyportFieldCache,Kind);
    DOREPLIFETIME(AShadyportFieldCache,Title);
    DOREPLIFETIME(AShadyportFieldCache,FurnitureIndex);
    DOREPLIFETIME(AShadyportFieldCache,HeistSite);
    DOREPLIFETIME(AShadyportFieldCache,FurnitureState);
    DOREPLIFETIME(AShadyportFieldCache,OpeningUntil);
    DOREPLIFETIME(AShadyportFieldCache,bAlertLight);
}

void AShadyportFieldCache::OnRep_Kind()
{
    if (Kind==Person)
    {
        if (UStaticMesh* DropMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Equipment/Duffel/SM_Duffel_Drop.SM_Duffel_Drop")))
        {
            Mesh->EmptyOverrideMaterials();
            Mesh->SetStaticMesh(DropMesh);
            Mesh->SetWorldScale3D(FVector(1.f));
            // BeginPlay and RepNotify can both run on the receiving client.
            if (GetNetMode()!=NM_DedicatedServer && !FindComponentByClass<UInstancedStaticMeshComponent>())
            {
                if (auto* Stack=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Equipment/Cash/SM_CashStack.SM_CashStack")))
                {
                    auto* Notes=NewObject<UInstancedStaticMeshComponent>(this);
                    Notes->SetupAttachment(Mesh);
                    Notes->SetStaticMesh(Stack);
                    Notes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Notes->SetCanEverAffectNavigation(false);
                    // Same arrangement as Duffel/Drop/drop.py, in cm with Blender Y reflected.
                    for (int32 Layer=0; Layer<4; ++Layer)
                        for (double X : {-6.5,6.5})
                            for (double Y : {-3.03,3.03})
                                Notes->AddInstance(FTransform(FRotator::ZeroRotator,FVector(X,Y,13.2+1.8*Layer),FVector(.86,.86,1)));
                    Notes->AddInstance(FTransform(FRotator(0,-12,0),FVector(-8.1,-.2,20.4)));
                    Notes->AddInstance(FTransform(FRotator(0,8,0),FVector(8.1,.7,20.4)));
                    Notes->RegisterComponent();
                }
            }
        }
        else
            Mesh->SetWorldScale3D(FVector(.41,.34,.26));
    }
    else
        Mesh->SetWorldScale3D(Kind==Locker ? FVector(.40,.58,1.08) : FVector(.59,.51,.43));
    Mesh->SetVisibility(Kind!=Safe && FurnitureIndex==INDEX_NONE && HeistSite>=INDEX_NONE);
}

void AShadyportFieldCache::SetAlertLight(bool Enabled)
{
    if (!HasAuthority() || bAlertLight==Enabled) return;
    FlushNetDormancy();
    bAlertLight=Enabled;
    OnRep_Furniture();
    ForceNetUpdate();
}

void AShadyportFieldCache::SetFurnitureState(uint8 State)
{
    FurnitureState=State;
    OpeningUntil=0;
    bDrilling=false;
    OnRep_Furniture();
    ForceNetUpdate();
}

void AShadyportFieldCache::SetOpening(double Until)
{
    OpeningUntil=Until;
    OnRep_Furniture();
    ForceNetUpdate();
}

int32 AShadyportFieldCache::OpenSeconds() const
{
    if (FurnitureIndex!=INDEX_NONE) return BayHeists::ContainerAt(HeistSite,FurnitureIndex).OpenSeconds;
    // The drawer chest placed on its own opens like the one in the houses.
    return HeistSite==-2 ? BayHeists::Furniture[0].OpenSeconds : 0;
}

double AShadyportFieldCache::DrawerTravel() const
{
    if (FurnitureState) return FurnitureState==2 ? 1. : .75;
    const auto* State=GetWorld()->GetGameState();
    const int32 Seconds=OpenSeconds();
    if (OpeningUntil<=0 || Seconds<=0 || !State) return 0;
    // A quick pull that eases out, in step with Drawer_A and Drawer_B.
    const double Left=FMath::Clamp((OpeningUntil-State->GetServerWorldTimeSeconds())/Seconds,0.,1.);
    return .75*(1.-Left*Left*Left);
}

void AShadyportFieldCache::SoundDrawers()
{
    const bool bPull=!FurnitureState && OpeningUntil>0;
    if (bPull==bPulled) return;
    bPulled=bPull;
    if (!bPull)
    {
        if (!FurnitureState && PullVoice.IsValid()) PullVoice->FadeOut(.08f,0.f);
        return;
    }
    if (!ShadyportSfx::CanPlay(GetWorld())) return;
    static TStrongObjectPtr<USoundAttenuation> Room;
    if (!Room.IsValid())
    {
        Room.Reset(NewObject<USoundAttenuation>(GetTransientPackage(),NAME_None,RF_Transient));
        Room->Attenuation.bAttenuate=Room->Attenuation.bSpatialize=true;
        // Full level for the player at the drawers, whose camera sits behind them. Gone two rooms away.
        Room->Attenuation.AttenuationShapeExtents=FVector(500.);
        Room->Attenuation.FalloffDistance=900.f;
    }
    if (auto* Cue=ShadyportSfx::Load(FMath::RandBool() ? TEXT("Drawer_A") : TEXT("Drawer_B")))
        PullVoice=UGameplayStatics::SpawnSoundAtLocation(this,Cue,GetActorLocation()+FVector(0,0,60),
            FRotator::ZeroRotator,.14f,1.f,0.f,Room.Get());
}

void AShadyportFieldCache::Tick(float Delta)
{
    Super::Tick(Delta);
    SoundDrawers();
    const double Goal=DrawerTravel();
    const bool bWasClosed=Slid<=0;
    Slid=FMath::FInterpConstantTo(Slid,Goal,Delta,Goal>.75 ? 1. : 2.5);
    if (bWasClosed!=(Slid<=0)) OnRep_Furniture();
    else if (auto* Piece=SlidingDrawers.Get())
    {
        FVector Place=Piece->GetRelativeRotation().UnrotateVector(Piece->GetRelativeLocation());
        Place.X=32.64*Slid;
        Piece->SetRelativeLocation(Piece->GetRelativeRotation().RotateVector(Place));
    }
    if (Slid==Goal && (FurnitureState || OpeningUntil<=0)) SetActorTickEnabled(false);
}

void AShadyportFieldCache::OnRep_Furniture()
{
    const bool StandalonePiece=FurnitureIndex==INDEX_NONE && HeistSite<=-2 && HeistSite>=-43;
    if (!StandalonePiece && (FurnitureIndex<0 || HeistSite<0)) return;
    const int32 Model=StandalonePiece ? -2-HeistSite : BayHeists::ModelAt(HeistSite,FurnitureIndex);
    Mesh->SetVisibility(false);
    Mesh->SetWorldScale3D(FVector::OneVector);
    const FRotator Facing(0,FurnitureIndex==1 || (HeistSite==36 && Model==23) ? 180 : 0,0);
    const double FloorOffset=StandalonePiece ? 0 : (HeistSite==36 && (Model==31 || FurnitureIndex==0)) ? 0 : HeistSite>=15 && HeistSite<25 ? 22 : HeistSite>=6 ? 50 : FurnitureIndex==1 ? 54 : 22;
    int32 N=0;
    const auto Part=[&](FVector Center,FVector Size,FVector Pivot,FVector Slide,double Yaw,double Pitch,bool bStock,const TCHAR* Finish)
    {
        UStaticMeshComponent* Piece=FurnitureParts.IsValidIndex(N) ? FurnitureParts[N].Get() : nullptr;
        if (!Piece)
        {
            Piece=NewObject<UStaticMeshComponent>(this);
            Piece->SetupAttachment(Mesh);
            Piece->SetStaticMesh(Mesh->GetStaticMesh());
            Piece->SetCanEverAffectNavigation(false);
            Piece->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Piece->SetCollisionResponseToAllChannels(ECR_Ignore);
            Piece->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
            if (GetNetMode()!=NM_DedicatedServer)
            {
                const FString Path=FString::Printf(TEXT("/Game/Shadyport/Art/Palette/M_%s.M_%s"),Finish,Finish);
                Piece->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,*Path));
            }
            Piece->RegisterComponent();
            if (FurnitureParts.IsValidIndex(N)) FurnitureParts[N]=Piece;
            else FurnitureParts.Add(Piece);
        }
        ++N;
        const double Open=FurnitureState==2 ? 1. : FurnitureState==1 ? .75 : 0.;
        const FRotator Swing(Pitch*Open,Yaw*Open,0);
        Piece->SetVisibility(!bStock || FurnitureState!=2);
        if (bStock) Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        const FVector Local=Pivot+Swing.RotateVector(Center-Pivot)+Slide*Open-FVector(0,0,FloorOffset);
        Piece->SetRelativeTransform(FTransform(Facing.Quaternion()*Swing.Quaternion(),Facing.RotateVector(Local),Size/100.));
    };
    if (HeistSite==36 && Model==23)
    {
        const FVector None=FVector::ZeroVector, Pull(30,0,0);
        Part(FVector(0,0,45),FVector(55,48,90),None,None,0,0,false,TEXT("road"));
        Part(FVector(29,0,67),FVector(3,43,42),None,Pull,0,0,false,TEXT("floor"));
        Part(FVector(32,0,67),FVector(3,15,4),None,Pull,0,0,false,TEXT("amber"));
        Part(FVector(31,0,39),FVector(18,28,8),None,Pull,0,0,true,TEXT("timber"));
        return;
    }
    if (BayHeists::HasSidePanel(HeistSite,FurnitureIndex))
    {
        const FVector Origin(0,-53,0);
        const FVector Fixed=FVector::ZeroVector;
        Part(Origin+FVector(0,0,40),FVector(5,5,80),Fixed,Fixed,0,0,false,TEXT("road"));
        Part(Origin+FVector(0,0,87),FVector(8,24,26),Fixed,Fixed,0,0,false,TEXT("floor"));
        Part(Origin+FVector(5,0,91),FVector(2,16,5),Fixed,Fixed,0,0,false,TEXT("amber"));
        if (FurnitureParts.Last().IsValid()) FurnitureParts.Last()->SetVisibility(bAlertLight);
    }
    if (Model==0)
    {
        // Drawer chest. Closed it is a single mesh without the hidden trays. Open it is the shell plus the three drawers.
        const auto Load=[](const TCHAR* Suffix)
        {
            return LoadObject<UStaticMesh>(nullptr,*FString::Printf(
                TEXT("/Game/Shadyport/Environments/Interiors/SM_DrawerChest%s.SM_DrawerChest%s"),Suffix,Suffix));
        };
        auto* Closed=Load(TEXT(""));
        auto* Shell=Load(TEXT("_Body"));
        auto* Drawers=Load(TEXT("_Drawers"));
        if (Closed && Shell && Drawers)
        {
            // Late arrivals and dedicated servers take the final position. Everyone else sees the travel.
            if (!HasActorBegunPlay() || GetNetMode()==NM_DedicatedServer)
                Slid=FurnitureState==2 ? 1. : FurnitureState==1 ? .75 : 0.;
            else SetActorTickEnabled(true);
            const double Open=Slid;
            for (int32 I=0; I<2; ++I)
            {
                UStaticMeshComponent* Piece=FurnitureParts.IsValidIndex(N) ? FurnitureParts[N].Get() : nullptr;
                const bool bShow=I==0 || Open>0;
                if (!Piece)
                {
                    if (!bShow) break;
                    Piece=NewObject<UStaticMeshComponent>(this);
                    Piece->SetupAttachment(Mesh);
                    Piece->SetCanEverAffectNavigation(false);
                    Piece->SetCollisionResponseToAllChannels(ECR_Ignore);
                    Piece->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
                    Piece->SetStaticMesh(I ? Drawers : Closed);
                    Piece->RegisterComponent();
                    if (FurnitureParts.IsValidIndex(N)) FurnitureParts[N]=Piece;
                    else FurnitureParts.Add(Piece);
                }
                ++N;
                if (I==0) Piece->SetStaticMesh(Open>0 ? Shell : Closed);
                if (I) SlidingDrawers=Piece;
                Piece->SetVisibility(bShow);
                // Moving drawers only block once open, so the server and the clients agree.
                Piece->SetCollisionEnabled(I==0 || FurnitureState ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
                const FVector Local((I ? 32.64*Open : 0.),0,-FloorOffset);
                Piece->SetRelativeLocationAndRotation(Facing.RotateVector(Local),Facing);
            }
            return;
        }
    }
#include "Heists/HouseBlocks.inl"
}

const TCHAR* AShadyportFieldCache::Label(EKind Type)
{
    switch (Type)
    {
    case House: return TEXT("House");
    case Locker: return TEXT("Locker");
    case Crate: return TEXT("Crate");
    case Safe: return TEXT("Safe");
    case Person: return TEXT("Personal loot");
    }
    return TEXT("Loot");
}

FVector AShadyportFieldCache::Handle() const
{
    return GetActorLocation()+FVector(0,0,FurnitureIndex==INDEX_NONE && HeistSite<=-2 ? 45. : 0.);
}

bool AShadyportFieldCache::LootPoint(FVector& Point) const
{
    const auto* Drawers=SlidingDrawers.Get();
    if (!Drawers || !Drawers->GetStaticMesh() || Slid<=0) return false;
    const FBox Box=Drawers->GetStaticMesh()->GetBoundingBox();
    Point=Drawers->GetComponentTransform().TransformPosition(FVector(Box.Max.X-14.,Box.GetCenter().Y,Box.Max.Z-6.));
    return true;
}

bool AShadyportFieldCache::CanReach(const AShadyportCharacter& Runner) const
{
    if (HeistSite==-26 || (HeistSite>=-43 && HeistSite<=-28)) return false;
    if (!Runner.OnFootNow() ||
        FVector::DistSquared(Runner.GetActorLocation(),Handle())>FMath::Square(252.)) return false;
    if (Kind==Safe)
    {
        const auto* State=GetWorld()->GetGameState<AShadyportGameState>();
        if (!State || State->bLocked) return false;
    }
    FCollisionQueryParams Trace(SCENE_QUERY_STAT(FieldCacheUse),false,&Runner);
    // Trace to the face of the control, above the solid pedestal supporting it.
    const bool OnStand=HeistSite==36 && (FurnitureIndex==0 || FurnitureIndex==13 ||
        FurnitureIndex==14 || FurnitureIndex>=16);
    const FVector Target=Kind==Person ? Mesh->Bounds.Origin :
        Handle()+FVector(0,0,OnStand ? 20. : 0.);
    return !GetWorld()->LineTraceTestByChannel(Runner.GetPawnViewLocation(),Target,ECC_Visibility,Trace);
}

AShadyportFieldCache* AShadyportFieldCache::Nearby(const AShadyportCharacter& Runner)
{
    AShadyportFieldCache* Result=nullptr;
    double Best=FMath::Square(252.);
    for (TActorIterator<AShadyportFieldCache> It(Runner.GetWorld());It;++It)
    {
        const double Distance=FVector::DistSquared(Runner.GetActorLocation(),It->Handle());
        if (Distance>=Best || !It->CanReach(Runner)) continue;
        Result=*It;
        Best=Distance;
    }
    return Result;
}

AShadyportFieldCache* AShadyportFieldCache::Create(UWorld& World,EKind Type,const FVector& Position,
    const FString& Name,TArray<FShadyportFieldItem> Contents,FRotator Rotation)
{
    const FTransform Transform(Rotation,Position);
    auto* Box=World.SpawnActorDeferred<AShadyportFieldCache>(StaticClass(),Transform,nullptr,nullptr,
        ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!Box) return nullptr;
    Box->Kind=Type;
    Box->Title=Name;
    Box->Stock=MoveTemp(Contents);
    Box->FinishSpawning(Transform);
    if (Type==Person) Box->SetLifeSpan(120.f);
    return Box;
}
