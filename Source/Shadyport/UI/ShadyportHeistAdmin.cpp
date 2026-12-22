#include "ShadyportHeistAdmin.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportFieldCache.h"
#include "ShadyportGameMode.h"
#include "Heists/ShadyportHouse.h"
#include "Heists/Missions/HeistMissions.h"
#include "Heists/Missions/MissionRules.h"
#include "Heists/Events/HeistEvents.h"
#include "Heists/Events/EventRules.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace ShadyportHeistAdmin
{
    namespace Jobs = BayHeists::Missions;
    namespace City = BayHeists::Events;
    namespace Grid = ShadyportFieldGrid;
    using MenuType = FShadyportAdminMenu;

    // Model IDs follow HouseBlocks.inl, including scenery without storage.
    static constexpr const TCHAR* Models[] = {
        TEXT("Drawers"), TEXT("Nightstand"), TEXT("Double wardrobe"), TEXT("Kitchen cabinet"),
        TEXT("Fridge"), TEXT("Bookcase"), TEXT("Wall safe"), TEXT("Small safe"), TEXT("Large safe"),
        TEXT("Cash register"), TEXT("Shop shelf"), TEXT("Glass display"), TEXT("Jewelry counter"),
        TEXT("ATM"), TEXT("Metal locker"), TEXT("Filing cabinet"), TEXT("Office desk"),
        TEXT("Pharmacy cabinet"), TEXT("Nursing cart"), TEXT("Evidence box"), TEXT("Gun cabinet"),
        TEXT("Wooden crate"), TEXT("Shipping container"), TEXT("Deposit boxes"), TEXT("Vault door"),
        TEXT("Gold cart"), TEXT("Door"), TEXT("Locked door"), TEXT("Card reader door"),
        TEXT("Breakable window"), TEXT("Gate"), TEXT("Alarm panel"), TEXT("Siren"), TEXT("Camera"),
        TEXT("Camera server"), TEXT("Alarm sensor"), TEXT("Counter"), TEXT("Bed"), TEXT("Sofa"),
        TEXT("Table"), TEXT("Hospital bed"), TEXT("Mission board")
    };
    static constexpr int32 ModelCount = UE_ARRAY_COUNT(Models);
    static_assert(ModelCount == 42);
    static constexpr const TCHAR* Commands[] = { TEXT("Restock site"), TEXT("Trigger alarm"), TEXT("Stop alarm") };
    static constexpr int32 Actions = UE_ARRAY_COUNT(Commands);
    // Shared with the furniture of the TestZone town.
    const TCHAR* PieceName(int32 Model) { return Models[Model]; }
    // The fridge is scenery, like everything from the vault door on but the gold cart.
    bool StoresLoot(int32 Model) { return (Model < 24 && Model != 4) || Model == 25; }

    static bool IsItem(int32 Kind)
    {
        return Kind == Grid::Silk || Kind == Grid::Watch ||
            (Kind >= BayHeists::PickKind && Kind <= Jobs::FirstPainting + 2 &&
             Kind != BayHeists::DispatchCodeKind && Grid::Valid(uint8(Kind)));
    }

    const TCHAR* Verb(int32 Index)
    {
        if (Index == Open) return TEXT("Open");
        if (Index == Item + BayHeists::DispatchCodeKind) return TEXT("Read code");
        if (Index < Piece) return TEXT("Add");
        if (Index < Site) return TEXT("Spawn");
        if (Index < Mission) return Commands[(Index - Site) % Actions];
        return TEXT("Start");
    }

    void Append(TArray<MenuType::FEntry>& Items)
    {
        auto Add = [&](int32 Category, int32 Index, const FString& Name, const FString& Detail)
        {
            Items.Add({Name, Detail, {}, Category, MenuType::TestAction, Index});
        };
        Add(MenuType::Testing, Open, TEXT("Heists"), TEXT("Loot, interiors, sites, missions and events"));
        for (int32 Kind = Grid::Silk; Kind <= Jobs::FirstPainting + 2; ++Kind)
        {
            if (!IsItem(Kind)) continue;
            const auto Def = Grid::Describe(uint8(Kind));
            Add(Loot, Item + Kind, Def.Name, Def.Detail);
        }
        Add(Loot, Item + BayHeists::DispatchCodeKind, TEXT("Shipping code"), TEXT("Dock Warehouse"));
        for (int32 Model = 0; Model < ModelCount; ++Model)
            Add(Pieces, Piece + Model, Models[Model], StoresLoot(Model) ? TEXT("Loot container") : TEXT("Scenery"));

        int32 Number = 0;
        for (int32 Id = 0; Id < BayHeists::SiteCount; ++Id)
        {
            const FString Name = UTF8_TO_TCHAR(BayHeists::Location(Id).Name);
            Number = Id && Name == UTF8_TO_TCHAR(BayHeists::Location(Id - 1).Name) ? Number + 1 : 1;
            const bool bStreet = Id >= City::FirstCrate && Id < City::FirstCrate + City::Crates;
            const FString Label = FString::Printf(TEXT("%s · %d"), bStreet ? TEXT("Street crate") : *Name, Number);
            for (int32 Action = 0; Action < Actions; ++Action)
                Add(Sites, Site + Id * Actions + Action, Label, Commands[Action]);
        }
        for (int32 Id = Jobs::FirstNight; Id <= Jobs::GoodWitness; ++Id)
            Add(Missions, Mission + Id, UHeistMissions::MissionName(Id),
                Jobs::Allowed(0, Id) ? TEXT("Thief") : Jobs::Allowed(1, Id) ? TEXT("Police") : TEXT("Civilian"));
        for (int32 Id = 0; Id < City::Count; ++Id)
            Add(Events, Event + Id, AHeistEvents::EventName(Id), TEXT("Replaces the current city event"));
    }

    static AShadyportHouse* FindSite(UWorld* World, int32 Id)
    {
        for (TActorIterator<AShadyportHouse> It(World); It; ++It)
            if (It->SiteId == Id) return *It;
        return nullptr;
    }

    void Apply(MenuType& Menu, AShadyportPlayerController& PC, AShadyportCharacter& Runner,
        int32 Index, FVector (*SpawnPoint)(const AShadyportCharacter&, float, float))
    {
        // RPC labels, paths and categories are client input. Only decode whitelisted IDs.
        Menu.Status = TEXT("Action unavailable");
        UWorld* World = PC.GetWorld();
        if (!World || !PC.HasAuthority() || !PC.AdminMode() || PC.GetPawn() != &Runner || Index < Item) return;
        if (Index == Item + BayHeists::DispatchCodeKind)
        {
            if (auto* Warehouse = FindSite(World, City::Warehouse); Warehouse && Warehouse->GrantCode(Runner))
                Menu.Status = FString::Printf(TEXT("Shipping code %04d"), Warehouse->DispatchCode);
        }
        else if (Index < Piece && IsItem(Index - Item))
        {
            const uint8 Kind = uint8(Index - Item);
            if (!PC.FieldReady()) Menu.Status = TEXT("Enter a city or TestZone to use the backpack.");
            else if (PC.GrantHeistItem(Kind))
                Menu.Status = FString::Printf(TEXT("Added to the backpack: %s"), *Grid::Describe(Kind).Name);
            else Menu.Status = TEXT("No space in backpack");
        }
        else if (Index >= Piece && Index < Piece + ModelCount)
        {
            const int32 Model = Index - Piece;
            TArray<FShadyportFieldItem> Stock;
            if (StoresLoot(Model))
                if (auto* Game = World->GetAuthGameMode<AShadyportGameMode>())
                    Stock.Add(FShadyportFieldItem{Game->AllocateFieldItem(), Grid::Cash, 0, false});
            // Present the long side of the 606 cm container so its centre is still in reach.
            const FVector At = SpawnPoint(Runner, 190.f, 0.f);
            const FRotator Facing(0.f, Runner.GetActorRotation().Yaw + (Model == 22 ? 90.f : 180.f), 0.f);
            auto* Box = AShadyportFieldCache::Create(*World, AShadyportFieldCache::Crate, At,
                Models[Model], MoveTemp(Stock), Facing);
            if (!Box) return;
            Box->HeistSite = -2 - Model;
            Box->SetBare(!StoresLoot(Model));
            Box->SetFurnitureState(0);
            Menu.Spawned.Add(Box);
            Menu.Status = FString::Printf(TEXT("Spawned: %s"), Models[Model]);
        }
        else if (Index >= Site && Index < Site + Actions * BayHeists::SiteCount)
        {
            const int32 Id = (Index - Site) / Actions;
            const int32 Action = (Index - Site) % Actions;
            if (auto* House = FindSite(World, Id))
                Menu.Status = House->AdminCommand(Action, Runner) ? TEXT("Site updated") : TEXT("Site busy");
        }
        else if (Index >= Mission + Jobs::FirstNight && Index <= Mission + Jobs::GoodWitness)
        {
            auto* Board = PC.FindComponentByClass<UHeistMissions>();
            if (!Board) return;
            if (!Board->ActiveName().IsEmpty()) { Menu.Status = TEXT("A mission is already active"); return; }
            Board->AdminMission(Index - Mission);
            Menu.Status = Board->ActiveName();
            if (Menu.Status.IsEmpty()) Menu.Status = TEXT("Mission unavailable for this profile or site");
        }
        else if (Index >= Event && Index < Event + City::Count)
        {
            if (auto* Manager = AHeistEvents::Find(World))
            {
                Manager->AdminStart(Index - Event);
                Menu.Status = Manager->Summary();
                if (Menu.Status.IsEmpty()) Menu.Status = TEXT("Event unavailable");
            }
        }
    }
}
