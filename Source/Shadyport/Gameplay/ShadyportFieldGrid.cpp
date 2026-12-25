#include "ShadyportFieldGrid.h"
#include "Heists/TierTwo.h"
#include "ShadyportShipyard.h"
#include "ShadyportTrade.h"
#include "ShadyportCaldera.h"
static_assert(Caldera::Count==7);

namespace
{
    struct FTraits
    {
        const TCHAR* Detail;
        uint8 Rarity;
        uint8 Width;
        uint8 Height;
    };

    static_assert(ShadyportFieldGrid::Capacity==ShadyportTrade::BackpackCells);
    constexpr FTraits TradeTraits[]={
        {TEXT(""),0,0,0},
        // One bag, five levels. The rarity tells them apart.
        {TEXT("Backpack"),0,2,1},
        {TEXT("Backpack"),1,2,1},
        {TEXT("Backpack"),2,2,2},
        {TEXT("Backpack"),3,2,2},
        {TEXT("Backpack"),5,2,1},
        {TEXT(""),0,0,0},
        {TEXT("Vest"),1,2,2},
        {TEXT("Vest"),2,2,2},
        {TEXT("Vest"),3,2,2},
        {TEXT("Vest"),5,2,2},
        {TEXT(""),0,0,0},
        {TEXT(""),0,0,0},
        {TEXT("Repair Kit"),2,2,1},
        {TEXT(""),0,0,0},
        {TEXT(""),0,0,0},
        {TEXT(""),0,0,0},
        {TEXT("Medic kit"),2,2,1},
        {TEXT("Cocaine"),3,1,1},
        {TEXT("Armor plate"),1,1,1},
        {TEXT("Self-revive while knocked"),ShadyportFieldGrid::Legendary,2,1},
        {TEXT("Restores 50 HP over 4 s"),1,1,1}
    };
    static_assert(UE_ARRAY_COUNT(TradeTraits)==ShadyportTrade::Count);
    static_assert([] {
        for (int Id=ShadyportTrade::FirstStock;Id<ShadyportTrade::Count;++Id)
            if (ShadyportTrade::Valid(Id) && TradeTraits[Id].Width*TradeTraits[Id].Height!=ShadyportTrade::Size[Id-ShadyportTrade::FirstStock]) return false;
        return true;
    }());
    static_assert(ShadyportTrade::Count<=ShadyportFieldGrid::WeaponBase);
    static_assert(ShadyportFieldGrid::Cash<ShadyportFieldGrid::UtilityBase);
    static_assert(ShadyportFieldGrid::UtilityBase+Caldera::Count<=ShadyportFieldGrid::PouchBase);
    static_assert(ShadyportFieldGrid::Epic+ShadyportFieldGrid::PouchCount==ShadyportFieldGrid::RarityCount);

    constexpr const TCHAR* PouchDetails[]={
        TEXT("Keeps 2 slots of consumables when you die"),
        TEXT("Keeps 4 slots of consumables when you die"),
        TEXT("Keeps 6 slots of consumables when you die")
    };
    static_assert(UE_ARRAY_COUNT(PouchDetails)==ShadyportFieldGrid::PouchCount);
    static_assert(ShadyportFieldGrid::WeaponBase+Shipyard::Count<=ShadyportFieldGrid::Silk);

    struct FAmmo
    {
        const TCHAR* Name;
        int32 Stack;
    };

    // Approved pictures: Assets/Equipment/Ammo/Icons2D/municoes.json. Stack sizes set by the player.
    constexpr FAmmo Ammunition[]={
        {TEXT("Pistol Ammo"),60},
        {TEXT("SMG Ammo"),144},
        {TEXT("Rifle Ammo"),120},
        {TEXT("Sniper Ammo"),15},
        {TEXT("Shotgun Shells"),24}
    };
    static_assert(UE_ARRAY_COUNT(Ammunition)==ShadyportFieldGrid::AmmoCount);
    static_assert(ShadyportFieldGrid::UtilityBase+Caldera::Count<=ShadyportFieldGrid::AmmoBase);

    FTraits Traits(uint8 Kind)
    {
        using namespace ShadyportFieldGrid;
        if (const auto* V=BayHeists::FindValuable(Kind))
            return {TEXT("Valuables"),uint8(V->Rarity),uint8(V->Width),uint8(V->Height)};
        if (Kind==133) return {TEXT("Valuables"),3,2,1};
        if (Kind==134) return {TEXT("Valuables"),4,3,2};
        if (Kind>=135 && Kind<=137) return {TEXT("Valuables"),4,2,1};
        if (Kind==132) return {TEXT("Valuables"),5,3,2};
        if (IsUtility(Kind)) return {TEXT("Utility"),2,1,1};
        if (IsAmmo(Kind)) return {TEXT("Ammunition"),Uncommon,1,1};
        if (IsPouch(Kind)) return {PouchDetails[Kind-PouchBase],uint8(Epic+Kind-PouchBase),1,1};
        if (Kind==ShadyportTrade::Adrenaline) return {TEXT("40 HP + 25 temporary HP for 15 s"),Legendary,1,1};
        if (Kind==ShadyportTrade::Regenerator) return {TEXT("Restores 80 HP over 8 s"),Legendary,1,1};
        if (ShadyportTrade::Valid(Kind)) return TradeTraits[Kind];
        if (IsWeapon(Kind))
        {
            const int32 Design=Kind-WeaponBase;
            return {IsPistol(Kind) ? TEXT("Pistol") : TEXT("Primary weapon"),LowestRarity(Design),2,1};
        }
        switch (Kind)
        {
        case Silk: return {TEXT("Fabric Shop"),1,1,1};
        case Watch: return {TEXT("Jewelry Store"),3,2,1};
        case Case: return {TEXT("Bank valuables"),3,2,2};
        case Cash: return {TEXT("Banknotes"),1,1,1};
        case 100: return {TEXT("Safe tool"),1,1,1};
        case 101: return {TEXT("Pry tool"),1,2,1};
        case 106: return {TEXT("Three uses"),3,2,2};
        case 102: case 103: case 104: case 105: case 107: case 108: return {TEXT("Access"),2,1,1};
        default: return {TEXT(""),0,0,0};
        }
    }

    bool Fits(int32 Cell,const FTraits& Shape)
    {
        using namespace ShadyportFieldGrid;
        return Shape.Width && Shape.Height && Cell>=0 && Cell<Capacity &&
            Cell%Columns+Shape.Width<=Columns && Cell/Columns+Shape.Height<=Rows;
    }

    bool Overlaps(int32 A,const FTraits& ShapeA,int32 B,const FTraits& ShapeB)
    {
        using ShadyportFieldGrid::Columns;
        const int32 AX=A%Columns,AY=A/Columns,BX=B%Columns,BY=B/Columns;
        return AX<BX+ShapeB.Width && BX<AX+ShapeA.Width && AY<BY+ShapeB.Height && BY<AY+ShapeA.Height;
    }
}

uint8 ShadyportFieldGrid::AmmoOf(int32 Design)
{
    // Same order as Shipyard::Designs.
    static constexpr EAmmo Calibres[]={RifleAmmo,PistolAmmo,ShotgunShells,SniperAmmo,RifleAmmo,SMGAmmo,ShotgunShells,SMGAmmo,PistolAmmo};
    static_assert(UE_ARRAY_COUNT(Calibres)==Shipyard::Count);
    return Design>=0 && Design<Shipyard::Count ? uint8(AmmoBase+Calibres[Design]) : 0;
}

uint8 ShadyportFieldGrid::LowestRarity(int32 Design)
{
    if (Design<0 || Design>=Shipyard::Count) return Common;
    // By weapon name so new designs need no entry here unless they are a sniper or a rifle.
    const FString Name=Shipyard::Designs[Design].Name;
    if (Name==TEXT("AWX")) return Covert;
    if (Name==TEXT("KA-47") || Name==TEXT("MK4-A")) return Epic;
    return Common;
}

bool ShadyportFieldGrid::AllowsRarity(int32 Design,uint8 Rarity)
{
    return Rarity<RarityCount && Rarity>=LowestRarity(Design);
}

uint8 ShadyportFieldGrid::ClampRarity(int32 Design,uint8 Rarity)
{
    return uint8(FMath::Clamp<int32>(Rarity,LowestRarity(Design),Legendary));
}

bool ShadyportFieldGrid::IsWeapon(uint8 Kind)
{
    return Kind>=WeaponBase && Kind<WeaponBase+Shipyard::Count;
}

bool ShadyportFieldGrid::IsPistol(uint8 Kind)
{
    return IsWeapon(Kind) && Shipyard::IsPistol(Kind-WeaponBase);
}

bool ShadyportFieldGrid::IsVest(uint8 Kind)
{
    return Kind>=ShadyportTrade::Harbor && Kind<=ShadyportTrade::Riverside;
}

bool ShadyportFieldGrid::Valid(uint8 Kind)
{
    return Traits(Kind).Width>0;
}

ShadyportFieldGrid::FDefinition ShadyportFieldGrid::Describe(uint8 Kind)
{
    const FTraits Shape=Traits(Kind);
    if (!Shape.Width) return {};

    if (IsUtility(Kind)) return {Caldera::Label(Kind-UtilityBase),Shape.Detail,0,Shape.Rarity};
    if (IsAmmo(Kind)) return {Ammunition[Kind-AmmoBase].Name,Shape.Detail,0,Shape.Rarity};
    if (IsPouch(Kind)) return {TEXT("Pouch"),Shape.Detail,0,Shape.Rarity};
    if (const auto* V=BayHeists::FindValuable(Kind))
        return {UTF8_TO_TCHAR(V->Name),Shape.Detail,V->Credits,Shape.Rarity,Shape.Width,Shape.Height};
    FString Name;
    int32 Value=0;
    if (ShadyportTrade::TrialKit(Kind)) Name=ShadyportTrade::ItemName(Kind);
    else if (ShadyportTrade::Valid(Kind))
    {
        Name=ShadyportTrade::ItemName(Kind);
        Value=ShadyportTrade::Price[Kind];
    }
    else if (IsWeapon(Kind))
    {
        const int32 Design=Kind-WeaponBase;
        Name=Shipyard::Designs[Design].Name;
    }
    else
    {
        switch (Kind)
        {
        case Silk: Name=TEXT("Silk"); Value=ShadyportTrade::Goods{1,0}.Value(); break;
        case Watch: Name=TEXT("Watch"); Value=ShadyportTrade::Goods{0,1}.Value(); break;
        case Case: Name=TEXT("Bag"); Value=1200; break;
        case Cash: Name=TEXT("Cash"); Value=1; break;
        case 100: Name=TEXT("Lockpick"); break;
        case 101: Name=TEXT("Crowbar"); break;
        case 106: Name=TEXT("Drill"); break;
        case 102: case 103: case 104: Name=FString::Printf(TEXT("Corner Store %d key"),int32(Kind)-101); break;
        case 105: Name=TEXT("Medical pass"); break;
        case 107: Name=TEXT("Police pass"); break;
        case 108: Name=TEXT("Bank pass"); break;
        case 133: Name=TEXT("Evidence bag"); Value=1000; break;
        case 134: Name=TEXT("Special cargo"); Value=1500; break;
        case 135: Name=TEXT("Red sails"); Value=2500; break;
        case 136: Name=TEXT("Blue lighthouse"); Value=2500; break;
        case 137: Name=TEXT("White bridge"); Value=2500; break;
        case 132: Name=TEXT("Bahia crown"); Value=15000; break;
        }
    }
    return {Name,Shape.Detail,Value,Shape.Rarity,Shape.Width,Shape.Height};
}

bool ShadyportFieldGrid::CanPlace(const TArray<FShadyportFieldItem>& Items,const FShadyportFieldItem& Item,int32 Cell,int32 IgnoreId)
{
    const FTraits Shape=Traits(Item.Kind);
    if (Item.Id<=0 || !Fits(Cell,Shape)) return false;
    for (const FShadyportFieldItem& Present : Items)
    {
        if (Present.Cell==HotbarCell || (IgnoreId>0 && Present.Id==IgnoreId)) continue;
        const FTraits OtherShape=Traits(Present.Kind);
        if (Present.Id<=0 || !Fits(Present.Cell,OtherShape) || Overlaps(Cell,Shape,Present.Cell,OtherShape)) return false;
    }
    return true;
}

int32 ShadyportFieldGrid::FirstFit(const TArray<FShadyportFieldItem>& Items,const FShadyportFieldItem& Item,int32 IgnoreId)
{
    for (int32 Cell=0;Cell<Capacity;++Cell)
        if (CanPlace(Items,Item,Cell,IgnoreId)) return Cell;
    return INDEX_NONE;
}

bool ShadyportFieldGrid::Insert(TArray<FShadyportFieldItem>& Items,FShadyportFieldItem Item,int32 Cell)
{
    if (Items.ContainsByPredicate([&Item](const FShadyportFieldItem& Present){ return Present.Id==Item.Id; })) return false;
    if (Cell==INDEX_NONE)
    {
        Cell=FirstFit(Items,Item);
        if (Cell==INDEX_NONE) return false;
    }
    else if (!CanPlace(Items,Item,Cell)) return false;
    Item.Cell=uint8(Cell);
    Items.Add(Item);
    return true;
}

int32 ShadyportFieldGrid::Used(const TArray<FShadyportFieldItem>& Items)
{
    int32 Total=0;
    for (const FShadyportFieldItem& Item : Items)
    {
        const FTraits Shape=Traits(Item.Kind);
        if (Item.Cell==HotbarCell) continue;
        Total+=Shape.Width*Shape.Height;
    }
    return Total;
}

int32 ShadyportFieldGrid::StackLimit(uint8 Kind)
{
    if (IsUtility(Kind)) return 5;
    if (Kind==Cash) return CashStack;
    if (Kind==100) return 5;
    if (IsAmmo(Kind)) return Ammunition[Kind-AmmoBase].Stack;
    return ShadyportTrade::Valid(Kind) || ShadyportTrade::TrialKit(Kind) ? ShadyportTrade::Stack(Kind) : 1;
}

int32 ShadyportFieldGrid::FindStack(const TArray<FShadyportFieldItem>& Items,const FShadyportFieldItem& Item,int32 Cell)
{
    const FTraits Shape=Traits(Item.Kind);
    if (Cell!=INDEX_NONE && !Fits(Cell,Shape)) return INDEX_NONE;
    return Items.IndexOfByPredicate([&](const FShadyportFieldItem& Present)
    {
        return Present.Cell!=HotbarCell && Present.Id!=Item.Id && Present.Kind==Item.Kind && Present.bPersonal==Item.bPersonal &&
            Present.Count<StackLimit(Item.Kind) && (Cell==INDEX_NONE || Overlaps(Cell,Shape,Present.Cell,Shape));
    });
}

bool ShadyportFieldGrid::FitsPouch(uint8 Kind)
{
    return IsAmmo(Kind) || (Kind>=ShadyportTrade::RepairKit && ShadyportTrade::Valid(Kind));
}

int32 ShadyportFieldGrid::PouchSize(uint8 Kind)
{
    const auto Shape=Traits(Kind);
    return Shape.Width*Shape.Height;
}

bool ShadyportFieldGrid::FitsPouchLimits(const TArray<FShadyportFieldItem>& Pouch,int32 Spaces)
{
    if (Spaces<0 || Spaces>PouchCapacity || Spaces%2) return false;
    for (const auto& Item : Pouch)
    {
        if (!FitsPouch(Item.Kind) || Item.Count<1 || Item.Count>StackLimit(Item.Kind)) return false;
        Spaces-=PouchSize(Item.Kind);
    }
    return Spaces>=0;
}

// Columns run top to bottom. Fill complete columns before placing single cells.
void ShadyportFieldGrid::CompactPouch(TArray<FShadyportFieldItem>& Pouch)
{
    int32 Cell=0;
    for (int32 Size : {2,1})
        for (auto& Item : Pouch)
            if (PouchSize(Item.Kind)==Size)
            {
                Item.Cell=uint8(Cell);
                Cell+=Size;
            }
}

int32 ShadyportFieldGrid::FindPouchStack(const TArray<FShadyportFieldItem>& Pouch,const FShadyportFieldItem& Item,int32 Cell)
{
    return Pouch.IndexOfByPredicate([&](const FShadyportFieldItem& Present)
    {
        return Present.Id!=Item.Id && Present.Kind==Item.Kind && Present.Count<StackLimit(Item.Kind) &&
            (Cell==INDEX_NONE || (Cell>=Present.Cell && Cell<Present.Cell+PouchSize(Present.Kind)));
    });
}

bool ShadyportFieldGrid::PlaceInPouch(TArray<FShadyportFieldItem>& Pouch,int32 Spaces,FShadyportFieldItem Item,int32 Cell)
{
    if (!FitsPouch(Item.Kind) || Cell<INDEX_NONE || Cell>=Spaces || !FitsPouchLimits(Pouch,Spaces)) return false;
    const int32 Size=PouchSize(Item.Kind);
    auto Next=Pouch;
    auto* Inside=Next.FindByPredicate([&](const auto& P){return P.Id==Item.Id;});
    if (Inside && (Inside->Kind!=Item.Kind || Inside->Count!=Item.Count || Cell==INDEX_NONE)) return false;
    if (Cell==INDEX_NONE)
    {
        for (int32 I=0;I<Spaces;I+=Size)
            if (PlaceInPouch(Pouch,Spaces,Item,I)) return true;
        Next.Add(Item);
        if (!FitsPouchLimits(Next,Spaces)) return false;
        CompactPouch(Next);
    }
    else
    {
        if (Size==2) Cell-=Cell%2;
        if (Inside)
        {
            for (auto& P : Next)
                if (P.Id!=Item.Id && Cell>=P.Cell && Cell<P.Cell+PouchSize(P.Kind))
                    P.Cell=uint8(PouchSize(P.Kind)==2 ? Inside->Cell/2*2 : Inside->Cell);
            Inside->Cell=uint8(Cell);
        }
        else
        {
            Item.Cell=uint8(Cell);
            Next.Add(Item);
        }
        if (!FitsPouchLimits(Next,Spaces)) return false;
        int32 Used=0;
        for (const auto& P : Next)
        {
            const int32 N=PouchSize(P.Kind);
            if (P.Cell+N>Spaces || (N==2 && P.Cell%2)) return false;
            const int32 Mask=((1<<N)-1)<<P.Cell;
            if (Used&Mask) return false;
            Used|=Mask;
        }
    }
    Pouch=MoveTemp(Next);
    return true;
}

bool ShadyportFieldGrid::CanPouch(const TArray<FShadyportFieldItem>& Pouch,int32 Spaces,const FShadyportFieldItem& Item,int32 Cell)
{
    if (Cell<0 || Cell>=Spaces || !FitsPouch(Item.Kind) || Item.Count<1 || Item.Count>StackLimit(Item.Kind) ||
        !FitsPouchLimits(Pouch,Spaces)) return false;
    if (FindPouchStack(Pouch,Item,Cell)!=INDEX_NONE) return true;
    auto Next=Pouch;
    return PlaceInPouch(Next,Spaces,Item,Cell);
}

bool ShadyportFieldGrid::AddUnits(TArray<FShadyportFieldItem>& Items,uint8 Kind,int32 Units,bool bPersonal,TFunctionRef<int32()> NextId)
{
    if (!Valid(Kind) || Units<=0) return false;
    auto Next=Items;
    while (Units>0)
    {
        FShadyportFieldItem Extra{0,Kind,0,bPersonal};
        if (const int32 Stack=FindStack(Next,Extra); Stack!=INDEX_NONE)
        {
            const int32 Added=FMath::Min(Units,StackLimit(Kind)-Next[Stack].Count);
            Next[Stack].Count+=Added;
            Units-=Added;
            continue;
        }
        Extra.Id=1;
        if (FirstFit(Next,Extra)==INDEX_NONE) return false;
        Extra.Id=NextId();
        Extra.Count=FMath::Min(Units,StackLimit(Kind));
        if (!Insert(Next,Extra)) return false;
        Units-=Extra.Count;
    }
    Items=MoveTemp(Next);
    return true;
}

int32 ShadyportFieldGrid::Units(const TArray<FShadyportFieldItem>& Items,uint8 Kind)
{
    int32 Total=0;
    for (const auto& Item : Items) if (Item.Kind==Kind) Total+=Item.Count;
    return Total;
}

int32 ShadyportFieldGrid::TakeUnits(TArray<FShadyportFieldItem>& Items,uint8 Kind,int32 Wanted)
{
    int32 Taken=0;
    while (Taken<Wanted)
    {
        int32 Smallest=INDEX_NONE;
        for (int32 I=0;I<Items.Num();++I)
            if (Items[I].Kind==Kind && (Smallest==INDEX_NONE || Items[I].Count<Items[Smallest].Count)) Smallest=I;
        if (Smallest==INDEX_NONE) break;
        const int32 Part=FMath::Min(Wanted-Taken,Items[Smallest].Count);
        Taken+=Part;
        Items[Smallest].Count-=Part;
        if (Items[Smallest].Count<=0) Items.RemoveAt(Smallest);
    }
    return Taken;
}

int32 ShadyportFieldGrid::HotbarSize(int32 Pack)
{
    using namespace ShadyportTrade;
    switch (Pack)
    {
    case Duffel1: case Duffel2: return 3;
    case Duffel3: return 4;
    case Duffel4: return 5;
    case Duffel5: return 6;
    default: return 2;
    }
}

bool ShadyportFieldGrid::AcceptsShortcut(int32 Cell,uint8 Kind)
{
    using namespace ShadyportTrade;
    if (Kind>=UtilityBase && Kind<UtilityBase+Caldera::Count) return IsUtility(Kind) && Cell>=2 && Cell<=4;
    switch (Cell)
    {
    // Slot 1 takes any weapon but a pistol; slot 2 takes pistols only.
    case 0: return IsWeapon(Kind) && !IsPistol(Kind);
    case 1: return IsPistol(Kind);
    case 2: case 3: return Kind!=Case && Kind!=Cash && !IsAmmo(Kind) && !IsPouch(Kind) && !IsWeapon(Kind);
    case 5: return Kind==MedicKit || Kind==Pills || TrialKit(Kind);
    default: return false;
    }
}

int32 ShadyportFieldGrid::FreeShortcut(const TArray<int32>& Keys,uint8 Kind)
{
    // Fill dedicated slots before consuming a flexible slot.
    for (int32 Cell : {4,5,0,1,2,3})
        if (Keys.IsValidIndex(Cell) && !Keys[Cell] && AcceptsShortcut(Cell,Kind)) return Cell;
    return INDEX_NONE;
}

bool ShadyportFieldGrid::CanBindShortcut(const TArray<int32>& Keys,const TArray<FShadyportFieldItem>& Pack,
    const TArray<FShadyportFieldItem>& Equipment,const FShadyportFieldItem& Item,int32 Cell)
{
    if (!Keys.IsValidIndex(Cell) || !AcceptsShortcut(Cell,Item.Kind)) return false;
    const auto Matches=[&](const FShadyportFieldItem& Entry){return Entry.Id==Item.Id;};
    if (!(IsWeapon(Item.Kind) ? Equipment : Pack).ContainsByPredicate(Matches)) return false;
    const int32 Previous=Keys.IndexOfByKey(Item.Id);
    if (Previous==INDEX_NONE || !Keys[Cell]) return true;
    const auto Other=[&](const FShadyportFieldItem& Entry){return Entry.Id==Keys[Cell];};
    const auto* Bound=Pack.FindByPredicate(Other);
    if (!Bound) Bound=Equipment.FindByPredicate(Other);
    return Bound && AcceptsShortcut(Previous,Bound->Kind);
}

bool ShadyportFieldGrid::CanTakeToShortcut(const TArray<int32>& Keys,const TArray<FShadyportFieldItem>& Pack,
    const FShadyportFieldItem& Item,int32 Cell)
{
    if (!Keys.IsValidIndex(Cell) || IsWeapon(Item.Kind) || !AcceptsShortcut(Cell,Item.Kind)) return false;
    if (const int32 BoundId=Keys[Cell])
        if (const auto* Bound=Pack.FindByPredicate([BoundId](const FShadyportFieldItem& Entry){ return Entry.Id==BoundId; });
            Bound && Bound->Kind==Item.Kind && !Bound->bPersonal && Bound->Count<StackLimit(Item.Kind))
            return true;
    return FindStack(Pack,Item)!=INDEX_NONE || FirstFit(Pack,Item)!=INDEX_NONE;
}
