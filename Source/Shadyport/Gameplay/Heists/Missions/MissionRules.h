#pragma once

#include "../HeistContracts.h"

namespace BayHeists::Missions
{
    // IDs 1..6 and the entire first page are the original map contract.
    enum Job
    {
        None, FirstNight, ShoppingList, QuietHands, Patrol, AlarmResponse, PharmacyRun,
        SmashAndRun, NightShift, WrongPainting, SpecialDelivery, LostEvidence, InsideJob,
        CaptainsSafe, RecoveredGoods, Stakeout, BankParcel, ShopRestock, GoodWitness
    };
    inline constexpr int Credits[]={0,500,1500,1200,600,500,1050,2500,3000,2800,3500,5000,1000,4000,0,900,300,600,400};
    static_assert(sizeof(Credits)/sizeof(Credits[0])==GoodWitness+1);
    inline constexpr int Picks=3, CancelSeconds=120, ResponseSeconds=60;
    inline constexpr int SmashSeconds=45, GuardSeconds=180, ReportSeconds=30;
    inline constexpr int Antibiotics=129, Evidence=133, Cargo=134, FirstPainting=135, CargoVan=17; // AShadyportCar::ProxityVariant
    inline constexpr double VisitCm=1500.;

    enum class QuietResult { Continue, Cleared, Alarmed, Unavailable };
    constexpr QuietResult CheckHouse(Alarm State,int Expected,int Present,int Empty,
        int InitialUnits,int Taken,int Remaining)
    {
        if (State==Alarm::Silent || State==Alarm::Loud) return QuietResult::Alarmed;
        if (Present!=Expected || InitialUnits<=0 || Remaining+Taken<InitialUnits) return QuietResult::Unavailable;
        // Never turn a delayed, silent alarm into a payout by leaving early.
        if (Empty!=Expected || State==Alarm::Pending) return QuietResult::Continue;
        return QuietResult::Cleared;
    }

    constexpr int Pages(int Profile) { return Profile==0 ? 4 : Profile==1 || Profile==2 ? 2 : 0; }

    constexpr Job Offer(int Profile,int Slot,int Page=0)
    {
        if (Slot<0 || Slot>2 || Page<0 || Page>=Pages(Profile)) return None;
        constexpr Job Rows[][3]={
            {FirstNight,ShoppingList,QuietHands},
            {SmashAndRun,NightShift,WrongPainting},
            {SpecialDelivery,LostEvidence,InsideJob},
            {CaptainsSafe,ShoppingList,QuietHands},
            {Patrol,AlarmResponse,Patrol},
            {RecoveredGoods,Stakeout,AlarmResponse},
            {PharmacyRun,PharmacyRun,PharmacyRun},
            {BankParcel,ShopRestock,GoodWitness}
        };
        return Rows[(Profile==0 ? 0 : Profile==1 ? 4 : 6)+Page][Slot];
    }

    constexpr bool Allowed(int Profile,int Id)
    {
        if (Id<=None || Id>GoodWitness) return false;
        for (int Page=0;Page<Pages(Profile);++Page)
            for (int Slot=0;Slot<3;++Slot)
                if (Offer(Profile,Slot,Page)==Id) return true;
        return false;
    }

    constexpr int Prize(Job Task,int Seized)
    {
        return Task==RecoveredGoods ? (Seized>0 ? Seized/10 : 0) : Credits[Task];
    }

    constexpr bool CanAdminister(bool Authority,bool Admin,int Profile,int Id)
    {
        return Authority && Admin && Allowed(Profile,Id);
    }

    constexpr bool Witnessed(bool SameSuspect,double Until,double Now)
    {
        return SameSuspect && Until>0 && Now<Until;
    }

    constexpr bool ParcelDelivery(Job Task,bool HasParcel,bool OnFoot,bool AtDepot)
    {
        return Task==BankParcel && HasParcel && OnFoot && AtDepot;
    }

    constexpr bool YachtExit(bool Open,bool MountedByMember,bool OnFoot,bool AtGangway)
    {
        return Open && MountedByMember && OnFoot && AtGangway;
    }

    constexpr double RestockAt(double Due,double Now)
    {
        return Due>Now ? Now+(Due-Now)*.5 : Due;
    }

    struct Displays
    {
        unsigned Mask=0;
        double Deadline=0;
        bool Expired(double Now) const { return Mask && Now>=Deadline; }
        bool Smash(int Index,double Now)
        {
            if (Index<0 || Index>=4 || Expired(Now) || (Mask & (1u<<Index))) return false;
            if (!Mask) Deadline=Now+SmashSeconds;
            Mask|=1u<<Index;
            return true;
        }
        bool Escaped(double Now,bool Outside) const { return Mask==15 && !Expired(Now) && Outside; }
    };

    struct Watch
    {
        double Until=0;
        bool Guard(double Now,bool Occupied)
        {
            if (!Occupied) Until=0;
            else if (!Until) Until=Now+GuardSeconds;
            return Occupied && Now>=Until;
        }
    };

    struct Insider
    {
        int Step=0;
        bool Take(int Site,int Kind)
        {
            if ((Step==0 && Site>=6 && Site<=8 && Kind==67) || (Step==1 && Site==29 && Kind==115))
            {
                ++Step;
                return true;
            }
            return false;
        }
    };

    struct Delivery
    {
        int ItemId=0, InitialIntegrity=0;
        bool Taken=false;
        bool Load(int Id,int Variant,int Integrity,bool AtWarehouse)
        {
            if (!Taken || InitialIntegrity || Id<=0 || Id!=ItemId || Variant!=CargoVan ||
                Integrity<=0 || !AtWarehouse) return false;
            InitialIntegrity=Integrity;
            return true;
        }
        bool Intact(int Id,int Integrity) const
        {
            return InitialIntegrity && Id==ItemId && Integrity>=InitialIntegrity;
        }
    };

    constexpr bool Matches(Job Task,int Site,int Kind,int TargetSite,int TargetKind)
    {
        return (Task==NightShift && Site==31 && Kind==Antibiotics) ||
            (Task==LostEvidence && Site==35 && Kind==Evidence) ||
            (Task==WrongPainting && Site>=0 && Site<6 && Site==TargetSite &&
                Kind>=FirstPainting && Kind<FirstPainting+3 && Kind==TargetKind);
    }

    constexpr int Share(int Total,int Members,int Index)
    {
        return Members>0 && Index>=0 && Index<Members ? Total/Members+(Index<Total%Members) : 0;
    }

    constexpr unsigned long long Bit(int Id) { return Id>=0 && Id<63 ? 1ull<<Id : 0; }
    constexpr int Count(unsigned long long Bits)
    {
        int N=0;
        while (Bits) { Bits&=Bits-1; ++N; }
        return N;
    }

    // Keep alternative origins. Cash from H1 must not block picks from H1 if
    // another member later takes cash at the store.
    struct List
    {
        unsigned long long Sites[3]={};
        void Merge(const List& Other)
        {
            for (int I=0;I<3;++I) Sites[I]|=Other.Sites[I];
        }
        int Progress() const
        {
            const unsigned long long A=Sites[0], B=Sites[1], C=Sites[2];
            const int Distinct=Count(A|B|C);
            if (Distinct<2) return Distinct;
            if ((!A && !B) || (!B && !C) || (!A && !C)) return 1;
            // Three different sites exist iff every pair can use two and
            // the union contains at least three (the three-item matching rule).
            return Distinct>=3 && A && B && C && Count(A|B)>1 && Count(B|C)>1 && Count(A|C)>1 ? 3 : 2;
        }
    };

    struct Route
    {
        unsigned long long Targets=0, Visited=0;
        bool Visit(int Id)
        {
            if (!(Targets & Bit(Id)) || (Visited & Bit(Id))) return false;
            Visited|=Bit(Id);
            return true;
        }
        bool Complete() const { return Targets && Visited==Targets; }
        bool Plan(Job Task,int Slot,unsigned long long Houses)
        {
            const int Needed=Task==Patrol ? 4 : 2;
            const int Start=Task==Patrol ? Slot : 2*Slot;
            for (int I=0;I<6 && Count(Targets)<Needed;++I)
                Targets|=Houses & Bit((Start+I)%6);
            return Count(Targets)==Needed;
        }
    };

    struct Response
    {
        int Site=-1;
        double Deadline=0;
        bool Start(int Id,double Now)
        {
            if (!Bit(Id) || Site!=-1) return false;
            Site=Id;
            Deadline=Now+ResponseSeconds;
            return true;
        }
        bool Expired(double Now) const { return Site!=-1 && Now>=Deadline; }
    };
}
