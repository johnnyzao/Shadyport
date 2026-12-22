// Standalone C++20. Build with an absolute source path (see Docs/Economy.md).
// The clock runs continuously. Costs hit the hour of purchase, rewards the
// hour of payment. Never reset a site, a mission or a trip at an hour boundary.
#include "../Source/Shadyport/Gameplay/Heists/HeistCatalog.h"
#include "../Source/Shadyport/Gameplay/Heists/Missions/MissionRules.h"
#include "../Source/Shadyport/Gameplay/Heists/Security/BankVault.h"
#include "../Source/Shadyport/Gameplay/ShadyportRules.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <numeric>
#include <random>
#include <string>
#include <vector>

#ifdef NDEBUG
#error Keep assertions enabled
#endif

namespace EconomyRoles
{
using namespace BayHeists;
namespace Jobs = BayHeists::Missions;
constexpr int Hours = 10000, Seed = 1283, Hour = 3600;
constexpr double End = (Hours+1.)*Hour; // discard the first hour
constexpr int PickPrice = 100, BarPrice = 400, DrillPrice = 3000;
constexpr int OldDrill = 6000, OldPharmacy = 500; // L83, before duty pay
static_assert(Jobs::Prize(Jobs::PharmacyRun,0)==1050);
constexpr int Arrest = 450, Close = 200, Salary = 5000, Shift = 1800;
constexpr int AlertLife = 90, Idle = 300;

// These prices and payments are in Unreal translation units. Fail on drift
// instead of silently running a second price table. Ignore formatting.
void CheckSource(const char* File, std::initializer_list<std::string> Rules)
{
    const auto Root = std::filesystem::absolute(__FILE__).parent_path().parent_path();
    std::ifstream In(Root/"Source/Shadyport/Gameplay"/File);
    assert(In && "Build with the absolute path to heist_economy_roles.cpp");
    std::string Code, Word;
    while (In >> Word) Code += Word;
    for (const auto& Rule : Rules)
    {
        if (Code.find(Rule) != std::string::npos) continue;
        std::fprintf(stderr, "Review %s: missing %s\n",File,Rule.c_str());
        assert(false);
    }
}

void Contracts()
{
    using std::to_string;
    CheckSource("ShadyportShops.cpp",{"Kind==100?"+to_string(PickPrice)+":Kind==101?"+
        to_string(BarPrice)+":"+to_string(DrillPrice)});
    CheckSource("ShadyportTrade.cpp",{"Job==Police?"+to_string(Arrest)+":"+to_string(Jobs::Prize(Jobs::BankParcel,0)),
        "->Shift.Step("});
    CheckSource("ShadyportRoles.h",{"SalaryPay="+to_string(Salary),"SalarySeconds="+to_string(Shift),"IdleSeconds="+to_string(Idle)});
    CheckSource("Heists/PoliceShift.h",{"ActiveUntil=Now+IdleSeconds","Earned-=SalarySeconds","Wallet.Credits+=SalaryPay"});
    CheckSource("Heists/ShadyportHouse.cpp",{"FMath::Min("+to_string(Close)+",ShadyportTrade::Limit",
        "AlertEnds=Now+"+to_string(AlertLife),"Cycle.Alert.Due+15"});
    CheckSource("ShadyportFieldInventory.cpp",{"DrillUses>=3","AddUnits(FieldPack,Kind,1,bTopUpKit",
        "!Item.bPersonal&&(bDrop||(!IsAmmo(Item.Kind)&&!IsPouch(Item.Kind)))"});
    CheckSource("ShadyportCity.h",{"Dispatch(-900,-430,295)","Depot(15100,-600,95)",
        "Market(-8950,-11500,105)","Exchange(15300,420,95)"});
    assert(!TierFourEntry::For(36,0).Pass && TierFourEntry::For(36,1).Pass==BankPass);
    Jobs::Response Alarm;
    assert(Alarm.Start(32,0) && !Alarm.Start(33,1));
    assert(!Alarm.Expired(59.99) && Alarm.Expired(60));
    assert(!Jobs::ParcelDelivery(Jobs::BankParcel,false,true,true));
    assert(!Jobs::ParcelDelivery(Jobs::BankParcel,true,false,true));
    assert(!Jobs::ParcelDelivery(Jobs::BankParcel,true,true,false));
    assert(Jobs::Allowed(1,Jobs::Patrol) && Jobs::Allowed(1,Jobs::AlarmResponse));
    assert(Jobs::Allowed(2,Jobs::BankParcel) && Jobs::Allowed(2,Jobs::PharmacyRun));
    assert(Jobs::Allowed(0,Jobs::SmashAndRun) && Jobs::Allowed(0,Jobs::CaptainsSafe));
}

struct Random
{
    std::mt19937 Engine;
    explicit Random(unsigned Initial) : Engine(Initial) {}
    int operator()(int A, int B)
    {
        assert(A<=B);
        return std::uniform_int_distribution<int>(A,B)(Engine);
    }
    bool Chance(int Percent) { return (*this)(1,100)<=Percent; }
};

struct Account
{
    // Potential includes unpaid attempts. A lost parcel or expired response
    // forgoes a reward, it never debits the wallet.
    long long Potential=0, Lost=0, Cost=0, Paid=0;
    std::vector<int> Net = std::vector<int>(Hours);
    void Post(double Now, int Value, bool Success=true)
    {
        if (Now<Hour || Now>=End) return;
        if (Value<0) Cost-=Value;
        else
        {
            Potential+=Value;
            if (Success) Paid+=Value;
            else Lost+=Value;
        }
        if (Success) Net[int(Now/Hour)-1]+=Value;
    }
    double Report(const char* Name, const char* Version, int Players, int Min, int Max)
    {
        const auto Total=std::accumulate(Net.begin(),Net.end(),0LL);
        assert(Potential-Lost==Paid && Paid-Cost==Total);
        std::sort(Net.begin(),Net.end());
        const double Scale=1./(Hours*Players), Mean=Total*Scale;
        const double Low=std::accumulate(Net.begin(),Net.begin()+Hours/10,0LL)*Scale*10;
        const double High=std::accumulate(Net.end()-Hours/10,Net.end(),0LL)*Scale*10;
        assert(Low<=Mean && Mean<=High && Paid>0);
        std::printf("%-21s %-6s potential=%.2f lost=%.2f paid=%.2f cost=%.2f net=%.2f "
            "lower10=%.2f upper10=%.2f target=%d..%d %s\n",Name,Version,Potential*Scale,
            Lost*Scale,Paid*Scale,Cost*Scale,Mean,Low,High,Min,Max,
            Mean<Min ? "BELOW" : Mean>Max ? "ABOVE" : "IN RANGE");
        return Mean;
    }
};

// Price the very same events twice. Neither ledger influences the route or RNG.
struct Comparison
{
    Account Before, After;
    void Post(double Now, int Value, bool Success=true)
    {
        Before.Post(Now,Value,Success);
        After.Post(Now,Value,Success);
    }
    double Report(const char* Name, int Players, int Min, int Max)
    {
        const double Old=Before.Report(Name,"before",Players,Min,Max);
        const double Current=After.Report(Name,"after",Players,Min,Max);
        std::printf("  change=%+.2f per_person_h\n",Current-Old);
        return Current;
    }
};

// L83 starts the duty counter at zero after warm-up. Only the part of
// each stationary wait beyond Idle pauses it. Assume qualifying movement
// between calls, without simulating the server's individual movement samples.
// Keep partial shifts across hours.
struct Duty
{
    double Next=Hour+Shift, Inactive=0;
    int Payments=0;
    void PayThrough(Account& A, double Until)
    {
        while (Next<=std::min(Until,End))
        {
            // A shift ending exactly on the hour belongs to the hour worked.
            A.Post(std::nextafter(Next,0.),Salary);
            ++Payments;
            Next+=Shift;
        }
    }
    void WaitForCall(Account& A, double Start, int Seconds)
    {
        const double Pause=std::max(Start+Idle,double(Hour));
        const double Resume=std::min(Start+Seconds,End);
        if (Resume<=Pause) return;
        PayThrough(A,Pause);
        Inactive+=Resume-Pause;
        Next+=Resume-Pause;
    }
    void Finish(Comparison& A)
    {
        PayThrough(A.After,End);
        assert(Payments==int((Hours*Hour-Inactive)/Shift));
        assert(A.After.Paid-A.Before.Paid==Payments*Salary);
        std::printf("  shifts=%d inactive_s=%.2f salary_per_h=%.2f\n",
            Payments,Inactive,double(Payments)*Salary/Hours);
    }
};

// XY metres from ShadyportBay, ShadyportCity, HouseLayout and Tier*Layout.
struct Point { double X,Y; };
constexpr Point Entries[]={{-313,310},{-89,-217},{43,-216},{192,231},
    {-310,757},{228,814},{-450,1120},{-15,1157}};
constexpr Point Homes[]={{-5,775},{-60,90},{-60,-90},{-144,784},{-360,1016},{-179,1050}};
constexpr Point Sites[]={{-141,-95},{133,131},{-249,1033},{-30,-42.5},{-183,1087},
    {-210,777},{-74,777},{43,43},{118,0},{-284,1137},{-30,151},{22,0}};
constexpr Point Market{-89.5,-115}, Dock{153,4.2}, Dispatch{-9,-4.3}, Depot{151,-6};
constexpr Point Reception{-74,773.1};
double Distance(Point A, Point B) { return std::hypot(A.X-B.X,A.Y-B.Y); }

// Tools/foz.py: lower deck and Ponte da Luz. Street detour on land only.
// The three districts are disjoint for the endpoints in this test.
int District(Point P) { return P.Y<495 ? 0 : P.Y<920 ? 1 : 2; }
double Walk(Point A, Point B, double Speed)
{
    if (District(A)>District(B)) return Walk(B,A,Speed);
    double Metres=0;
    constexpr Point Near[]={{80,405},{-115,830}}, Far[]={{80,585},{-180,1012}};
    for (int I=District(A);I<District(B);++I)
    {
        Metres+=1.25*Distance(A,Near[I])+Distance(Near[I],Far[I]);
        A=Far[I];
    }
    return (Metres+1.25*Distance(A,B))/Speed;
}

// Follow the closest outstanding objective just like HeistMissions::Update.
double Houses(Point& Here, Jobs::Job Task, int Slot, double Speed)
{
    Jobs::Route Route;
    assert(Route.Plan(Task,Slot,63));
    const bool Delivery=Task==Jobs::PharmacyRun;
    double Seconds=0;
    while (!Route.Complete())
    {
        int Next=-1;
        Point To{};
        for (int I=0;I<6;++I)
        {
            if (!(Route.Targets & ~Route.Visited & Jobs::Bit(I))) continue;
            const Point P=Delivery ? Point{Homes[I].X,Homes[I].Y-8.2}
                                   : Point{Homes[I].X-3,Homes[I].Y-1.8};
            if (Next<0 || Distance(Here,P)<Distance(Here,To)) { Next=I; To=P; }
        }
        assert(Route.Visit(Next) && !Route.Visit(Next));
        Seconds+=Walk(Here,To,Speed)+(Delivery ? 5 : 0);
        Here=To;
    }
    assert(Jobs::Count(Route.Visited)==(Delivery ? 2 : 4));
    return Seconds;
}

struct Carrier
{
    StockGrid Pack{30};
    int Value=0;
    void Put(int Width, int Height, int Credits=0)
    {
        assert(Pack.Place(Pack.FirstFit(Width,Height),Width,Height));
        Value+=Credits;
    }
};

// One roll per container, not per member. Reserve tools for the entire visit,
// even after consumption. Cash stacks are kept separate (conservative fit).
struct Crew
{
    Carrier Members[3];
    int Picks=0, Charges=3, Bars=0, Gold=0, Taken=0, Left=0, Rolled=0;
    bool ServerReserved=false, BankTrip=false;
    int Equip(bool North, bool Bank)
    {
        Bars=North ? 1 : 3;
        Picks=North ? 4 : 3+(Bank ? 12 : 0);
        ServerReserved=!North;
        BankTrip=Bank;
        if (ServerReserved) Members[2].Put(3,2);
        Members[0].Put(2,2);
        for (int I=0;I<Bars;++I) Members[I].Put(2,1);
        // Northern picks 2/1/1 admitted to the yacht before the townhouses.
        // Southern picks 3/6/6 if the bank is ready (two lock operators).
        for (int I=0;I<3;++I)
        {
            if (Bank) Members[I].Put(2,1); // leave room for one bar each
            const int Count=North ? (I ? 1 : 2) : (I ? (Bank ? 6 : 0) : 3);
            for (int K=0;K<Count;K+=5) Members[I].Put(1,1);
        }
        return Picks*PickPrice+Bars*BarPrice+DrillPrice;
    }
    void Take(int Kind, int Count)
    {
        int W=1,H=1,Price=0;
        if (const auto* V=FindValuable(Kind)) { W=V->Width; H=V->Height; Price=V->Credits; }
        else if (Kind==64) Price=ShadyportTrade::Goods{1,0}.Value();
        else if (Kind==65) { W=2; Price=ShadyportTrade::Goods{0,1}.Value(); }
        else if (Kind==67) Price=1;
        else return; // no resale for gear, spare tools, passes or ammunition
        Rolled+=Price*Count;
        if (Kind==128 && ServerReserved)
        {
            assert(W==3 && H==2 && Count==1);
            Members[2].Value+=Price;
            Taken+=Price;
            ServerReserved=false;
            return;
        }
        int Index=-1;
        for (int I=0;I<3;++I)
            if (Members[I].Pack.FirstFit(W,H)>=0 && (Index<0 || Members[I].Value<Members[Index].Value))
                Index=I;
        if (Kind==130)
        {
            assert(Gold<3 && Count==1 && W==2 && H==1);
            if (BankTrip)
            {
                Members[Gold].Value+=Price;
                Taken+=Price;
                ++Gold;
                return;
            }
            ++Gold;
        }
        if (Index<0) { Left+=Price*Count; return; }
        Members[Index].Put(W,H,Price*Count);
        Taken+=Price*Count;
    }
};

int VaultSeconds(int Stops, Crew& Team)
{
    BankVault Vault;
    Vault.Cipher=123;
    for (int I=0;I<3;++I) assert(Vault.Press(Vault.Symbol(I)));
    assert(Vault.Mount(0,Stops,[&] { return --Team.Charges>=0; }));
    int Seconds=0;
    while (Vault.State!=BankVault::Open)
    {
        assert(++Seconds<=BankVault::Duration+10);
        if (Vault.Advance(Seconds) && Vault.State==BankVault::Jammed)
        {
            Seconds+=5; // operator reaction, no second charge
            assert(Vault.Resume(Seconds));
        }
    }
    return Seconds;
}

int Visit(Crew& Team, int Id, Random& Rng)
{
    double Manual=0, Drill=0, Cart=0;
    bool Code=false;
    if (Id==34) assert(Team.Picks>=3);
    if (Id==32 || Id==33) assert(Team.Bars==3);
    for (int B=0;B<Containers(Id);++B)
    {
        const auto Box=ContainerAt(Id,B);
        if (!Box.Cells) continue;
        const int Tool=Box.RequiredItem;
        if (Tool==PickKind) assert(--Team.Picks>=0);
        else if (Tool==CrowbarKind) assert(Team.Bars);
        else if (Tool==DispatchCodeKind) assert(Code);
        else if (Tool==DrillKind || (Id==30 && Tool==PolicePass))
        {
            assert(--Team.Charges>=0 && !Drill);
            Drill=Box.OpenSeconds;
        }
        else assert(!Tool);
        if (Id==33 && B==0) Code=true; // same operator opens the container
        if (Id==36 && B==15) Cart=Box.OpenSeconds;
        else if (Tool!=DrillKind && Tool!=PolicePass) Manual+=Box.OpenSeconds;
        const auto Rand=[&](int A,int Z){return Rng(A,Z);};
        const auto Put=[&](int K,int Q){Team.Take(K,Q);};
        if (Id<=30) RollTierTwo(Id,B,Rand,Put);
        else if (Id<=34) RollTierThree(Id,B,Rand,Put);
        else RollTierFour(Id,B,Rand,Put);
    }
    // One mounts the drill while the others clear the room. Even opening
    // deposit boxes in series fits within the drill window.
    if (Id==36)
    {
        Drill=10+VaultSeconds(Rng(0,3),Team); // read and enter the cipher
        assert(Team.Gold==3 && Manual<Drill);
    }
    return 20+std::max(Manual,Drill)+Cart;
}

double TeamRun(const char* Name, int Loss=15, double Speed=5)
{
    Random Rng(Seed), Risk(Seed+1);
    Comparison A;
    int Purchases=0;
    double Ready[SiteCount]{}, Now=0;
    int Trips=0, Banks=0, Failures=0, Left=0;
    long long Sales=0, Rewards=0;
    bool North=false;
    while (Now<End)
    {
        // Distinct shuffled entries. Rendezvous and buy this visit's tools.
        int Starts[8]={0,1,2,3,4,5,6,7};
        double Meet=0;
        for (int I=0;I<3;++I)
        {
            std::swap(Starts[I],Starts[Rng(I,7)]);
            Meet=std::max(Meet,Walk(Entries[Starts[I]],Market,Speed));
        }
        Now+=Meet;
        constexpr int SouthRoute[]={25,28,32,36,33}, NorthRoute[]={30,34,27,29,26};
        // Check the map before committing to the kit. Wait away from the
        // sites for the core route. The bank is optional and uses the front.
        const auto& Route=North ? NorthRoute : SouthRoute;
        for (int Id : Route) if (Id!=36) Now=std::max(Now,Ready[Id]);
        const bool Bank=!North && Ready[36]<=Now;
        Crew Team;
        Now+=5;
        const int Kit=Team.Equip(North,Bank);
        A.Before.Post(Now,-Kit+DrillPrice-OldDrill);
        A.After.Post(Now,-Kit);
        if (Now>=Hour && Now<End) ++Purchases;
        Point Here=Market;
        for (int Id : Route)
        {
            if (Id==36 && !Bank) continue;
            const Point To=Sites[Id-25];
            // 5 m/s is below the gold carrier's non-sprinting 5.6 m/s cap.
            Now+=Walk(Here,To,Team.Gold ? std::min(Speed,5.6) : Speed);
            assert(Now>=Ready[Id]);
            Here=To;
            const int Seconds=Visit(Team,Id,Rng);
            if (Id==32 || Id==34)
            {
                // Only one job active. One breaks the four displays and
                // leaves while another waits for the safe. On the yacht the
                // drill operator walks out via the gangway after opening.
                const auto Job=Id==32 ? Jobs::SmashAndRun : Jobs::CaptainsSafe;
                Jobs::Displays Glass;
                int Escape=0;
                if (Id==32)
                    for (int B=0;B<4;++B)
                    {
                        Escape+=ContainerAt(Id,B).OpenSeconds+3;
                        assert(Glass.Smash(B,Now+Escape));
                    }
                Escape+=5;
                const bool Won=Id==32 ? Glass.Escaped(Now+Escape,true) :
                    Jobs::YachtExit(Seconds>=ContainerAt(34,3).OpenSeconds,Team.Charges==1,true,true);
                const int Prize=Jobs::Prize(Job,0);
                int Total=0;
                for (int I=0;I<3;++I) Total+=Jobs::Share(Prize,3,I);
                assert(Total==Prize);
                const double Finish=Now+(Id==32 ? Escape : Seconds);
                A.Post(Finish,Total,Won);
                if (Won && Finish>=Hour && Finish<End) Rewards+=Total;
            }
            Now+=Seconds;
            Ready[Id]=Now+Location(Id).RefillSeconds;
        }
        assert(!Team.Picks && Team.Charges==(North || Bank ? 1 : 2));
        Now+=Walk(Here,Dock,Team.Gold ? std::min(Speed,5.6) : Speed)+ShadyportRules::CaseState::Hold/1000.;
        const bool Sample=Now>=Hour && Now<End;
        int Total=0;
        for (const Carrier& Member : Team.Members)
        {
            const bool Lost=Risk.Chance(Loss);
            A.Post(Now,Member.Value,!Lost);
            Total+=Member.Value;
            if (Sample && !Lost) Sales+=Member.Value;
            if (Sample && Lost) ++Failures;
        }
        assert(!Team.ServerReserved && Total==Team.Taken && Total+Team.Left==Team.Rolled);
        if (Sample) { ++Trips; Banks+=Bank; Left+=Team.Left; }
        Now+=30; // regroup and rejoin the same city, no fresh world
        North=!North;
    }
    assert(Banks>0 && Banks<=1+Hours*Hour/Location(36).RefillSeconds);
    assert(Rewards+Sales==A.After.Paid && A.After.Cost>0);
    assert(A.Before.Cost-A.After.Cost==Purchases*(OldDrill-DrillPrice));
    assert(Loss ? Failures>0 : !Failures && !A.After.Lost);
    std::printf("  visits=%d drills=%d banks=%d carriers_lost=%d unpacked_per_person_h=%.2f sales=%.2f missions=%.2f\n",
        Trips,Purchases,Banks,Failures,Left/(3.*Hours),Sales/(3.*Hours),Rewards/(3.*Hours));
    return A.Report(Name,3,30000,45000);
}

// Police destinations use the first fixture (SitePoint), not floor centres.
Point FirstFixture(int Id)
{
    constexpr Point Stores[]={{-128.2,-3},{62.8,770},{-275.2,1048},{-135.2,92},{83.8,771.5},
        {-88,57},{149,-24},{-146,764},{-361,1050}};
    constexpr Point Upper[]={{-146,-97.8},{128,128.2},{-254,1030.2},{-31.5,-45.5},
        {-188,1084},{-215,774},{-77.4,778},{40.6,39.2},{109.9,-3.7},{-286.6,1133.2},
        {-34,154},{25,-6.5}};
    assert((Id>=6 && Id<=14) || (Id>=25 && Id<=36));
    return Id<25 ? Stores[Id-6] : Upper[Id-25];
}

double PoliceRun(const char* Name, int Wait=240, int Capture=50)
{
    Random Rng(Seed+2), Risk(Seed+3);
    Comparison A;
    Duty Service;
    Point Here=Entries[Rng(0,7)];
    double Now=0, Ready[SiteCount]{};
    int Patrols=0, Alarms=0, Responses=0, Arrests=0, Closures=0;
    // Alternate a four-stop patrol with two calls. Wait is time to the
    // next available crime after accepting, not total crimes citywide.
    while (Now<End)
    {
        const int Slot=Rng(0,1)*2;
        assert(Jobs::Offer(1,Slot)==Jobs::Patrol);
        Now+=5+Houses(Here,Jobs::Patrol,Slot,5);
        A.Post(Now,Jobs::Prize(Jobs::Patrol,0));
        if (Now>=Hour && Now<End) ++Patrols;
        for (int I=0;I<2;++I)
        {
            Now+=5;
            const int Delay=Rng(Wait/2,Wait*3/2);
            Service.WaitForCall(A.After,Now,Delay);
            Now+=Delay;
            if (Now>=End) break;
            // Condition on actual alarms, not mere entries.
            constexpr int Calls[]={6,7,8,9,10,11,12,13,14,25,26,27,28,29,30,32,33};
            int Options[std::size(Calls)];
            int N=0;
            for (int Id : Calls) if (Now>=Ready[Id]) Options[N++]=Id;
            assert(N>0);
            const int Id=Options[Rng(0,N-1)];
            const auto SitePoint=FirstFixture(Id);
            const int Stay=Rng(20,80); // last wanted player within 20 m
            Ready[Id]=Now+Stay+Location(Id).RefillSeconds;
            Jobs::Response Mission;
            assert(Mission.Start(Id,Now));
            const double Travel=Walk(Here,SitePoint,5);
            const double Reaction=Rng(5,15);
            const double Arrival=Now+Reaction+std::max(0.,Travel-Jobs::VisitCm/100./5);
            const bool Success=!Mission.Expired(Arrival);
            const double Finish=std::min(Arrival,Mission.Deadline);
            A.Post(Finish,Jobs::Prize(Jobs::AlarmResponse,0),Success);
            if (Finish>=Hour && Finish<End) { ++Alarms; Responses+=Success; }
            const double Reach=Reaction+Travel;
            // Decline a trip that cannot reach the panel before expiry.
            // Let the response time out, without teleporting the officer.
            if (Reach>=AlertLife) { Now=Mission.Deadline; continue; }
            Here=SitePoint;
            const bool Caught=Risk.Chance(Capture) && Reach<Stay;
            if (Caught)
            {
                A.Post(Now+Reach,Arrest);
                if (Now+Reach>=Hour && Now+Reach<End) ++Arrests;
            }
            // If not arrested, wait for the suspect to leave before closing.
            const double Resolve=(Caught ? Reach : std::max(Reach,double(Stay)))+5;
            if (Resolve<AlertLife)
            {
                bool Panel=HasSidePanel(Id,0);
                for (int B=0;B<Containers(Id);++B) Panel|=IsControl(Id,B);
                assert(Panel);
                A.Post(Now+Resolve,Close);
                if (Now+Resolve>=Hour && Now+Resolve<End) ++Closures;
            }
            Now+=std::min(Resolve,double(AlertLife));
        }
    }
    assert(Responses>0 && Responses<Alarms && Closures<=Alarms && Arrests<=Closures);
    assert(Capture ? Arrests>0 : Arrests==0);
    assert(!A.After.Cost && A.After.Lost==(Alarms-Responses)*Jobs::Prize(Jobs::AlarmResponse,0));
    assert(A.Before.Paid==Patrols*Jobs::Prize(Jobs::Patrol,0)+Responses*Jobs::Prize(Jobs::AlarmResponse,0)
        +Arrests*Arrest+Closures*Close);
    std::printf("  patrols=%d alarms=%d reached=%d arrests=%d closed=%d\n",
        Patrols,Alarms,Responses,Arrests,Closures);
    Service.Finish(A);
    return A.Report(Name,1,12000,20000);
}

// Alternative active shift in a quiet city. With every site fresh, the
// first random candidate in PlanNew is always available. No arrest income.
void Stakeouts()
{
    Random Rng(Seed+2);
    Point Here=Entries[Rng(0,7)];
    Comparison A;
    assert(Jobs::Allowed(1,Jobs::Stakeout));
    double Now=0;
    while (Now<End)
    {
        const auto To=FirstFixture(Rng(25,36));
        Now+=5+Walk(Here,To,5);
        Here=To;
        Jobs::Watch Watch;
        assert(!Watch.Guard(Now,true));
        Now+=Jobs::GuardSeconds;
        assert(Watch.Guard(Now,true));
        A.Post(Now,Jobs::Prize(Jobs::Stakeout,0));
    }
    Duty Service;
    Service.Finish(A);
    assert(Service.Payments==Hours*Hour/Shift);
    A.Report("police/stakeout",1,12000,20000);
}

double CivilRun(const char* Name, int ParcelPercent=50, int Interrupted=10, double Speed=5)
{
    Random Rng(Seed+4), Risk(Seed+5);
    Comparison A;
    Point Here=Entries[Rng(0,7)];
    double Now=0;
    int Parcels=0, Pharmacy=0, Blocked=0, Failed=0;
    // A front-door robbery every refill plus a 3-minute raid and a
    // 0..15 minute gap. Silent alarm becomes loud 15 s later for 90 s.
    Random Crime(Seed+6);
    double AlarmAt=Crime(0,Location(36).RefillSeconds);
    while (Now<End)
    {
        const bool Parcel=Rng.Chance(ParcelPercent);
        const int Slot=Rng(0,2);
        const auto Job=Parcel ? Jobs::BankParcel : Jobs::Offer(2,Slot);
        Now+=5; // accept, no concurrent job
        if (Parcel)
        {
            Now+=Walk(Here,Dispatch,Speed);
            const double Duration=15+AlertLife;
            while (Now>=AlarmAt+Duration)
                AlarmAt+=Location(36).RefillSeconds+180+Crime(0,900);
            if (Now>=AlarmAt)
            {
                Now=AlarmAt+Duration;
                if (Now>=Hour && Now<End) ++Blocked;
            }
            Now+=5+Walk(Dispatch,Depot,Speed)+5;
            Here=Depot;
        }
        else
        {
            assert(Job==Jobs::PharmacyRun);
            Now+=Walk(Here,Reception,Speed)+5;
            Here=Reception;
            Now+=Houses(Here,Job,Slot,Speed);
        }
        // Late interruption loses work in progress, never previous credits.
        // DeliverParcel replaces the ordinary payment. Do not add both.
        const bool Lost=Risk.Chance(Interrupted);
        const bool Paid=Parcel ? Jobs::ParcelDelivery(Job,!Lost,true,true) : !Lost;
        A.Before.Post(Now,Parcel ? Jobs::Prize(Job,0) : OldPharmacy,Paid);
        A.After.Post(Now,Jobs::Prize(Job,0),Paid);
        if (Now>=Hour && Now<End)
        {
            if (Lost) ++Failed;
            else if (Parcel) ++Parcels;
            else ++Pharmacy;
        }
        if (Lost) { Now+=30; Here=Entries[Risk(0,7)]; }
    }
    assert(!A.After.Cost && (Interrupted ? A.After.Lost>0 : !A.After.Lost));
    assert((ParcelPercent>0)==(Parcels>0) && (ParcelPercent<100)==(Pharmacy>0));
    assert(A.After.Paid==Parcels*Jobs::Prize(Jobs::BankParcel,0)+Pharmacy*Jobs::Prize(Jobs::PharmacyRun,0));
    assert(A.After.Paid-A.Before.Paid==Pharmacy*(Jobs::Prize(Jobs::PharmacyRun,0)-OldPharmacy));
    std::printf("  parcels=%d pharmacy=%d blocked=%d failed=%d\n",Parcels,Pharmacy,Blocked,Failed);
    return A.Report(Name,1,8000,12000);
}
}

int main()
{
    using namespace EconomyRoles;
    Contracts();
    {
        Duty Service;
        Account A;
        Service.WaitForCall(A,Hour,Idle);
        assert(!Service.Inactive);
        Service.WaitForCall(A,Hour+Idle,Idle+1);
        Service.PayThrough(A,Hour+Shift);
        assert(Service.Inactive==1 && !A.Paid);
        Service.PayThrough(A,Hour+Shift+1);
        Service.PayThrough(A,Hour+Shift+1);
        assert(A.Paid==Salary && A.Net[0]==Salary);
    }
    for (int Mask=0;Mask<4;++Mask)
    {
        Crew C;
        assert(VaultSeconds(Mask,C)==BankVault::Duration+5*Jobs::Count(Mask) && C.Charges==2);
    }
    const double Team=TeamRun("crew/base");
    assert(TeamRun("crew/no loss",0)>Team);
    assert(TeamRun("crew/30% loss",30)<Team);
    TeamRun("crew/4 m per s",15,4);
    const double Police=PoliceRun("police/base");
    assert(PoliceRun("police/no arrest",240,0)<Police);
    PoliceRun("police/120s wait",120);
    PoliceRun("police/480s wait",480);
    Stakeouts();
    const double Civil=CivilRun("civil/base");
    assert(CivilRun("civil/no loss",50,0)>Civil);
    CivilRun("civil/parcels",100);
    CivilRun("civil/pharmacy",0);
    CivilRun("civil/4 m per s",50,10,4);
    std::printf("PASS hours_each=%d warmup_hours=1 seed=%d scenarios=14\n",Hours,Seed);
}
