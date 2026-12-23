#include "../Source/Shadyport/Gameplay/Vehicles/ShadyportRoadStep.h"
#include <cmath>
#include <cstdio>
#include <initializer_list>
using namespace ShadyportDriving;

// A nose tapping the tail of a car ahead has to turn it around, and a touch anywhere else must not.
constexpr int Ids[]={7,10,11,12,13,14,15,16,17,18};
constexpr VehicleClass Types[]={VehicleClass::Supercar,VehicleClass::SportSUV,VehicleClass::Compact,VehicleClass::SportSedan,
    VehicleClass::Supercar,VehicleClass::Supercar,VehicleClass::Supercar,VehicleClass::Supercar,VehicleClass::Van,VehicleClass::OffRoad};
constexpr Body Shells[]={{229,104},{256,101},{213,89},{262,95},{230,89},{225,86},{226,91},{226,92},{239,92},{302,102}};
constexpr int Count=sizeof(Ids)/sizeof(int);
struct Point { float X,Y; };
float Cross(Point a,Point b) { return a.X*b.Y-a.Y*b.X; }

struct Ahead
{
    Tune Setup; Body Shell; ShadyportRoad::State Road; Motion Spin; int Id;
    float Speed,Rack=0,Slip=0,Yaw=0,Peak=0;
    Ahead(int i,float speed):Setup(FleetProfile(Types[i],Ids[i])),Shell(Shells[i]),Id(Ids[i]),Speed(speed) { Shell.Mass=Setup.Mass; }
    void Run(float seconds,int hz,float gas)
    {
        for (int k=0;k<int(seconds*hz);++k)
        {
            Yaw+=ShadyportRoad::Advance(Road,1.f/hz,gas,0,false,Speed,Rack,Slip,Setup,Spin,Flats{},Id);
            if (Abs(Yaw)>Peak) Peak=Abs(Yaw);
        }
    }
};

// The other car comes from the given side at an angle, 8% faster. Along is the contact on the tail.
float Tap(Ahead& car,int by,float side,float angle,float along)
{
    Body other=Shells[by]; other.Mass=FleetProfile(Types[by],Ids[by]).Mass;
    const float faster=car.Speed*1.08f, a=-side*angle*Degree;
    const Point nose{std::cos(a),std::sin(a)}, normal{0,side}, tangent{-side,0};
    const Point armA{nose.X*other.HalfLength+side*nose.Y*other.HalfWidth,nose.Y*other.HalfLength-side*nose.X*other.HalfWidth};
    const Point armB{along*car.Shell.HalfLength,side*car.Shell.HalfWidth};
    const Point relative{car.Speed-nose.X*faster,-nose.Y*faster};
    const float closing=relative.X*normal.X+relative.Y*normal.Y;
    const auto p=SolvePair(closing,relative.X*tangent.X+relative.Y*tangent.Y,Cross(armA,normal),Cross(armB,normal),
        Cross(armA,tangent),Cross(armB,tangent),other,car.Shell);
    const Point push{-(normal.X*p.Normal+tangent.X*p.Tangent),-(normal.Y*p.Normal+tangent.Y*p.Tangent)};
    float kick=SpinDegrees(Cross(armB,push),car.Shell);
    const float shove=ShadyportPit::Strength(closing,nose.X,car.Speed,faster,armB.X,car.Shell.HalfLength,
        armA.X*nose.X+armA.Y*nose.Y,other.HalfLength,kick);
    if (shove)
    {
        ShadyportPit::Take(car.Speed+push.X*car.Shell.InvMass(),push.Y*car.Shell.InvMass(),car.Speed,car.Slip,kick,car.Spin);
        car.Road.Pit=ShadyportPit::Duration;
        car.Road.Shove=shove;
    }
    return shove;
}

int main()
{
    int cases=0;
    for (int i=0;i<Count;++i) for (int by=0;by<Count;++by)
    for (int hz:{30,60,120}) for (float side:{-1.f,1.f})
    for (float km:{60.f,110.f}) for (float angle:{8.f,15.f})
    {
        Ahead car(i,km/.036f);
        car.Run(.25f,hz,1);
        car.Speed=km/.036f;
        const float shove=Tap(car,by,side,angle,-.75f);
        if (!shove || shove*side<=0) { printf("no pit %d by %d\n",Ids[i],Ids[by]); return 1; }
        const float before=car.Speed;
        car.Run(2.5f,hz,1);
        // Turned well off its line, towards the side it was hit from, without gaining energy from the hit.
        if (car.Peak<45 || car.Yaw*side<=0) { printf("weak %d by %d at %.0f: %.0f\n",Ids[i],Ids[by],km,car.Peak); return 2; }
        if (!(Abs(car.Speed)<=(before>car.Setup.ForwardSpeed ? before : car.Setup.ForwardSpeed)*1.05f)) return 3;
        // It must end and hand the car back.
        if (car.Road.Pit!=0 || Abs(car.Spin.Spin)>.6f) { printf("still turning %d at %.0f, %d Hz: %.2f\n",Ids[i],km,hz,car.Spin.Spin); return 4; }
        if (hz==120 && by==3 && side>0) printf("%d at %3.0f km/h, %2.0f deg: turned %3.0f, now %3.0f km/h\n",Ids[i],km,angle,car.Peak,car.Speed*.036f);
        ++cases;
    }
    // The nose, the door and a slow or opposite touch leave the car to the ordinary collision.
    for (int i=0;i<Count;++i)
    {
        Ahead nose(i,3000.f), door(i,3000.f), slow(i,800.f), rub(i,1700.f);
        if (Tap(nose,3,1,12,.75f) || Tap(door,3,1,12,0) || Tap(slow,3,1,12,-.75f) || Tap(rub,3,1,2,-.75f)) return 5;
    }
    if (ShadyportPit::Strength(500,-1,2000,2000,-200,229,200,229,40)) return 6;
    if (ShadyportPit::Strength(500,1,2000,2000,-200,229,200,229,1)) return 7; // centred push stays straight
    // Taking a push keeps the whole velocity.
    for (float x:{-900.f,0.f,2500.f}) for (float y:{-700.f,0.f,400.f})
    {
        float speed=0,slip=0,kick=30; Motion m;
        ShadyportPit::Take(x,y,speed,slip,kick,m);
        const float a=slip*Degree;
        if (Abs(speed*std::cos(a)-x)>1 || Abs(speed*std::sin(a)-y)>1 || kick || Abs(m.Spin-30*Degree)>.001f) return 8;
    }
    printf("%d pits passed\n",cases);
}
