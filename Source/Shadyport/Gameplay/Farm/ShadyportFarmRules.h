#pragma once

#include "ShadyportFarmApi.h"
#include <climits>

namespace ShadyportFarm
{
    // All durations are in seconds. Pots currently hold the first crop only.
    struct Crop
    {
        int Kind, Growth, LitGrowth, AutoDelay, ManualYield, AutoYield, HarvestLimit;
    };
    struct ItemShape
    {
        std::uint8_t Rarity, Width, Height;
    };
    struct Balance
    {
        Crop Crops[1]={{Cutting,60*60,48*60,15*60,10,6,24}};
        int InitialCuttings=1, InitialPots=4, ExtraPots=4;
        // Tables, lights, ventilation, irrigation, second bench, larger shelf.
        int UpgradeCost[6]={5000,7500,5000,10000,12000,8000};
        int UpgradeLevels[6]={2,1,1,1,1,1};
        int VentBonus=1, WaterBonus=2;
        int LeafCapacity=120, LeavesPerBag=5, BagDuration=300, FastBagDuration=150, ManualSeconds=3;
        int SmallShelf=40, LargeShelf=80;
        int CraftSeconds=90*60, CraftCost=600, QueueCapacity=3, LockerCapacity=12;
        int BagPrice=110, DecodeCost=500, PlanPrice=500;
        int CuttingSeconds=2, SafeSeconds=6, CuttingRespawn=20*60, SafeRespawn=30*60;
        // Field grid rarity order: uncommon, rare, epic. The third option in each row is epic.
        ItemShape CuttingShape{1,1,2}, PlanShape{2,2,1}, CardShape{3,1,1};
        ItemShape PartShapes[3]={{2,1,1},{2,1,1},{3,1,1}};
        int ItemStack=1;
        // Accessories::Pick returns zero for an empty mount.
        float SightReduction[4]={0.f,.10f,.15f,.20f};
        float GripScale[4]={1.f,.94f,.91f,.88f};
        float TipScale[4]={1.f,.92f,.88f,1.f};
    };
    inline constexpr Balance Rules{};
    inline constexpr int PartCount=End-Attachment;
    static_assert(Rules.InitialPots+Rules.ExtraPots*Rules.UpgradeLevels[0]==sizeof(State::Pots)/sizeof(Pot));
    static_assert(Rules.QueueCapacity==sizeof(State::Queue)/sizeof(int));

    constexpr ItemShape ShapeOf(int Kind)
    {
        if (Kind==Cutting) return Rules.CuttingShape;
        if (Kind>=Blueprint && Kind<Card) return Rules.PlanShape;
        if (Kind>=Card && Kind<Attachment) return Rules.CardShape;
        if (Kind>=Attachment && Kind<End) return Rules.PartShapes[(Kind-Attachment)%3];
        return {};
    }

    constexpr int PotCount(const State& S) { return Rules.InitialPots+Rules.ExtraPots*S.Upgrades[0]; }
    constexpr int GrowthSeconds(const State& S)
    {
        return S.Upgrades[1] ? Rules.Crops[0].LitGrowth : Rules.Crops[0].Growth;
    }
    constexpr int AutoYield(const State& S)
    {
        return Rules.Crops[0].AutoYield+Rules.VentBonus*S.Upgrades[2]+Rules.WaterBonus*S.Upgrades[3];
    }
    constexpr int BagSeconds(const State& S) { return S.Upgrades[4] ? Rules.FastBagDuration : Rules.BagDuration; }
    constexpr int ShelfCapacity(const State& S) { return S.Upgrades[5] ? Rules.LargeShelf : Rules.SmallShelf; }
    constexpr int LockerCount(const State& S)
    {
        int Total=0;
        for (int N : S.Locker) Total+=N;
        return Total;
    }

    namespace Detail
    {
        // Leave room for the next deadline, including the automatic harvest grace period.
        constexpr Time LastTime=INT64_MAX-Rules.CraftSeconds-Rules.Crops[0].Growth-Rules.Crops[0].AutoDelay;
        constexpr bool IsPart(int I) { return I>=0 && I<PartCount; }

        inline bool ValidProduction(const State& S)
        {
            if (S.Now<0 || S.Now>LastTime || S.Queued<0 || S.Queued>Rules.QueueCapacity) return false;
            for (int I=0;I<6;++I)
                if (S.Upgrades[I]<0 || S.Upgrades[I]>Rules.UpgradeLevels[I]) return false;
            for (int N : S.Locker) if (N<0 || N>Rules.LockerCapacity) return false;
            if (LockerCount(S)>Rules.LockerCapacity || S.Leaves<0 || S.Leaves>Rules.LeafCapacity ||
                S.Bags<0 || S.Bags>ShelfCapacity(S) || S.BagDue<0 || S.PartDue<0 ||
                S.BagDue>S.Now+BagSeconds(S) || S.PartDue>S.Now+Rules.CraftSeconds ||
                (S.BagDue && (S.Bags==ShelfCapacity(S) || S.Leaves<Rules.LeavesPerBag)) ||
                (S.PartDue && (!S.Queued || LockerCount(S)==Rules.LockerCapacity))) return false;
            for (int I=0;I<S.Queued;++I) if (!IsPart(S.Queue[I])) return false;
            for (int I=0;I<int(sizeof(S.Pots)/sizeof(Pot));++I)
            {
                const Pot& P=S.Pots[I];
                if (P.Harvests<0 || P.Harvests>Rules.Crops[0].HarvestLimit ||
                    P.Dry!=(P.Harvests==Rules.Crops[0].HarvestLimit) || (P.Dry && P.Ready) ||
                    (!P.Ready && !P.Dry && P.Harvests) || (I>=PotCount(S) && (P.Ready || P.Dry)) ||
                    P.Ready<0 || P.Ready>S.Now+GrowthSeconds(S)) return false;
            }
            return true;
        }

        inline void Harvest(State& S,Pot& P,int Yield)
        {
            S.Leaves+=Yield;
            P.Dry=++P.Harvests==Rules.Crops[0].HarvestLimit;
            P.Ready=P.Dry ? 0 : S.Now+GrowthSeconds(S);
        }

        inline void FinishBag(State& S)
        {
            S.Leaves-=Rules.LeavesPerBag;
            ++S.Bags;
            S.BagDue=0;
        }

        // Finish jobs first so a harvest blocked on space can use it at the very same instant.
        inline void Settle(State& S,Report& R)
        {
            if (S.BagDue && S.BagDue<=S.Now && S.Bags<ShelfCapacity(S) && S.Leaves>=Rules.LeavesPerBag)
            {
                FinishBag(S);
                ++R.Bags;
            }
            if (S.PartDue && S.PartDue<=S.Now && S.Queued && LockerCount(S)<Rules.LockerCapacity)
            {
                ++S.Locker[S.Queue[0]];
                for (int I=1;I<S.Queued;++I) S.Queue[I-1]=S.Queue[I];
                S.Queue[--S.Queued]=0;
                S.PartDue=0;
                ++R.Parts;
            }
            const int Yield=AutoYield(S);
            for (int I=0;I<PotCount(S);++I)
            {
                Pot& P=S.Pots[I];
                if (!P.Ready || P.Ready+Rules.Crops[0].AutoDelay>S.Now) continue;
                if (S.Leaves>Rules.LeafCapacity-Yield) break;
                Harvest(S,P,Yield);
                R.Leaves+=Yield;
            }
            if (!S.BagDue && S.Leaves>=Rules.LeavesPerBag && S.Bags<ShelfCapacity(S))
                S.BagDue=S.Now+BagSeconds(S);
            if (!S.PartDue && S.Queued && LockerCount(S)<Rules.LockerCapacity)
                S.PartDue=S.Now+Rules.CraftSeconds;
        }

        inline void Rebase(Time& Due,Time Old,Time Now)
        {
            if (!Due) return;
            const Time Shift=Old-Now;
            Due=Due>Shift ? Due-Shift : 1; // Zero is reserved for an empty slot.
        }

        // Packed items must still fit if a failed departure sends them all back.
        inline bool Move(int& From,int& To,int Count,int Reserved=0)
        {
            if (Count<=0 || From<Count || To<0 || Reserved<0 || To>INT_MAX-Count-Reserved) return false;
            From-=Count;
            To+=Count;
            return true;
        }

        inline int* CargoSlot(Stock& Items,int Kind)
        {
            if (Kind==0) return &Items.Bags;
            if (Kind>=Blueprint && Kind<Card) return &Items.Plans[Kind-Blueprint];
            if (Kind>=Attachment && Kind<End) return &Items.Parts[Kind-Attachment];
            return nullptr;
        }

        // Preserve the fraction completed when lights or a second bench are installed.
        inline void SpeedUp(Time& Due,Time Now,int Before,int After)
        {
            if (Due>Now && Due-Now<=Before) Due=Now+((Due-Now)*After+Before-1)/Before;
        }
    }

    inline Report Advance(State& S,Time To)
    {
        Report R{};
        if (To<0 || To>Detail::LastTime || !Detail::ValidProduction(S)) return R;
        if (To<S.Now)
        {
            for (Pot& P : S.Pots) Detail::Rebase(P.Ready,S.Now,To);
            Detail::Rebase(S.BagDue,S.Now,To);
            Detail::Rebase(S.PartDue,S.Now,To);
            S.Now=To;
        }
        else
        {
            for (;;)
            {
                Detail::Settle(S,R);
                if (S.Now==To) break;
                Time Next=To;
                const auto Consider=[&](Time Due) { if (Due>S.Now && Due<Next) Next=Due; };
                Consider(S.BagDue);
                Consider(S.PartDue);
                for (int I=0;I<PotCount(S);++I)
                {
                    const Time Ready=S.Pots[I].Ready;
                    if (Ready) Consider(Ready+Rules.Crops[0].AutoDelay);
                }
                // Ready itself is a timestamp query. Only automatic collection changes state.
                S.Now=Next;
            }
        }
        R.ShelfFull=S.Bags==ShelfCapacity(S);
        R.LockerFull=LockerCount(S)==Rules.LockerCapacity;
        R.LeavesFull=S.Leaves==Rules.LeafCapacity;
        if (S.Leaves>Rules.LeafCapacity-AutoYield(S))
            for (int I=0;I<PotCount(S);++I)
                if (S.Pots[I].Ready && S.Pots[I].Ready+Rules.Crops[0].AutoDelay<=S.Now) R.LeavesFull=true;
        return R;
    }

    // Call Advance first. Each branch checks every precondition before the first write.
    inline bool Apply(State& S,Command Cmd,int& Credits)
    {
        if (Credits<0 || !Detail::ValidProduction(S) || Cmd.Count<=0) return false;
        const int I=Cmd.Index;
        if (Cmd.Count!=1 && Cmd.Op!=Action::CollectBag && Cmd.Op!=Action::CollectPart &&
            Cmd.Op!=Action::Pack && Cmd.Op!=Action::Unpack) return false;
        switch (Cmd.Op)
        {
        case Action::Plant:
        case Action::Harvest:
        case Action::Clear:
        {
            if (I<0 || I>=PotCount(S)) return false;
            Pot& P=S.Pots[I];
            if (Cmd.Op==Action::Plant)
            {
                if (P.Ready || P.Dry || S.Depot.Cuttings<=0) return false;
                --S.Depot.Cuttings;
                P={0,S.Now+GrowthSeconds(S),false};
            }
            else if (Cmd.Op==Action::Harvest)
            {
                if (!P.Ready || P.Ready>S.Now || S.Leaves>Rules.LeafCapacity-Rules.Crops[0].ManualYield)
                    return false;
                Detail::Harvest(S,P,Rules.Crops[0].ManualYield);
            }
            else
            {
                if (!P.Dry) return false;
                P={};
            }
            break;
        }
        case Action::Process:
            // The interaction sends this command only after a completed hold.
            if (I!=0 || !S.BagDue || S.BagDue<=S.Now || S.Leaves<Rules.LeavesPerBag ||
                S.Bags>=ShelfCapacity(S)) return false;
            Detail::FinishBag(S);
            break;
        case Action::Upgrade:
            if (I<0 || I>=6 || S.Upgrades[I]>=Rules.UpgradeLevels[I] || Credits<Rules.UpgradeCost[I]) return false;
            Credits-=Rules.UpgradeCost[I];
            ++S.Upgrades[I];
            if (I==1)
                for (Pot& P : S.Pots) Detail::SpeedUp(P.Ready,S.Now,Rules.Crops[0].Growth,GrowthSeconds(S));
            if (I==4) Detail::SpeedUp(S.BagDue,S.Now,Rules.BagDuration,BagSeconds(S));
            break;
        case Action::Learn:
            if (!Detail::IsPart(I) || (S.Learned&(1u<<I)) || S.Depot.Cards[I]<=0) return false;
            --S.Depot.Cards[I];
            S.Learned|=1u<<I;
            break;
        case Action::Craft:
            if (!Detail::IsPart(I) || !(S.Learned&(1u<<I)) || S.Queued>=Rules.QueueCapacity ||
                Credits<Rules.CraftCost) return false;
            Credits-=Rules.CraftCost;
            S.Queue[S.Queued++]=I;
            break;
        case Action::CollectBag:
            if (I!=0 || !Detail::Move(S.Bags,S.Depot.Bags,Cmd.Count,S.Cargo.Bags)) return false;
            break;
        case Action::CollectPart:
            if (!Detail::IsPart(I) || !Detail::Move(S.Locker[I],S.Depot.Parts[I],Cmd.Count,S.Cargo.Parts[I]))
                return false;
            break;
        case Action::Pack:
        case Action::Unpack:
        {
            int* Depot=Detail::CargoSlot(S.Depot,I);
            int* Cargo=Detail::CargoSlot(S.Cargo,I);
            if (!Depot || !Cargo) return false;
            return Cmd.Op==Action::Pack ? Detail::Move(*Depot,*Cargo,Cmd.Count) : Detail::Move(*Cargo,*Depot,Cmd.Count);
        }
        default: return false;
        }
        Report Immediate{};
        Detail::Settle(S,Immediate);
        return true;
    }
}
