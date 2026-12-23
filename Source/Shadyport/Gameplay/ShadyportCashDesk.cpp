#include "ShadyportConnection.h"
#include "ShadyportLootGesture.h"
#include "ShadyportCharacter.h"
#include "ShadyportHomeMode.h"
#include "ShadyportText.h"
#include "ShadyportAdminMenu.h"
#include "ShadyportBlock.h"
#include "ShadyportGameState.h"
#include "ShadyportTestTown.h"
#include "Components/InstancedStaticMeshComponent.h"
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
    // A full stack on the table is one light mesh. The detailed bundles stay for the remainder.
    void AddBrick(UInstancedStaticMeshComponent& Mesh,int32 Index)
    {
        FRandomStream Random(412+Index*31);
        const FVector Shift(Random.FRandRange(-.1f,.1f),Random.FRandRange(-.12f,.12f),0);
        Mesh.AddInstance(FTransform(FRotator(0,(Index%2 ? 270. : 90.)+Random.FRandRange(-.8f,.8f),0),Slot(Index)+Shift));
    }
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
        const auto* State=World->GetGameState<AShadyportGameState>();
        if (!AdminMode() || !FieldReady() || !State || !State->Block || !State->Block->Shop.bLab) return;
        CashStart=-1;
        CashBalance=Cap;
        auto* Notes=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Equipment/Cash/SM_CashStack.SM_CashStack"));
        auto* Brick=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Equipment/Cash/SM_CashBrick.SM_CashBrick"));
        auto* Table=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Equipment/Cash/SM_CashTable.SM_CashTable"));
        if (!Notes || !Brick || !Table) return;
        // The desk looks away from the player, and the table is 12 cm further along than its origin.
        const FTransform Place=ShadyportTestTown::CashTable();
        const FRotator Rotation(0,Place.Rotator().Yaw+180,0);
        const FVector Origin=FShadyportBlock::Origin+Place.GetLocation()-Rotation.Vector()*12.+FVector(0,0,78);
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
        CashAmount=0;
        bCashTaking=bCashHeld=false;
    };
    if (!bCashNear && (bCashTaking || bCashHeld || CashAmount))
    {
        if (CashAmount && !bCashDone) ShadyportLootGesture::Cancel(Runner);
        Stop();
    }
    if (bCashTaking && !CashAmount)
    {
        CashAmount=FMath::Min(Stack,CashBalance);
        if (!CashAmount) Stop();
        else
        {
            CashStart=Now;
            bCashDone=false;
            CashSlot=CashLayout.Target();
            const FTransform Seat(FRotator(0,90,0),Slot(CashSlot)+FVector(0,0,Height(CashAmount)*.5));
            ShadyportLootGesture::Play(Runner,ShadyportFieldGrid::Cash,CashAmount,Seat*Desk,false);
        }
    }
    if (CashAmount)
    {
        // The money leaves the table as the object starts its jump to the hand. The gesture itself is only drawn.
        const double T=(Now-CashStart)/ShadyportLootGesture::Duration;
        if (!bCashDone && T>=ShadyportLootGesture::Leave)
        {
            if (!TakeCash(CashAmount))
            {
                ClientMessage(ShadyportText::Show(TEXT("No room for the cash")));
                ShadyportLootGesture::Cancel(Runner);
                Stop();
            }
            bCashDone=true;
        }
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
