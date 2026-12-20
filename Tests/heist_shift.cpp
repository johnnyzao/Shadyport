// Standalone MSVC C++20 with /I Tests/Journey. Exercise the server hook itself.
#include "Journey/CoreMinimal.h"
#include <cassert>
#include <cstdio>
#include <limits>

#ifdef NDEBUG
#error Keep assertions enabled for the police shift test.
#endif

// ShadyportCity.h also declares counter locations, unused by the shift.
struct FVector
{
    double X=0,Y=0,Z=0;
    static double DistSquared(FVector A,FVector B)
    {
        return (A.X-B.X)*(A.X-B.X)+(A.Y-B.Y)*(A.Y-B.Y)+(A.Z-B.Z)*(A.Z-B.Z);
    }
};
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable:4100) // Existing fixed ArrestReward ignores Seized.
#endif
#include "../Source/Shadyport/Gameplay/ShadyportRoles.h"
#ifdef _MSC_VER
#pragma warning(pop)
#endif
#include "../Source/Shadyport/Gameplay/Heists/PoliceShift.h"

using namespace ShadyportRoles;
static_assert(SalaryPay==5000 && SalarySeconds==1800 && IdleSeconds==300);

struct World
{
    bool bCity=true, Block=false, bAlpha=false;
    double Now=0;
    double GetServerWorldTimeSeconds() const { return Now; }
};
struct Officer
{
    uint8 Profile=ShadyportCity::Police;
    bool bReturning=false, Spectator=false, Bot=false, Inactive=false;
    bool IsOnlyASpectator() const { return Spectator; }
    bool IsABot() const { return Bot; }
    bool IsInactive() const { return Inactive; }
};
struct Body;
struct Car
{
    Body* Driver=nullptr;
    FVector Position;
    FVector GetActorLocation() const { return Position; }
};
struct Body
{
    bool Gone=false, Knocked=false, Falling=false;
    Car* Ride=nullptr;
    int RideSeat=0;
    FVector Position;
    FVector GetActorLocation() const { return Position; }
    bool Out() const { return Gone; }
    bool Downed() const { return Knocked; }
    bool Tumbling() const { return Falling; }
};
struct Visit
{
    struct Balance : ShadyportTrade::Kit
    {
        int Arrests=3;
        int Encode() const { return Credits; }
    } Wallet;
    bool Authority=true, Destroying=false, bHasBase=true, bVaultRejected=false, Ready=true;
    int VaultSale=0, VaultPicks=0, Applying=0, Statements=0;
    double SaleStart=-1;
    bool HasAuthority() const { return Authority; }
    bool IsActorBeingDestroyed() const { return Destroying; }
    bool FieldReady() const { return Ready; }
    World GS;
    Officer PS;
    Body Runner;
    BahiaHeists::PoliceShift Shift;
    void ClientStatement(int Snapshot,int Job,int Value)
    {
        assert(Job==-2 && Value==-SalaryPay && Snapshot==Wallet.Credits);
        assert(Shift.Seconds()>=0 && Shift.Seconds()<SalarySeconds);
        ++Statements;
        assert(Sample()==0); // Synchronous host callback at the same instant.
    }
    int Sample() { return Shift.Step(this,&GS,&PS,&Runner); }
    int Walk(double Dt=1.)
    {
        GS.Now+=Dt;
        Runner.Position.X+=400.*Dt;
        return Sample();
    }
};

static void Payroll()
{
    Visit V;
    V.Wallet.Credits=4260;
    V.GS.Now=7000;
    assert(!V.Sample());
    for (int I=1;I<SalarySeconds;++I) assert(!V.Walk());
    assert(!V.Walk(.75) && V.Shift.Seconds()==1799.75);
    assert(V.Walk(.25)==SalaryPay && V.Shift.Seconds()==0);
    assert(!V.Sample() && V.Statements==1);
    for (int I=1;I<SalarySeconds;++I) assert(!V.Walk());
    assert(V.Walk(1.25)==SalaryPay && V.Shift.Seconds()==.25);
    assert(V.Wallet.Credits==14260 && V.Wallet.Arrests==3 && V.Statements==2);
    Visit Fresh;
    assert(!Fresh.Sample() && Fresh.Shift.Seconds()==0);
}

static void Inactivity()
{
    Visit V;
    assert(!V.Sample());
    for (int I=1;I<=3600;++I)
    {
        V.GS.Now=I;
        V.Runner.Position={double(I%2 ? 80 : -80),0,double(I*10)};
        assert(!V.Sample());
    }
    assert(V.Shift.Seconds()==0 && V.Statements==0);
    assert(!V.Walk());
    for (int I=1;I<IdleSeconds;++I) { ++V.GS.Now; assert(!V.Sample()); }
    V.GS.Now+=1.75;
    assert(!V.Sample() && V.Shift.Seconds()==1+IdleSeconds);
    for (int I=0;I<3600;++I) { ++V.GS.Now; assert(!V.Sample()); }
    assert(!V.Walk() && V.Shift.Seconds()==2+IdleSeconds && !V.Statements);
    // Slow continuous movement crosses the threshold despite tiny individual steps.
    for (int I=0;I<3200;++I) assert(!V.Walk(.125));
    assert(V.Shift.Seconds()==402+IdleSeconds);
}

static void TickRates()
{
    for (const int Hz : {30,60,144})
    {
        Visit V;
        V.GS.Now=9000;
        assert(!V.Sample());
        for (int Frame=1;Frame<=3600*Hz;++Frame)
        {
            const double Time=double(Frame)/Hz;
            V.GS.Now=9000+Time;
            V.Runner.Position.Y=400.*Time;
            assert(V.Sample()==(Frame%(SalarySeconds*Hz)==0 ? SalaryPay : 0));
        }
        assert(V.Statements==2 && V.Shift.Seconds()==0);
    }
}

static void Guards()
{
    Visit Ready;
    assert(!Ready.Sample());
    for (int I=1;I<SalarySeconds;++I) assert(!Ready.Walk());
    const auto Blocked=[&](auto Change)
    {
        Visit V=Ready;
        Change(V);
        const int Before=V.Wallet.Credits;
        for (int I=0;I<3;++I) assert(!V.Walk());
        assert(V.Shift.Seconds()==1799 && V.Wallet.Credits==Before && !V.Statements);
    };
    Blocked([](Visit& V){ V.Authority=false; });
    Blocked([](Visit& V){ V.Destroying=true; });
    Blocked([](Visit& V){ V.GS.bCity=false; });
    Blocked([](Visit& V){ V.GS.Block=true; });
    Blocked([](Visit& V){ V.GS.bAlpha=true; });
    Blocked([](Visit& V){ V.PS.Profile=ShadyportCity::Civil; });
    Blocked([](Visit& V){ V.PS.Profile=ShadyportCity::Thief; });
    Blocked([](Visit& V){ V.PS.bReturning=true; });
    Blocked([](Visit& V){ V.PS.Spectator=true; });
    Blocked([](Visit& V){ V.PS.Bot=true; });
    Blocked([](Visit& V){ V.PS.Inactive=true; });
    Blocked([](Visit& V){ V.Runner.Gone=true; });
    Blocked([](Visit& V){ V.Runner.Knocked=true; });
    Blocked([](Visit& V){ V.Runner.Falling=true; });
    Blocked([](Visit& V){ V.Ready=false; });
    Blocked([](Visit& V){ V.bHasBase=false; });
    Blocked([](Visit& V){ V.bVaultRejected=true; });
    Blocked([](Visit& V){ V.VaultSale=500; });
    Blocked([](Visit& V){ V.VaultSale=-500; });
    Blocked([](Visit& V){ V.VaultPicks=1; });
    Blocked([](Visit& V){ V.SaleStart=0; });
    Blocked([](Visit& V){ V.Applying=ShadyportTrade::Plate; });
    Blocked([](Visit& V){ V.Wallet.Credits=-1; });
    Blocked([](Visit& V){ V.Wallet.Credits=ShadyportTrade::Limit-SalaryPay+1; });
    Visit V=Ready;
    V.VaultSale=-500;
    assert(!V.Walk());
    V.VaultSale=0;
    V.Wallet.Credits=ShadyportTrade::Limit-SalaryPay;
    assert(!V.Walk() && V.Shift.Seconds()==1799);
    assert(V.Walk()==SalaryPay && V.Wallet.Credits==ShadyportTrade::Limit && V.Statements==1);
    ++Ready.GS.Now;
    assert(!Ready.Shift.Step(&Ready,&Ready.GS,&Ready.PS,static_cast<Body*>(nullptr)));
    assert(!Ready.Walk() && Ready.Shift.Seconds()==1799);
}

static void Samples()
{
    Visit V;
    assert(!V.Sample() && !V.Walk());
    V.GS.Now=0;
    assert(!V.Sample());
    V.GS.Now=1;
    assert(!V.Sample() && V.Shift.Seconds()==1);
    V.GS.Now=std::numeric_limits<double>::quiet_NaN();
    assert(!V.Sample());
    V.GS.Now=2;
    assert(!V.Sample());
    V.Runner.Position.Y=std::numeric_limits<double>::infinity();
    assert(!V.Walk());
    V.Runner.Position.Y=0;
    assert(!V.Walk() && !V.Walk(3600));
    for (int I=0;I<100;++I)
    {
        V.Runner.Position.Y+=10000;
        assert(!V.Walk());
    }
    assert(V.Shift.Seconds()==1);

    Car Ride;
    V.Runner.Ride=&Ride;
    V.Runner.RideSeat=1;
    for (int I=0;I<3600;++I) { Ride.Position.Y+=3000; ++V.GS.Now; assert(!V.Sample()); }
    V.Runner.RideSeat=0;
    assert(!V.Walk() && V.Shift.Seconds()==1); // Seat alone is not ownership.
    Ride.Driver=&V.Runner;
    assert(!V.Sample());
    for (int I=0;I<1799;++I)
    {
        Ride.Position.Y+=3000;
        ++V.GS.Now;
        assert(V.Sample()==(I==1798 ? SalaryPay : 0));
    }
    assert(V.Statements==1 && V.Shift.Seconds()==0);
}

int main()
{
    Payroll();
    Inactivity();
    TickRates();
    Guards();
    Samples();
    std::printf("PASS police shift: pay=%d period=%d idle=%d active_hour=%d\n",
        SalaryPay,SalarySeconds,IdleSeconds,2*SalaryPay);
}
