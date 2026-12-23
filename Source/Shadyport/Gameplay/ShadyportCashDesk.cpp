#include "ShadyportConnection.h"
#include "ShadyportInteraction.h"
#include "ShadyportLootGesture.h"
#include "ShadyportCharacter.h"
#include "ShadyportHomeMode.h"
#include "ShadyportText.h"
#include "ShadyportLootReveal.h"
#include "ShadyportFieldCache.h"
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
    if (Event==IE_Released || !bCashNear || !CashDesk.IsValid() || (Admin && Admin->bOpen)) return false;
    if (Key!=EKeys::E) return false;
    if (!CashAmount) CashPressed=GetWorld()->GetTimeSeconds();
    bCashTaking=true;
    return true;
}

void AShadyportPlayerController::PileTick(AShadyportCharacter& Runner)
{
    if (PileAsked<0) return;
    if (ShadyportLootGesture::Stands(Runner))
    {
        PileAsked=-1;
        if (auto* Cart=AShadyportFieldCache::Nearby(Runner); Cart && Cart->IsCart() && !FieldOpen()) ServerEmptyShelf(Cart);
    }
    else if (GetWorld()->GetTimeSeconds()-PileAsked>ShadyportLootReveal::DragPatience) PileAsked=-1;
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
        (bCashTaking || FShadyportInteractionRay(Runner).Score(
            Desk.TransformPosition(FVector(12,0,4)),FVector(38,75,22),Desk.GetRotation())<DBL_MAX);
    // The table changed by other means than a hand.
    if (CashLayout.Balance()!=CashBalance) { CashLayout.Set(CashBalance); bCashDirty=true; }
    auto Stop=[&]()
    {
        CashAmount=0;
        CashQueue.Reset();
        bCashTaking=false;
    };
    const bool bPile=CashQueue.Num()>1;
    // A pile is only taken standing still. What already left the table stays in the backpack.
    if ((bCashTaking || CashAmount) && (!bCashNear || (bPile && CashAmount && Runner.GetVelocity().Size()>ShadyportLootReveal::DragMoves)))
    {
        if (CashAmount) ShadyportLootGesture::Cancel(Runner);
        Stop();
    }
    if (bCashTaking && !CashAmount)
    {
        // Somebody arriving at the table gets a moment to stop.
        if (!ShadyportLootGesture::Stands(Runner)) { if (Now-CashPressed>ShadyportLootReveal::DragPatience) Stop(); }
        else
        {
            // As much as fits in the backpack, tried on a copy.
            const bool bRight=Runner.LeftHold();
            int32 Order[Slots+1]={},Room=0;
            auto Pack=FieldPack;
            int32 Id=MAX_int32-Slots-1;
            while (Room<=Slots && ShadyportFieldGrid::AddUnits(Pack,ShadyportFieldGrid::Cash,Stack,false,[&Id]{ return Id++; })) ++Room;
            // The runner looks along +X, so the left shoulder is towards -Y.
            int32 Count=CashLayout.Haul(Local.Y,65.,bRight ? 1 : -1,Room,Order);
            if (!Count) Count=CashLayout.Haul(Local.Y,DBL_MAX,bRight ? 1 : -1,FMath::Min(Room,1),Order);
            if (!Count)
            {
                if (CashBalance && !Room) ClientMessage(ShadyportText::Show(TEXT("No room for the cash")));
                Stop();
            }
            else
            {
                CashQueue=TArray<int32>(Order,Count);
                CashNext=0;
                CashStart=Now;
                CashAmount=CashLayout.Worth(Order[0]);
                TArray<FShadyportPileItem> Items;
                for (const int32 Place:CashQueue)
                {
                    const int32 Worth=CashLayout.Worth(Place);
                    auto& Item=Items.AddDefaulted_GetRef();
                    Item.Mesh=ShadyportLootGesture::Model(ShadyportFieldGrid::Cash,Worth);
                    Item.Home=FTransform(FRotator(0,90,0),Slot(Place)+FVector(0,0,Height(Worth)*.5))*Desk;
                }
                if (Count==1) ShadyportLootGesture::Play(Runner,ShadyportFieldGrid::Cash,CashAmount,Items[0].Home,false);
                else ShadyportLootGesture::PlayPile(Runner,MoveTemp(Items));
            }
        }
    }
    if (CashAmount)
    {
        // The money leaves the table as each object starts its jump to the hand. The gesture itself is only drawn.
        const double Gap=ShadyportLootReveal::DragGap(CashQueue.Num());
        while (CashQueue.IsValidIndex(CashNext) && Now-CashStart>=ShadyportLootReveal::SweepFirst+Gap*CashNext)
        {
            const int32 Place=CashQueue[CashNext++];
            CashAmount=CashLayout.Worth(Place);
            if (!CashAmount || !TakeCash(CashAmount))
            {
                ClientMessage(ShadyportText::Show(TEXT("No room for the cash")));
                ShadyportLootGesture::Cancel(Runner);
                Stop();
                break;
            }
            CashLayout.Take(Place);
        }
        if (CashAmount && Now-CashStart>=ShadyportLootGesture::Duration+Gap*(CashQueue.Num()-1)) Stop();
    }
    if (bCashDirty)
    {
        CashPile->ClearInstances();
        CashLoose->ClearInstances();
        for (int32 I=0;I<Slots;++I) if (CashLayout.Has(I)) AddBrick(*CashPile,I);
        Add(*CashLoose,CashLayout.Loose,Slots,Slot(Slots));
        bCashDirty=false;
        UE_LOG(LogTemp,Verbose,TEXT("CASH_DESK table=%d stacks=%d loose=%d"),CashBalance,CashPile->GetInstanceCount(),CashLoose->GetInstanceCount());
    }
#if !UE_BUILD_SHIPPING
#include "ShadyportCashProbe.inl"
#endif
}
