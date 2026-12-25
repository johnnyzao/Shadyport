#include "ShadyportBlockShop.h"
#include "ShadyportCombatKits.h"
#include "ShadyportInteraction.h"
#include "TimerManager.h"
#include "ShadyportHomeMode.h"
#include "ShadyportKeys.h"
#include "Engine/Texture2D.h"
#include "ShadyportCar.h"
#include "ShadyportFleetMeshes.h"
#include "ShadyportBlock.h"
#include "ShadyportAlpha.h"
#include "ShadyportHazeCanvas.h"
#include "ShadyportCity.h"
#include "ShadyportConnection.h"
#include "ShadyportShipyard.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "ShadyportSfx.h"
#include "ShadyportSlotArt.h"
#include "ShadyportStore.h"
#include "ShadyportAmmoCard.h"
#include "ShadyportTurntable.h"
#include "Engine/World.h"

namespace ShadyportDockStore
{
    constexpr int32 ShopItemCount=Shipyard::Count;
    constexpr int32 Prices[]={1400,450,1100,2200,1650,950,1900,1050,850};
    static_assert(ShopItemCount==9 && UE_ARRAY_COUNT(Prices)==ShopItemCount);
    // One full stack of each calibre, in the order of ShadyportFieldGrid::EAmmo.
    constexpr int32 AmmoPrices[]={60,140,180,225,120};
    static_assert(UE_ARRAY_COUNT(AmmoPrices)==ShadyportFieldGrid::AmmoCount);
    const TCHAR* const Sections[]={TEXT("Weapons"),TEXT("Ammo")};
    // The weapons that fire a calibre, for the panel of its card.
    FString Users(int32 Ammo)
    {
        FString Text;
        for (int32 I=0;I<Shipyard::Count;++I)
            if (ShadyportFieldGrid::AmmoOf(I)==ShadyportFieldGrid::AmmoBase+Ammo) Text+=(Text.IsEmpty() ? TEXT("") : TEXT("   ·   "))+FString(Shipyard::Designs[I].Name);
        return Text;
    }
    FString Digit(int32 I) { return ShadyportKeys::Name(ShadyportKeys::Slot(I)); }
    int32 Shortcut(const FKey& Key)
    {
        const int32 Slot=ShadyportKeys::SlotOf(Key);
        return Slot<Shipyard::Count ? Slot : INDEX_NONE;
    }
    const TCHAR* ItemName(int32 Id)
    {
        return Shipyard::Designs[Id].Name;
    }
    ShadyportStore::FHit Press(const AShadyportPlayerController& PC,const FShadyportBlockShop& Shop)
    {
        ShadyportStore::FPage Page;
        Shop.Page(PC,Page);
        return ShadyportStore::Under(Page,ShadyportStore::Pointer(PC));
    }
    bool Browse(const AShadyportPlayerController& PC,const FKey& Key,int32& Row,int32 Count)
    {
        const int32 Before=Row;
        if (!ShadyportStore::Move(Key,Row,Count)) return false;
        if (Row!=Before) ShadyportSfx::Menu(&PC,ShadyportSfx::EMenu::Move);
        return true;
    }
}

FShadyportBlockShop* FShadyportBlockShop::For(const AShadyportCharacter& P)
{
    if (P.IsBot() || P.GetNetMode()!=NM_Standalone) return nullptr;
    const auto* GS=P.GetWorld()->GetGameState<AShadyportGameState>();
    return GS && GS->Block ? &GS->Block->Shop : nullptr;
}

bool FShadyportBlockShop::Near(const AShadyportCharacter& P)
{
    // The TestZone desks also serve the players of an Alpha-Tester room, which For leaves out.
    const auto* GS=P.GetWorld() ? P.GetWorld()->GetGameState<AShadyportGameState>() : nullptr;
    const auto* Shop=GS && GS->Block && !P.IsBot() ? &GS->Block->Shop : nullptr;
    if (Shop && Shop->bLab)
        return FVector::Dist(P.GetActorLocation(),FShadyportBlock::Origin+EquipmentDesk+FVector(0,0,95))<340 &&
        FShadyportInteractionRay(P).Score(FShadyportBlock::Origin+EquipmentDesk+FVector(0,0,80),FVector(125,52,80))<DBL_MAX;
    const FVector Local=P.GetActorLocation()-FShadyportBlock::Origin-Counter;
    return Local.X<=0 && Local.X>=-288 && FMath::Abs(Local.Y)<164 && FMath::Abs(Local.Z-95)<105 &&
        FShadyportInteractionRay(P).Score(FShadyportBlock::Origin+Counter+FVector(0,0,80),FVector(48,155,80))<DBL_MAX;
}

bool FShadyportBlockShop::AtCars(const AShadyportCharacter& P) const
{
    return bLab && FVector::Dist(P.GetActorLocation(),FShadyportBlock::Origin+CarDesk+FVector(0,0,95))<340 &&
        // The showroom camera faces the car, so only require a sightline to enter.
        (View==EView::Showroom ||
            FShadyportInteractionRay(P).Score(FShadyportBlock::Origin+CarDesk+FVector(0,0,80),FVector(125,52,80))<DBL_MAX);
}

void FShadyportBlockShop::ClearFleet()
{
    for (auto& Car:Fleet) if (Car.IsValid()) Car->Destroy();
    PendingCars.Reset();
    Fleet.Reset();
    Deliveries.Reset();
}

int32 FShadyportBlockShop::ClearDeliveredCars(AShadyportPlayerController& PC)
{
    if (!PC.HasAuthority()) return 0;
    PendingCars.Remove(&PC);
    int32 Cleared=0;
    for (auto It=Deliveries.CreateIterator();It;++It)
    {
        const auto Ref=It.Key();
        auto* Car=Ref.Get();
        if (Car && (It.Value().Get()!=&PC || Car->Driver || Car->Seats()!=0)) continue;
        if (Car && !Car->RetireDelivery()) continue;
        Fleet.Remove(Ref);
        It.RemoveCurrent();
        if (Car) ++Cleared;
    }
    return Cleared;
}

void FShadyportBlockShop::BeginCarDraw(AShadyportPlayerController& PC)
{
    DrawCars.Reset();
    for (int32 Id:AShadyportCar::GarageCars)
        if (AShadyportCar::IsFourWheeled(Id)) DrawCars.Add(Id);
    if (DrawCars.IsEmpty())
    {
        SetView(PC,EView::Closed);
        PC.CityNotice(TEXT("Model unavailable"),true);
        return;
    }
    // A shuffled ring ends at index zero. The same ID drives the HUD and delivery.
    for (int32 I=DrawCars.Num()-1;I>0;--I) DrawCars.Swap(I,FMath::RandRange(0,I));
    DrawTime=0;
    SetView(PC,EView::CarDraw);
    PC.bShowMouseCursor=false;
    PC.SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    UE_LOG(LogTemp,Display,TEXT("TESTZONE_DRAW model=%d pool=%d"),DrawCars[0],DrawCars.Num());
}

float FShadyportBlockShop::ReelPosition() const
{
    const float Left=1.f-FMath::Clamp(DrawTime/SpinSeconds,0.f,1.f);
    return DrawCars.Num()*(2.f-.6f*Left*Left);
}

void FShadyportBlockShop::TickCarDraw(AShadyportPlayerController& PC,float Delta)
{
    if (View!=EView::CarDraw) return;
    DrawTime+=FMath::Min(Delta,.1f);
    const int32 Model=DrawCars[0];
    const bool Ready=ShadyportFleetMeshes::PrepareGarageCar(Model);
    if (DrawTime<SpinSeconds+RevealSeconds || (!Ready && DrawTime<15.f)) return;
    SetView(PC,EView::Closed);
    const auto* Runner=Cast<AShadyportCharacter>(PC.GetPawn());
    if (!Ready || !Runner || !Available(*Runner))
    {
        PC.CityNotice(TEXT("Car delivery unavailable"),true);
        return;
    }
    if (PC.HasAuthority()) DeliverCar(PC,Model,INDEX_NONE,true);
    else PC.ServerTestZoneCar(Model,INDEX_NONE,true);
}

void FShadyportBlockShop::BuyCar(AShadyportPlayerController& PC)
{
    if (!PC.AdminMode() || !bLab || Row<0 || Row>=AShadyportCar::GarageCount) return;
    const int32 Model=AShadyportCar::GarageCars[Row];
    const bool bShowroom=View==EView::Showroom;
    SetView(PC,EView::Closed);
    // From the catalogue the next colour is up to the shop.
    const int32 Coat=bShowroom ? ShownCoat : INDEX_NONE;
    if (PC.HasAuthority()) DeliverCar(PC,Model,Coat);
    else PC.ServerTestZoneCar(Model,Coat);
}

void FShadyportBlockShop::DeliverCar(AShadyportPlayerController& PC,int32 Model,int32 Coat,bool bStartDriving)
{
    auto* World=PC.GetWorld();
    if (!PC.HasAuthority() || PC.bAwaitingGarage || !PC.AdminMode() || !bLab || !AShadyportCar::IsGarageCar(Model) ||
        (bStartDriving && !AShadyportCar::IsFourWheeled(Model))) return;
    // A cold order waits for render buffers without blocking play. Revalidate
    // the controller, world and request on every retry, including after restart or car cleanup.
    PendingCars.Remove(&PC);
    auto* Runner=Cast<AShadyportCharacter>(PC.GetPawn());
    if (!Runner || !Available(*Runner)) return;
    if (!ShadyportFleetMeshes::PrepareGarageCar(Model))
    {
        const auto Token=++NextOrder;
        PendingCars.Add(&PC,Token);
        World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(&PC,[World,&PC,Token,Model,Coat,bStartDriving]
        {
            if (PC.GetWorld()!=World) return;
            auto* State=World->GetGameState<AShadyportGameState>();
            if (!State || !State->Block) return;
            auto& Shop=State->Block->Shop;
            if (Shop.PendingCars.FindRef(&PC)==Token) Shop.DeliverCar(PC,Model,Coat,bStartDriving);
        }));
        return;
    }
    auto& Lab=*World->GetGameState<AShadyportGameState>()->Block;
    // The host reads the TestZone banner. A guest receives the same line in their own HUD.
    const auto Say=[&](const FString& Text)
    {
        if (PC.IsLocalController()) Lab.Announce(World,Text);
        else PC.CityNotice(Text);
    };
    const bool bShared=ShadyportAlpha::Active(World);
    Fleet.RemoveAll([](const TWeakObjectPtr<AShadyportCar>& Car){ return !Car.IsValid(); });
    for (auto It=Deliveries.CreateIterator();It;++It) if (!It.Key().IsValid()) It.RemoveCurrent();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(TestZoneDelivery),false);
    TWeakObjectPtr<AShadyportCar> PreviousCar;
    for (const auto& Entry:Deliveries)
        if (Entry.Value.Get()==&PC) { PreviousCar=Entry.Key; break; }
    if (PreviousCar.IsValid())
    {
        if (PreviousCar->Driver || PreviousCar->Seats() || PreviousCar->HasRemainingRiders()) { Say(TEXT("Car delivery unavailable")); return; }
        if (PreviousCar->FieldStock.IsEmpty()) Query.AddIgnoredActor(PreviousCar.Get());
    }
    // Only reclaim abandoned deliveries when all bays are blocked.
    const int32 RetryBay=PreviousCar.IsValid() && !PreviousCar->FieldStock.IsEmpty() ? 1 : 0;
    for (int32 Attempt=0;Attempt<=RetryBay+int32(bShared);++Attempt)
    {
        for (int32 I : {2,1,3,0,4})
        {
            const FVector Spot=FShadyportBlock::Origin+FVector(-2300,-1320+660*I,73);
            if (AShadyportCar::IsParkingBlocked(*World,Model,Spot,Query)) continue;
            FActorSpawnParameters Spawn;
            Spawn.Owner=&PC;
            Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            auto* Car=World->SpawnActor<AShadyportCar>(Spot,FRotator::ZeroRotator,Spawn);
            if (!Car) continue;
            if (!Car->SelectFleetCar(Model))
            {
                Car->Destroy();
                Say(TEXT("Model unavailable"));
                return;
            }
            Car->SetCoat(AShadyportCar::Coats().IsValidIndex(Coat) ? Coat : NextCoat++%AShadyportCar::Coats().Num()); // each order comes in the next colour
            Car->SetGarageHome(Spot);
            Car->SetActorLocationAndRotation(Spot,FRotator::ZeroRotator);
            Car->ResetMotion();
            const FVector Before=Runner->GetActorLocation();
            if (bStartDriving)
            {
                Car->bEast=Runner->East();
                Runner->SetActorLocation(Spot+FVector(0,-Car->CollisionExtent().Y-80,25),false,nullptr,ETeleportType::TeleportPhysics);
                Runner->ServerUseVehicle(Car,FRotator::ZeroRotator);
                if (Runner->Ride!=Car || Car->Driver!=Runner)
                {
                    Runner->SetActorLocation(Before,false,nullptr,ETeleportType::TeleportPhysics);
                    Car->Destroy();
                    continue;
                }
                PC.SetControlRotation(Car->GetActorRotation());
                PC.ClientSetRotation(Car->GetActorRotation(),true);
            }
            if (PreviousCar.IsValid())
            {
                if (!PreviousCar->RetireDelivery(Car))
                {
                    if (bStartDriving)
                    {
                        Runner->Dismount(true);
                        Runner->SetActorLocation(Before,false,nullptr,ETeleportType::TeleportPhysics);
                    }
                    Car->Destroy();
                    Say(TEXT("Car delivery unavailable"));
                    return;
                }
                Deliveries.Remove(PreviousCar);
                Fleet.Remove(PreviousCar);
            }
            Fleet.Add(Car);
            Deliveries.Add(TWeakObjectPtr<AShadyportCar>(Car),TWeakObjectPtr<AShadyportPlayerController>(&PC));
            if (!bStartDriving && PC.IsLocalController()) ShadyportSfx::PurchaseCue(&PC);
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TESTZONE car=%d bay=%d"),Model,I+1);
            if (!bStartDriving) Say(FString::Printf(TEXT("%s   /   Spot 0%d"),Car->FleetName(),I+1));
            return;
        }
        if (Attempt<RetryBay)
        {
            Query.AddIgnoredActor(PreviousCar.Get());
            continue;
        }
        if (!bShared || Attempt!=RetryBay) break;
        const int32 Oldest=Fleet.IndexOfByPredicate([this](const TWeakObjectPtr<AShadyportCar>& Car)
        {
            const auto* Buyer=Deliveries.Find(Car);
            return Buyer && !Buyer->IsValid() && !Car->HasRemainingRiders() && !Car->Driver && Car->Seats()==0;
        });
        if (Oldest==INDEX_NONE) break;
        if (!Fleet[Oldest]->RetireDelivery()) break;
        Deliveries.Remove(Fleet[Oldest]);
        Fleet.RemoveAt(Oldest);
    }
    Say(TEXT("Spots occupied"));
}

bool FShadyportBlockShop::Available(const AShadyportCharacter& P)
{
    const auto* PS=P.GetPlayerState<AShadyportPlayerState>();
    return P.OnFootNow() && !P.HasCase() && PS && PS->Profile!=ShadyportCity::Civil;
}

bool FShadyportBlockShop::EmptyHands(const AShadyportCharacter& P)
{
    if (P.bHolstered && !P.Utility) return true;
    if (P.GetWorld() && P.GetWorld()->GetAuthGameMode<AShadyportHomeMode>()) return true;
    const auto* S=For(P);
    if (!S || P.Utility) return false;
    const int32 Current=P.DesignIndex();
    if (S->bLab)
    {
        const auto* PC=Cast<AShadyportPlayerController>(P.GetController());
        return !PC || !PC->FieldOwnsDesign(Current);
    }
    return S->Selected!=Current;
}

void FShadyportBlockShop::SetView(AShadyportPlayerController& PC,EView Next)
{
    if (Next==View) return;
    View=Next;
    if (Open())
    {
        if (auto* P=Cast<AShadyportCharacter>(PC.GetPawn())) P->SuspendMatchInput();
        Tab=0;
        bTurning=false;
        Row=View==EView::Showroom ? Shown : View==EView::Cars ? 0 : FMath::Max(0,View==EView::Shop ? Selected : Slots.IndexOfByKey(Selected));
    }
    PC.FlushPressedKeys();
    PC.bShowMouseCursor=Open();
    if (Open()) PC.SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)
        .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    else PC.SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
}

void FShadyportBlockShop::Reset(AShadyportPlayerController& PC,AShadyportCharacter& P)
{
    SetView(PC,EView::Closed);
    Slots.Reset();
    Selected=Previous=INDEX_NONE;
    P.bCompact=false;
    P.bHolstered=false;
    P.PrimaryDesign=0;
    P.SidearmDesign=1;
}

void FShadyportBlockShop::Select(int32 Id,AShadyportCharacter& P)
{
    if (!Slots.Contains(Id) || !Available(P)) return;
    if (P.Utility) P.ServerUtility(0);
    if (Selected==Id) return;
    Previous=Selected;
    Selected=Id;
    P.ReloadUntil=0;
    P.EquipUntil=0;
}

void FShadyportBlockShop::OpenTeams(AShadyportPlayerController& PC)
{
    SetView(PC,EView::Teams);
    // Continue keeps the current team, so a second press is enough to go back in.
    Row=ShadyportCombatKits::ContinueRow;
    LastKitHover=HoverKit(PC);
}

void FShadyportBlockShop::OpenKits(AShadyportPlayerController& PC)
{
    SetView(PC,EView::CombatKits);
    Row=FMath::Max(0,PC.RoomKit);
    LastKitHover=HoverKit(PC);
}

int32 FShadyportBlockShop::HoverKit(const AShadyportPlayerController& PC) const
{
    int32 W=0,H=0;
    float X=0,Y=0;
    PC.GetViewportSize(W,H);
    const float Scale=FMath::Min(W/1152.f,H/684.f);
    if (Scale<=0 || !PC.GetMousePosition(X,Y)) return INDEX_NONE;
    return ShadyportCombatKits::Hit(FVector2D(X-W*.5f,Y-H*.5f)/Scale,View==EView::Teams);
}

bool FShadyportBlockShop::Input(AShadyportPlayerController& PC,const FKey& Key)
{
    using namespace ShadyportDockStore;
    auto* P=Cast<AShadyportCharacter>(PC.GetPawn());
    if (View==EView::CarDraw) return true;
    if (View==EView::Teams || View==EView::CombatKits)
    {
        const bool Teams=View==EView::Teams;
        const int32 Count=Teams ? ShadyportCombatKits::TeamRows : ShadyportCombatKits::Count;
        if (!P) return true;
        if (Key==EKeys::Escape)
        {
            if (!Teams && ShadyportAlpha::Active(PC.GetWorld())) OpenTeams(PC);
        }
        else if (Key==EKeys::Down || Key==EKeys::MouseScrollDown || Key==EKeys::Right)
            Row=(Row+1)%Count;
        else if (Key==EKeys::Up || Key==EKeys::MouseScrollUp || Key==EKeys::Left)
            Row=(Row+Count-1)%Count;
        else if (Key==EKeys::Enter || Key==EKeys::LeftMouseButton)
        {
            if (Key==EKeys::LeftMouseButton)
            {
                const int32 Hit=HoverKit(PC);
                if (Hit==INDEX_NONE) return true;
                Row=Hit;
            }
            if (Teams)
            {
                if (Row<ShadyportCombatKits::ContinueRow)
                {
                    PC.ServerJoinTeam(Row);
                    ShadyportSfx::MenuCue(&PC,true);
                    Row=ShadyportCombatKits::ContinueRow;
                }
                else OpenKits(PC);
            }
            else if (PC.bChoosingReturn)
            {
                PC.RoomKit=Row;
                PC.ServerChooseReturn(Row);
            }
            else if (PC.ChooseCombatKit(*P,Row)) BeginCarDraw(PC);
            else PC.CityNotice(TEXT("No space in backpack"),true);
        }
        return true;
    }
    if (!P || !Available(*P))
    {
        if (Open()) { SetView(PC,EView::Closed); return true; }
        return false;
    }
    if (bLab && PC.AdminMode())
    {
        if (!Open() && AtCars(*P) && ShadyportKeys::Is(EShadyportAction::Use,Key))
        {
            SetView(PC,EView::Showroom);
            return true;
        }
        if (View==EView::Showroom)
        {
            const auto Pick=[&](int32& Value,int32 Next)
            {
                if (Value==Next) return;
                Value=Next;
                ShadyportSfx::Menu(&PC,ShadyportSfx::EMenu::Move);
            };
            constexpr int32 Cars=AShadyportCar::GarageCount;
            const int32 Coats=AShadyportCar::Coats().Num();
            const auto Step=[&](int32 By) { Pick(Row,(Row+Cars+By)%Cars); };
            if (Key==EKeys::Escape || ShadyportKeys::Is(EShadyportAction::Use,Key)) SetView(PC,EView::Closed);
            else if (Key==EKeys::Left || Key==EKeys::MouseScrollUp) Step(-1);
            else if (Key==EKeys::Right || Key==EKeys::MouseScrollDown) Step(1);
            else if (Key==EKeys::Up || Key==EKeys::Down) Pick(ShownCoat,(ShownCoat+Coats+(Key==EKeys::Down ? 1 : -1))%Coats);
            else if (Key==EKeys::Enter) BuyCar(PC);
            else if (Key==EKeys::LeftMouseButton)
            {
                const auto Hit=ShadyportTurntable::Under(ShadyportStore::Pointer(PC),Row);
                switch (Hit.Zone)
                {
                case ShadyportTurntable::EZone::Previous: Step(-1); break;
                case ShadyportTurntable::EZone::Next: Step(1); break;
                case ShadyportTurntable::EZone::Coat: Pick(ShownCoat,Hit.Coat); break;
                case ShadyportTurntable::EZone::Buy: BuyCar(PC); break;
                case ShadyportTurntable::EZone::Bar: break;
                default: bTurning=true; break;
                }
            }
            return true;
        }
        if (View==EView::Cars)
        {
            constexpr int32 Count=AShadyportCar::GarageCount;
            if (Key==EKeys::Escape || ShadyportKeys::Is(EShadyportAction::Use,Key)) SetView(PC,EView::Closed);
            else if (Browse(PC,Key,Row,Count)) return true;
            else if (Key==EKeys::Enter) BuyCar(PC);
            else if (Key==EKeys::LeftMouseButton)
            {
                const auto Hit=Press(PC,*this);
                if (Hit.Is(ShadyportStore::EZone::Back)) SetView(PC,EView::Closed);
                if (Hit.Is(ShadyportStore::EZone::Card)) Row=Hit.Index;
                if (Hit.Is(ShadyportStore::EZone::Card) || Hit.Is(ShadyportStore::EZone::Action)) BuyCar(PC);
            }
            return true;
        }
    }
    const int32 Slot=Shortcut(Key);
    // The wheel always scrolls an open panel. Outside, the chosen keys cycle the gear.
    const bool Next=!Open() && ShadyportKeys::Is(EShadyportAction::NextItem,Key);
    const bool Back=!Open() && ShadyportKeys::Is(EShadyportAction::PreviousItem,Key);
    if (!Open())
    {
        if (ShadyportKeys::Is(EShadyportAction::Use,Key) && Near(*P)) SetView(PC,EView::Shop);
        else if (bLab) return false;
        else if (ShadyportKeys::Is(EShadyportAction::Inventory,Key)) SetView(PC,EView::Inventory);
        else if (P->Utility) return false; // Caldera handles its own selection.
        else if (Slot!=INDEX_NONE)
        {
            if (Slots.IsValidIndex(Slot))
            {
                const int32 Id=Slots[Slot];
                const bool bSame=Selected==Id;
                Select(Id,*P);
                if (Id<Shipyard::Count && Id==P->DesignIndex())
                    P->SelectDesign(uint8(Id),bSame);
            }
        }
        else if (ShadyportKeys::Is(EShadyportAction::Swap,Key)) Select(Previous,*P);
        else if (Next || Back)
        {
            const int32 I=Slots.IndexOfByKey(Selected);
            if (I!=INDEX_NONE) Select(Slots[(I+Slots.Num()+(Next?1:-1))%Slots.Num()],*P);
        }
        else return false;
        return true;
    }

    const bool Buying=View==EView::Shop;
    const auto Section=[&](int32 Wanted)
    {
        if (Wanted==Tab) return;
        Tab=Wanted;
        Row=0;
        ShadyportSfx::Menu(&PC,ShadyportSfx::EMenu::Tab);
    };
    if (bLab && Buying && Key==EKeys::Tab) { Section(1-Tab); return true; }
    if (Key==EKeys::Escape || ShadyportKeys::Is(EShadyportAction::Use,Key) ||
        ShadyportKeys::Is(EShadyportAction::Inventory,Key) || (Buying && !bLab && !Near(*P)))
        SetView(PC,EView::Closed);
    else if (Browse(PC,Key,Row,SellsAmmo() ? int32(ShadyportFieldGrid::AmmoCount) : ShopItemCount)) return true;
    else if (Slot!=INDEX_NONE && !bLab)
    {
        if (Buying)
        {
            const int32 From=Slots.IndexOfByKey(Row);
            if (From!=INDEX_NONE && Slots.IsValidIndex(Slot)) Slots.Swap(From,Slot);
        }
        else if (Slots.IsValidIndex(Slot)) { Row=Slot; Select(Slots[Slot],*P); }
    }
    else if (Key==EKeys::Enter || Key==EKeys::LeftMouseButton)
    {
        if (Key==EKeys::LeftMouseButton)
        {
            const auto Hit=Press(PC,*this);
            if (Hit.Is(ShadyportStore::EZone::Back)) { SetView(PC,EView::Closed); return true; }
            if (Hit.Is(ShadyportStore::EZone::Tab)) { Section(Hit.Index); return true; }
            if (Hit.Is(ShadyportStore::EZone::Card)) Row=Hit.Index;
            else if (!Hit.Is(ShadyportStore::EZone::Action)) return true;
        }
        if (SellsAmmo())
        {
            if (PC.BuyTestZoneAmmo(Row))
            {
                ShadyportStore::Fire();
                ShadyportSfx::PurchaseCue(&PC);
            }
            else PC.CityNotice(TEXT("No space in backpack"),true);
            return true;
        }
        const bool bNewPurchase=Buying && !Slots.Contains(Row);
        if (bLab)
        {
            if (PC.EquipTestZoneItem(*P,Row))
            {
                Slots.AddUnique(Row);
                Selected=Row;
                ShadyportStore::Fire();
                if (bNewPurchase) ShadyportSfx::PurchaseCue(&PC);
                else ShadyportSfx::MenuCue(&PC,true);
            }
            else PC.CityNotice(TEXT("No space in backpack"),true);
            return true;
        }
        if (Buying) Slots.AddUnique(Row);
        else if (!Slots.IsValidIndex(Row)) return true;
        Select(Buying ? Row : Slots[Row],*P);
        ShadyportStore::Fire();
        if (bNewPurchase) { ShadyportSfx::PurchaseCue(&PC); return true; }
        ShadyportSfx::MenuCue(&PC,true);
    }
    return true;
}

void FShadyportBlockShop::Page(const AShadyportPlayerController& PC,ShadyportStore::FPage& Out) const
{
    using namespace ShadyportDockStore;
    Out.Row=Row;
    if (View==EView::Cars)
    {
        Out.Hints.Add({TEXT("Enter"),TEXT("Spawn")});
        if (Row>=0 && Row<AShadyportCar::GarageCount) ShadyportFleetMeshes::PrepareGarageCar(AShadyportCar::GarageCars[Row]);
        Out.Title=TEXT("Choose a car");
        Out.Corner=TEXT("TestZone");
        Out.Note=TEXT("Delivered to the first free spot.");
        static const TCHAR* Models[]={TEXT("Sports car"),TEXT("Motorcycle"),TEXT("Motorcycle"),TEXT("SUV"),TEXT("Hot hatch"),TEXT("Sedan"),TEXT("Sports car"),TEXT("Sports car"),TEXT("Sports car"),TEXT("Sports car"),TEXT("Van"),TEXT("Pickup")};
        static_assert(UE_ARRAY_COUNT(Models)==AShadyportCar::GarageCount);
        for (int32 I:AShadyportCar::GarageCars)
            Out.Cards.Add({ShadyportStudio::Car(I+1),AShadyportCar::FleetName(I),Models[I-AShadyportCar::FirstGarageCar]});
        Out.Action=[](int32) { return FString(TEXT("Spawn")); };
        Out.Hints.Add({FString(TEXT("Esc")),TEXT("Close")});
        return;
    }
    Out.Hints.Add({TEXT("Enter"),View==EView::Inventory || (!SellsAmmo() && View==EView::Shop && Slots.Contains(Row)) ? TEXT("Equip") : TEXT("Buy")});
    const bool Buying=View==EView::Shop;
    Out.Title=Buying ? TEXT("Buy equipment") : TEXT("Inventory");
    Out.Corner=Buying ? FString(TEXT("Unlimited balance")) : FString::Printf(TEXT("%d of 10 shortcuts"),Slots.Num());
    Out.Note=bLab ? TEXT("Buying equips the item and stores the previous one in your backpack.") :
        Buying && Slots.Contains(Row) && Slots.Num()>1 ? TEXT("To move the highlighted item, press the key of another occupied slot.") :
        Buying ? TEXT("Each purchase takes the next free shortcut.") : TEXT("To buy more items, visit the shop on the right, past the car.");
    if (bLab && Buying)
    {
        Out.Tab=Tab;
        for (const auto* Name:Sections) Out.Tabs.Add(Name);
        Out.Hints.Add({TEXT("Tab"),TEXT("Section")});
    }
    if (SellsAmmo())
    {
        Out.Note=TEXT("Each purchase puts one full stack in your backpack.");
        for (int32 I=0;I<ShadyportFieldGrid::AmmoCount;++I)
        {
            const uint8 Kind=uint8(ShadyportFieldGrid::AmmoBase+I);
            auto& Card=Out.Cards.AddDefaulted_GetRef();
            Card.Photo=ShadyportStudio::Ammo(I);
            Card.Name=ShadyportFieldGrid::Describe(Kind).Name;
            Card.Detail=FString::Printf(TEXT("Ammunition · ×%d"),ShadyportFieldGrid::StackLimit(Kind));
            Card.Price=FString::Printf(TEXT("%d cr"),AmmoPrices[I]);
            Card.Body=Users(I);
        }
        Out.Action=[](int32) { return FString(TEXT("Buy")); };
        Out.Hints.Add({FString(TEXT("Esc")),TEXT("Close")});
        return;
    }
    const auto Held=[this,&PC](int32 Id) { return bLab ? PC.FieldOwnsDesign(Id) : Id==Selected; };
    for (int32 I=0;I<ShopItemCount;++I)
    {
        const int32 Id=Buying ? I : Slots.IsValidIndex(I) ? Slots[I] : INDEX_NONE;
        auto& Card=Out.Cards.AddDefaulted_GetRef();
        if (Id==INDEX_NONE)
        {
            Card.Name=TEXT("Empty");
            Card.Corner=Digit(I);
            Card.bEmpty=true;
            continue;
        }
        const int32 Slot=Slots.IndexOfByKey(Id);
        Card.Photo=ShadyportStudio::Weapon(Id);
        Card.Name=ItemName(Id);
        Card.Detail=FString(TEXT("Weapon   /   "))+Shipyard::Designs[Id].Finish;
        if (Buying) Card.Price=FString::Printf(TEXT("%d cr"),Prices[Id]);
        if (Slot!=INDEX_NONE && Held(Id)) Card.Mark=bLab ? TEXT("Equipped") : TEXT("In use");
        if (Slot!=INDEX_NONE && !bLab) Card.Corner=Digit(Slot);
    }
    Out.Action=[this,Buying](int32 I)
    {
        if (!Buying && !Slots.IsValidIndex(I)) return FString();
        return FString(Buying && !Slots.Contains(I) ? TEXT("Buy") : TEXT("Equip"));
    };
    Out.Hints.Add({FString(TEXT("Esc")),TEXT("Close")});
}

void FShadyportBlockShop::DrawGear(const ShadyportHUDCanvas::FHaze& B,const AShadyportCharacter& P) const
{
    using namespace ShadyportDockStore;
    using namespace ShadyportHUDCanvas;
    const float W=B.Canvas.SizeX/B.Scale,H=B.Canvas.SizeY/B.Scale;
    if (P.Ride || P.HasCase() || P.Utility) return;
    if (Slots.IsEmpty())
    {
        B.Say(TEXT("Empty hands"),W-72,H-93,24,Paper,260,2);
        B.Say(bLab ? ShadyportKeys::Name(EShadyportAction::Admin)+TEXT("   Equipment") : TEXT("Shop on the right, past the car"),W-72,H-63,18,Sand,320,2);
        return;
    }
    for (int32 I=0;I<Slots.Num();++I)
    {
        const int32 Id=Slots[I];
        const float X=W-26-144*(FMath::Min(5,Slots.Num()-5*(I/5))-I%5);
        const float Y=H-96-(Slots.Num()>5 && I<5 ? 78 : 0);
        const bool Active=Selected==Id;
        const auto Color=Active ? Sand : Paper;
        B.Box(X,Y,138,72,Night.CopyWithNewOpacity(Active ? .84f : .65f));
        if (Active) B.Frame(X,Y,138,72,Sand,2);
        const float U=X+69,V=Y+26;
        ShadyportSlotArt::ItemGlyph(Id,
            [&](float A,float D,float E,float F){B.Box(U+A,V+D,E,F,Color);},
            [&](float A,float D,float E,float F,float T){B.Line(U+A,V+D,U+E,V+F,Color,T);},
            [&](float A,float D,float R){B.Shape(U+A,V+D,R,false,Color);});
        FShadyportAmmoCard::For(P,Id).Draw(B,ItemName(Id),X,Y+72,138,Active,1.25f);
    }
}
