#include "ShadyportConnection.h"
#include "ShadyportCashCadence.h"
#include "ShadyportWearPack.h"
#include "ShadyportCharacter.h"
#include "ShadyportHomeMode.h"
#include "ShadyportText.h"
#include "ShadyportAdminMenu.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/GameViewportClient.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Misc/FileHelper.h"
#include "Misc/CoreDelegates.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"

#if !UE_BUILD_SHIPPING
namespace ShadyportPoseSkin
{
    void Dump(AShadyportCharacter&,USkeletalMeshComponent&,const FString&,const TCHAR*,int32,double);
}
#endif

namespace CashDeskSim
{
    using namespace ShadyportCashRules;
    static_assert(Stack==ShadyportFieldGrid::CashStack);
    FVector Slot(int32 Index)
    {
        const Spot& Place=Spots[FMath::Clamp(Index,0,Slots)];
        return FVector(Place.X,Place.Y,Place.Z);
    }
    void Add(UInstancedStaticMeshComponent& Mesh,int32 Amount,int32 Index,FVector Base)
    {
        for (int32 I=0;Amount>0;++I,Amount-=Unit)
        {
            FRandomStream Random(412+Index*31+I);
            const double Scale=Fraction(Amount);
            const FVector Shift(Random.FRandRange(-.16f,.16f),Random.FRandRange(-.2f,.2f),Thickness*I);
            Mesh.AddInstance(FTransform(FRotator(0,90.+Random.FRandRange(-2.f,2.f),0),Base+Shift,FVector(1,1,Scale)));
        }
    }
    // A full stack on the table is one light mesh. The detailed bundles stay for the hand and the remainder.
    void AddBrick(UInstancedStaticMeshComponent& Mesh,int32 Index)
    {
        FRandomStream Random(412+Index*31);
        const FVector Shift(Random.FRandRange(-.1f,.1f),Random.FRandRange(-.12f,.12f),0);
        Mesh.AddInstance(FTransform(FRotator(0,(Index%2 ? 270. : 90.)+Random.FRandRange(-.8f,.8f),0),Slot(Index)+Shift));
    }
}

bool AShadyportCharacter::CashGrip(FTransform& Centre,float& HeightCm,float& Weight) const
{
    const auto* PC=Cast<AShadyportPlayerController>(GetController());
    if (!PC || PC->CashWeight<=0 || PC->GetPawn()!=this) return false;
    Centre=PC->CashCentre;
    HeightCm=PC->CashHeight;
    Weight=PC->CashWeight;
    return true;
}

int32 AShadyportPlayerController::PocketCash() const
{
    int32 Total=0;
    for (const auto& Item:FieldPack)
        if (Item.Kind==ShadyportFieldGrid::Cash) Total+=Item.Count;
    return Total;
}

bool AShadyportPlayerController::TakeCash(int32 Amount)
{
    if (!HasAuthority() || GetNetMode()!=NM_Standalone || Amount<=0 || Amount>CashDeskSim::Stack || CashBalance<Amount ||
        !FieldReady() || !AdminMode() || !GrantFieldCash(Amount)) return false;
    CashBalance-=Amount;
    bCashDirty=true;
    UE_LOG(LogTemp,Display,TEXT("CASH_TRANSFER delta=%d table=%d available=%d"),-Amount,CashBalance,PocketCash());
    return true;
}

bool AShadyportPlayerController::CashKey(FKey Key,EInputEvent Event)
{
    if (Event==IE_Released)
    {
        if (Key==EKeys::E) bCashHeld=false;
        return false;
    }
    if (!bCashNear || !CashDesk.IsValid() || (Admin && Admin->bOpen)) return false;
    if (Key==EKeys::T)
    {
        if (!bCashTaking)
        {
            CashBalance=CashDeskSim::Cap;
            bCashDirty=true;
        }
        return true;
    }
    if (Key!=EKeys::E) return false;
    bCashHeld=bCashTaking=true;
    return true;
}

void AShadyportPlayerController::CashTick(AShadyportCharacter& Runner)
{
    using namespace CashDeskSim;
    UWorld* World=GetWorld();
    if (!CashDesk.IsValid())
    {
        if (CashStart<0 || !Runner.GetCharacterMovement()->IsMovingOnGround()) return;
        if (World->GetAuthGameMode<AShadyportHomeMode>())
        {
            // The base no longer keeps a table. Credits left on it return to the balance once.
            CashStart=-1;
            ShadyportCity::FBase Current;
            if (!HasAuthority() || GetNetMode()!=NM_Standalone || !Current.Load() || Current.TableCash<=0 ||
                Current.Credits>ShadyportTrade::Limit-Current.TableCash) return;
            Current.Credits+=Current.TableCash;
            Current.TableCash=0;
            if (Current.Save()) Wallet=Current;
            return;
        }
        if (!World->GetMapName().EndsWith(TEXT("TestZone"))) { CashStart=-1; return; }
        if (!AdminMode() || !FieldReady()) return;
        CashStart=-1;
        CashBalance=Cap;
        auto* Notes=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Equipamento/Dinheiro/SM_CashStack.SM_CashStack"));
        auto* Brick=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Equipamento/Dinheiro/SM_CashBrick.SM_CashBrick"));
        auto* Table=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Equipamento/Dinheiro/SM_MesaDinheiro.SM_MesaDinheiro"));
        if (!Notes || !Brick || !Table) return;
        const FRotator Rotation(0,Runner.GetActorRotation().Yaw+90,0);
        const auto& Floor=Runner.GetCharacterMovement()->CurrentFloor;
        const double Gap=Floor.bBlockingHit ? Floor.GetDistanceToFloor() : 0.;
        const FVector Origin=Runner.GetActorLocation()+Rotation.Vector()*155.-FVector(0,0,Runner.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+Gap-78.);
        auto* Desk=World->SpawnActor<AActor>();
        if (!Desk) return;
        auto* Root=NewObject<USceneComponent>(Desk);
        Desk->SetRootComponent(Root);
        Root->RegisterComponent();
        Desk->SetActorLocationAndRotation(Origin,Rotation);
        // The front edge stays where the approved pickup expects it, 17 cm before the desk origin.
        auto* Top=NewObject<UStaticMeshComponent>(Desk);
        Top->SetupAttachment(Root);
        Top->SetStaticMesh(Table);
        Top->SetRelativeLocationAndRotation(FVector(12,0,-78),FRotator(0,90,0));
        Top->SetCollisionProfileName(TEXT("BlockAll"));
        Top->RegisterComponent();
        auto Make=[&](UStaticMesh* Mesh)
        {
            auto* Part=NewObject<UInstancedStaticMeshComponent>(Desk);
            Part->SetupAttachment(Root);
            Part->SetStaticMesh(Mesh);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->RegisterComponent();
            return Part;
        };
        CashPile=Make(Brick);
        CashLoose=Make(Notes);
        CashHand=Make(Notes);
        CashHand->SetVisibility(false);
        CashDesk=Desk;
        CashStart=0;
        UE_LOG(LogTemp,Display,TEXT("CASH_DESK ready %s"),*Origin.ToString());
    }
    const FTransform Desk=CashDesk->GetActorTransform();
    const FVector Local=Desk.InverseTransformPosition(Runner.GetActorLocation());
    const double Now=World->GetTimeSeconds();
    bCashNear=Local.X>=-125 && Local.X<-20 && FMath::Abs(Local.Y)<87 && FMath::Abs(Local.Z)<50 &&
        Runner.OnFootNow() && !Runner.Out() && !Runner.Downed() && !Runner.Ride && !Trading() && !FieldOpen() &&
        !bSettingsOpen && !bMapOpen && !(Admin && Admin->bOpen) && Runner.GetCharacterMovement()->IsMovingOnGround() &&
        FVector::DotProduct(GetControlRotation().Vector(),Desk.GetUnitAxis(EAxis::X))>.45;
    auto Stop=[&]()
    {
        CashHand->ClearInstances();
        CashWeight=0;
        CashAmount=0;
        bCashTaking=bCashHeld=false;
    };
    if (!bCashNear && (bCashTaking || bCashHeld || CashAmount)) Stop();
    if (bCashTaking && !CashAmount)
    {
        CashAmount=FMath::Min(Stack,CashBalance);
        if (!CashAmount) Stop();
        else
        {
            CashStart=Now;
            bCashDone=false;
            CashHeight=Height(CashAmount);
            CashSlot=CashLayout.Target();
            ShadyportCashCadence::ChooseHand(Runner);
            CashHand->SetVisibility(false);
            CashHand->ClearInstances();
            Add(*CashHand,CashAmount,CashSlot,FVector(0,0,-CashHeight*.5));
        }
    }
    if (CashAmount)
    {
        const FVector Target=Slot(CashSlot);
        const bool bMirror=ShadyportCashCadence::Mirrored(Runner);
        const FVector Stand(ShadyportCashCadence::Stand(Target,bMirror),Local.Z);
        const FVector Delta=Stand-Local;
        if (!bCashDone && Delta.Size()>3. && CashWeight==0)
        {
            // Drive the normal locomotion layer during the short step to the selected pile.
            const double Dt=FMath::Max(.001,double(World->GetDeltaSeconds()));
            if (Delta.Size()<=135.*Dt)
            {
                // Slow frames overshoot the tolerance, so a rest that fits in one frame is closed directly.
                Runner.GetCharacterMovement()->StopMovementImmediately();
                Runner.SetActorLocation(Desk.TransformPosition(Stand),true);
                if (Now-CashStart>1.8 && FVector::Dist(Desk.InverseTransformPosition(Runner.GetActorLocation()),Stand)>3.) Stop();
                return;
            }
            Runner.GetCharacterMovement()->Velocity=Desk.TransformVectorNoScale(Delta/Dt).GetClampedToMaxSize(135.);
            Runner.AddMovementInput(Desk.TransformVectorNoScale(Delta.GetSafeNormal()),.24f);
            if (Now-CashStart>1.8) Stop();
            return;
        }
        if (!CashWeight && !bCashDone) CashStart=Now;
        Runner.GetCharacterMovement()->StopMovementImmediately();
        Runner.SetActorRotation(Desk.Rotator());
        const double T=FMath::Clamp((Now-CashStart)/ShadyportCashCadence::Duration,0.,1.);
        const FVector Seat=Target+FVector(0,0,CashHeight*.5);
        const FTransform Anchor(FRotator(0,-90,0),FVector(Local.X,Local.Y,-78.));
        FVector Mouth;
        const bool bBag=ShadyportWearPack::Mouth(Runner,Mouth);
        if (bBag) Mouth=(Anchor*Desk).InverseTransformPosition(Mouth);
        // Seat of the stack seen from the runner: X left, Y forward, Z above the floor.
        const FTransform Clip=ShadyportCashCadence::Carry(T,Target,FVector(Local.Y-Target.Y,Target.X-Local.X,78.+Seat.Z),bBag ? &Mouth : nullptr,bMirror);
        // Each instance already has a quarter turn in Add. Keep the table orientation at pickup.
        CashCentre=FTransform(FRotator(0,90,0))*Clip*Anchor*Desk;
        CashWeight=FMath::Max(.001,ShadyportCashCadence::Blend(T));
        CashHand->SetWorldTransform(CashCentre);
        if (!bCashDone && T>=ShadyportCashCadence::Take)
        {
            if (!TakeCash(CashAmount))
            {
                ClientMessage(ShadyportText::Show(TEXT("No room for the cash")));
                Stop();
                return;
            }
            bCashDone=true;
        }
        CashHand->SetVisibility(bCashDone && T<ShadyportCashCadence::Stowed);
        if (T>=1.)
        {
            const bool bRepeat=bCashHeld;
            Stop();
            bCashTaking=bCashHeld=bRepeat;
        }
    }
    if (bCashDirty)
    {
        CashPile->ClearInstances();
        CashLayout.Set(CashBalance);
        CashLoose->ClearInstances();
        for (int32 I=0;I<CashLayout.Full;++I) AddBrick(*CashPile,I);
        Add(*CashLoose,CashLayout.Loose,Slots,Slot(Slots));
        bCashDirty=false;
        UE_LOG(LogTemp,Display,TEXT("CASH_DESK table=%d stacks=%d loose=%d"),CashBalance,CashPile->GetInstanceCount(),CashLoose->GetInstanceCount());
    }
#if !UE_BUILD_SHIPPING
#include "ShadyportCashProbe.inl"
#endif
}
