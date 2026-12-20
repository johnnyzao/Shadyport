#include "ShadyportConnection.h"
#include "ShadyportCashCadence.h"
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
        static constexpr int Columns[]={0,-1,1,-2,2};
        return FVector(Index<5 ? 2 : -11,Columns[Index%5]*23.,0);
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
}

bool AShadyportCharacter::CashGrip(FTransform& Centre,float& HeightCm,float& Weight,bool& TwoHands) const
{
    const auto* PC=Cast<AShadyportPlayerController>(GetController());
    if (!PC || PC->CashWeight<=0 || PC->GetPawn()!=this) return false;
    Centre=PC->CashCentre;
    HeightCm=PC->CashHeight;
    Weight=PC->CashWeight;
    TwoHands=PC->CashDirection>0 && PC->CashAmount>20000;
    return true;
}

int32 AShadyportPlayerController::PocketCash() const
{
    if (bCashHome) return Wallet.Credits;
    int32 Total=0;
    for (const auto& Item:FieldPack)
        if (Item.Kind==ShadyportFieldGrid::Cash) Total+=Item.Count;
    return Total;
}

bool AShadyportPlayerController::MoveCash(int32 Amount,bool Deposit)
{
    if (!HasAuthority() || GetNetMode()!=NM_Standalone || Amount<=0 || Amount>CashDeskSim::Stack ||
        (Deposit ? PocketCash()<Amount || CashBalance>ShadyportTrade::Limit-Amount : CashBalance<Amount)) return false;
    const int32 Next=CashBalance+(Deposit ? Amount : -Amount);
    if (bCashHome)
    {
        ShadyportCity::FBase Current;
        if (!Current.Load() || Current.Encode()!=Wallet.Encode() || (!Deposit && Current.Credits>ShadyportTrade::Limit-Amount)) return false;
        Current.Credits+=CashBalance-Next;
        Current.TableCash=Next;
        if (!Current.Save()) return false;
        Wallet=Current;
    }
    else
    {
        if (!FieldReady() || !AdminMode()) return false;
        if (Deposit)
        {
            TArray<int32> CashIds;
            for (const auto& Item:FieldPack)
                if (Item.Kind==ShadyportFieldGrid::Cash) CashIds.Add(Item.Id);
            ShadyportFieldGrid::TakeUnits(FieldPack,ShadyportFieldGrid::Cash,Amount);
            for (auto& Shortcut:FieldShortcuts)
                if (CashIds.Contains(Shortcut) && !FieldPack.ContainsByPredicate([Shortcut](const auto& Item){return Item.Id==Shortcut;})) Shortcut=0;
            ForceNetUpdate();
        }
        else if (!GrantFieldCash(Amount)) return false;
    }
    CashBalance=Next;
    bCashDirty=true;
    UE_LOG(LogTemp,Display,TEXT("CASH_TRANSFER delta=%d table=%d available=%d"),Deposit ? Amount : -Amount,Next,PocketCash());
    return true;
}

bool AShadyportPlayerController::CashKey(FKey Key,EInputEvent Event)
{
    const int32 Dir=Key==EKeys::E ? 1 : Key==EKeys::R ? -1 : 0;
    if (Event==IE_Released)
    {
        if (CashHeld==Dir) CashHeld=0;
        return false;
    }
    if (!bCashNear || !CashDesk.IsValid() || (Admin && Admin->bOpen)) return false;
    if (!bCashHome && Key==EKeys::T && AdminMode())
    {
        if (!CashDirection && !GrantFieldCash(CashDeskSim::Stack)) ClientMessage(ShadyportText::Show(TEXT("Cash transfer failed")));
        return true;
    }
    if (!Dir) return false;
    CashHeld=Dir;
    if (!CashDirection) CashDirection=Dir;
    return true;
}

void AShadyportPlayerController::CashTick(AShadyportCharacter& Runner)
{
    using namespace CashDeskSim;
    UWorld* World=GetWorld();
    if (!CashDesk.IsValid())
    {
        if (CashStart<0 || !Runner.GetCharacterMovement()->IsMovingOnGround()) return;
        bCashHome=World->GetAuthGameMode<AShadyportHomeMode>()!=nullptr;
        if (!bCashHome && !World->GetMapName().EndsWith(TEXT("Patio"))) { CashStart=-1; return; }
        if (!bCashHome && (!AdminMode() || !FieldReady())) return;
        CashStart=-1;
        if (bCashHome)
        {
            if (!Wallet.Load()) return;
            CashBalance=Wallet.TableCash;
        }
        auto* Notes=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Equipamento/Dinheiro/SM_CashStack.SM_CashStack"));
        auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        if (!Notes || !Cube) return;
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
        auto Slab=[&](FVector Point,FVector Size)
        {
            auto* Part=NewObject<UStaticMeshComponent>(Desk);
            Part->SetupAttachment(Root);
            Part->SetStaticMesh(Cube);
            Part->SetRelativeLocation(Point);
            Part->SetRelativeScale3D(Size/100.);
            Part->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Barro/M_hill.M_hill")));
            Part->SetCollisionProfileName(TEXT("BlockAll"));
            Part->RegisterComponent();
        };
        Slab({0,0,-2},{34,154,4});
        for (int X:{-13,13}) for (int Y:{-70,70}) Slab({double(X),double(Y),-41},{5,5,74});
        auto Make=[&]()
        {
            auto* Part=NewObject<UInstancedStaticMeshComponent>(Desk);
            Part->SetupAttachment(Root);
            Part->SetStaticMesh(Notes);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->RegisterComponent();
            return Part;
        };
        CashPile=Make();
        CashHand=Make();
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
        CashAmount=CashDirection=CashHeld=0;
    };
    if (!bCashNear && (CashDirection || CashHeld || CashAmount)) Stop();
    if (CashDirection && !CashAmount)
    {
        const bool Deposit=CashDirection>0;
        CashAmount=FMath::Min(Stack,Deposit ? PocketCash() : CashBalance);
        if (!CashAmount) Stop();
        else
        {
            CashStart=Now;
            bCashDone=false;
            CashHeight=Height(CashAmount);
            CashSlot=CashLayout.Target(Deposit ? CashAmount : -CashAmount);
            CashHand->SetVisibility(false);
            CashHand->ClearInstances();
            Add(*CashHand,CashAmount,CashSlot,FVector(0,0,-CashHeight*.5));
        }
    }
    if (CashAmount)
    {
        const bool Deposit=CashDirection>0;
        const int32 Low=CashBalance-((Deposit==bCashDone) ? CashAmount : 0);
        // An overflow hand-off uses the clear edge, never the occupied volume of stack ten.
        const bool Overflow=Low>=Cap;
        const FVector Target=Overflow ? FVector(-11,67,0) : Slot(CashSlot);
        const FVector Stand(-59,Target.Y,Local.Z);
        const FVector Delta=Stand-Local;
        if (!bCashDone && Delta.Size()>3. && CashWeight==0)
        {
            // Drive the normal locomotion layer during the short step to the selected pile.
            const double Dt=FMath::Max(.001,double(World->GetDeltaSeconds()));
            Runner.GetCharacterMovement()->Velocity=Desk.TransformVectorNoScale(Delta/Dt).GetClampedToMaxSize(135.);
            Runner.AddMovementInput(Desk.TransformVectorNoScale(Delta.GetSafeNormal()),.24f);
            if (Now-CashStart>1.8) Stop();
            return;
        }
        if (!CashWeight && !bCashDone) CashStart=Now;
        Runner.GetCharacterMovement()->StopMovementImmediately();
        Runner.SetActorRotation(Desk.Rotator());
        const double T=FMath::Clamp((Now-CashStart)/(Deposit ? 1.30 : ShadyportCashCadence::Duration),0.,1.);
        const double BaseZ=CashAmount<Stack && Low<Cap ? Height(Low%Stack) : 0.;
        const FVector Seat=Target+FVector(0,0,BaseZ+CashHeight*.5);
        if (Deposit)
        {
            const double Reach=FMath::SmoothStep(.18,.73,T);
            FVector Centre=FMath::Lerp(Stand+FVector(28,0,14),Seat,Reach);
            Centre.Z+=8.*FMath::Sin(PI*Reach)+FMath::SmoothStep(.75,1.,T)*12.;
            CashCentre=FTransform(Desk.GetRotation(),Desk.TransformPosition(Centre));
            CashWeight=FMath::Max(.001,FMath::SmoothStep(0.,.19,T)*(1.-FMath::SmoothStep(.78,1.,T)));
        }
        else
        {
            // The approved take starts 48 cm from the body on a 78 cm high desk.
            // Account for both rows and fractional bundles, fading back to the bag path.
            FTransform Clip=ShadyportCashCadence::Bundle(T);
            const FVector Offset(-Target.Y+Local.Y,Target.X-Local.X-48.,Seat.Z-4.5);
            Clip.AddToTranslation(Offset*(1.-FMath::SmoothStep(.39,.57,T)));
            const FTransform Anchor(FRotator(0,-90,0),FVector(Local.X,Local.Y,-78.));
            // Each instance already has a quarter turn in Add. Keep the table orientation at pickup.
            CashCentre=FTransform(FRotator(0,90,0))*Clip*Anchor*Desk;
            CashWeight=FMath::Max(.001,ShadyportCashCadence::Blend(T));
        }
        CashHand->SetWorldTransform(CashCentre);
        if (!bCashDone && (Deposit ? T>=.73 : T>=ShadyportCashCadence::Take))
        {
            if (!MoveCash(CashAmount,Deposit))
            {
                ClientMessage(ShadyportText::Show(TEXT("Cash transfer failed")));
                Stop();
                return;
            }
            bCashDone=true;
        }
        CashHand->SetVisibility(Deposit ? !bCashDone && T>=.15 : bCashDone && T<ShadyportCashCadence::Stowed);
        if (T>=1.)
        {
            const int32 Repeat=CashHeld;
            Stop();
            CashDirection=CashHeld=Repeat;
        }
    }
    if (bCashDirty)
    {
        CashPile->ClearInstances();
        CashLayout.Set(CashBalance);
        for (int32 I=0;I<Slots;++I) Add(*CashPile,CashLayout.Piles[I],I,Slot(I));
        bCashDirty=false;
        UE_LOG(LogTemp,Display,TEXT("CASH_DESK table=%d instances=%d"),CashBalance,CashPile->GetInstanceCount());
    }
#if !UE_BUILD_SHIPPING
#include "ShadyportCashProbe.inl"
#endif
}
