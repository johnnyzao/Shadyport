#pragma once

#include <string>
#include <vector>

// The police file of a player: 24 charges, each proven once with its date, a few totals and the rare objects on the shelf. Pure rules, tested by
// Tests/RecordRules.cpp. FNight runs on the server and turns facts of the city into notes. FFile keeps the notes on the
// player's computer. Sites, containers and kinds are those of BayHeists and ShadyportFieldGrid.
namespace ShadyportRecord
{
    // In the order of the three sheets of the file. The order is saved: new charges go to the end.
    enum ECharge : int
    {
        BankEmptied, CashMachines, StationPass, TenAlarms, CaptainsSafe, NoShots, Displays, GoldSold,
        TenHouses, Medicine, Motorcycle, FullTrunk, GoldBridge, GunCabinet, WallSafe, DepositBoxes,
        CamerasOff, TenJobs, NoArmour, BankAndJewels, CornerStore, Container, BankAlone, SirenBridge, ChargeCount
    };
    constexpr int PerSheet=8, Sheets=ChargeCount/PerSheet;
    static_assert(Sheets*PerSheet==ChargeCount);

    // What the server tells the owner. Proven carries the charge; the others are counted in the file.
    enum ENote : int { Proven, House, Alarms, Job, Heist, Caught, Sold, Seen, Rare, NoteCount };
    struct FNote { int What=0, Value=0; };

    constexpr int GoldBar=130, MedicineBox=119, Antibiotics=129;
    constexpr int Many=10, Machines=4, DepositCount=12, GoldLoad=3;
    // Fame only rises: one point for each 100 credits sold and 500 for each proven charge.
    constexpr int FamePerCharge=500, CreditsPerFame=100, Most=999999999;

    constexpr bool IsHouse(int Site) { return (Site>=0 && Site<6) || (Site>=25 && Site<=27); }
    constexpr bool IsStore(int Site) { return Site>=6 && Site<=8; }
    constexpr bool IsMachine(int Site) { return Site>=11 && Site<=14; }

    // Rare objects, in the order of the shelf. The order is saved: new ones go to the end.
    enum ETrophy : int { Lighthouse, OldCamera, RedSails, Crown, Necklace, Statuette, Bottle, Ingot, OldCoins, GoldWatch, Violin, EvidenceBag, TrophyCount };
    // The object that this kind gives in this place, or -1. Common things only count where they mean something.
    constexpr int TrophyOf(int Kind,int Site)
    {
        switch (Kind)
        {
        case 136: return Lighthouse;
        case 135: return RedSails;
        case 131: return Violin;
        case 133: return EvidenceBag;
        case 132: return Site==30 ? Crown : -1;       // the lot of the auction
        case 127: return Site==33 ? Statuette : -1;   // the lot of the shipment
        case 116: return Site==29 ? OldCamera : -1;
        case 120: return Site==32 ? Necklace : -1;
        case 112: return Site==34 ? Bottle : -1;
        case GoldBar: return Site==36 ? Ingot : -1;
        case 122: return Site==30 ? OldCoins : -1;
        case 65: return IsHouse(Site) ? GoldWatch : -1;
        default: return -1;
        }
    }

    // One item taken out of a container of the city.
    struct FTake
    {
        int Site=0, Box=0, Kind=0;
        unsigned long long Cycle=0;     // the same stock is one robbery, however many trips it takes
        bool bBoxEmpty=false;           // nothing is left in the container
        bool bSiteEmpty=false;          // nor in the whole place
        bool bAlarm=false;              // the police already know
        bool bCamerasOff=false;
        bool bAlone=false;              // nobody else went in
    };

    // One visit to the city, on the server.
    struct FNight
    {
        std::vector<FNote> Notes;       // to be sent, in order

        void Take(const FTake& T)
        {
            if (First(Robbed,T.Site,T.Cycle))
            {
                Add(Heist);
                if (IsHouse(T.Site)) Add(House);
                if (IsMachine(T.Site) && ++MachineCount==Machines) Prove(CashMachines);
            }
            if (T.Site==36) bBank=true;
            if (T.Site==32) bJewels=true;
            if (bBank && bJewels) Prove(BankAndJewels);
            if (T.Site==36 && T.Box==15 && T.bBoxEmpty)
            {
                Prove(BankEmptied);
                if (!Shots) Prove(NoShots);
                if (T.bAlone) Prove(BankAlone);
            }
            if (T.Site==32 && T.Box<4 && T.bBoxEmpty)
            {
                if (T.Cycle!=GlassCycle) { GlassCycle=T.Cycle; Glass=0; }
                Glass|=1<<T.Box;
                if (Glass==15) Prove(Displays);
            }
            if (T.Site==34 && T.Box==3 && !T.bAlarm) Prove(CaptainsSafe);
            if (T.Site==31 && (T.Kind==MedicineBox || T.Kind==Antibiotics)) Prove(Medicine);
            if (T.Site==30 && T.Box==2) Prove(GunCabinet);
            if (T.Site>=25 && T.Site<=27 && T.Box==1) Prove(WallSafe);
            if (T.Site==33 && T.Box==2) Prove(Container);
            if (T.Site>=31 && T.Site<=36 && T.bCamerasOff && bSwitched) Prove(CamerasOff);
            if (IsStore(T.Site) && T.bSiteEmpty) Prove(CornerStore);
            if (const int Found=TrophyOf(T.Kind,T.Site);Found>=0) Finds.push_back({T.Site,Found});
        }
        // A rare object is the player's once they are far from the place it came from. IsFar(Site) says whether they are.
        template<class Far> void Escape(Far IsFar)
        {
            std::vector<FFind> Near;
            for (const FFind& Find : Finds)
            {
                if (IsFar(Find.Site)) Add(Rare,Find.Trophy);
                else Near.push_back(Find);
            }
            Finds.swap(Near);
        }
        // Out of the fight with the loot still near its place.
        void Fall() { Finds.clear(); }
        void Open(int Site,int Box,unsigned long long Cycle)
        {
            if (Site!=36 || Box<1 || Box>DepositCount) return;
            if (Cycle!=DepositCycle) { DepositCycle=Cycle; Deposits=0; }
            Deposits|=1<<Box;
            if (Deposits==((1<<DepositCount)-1)<<1) Prove(DepositBoxes);
        }
        void SwitchCameras() { bSwitched=true; }
        void Enter(int Site) { if (Site==35) Prove(StationPass); }
        void Shot() { ++Shots; }
        // The police were told about a place this player robbed.
        void Raise(int Site,unsigned long long Cycle) { if (First(Rung,Site,Cycle)) ++Pending; }
        void Ride(bool bFar) { if (Pending && bFar) Prove(Motorcycle); }
        void Trunk() { Prove(FullTrunk); }
        void Bridge(int Gold,bool bSiren)
        {
            if (Gold>=GoldLoad) Prove(GoldBridge);
            if (bSiren) Prove(SirenBridge);
        }
        void Finish() { Add(Job); }
        // Everything stolen was sold, so these alarms are behind. bBroken = the vest had plates tonight and has none now.
        void Sell(int Credits,int Gold,bool bBroken)
        {
            if (Credits<=0) return;
            Add(Sold,Credits);
            if (Gold>0) Prove(GoldSold);
            if (Pending)
            {
                Add(Alarms,Pending);
                if (bBroken) Prove(NoArmour);
            }
            Pending=0;
        }
        void Arrest() { Pending=0; Fall(); Add(Caught); }
        // The same car again is not news.
        void Drive(int Model,int Coat)
        {
            const int Car=Model*16+Coat+1;
            if (Car!=LastCar) Add(Seen,LastCar=Car);
        }

    private:
        struct FPlace { int Site; unsigned long long Cycle; };
        struct FFind { int Site,Trophy; };
        std::vector<FPlace> Robbed,Rung;
        std::vector<FFind> Finds;
        unsigned Said=0;
        int MachineCount=0,Glass=0,Deposits=0,Shots=0,Pending=0,LastCar=0;
        unsigned long long GlassCycle=0,DepositCycle=0;
        bool bBank=false,bJewels=false,bSwitched=false;

        static bool First(std::vector<FPlace>& List,int Site,unsigned long long Cycle)
        {
            for (const FPlace& Known : List) if (Known.Site==Site && Known.Cycle==Cycle) return false;
            List.push_back({Site,Cycle});
            return true;
        }
        void Add(int What,int Value=1) { Notes.push_back({What,Value}); }
        void Prove(int Charge)
        {
            if (Said & 1u<<Charge) return;
            Said|=1u<<Charge;
            Add(Proven,Charge);
        }
    };

    struct FKept
    {
        int Day=0;      // month * 100 + day; zero while the player does not have it
        int File=0;     // the burned file it survived, zero for none
    };

    // The file on the player's computer.
    struct FFile
    {
        int Number=1;                   // files burned before this one, plus one
        int Day[ChargeCount]={};        // month * 100 + day; zero while not proven
        int Houses=0,AlarmCount=0,Jobs=0;
        int Heists=0,CaughtTimes=0,Stolen=0,Fame=0;
        int Car=0;                      // model * 16 + colour + 1; zero before the first one
        FKept Shelf[TrophyCount];

        int ProvenCount() const { int N=0; for (const int D : Day) N+=D!=0; return N; }
        int Model() const { return (Car-1)/16; }
        int Coat() const { return (Car-1)%16; }

        // False when the note changes nothing.
        bool Write(FNote N,int Today)
        {
            if (N.What<0 || N.What>=NoteCount || N.Value<0 || !IsDay(Today)) return false;
            switch (N.What)
            {
            case Proven: return Prove(N.Value,Today);
            case House: return Count(Houses,1,TenHouses,Today);
            case Alarms: return Count(AlarmCount,N.Value,TenAlarms,Today);
            case Job: return Count(Jobs,1,TenJobs,Today);
            case Heist: Rise(Heists,1); return true;
            case Caught: Rise(CaughtTimes,1); return true;
            case Rare:
                if (N.Value>=TrophyCount || Shelf[N.Value].Day) return false;
                Shelf[N.Value].Day=Today;
                return true;
            case Seen: if (N.Value<1 || N.Value>9999 || N.Value==Car) return false; Car=N.Value; return true;
            default: break;
            }
            if (!N.Value) return false;
            // The rest of a sale under 100 credits counts with the next one.
            const int Before=Stolen/CreditsPerFame;
            Rise(Stolen,N.Value);
            Rise(Fame,Stolen/CreditsPerFame-Before);
            return true;
        }

        // Burning takes a full file and one object that has not survived another one.
        bool CanKeep(int Trophy) const { return Trophy>=0 && Trophy<TrophyCount && Shelf[Trophy].Day && !Shelf[Trophy].File; }
        bool CanBurn() const
        {
            if (ProvenCount()<ChargeCount) return false;
            for (int I=0;I<TrophyCount;++I) if (CanKeep(I)) return true;
            return false;
        }
        // Only the fame, that object and those that survived before go to the next file.
        bool Burn(int Keep)
        {
            if (!CanBurn() || !CanKeep(Keep)) return false;
            FFile Next;
            Next.Number=Number<Most ? Number+1 : Most;
            Next.Fame=Fame;
            for (int I=0;I<TrophyCount;++I) if (Shelf[I].File) Next.Shelf[I]=Shelf[I];
            Next.Shelf[Keep]={Shelf[Keep].Day,Number};
            *this=Next;
            return true;
        }

        std::string Encode() const
        {
            std::string Out="2";
            const auto Add=[&Out](int Value) { Out+=','; Out+=std::to_string(Value); };
            for (const int Value : {Number,Houses,AlarmCount,Jobs,Heists,CaughtTimes,Stolen,Fame,Car}) Add(Value);
            for (const int D : Day) Add(D);
            for (const FKept& Kept : Shelf) { Add(Kept.Day); Add(Kept.File); }
            return Out;
        }
        // False leaves this file as it was. Version 1 had no shelf.
        bool Decode(const std::string& Data)
        {
            constexpr int First=10+ChargeCount,Fields=First+2*TrophyCount;
            int Values[Fields],N=0;
            for (std::size_t At=0;At<=Data.size();)
            {
                std::size_t End=Data.find(',',At);
                if (End==std::string::npos) End=Data.size();
                if (N==Fields || End==At || End-At>9) return false;
                int Value=0;
                for (;At<End;++At)
                {
                    if (Data[At]<'0' || Data[At]>'9') return false;
                    Value=Value*10+Data[At]-'0';
                }
                Values[N++]=Value;
                At=End+1;
            }
            if (!(Values[0]==1 && N==First) && !(Values[0]==2 && N==Fields)) return false;
            if (Values[1]<1 || Values[9]>9999) return false;
            for (int I=10;I<First;++I) if (Values[I] && !IsDay(Values[I])) return false;
            FFile Next;
            int At=1;
            for (int* Into : {&Next.Number,&Next.Houses,&Next.AlarmCount,&Next.Jobs,&Next.Heists,&Next.CaughtTimes,&Next.Stolen,&Next.Fame,&Next.Car}) *Into=Values[At++];
            for (int& D : Next.Day) D=Values[At++];
            for (int I=0;I<TrophyCount && N==Fields;++I)
            {
                const FKept Kept{Values[First+2*I],Values[First+2*I+1]};
                if (Kept.Day ? !IsDay(Kept.Day) || Kept.File>=Next.Number : Kept.File!=0) return false;
                Next.Shelf[I]=Kept;
            }
            *this=Next;
            return true;
        }
        static bool IsDay(int D) { return D/100>=1 && D/100<=12 && D%100>=1 && D%100<=31; }

    private:
        static void Rise(int& Value,int By) { Value=By>Most-Value ? Most : Value+By; }
        bool Prove(int Charge,int Today)
        {
            if (Charge<0 || Charge>=ChargeCount || Day[Charge]) return false;
            Day[Charge]=Today;
            Rise(Fame,FamePerCharge);
            return true;
        }
        bool Count(int& Value,int By,int Charge,int Today)
        {
            if (By<1) return false;
            Rise(Value,By);
            if (Value>=Many) Prove(Charge,Today);
            return true;
        }
    };
}
