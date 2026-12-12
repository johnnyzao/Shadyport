#include "FugaTrack.h"
#include "FugaPracticeScene.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "EngineUtils.h"

void FFugaTrack::Build(UWorld* World)
{
    using namespace FugaRangeScene;
    for (TActorIterator<ADirectionalLight> It(World);It;++It)
        if (auto* L=It->FindComponentByClass<UDirectionalLightComponent>())
            L->SetForwardShadingPriority(L->IsUsedAsAtmosphereSunLight()?1:0);
    auto* Pier=Group(World);
    auto Add=[Pier](FVector Pos,FVector Size,const TCHAR* Color,FRotator Angle=FRotator::ZeroRotator)
    {
        auto* Mesh=Shape(Pier,Pos,Size,Color);
        Mesh->SetRelativeRotation(Angle);
        return Mesh;
    };
    auto Solid=[&](FVector Pos,FVector Size,const TCHAR* Color,bool Deck=false,FRotator Angle=FRotator::ZeroRotator)
    {
        auto* Mesh=Add(Pos,Size,Color,Angle);
        Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
        Mesh->SetCollisionResponseToChannel(Deck?ECC_Visibility:ECC_WorldDynamic,ECR_Block);
        Mesh->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
        Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    };
    Add({0,0,-280},{190000,190000,40},TEXT("sea"));
    Solid({6000,0,-105},{26600,14400,210},TEXT("road"),true);
    for (double Side:{-1.,1.})
    {
        Solid({6000,Side*7030,62},{26400,100,124},TEXT("paving"));
        Solid({6000+Side*13100,0,62},{100,14100,124},TEXT("paving"));
        Add({6000,Side*7030,125},{26400,104,8},TEXT("mint"));
        Add({6000+Side*13100,0,125},{104,14100,8},TEXT("coral"));
        for(int32 I=0;I<12;++I)
        {
            double X=-6450+I*2240.;
            Add({X,Side*7040,380},{28,28,760},TEXT("steel"));
            Add({X,Side*6930,765},{37,240,20},TEXT("slate"));
            Add({X,Side*6840,750},{50,95,16},TEXT("light"));
        }
    }
    const TCHAR* Signs[]={TEXT("01    SALTO"),TEXT("02    RAMPA"),TEXT("03    IMPACTO"),TEXT("04    SLALOM"),TEXT("05    TRAVAGEM")};
    for(int32 I=0;I<UE_ARRAY_COUNT(Signs);++I)
    {
        const double Y=Lanes[I];
        const auto* Accent=I==0 || I==3 ? TEXT("mint") : I==2 ? TEXT("coral") : TEXT("cyan");
        Add({-230,Y,1},{35,1300,2},TEXT("foam"));
        Add({60,Y,1},{46,1300,2},Accent);
        Shape(Pier,{2310,Y,623},{45,1480,256},TEXT("slate"),true);
        Label(Pier,{2278,Y,558},133,Signs[I]);
        Add({2280,Y,491},{39,1470,17},Accent);
        for(double Side:{-1.,1.})
        {
            Solid({2320,Y+Side*706,295},{64,64,590},TEXT("steel"));
            Add({2318,Y+Side*706,98},{85,85,196},Accent);
            Add({2750,Y+Side*629,1.3},{5540,14,2},TEXT("foam"));
            for(int32 J=0;J<10;++J)
                Add({5950+J*1240.,Y+Side*630,1.2},{730,14,2},TEXT("paving"));
            for(int32 J=0;J<3;++J)
                Add({1250+J*320.,Y+Side*130,1.6},{77,323,2},Accent,FRotator(0,Side*31,0));
        }
    }

    // The top face of each sloping deck is the surface actually probed by the car.
    for(int32 I=0;I<2;++I)
    {
        const double Length=I?1600.:1800., Rise=I?200.:480., Y=Lanes[I];
        const double Slope=FMath::Sqrt(Length*Length+Rise*Rise);
        const FRotator Rot(FMath::RadiansToDegrees(FMath::Atan2(Rise,Length)),0,0);
        const FVector Base(6000,Y,0);
        auto Along=[&](double X,double Offset,double Z){return Base+Rot.RotateVector({X,Offset,Z});};
        Solid(Along(Slope*.5,0,-30),{Slope,1150,60},TEXT("blue"),true,Rot);
        for(double Side:{-1.,1.})
        {
            Add(Along(Slope*.5,Side*547,2),{Slope,42,4},TEXT("mint"),Rot);
            for(int32 N=0;N<4;++N)
            {
                const double D=Slope*(.19+N*.215);
                const auto Stripe=(Rot.Quaternion()*FRotator(0,Side*35,0).Quaternion()).Rotator();
                Add(Along(D,Side*209,3),{104,516,4},TEXT("foam"),Stripe);
            }
            for(int32 N=1;N<=6;++N)
            {
                const double H=Rise*N/6.;
                Add({5980+Length*N/6.,Y+Side*516,H*.5-29},{43,86,H},TEXT("slate"));
            }
            for(int32 N=1;N<=7;++N)
            {
                double X=6000+Length+1000*N;
                Add({X,Y+Side*480,2},{27,274,3},N%2?TEXT("mint"):TEXT("foam"));
            }
        }
        // Stop a car approaching from behind without blocking the nose on ascent.
        Solid({5990+Length,Y,(Rise-90)*.5},{50,1140,Rise-90},TEXT("slate"));
        Add({5990+Length,Y,Rise-72},{50,1140,36},TEXT("slate"));
    }

    Solid({8600,Lanes[2],165},{186,1470,330},TEXT("slate"));
    for(int32 I=-4;I<=4;++I)
        Add({8498,Lanes[2]+I*156,161},{24,110,303},I%2?TEXT("coral"):TEXT("foam"),FRotator(0,0,19));
    for(int32 I=0;I<7;++I)
    {
        const FVector P(4350+I*1750.,Lanes[3]+(I%2?114:-114),0);
        Solid(P+FVector(0,0,85),{168,254,170},TEXT("brick"));
        Shape(Pier,P+FVector(0,0,98),{184,267,92},TEXT("foam"),true);
        Add(P+FVector(0,0,178),{174,260,22},TEXT("coral"));
    }
    for(int32 I=0;I<=10;++I)
    {
        const double X=6100+1000*I;
        Add({X,Lanes[4],2},{I==0?105.:28.,1260,3},I==0?TEXT("coral"):TEXT("foam"));
        Add({X,Lanes[4]-826,97},{36,318,194},TEXT("slate"));
        Label(Pier,{X-21,Lanes[4]-826,49},91,FString::Printf(TEXT("%d m"),I*10));
    }
    // Open turning apron behind the grid.
    for(int32 I=0;I<40;++I)
    {
        const FRotator Rot(0,9.*I,0);
        Add(FVector(-3630,0,2)+Rot.Vector()*2560.,{37,322,3},I%2?TEXT("mint"):TEXT("foam"),Rot);
    }

    // Port skyline, outside the driveable quay.
    for(int32 I=-5;I<=5;++I)
    {
        const double Y=I*1680., H=790+FMath::Abs(I*371%846);
        Add({26800,Y,H*.5},{2700,1550,H},I%2?TEXT("foam"):TEXT("paving"));
        Add({26800,Y,H},{2900,1650,100},TEXT("roof"));
        Add({25440,Y,H*.49},{45,1220,428},TEXT("blue"));
        Add({25440,Y,H*.81},{47,1210,102},TEXT("glass"));
    }
    for(double Y:{-9420.,9420.})
    {
        for(int32 I=0;I<8;++I)
        {
            double X=-4100+I*2740.;
            Add({X,Y,343},{2520,860,725},I%2?TEXT("blue"):TEXT("brick"));
            Add({X,Y,719},{2580,920,36},TEXT("foam"));
        }
        for(double X:{1250.,15700.})
        {
            Add({X,Y,1650},{223,270,3300},TEXT("ochre"));
            Add({X+680,Y,3080},{4500,245,219},TEXT("ochre"));
            Add({X-1100,Y,2940},{820,355,498},TEXT("slate"));
            Add({X+2700,Y,2310},{16,16,1460},TEXT("steel"));
            Add({X+2700,Y,1540},{162,140,110},TEXT("slate"));
        }
    }
    Add({18980,0,1130},{85,5130,620},TEXT("slate"));
    Label(Pier,{18925,0,938},395,TEXT("D O C A    /    0 8"));
    for(double Side:{-1.,1.})
        Solid({18998,Side*2430,450},{97,97,900},TEXT("steel"));
}
