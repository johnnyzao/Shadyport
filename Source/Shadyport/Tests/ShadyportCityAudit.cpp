#include "ShadyportCityAudit.h"
#if !UE_BUILD_SHIPPING
#include "ShadyportBahia.h"
#include "ShadyportCar.h"
#include "ShadyportCharacter.h"
#include "ShadyportCity.h"
#include "ShadyportFieldCache.h"
#include "ShadyportMaps.h"
#include "ShadyportPort.h"
#include "Heists/HeistCatalog.h"
#include "Heists/ShadyportHouse.h"
#include "Heists/TierThreeLayout.h"
#include "Heists/TierFourLayout.h"
#include "Heists/Events/EventRules.h"
#include "Heists/Events/HeistEvents.h"
#include "Heists/Security/HeistSecurity.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

namespace
{
    constexpr double Step=20.,Stand=94.;

    // Spreads a standing capsule from the edge of a square into the building.
    // Security leaves and vehicles are ignored: they move. Walls do not.
    struct FFlood
    {
        FVector Centre;
        int32 Half;
        TArray<uint8> Seen;

        FFlood(UWorld& World,const FVector& At,int32 Radius,const FCollisionQueryParams& Query) :
            Centre(At),Half(Radius)
        {
            const int32 Side=Half*2+1;
            Seen.Init(0,Side*Side);
            TArray<FIntPoint> Open;
            const auto Visit=[&](int32 X,int32 Y)
            {
                if (X<-Half || Y<-Half || X>Half || Y>Half) return;
                uint8& Cell=Seen[(Y+Half)*Side+X+Half];
                if (Cell) return;
                const FVector P=Spot(X,Y);
                const bool Free=!World.OverlapBlockingTestByChannel(P,FQuat::Identity,ECC_Pawn,
                    FCollisionShape::MakeCapsule(38.f,82.f),Query) &&
                    World.LineTraceTestByChannel(P,P-FVector(0,0,160),ECC_Pawn,Query);
                Cell=Free ? 2 : 1;
                if (Free) Open.Add(FIntPoint(X,Y));
            };
            for (int32 I=-Half;I<=Half;++I) { Visit(I,-Half); Visit(I,Half); Visit(-Half,I); Visit(Half,I); }
            while (Open.Num())
            {
                const FIntPoint P=Open.Pop(EAllowShrinking::No);
                Visit(P.X+1,P.Y); Visit(P.X-1,P.Y); Visit(P.X,P.Y+1); Visit(P.X,P.Y-1);
            }
        }
        FVector Spot(int32 X,int32 Y) const { return Centre+FVector(X*Step,Y*Step,Stand); }
        template<class Test> bool Any(Test Accept) const
        {
            for (int32 Y=-Half;Y<=Half;++Y)
                for (int32 X=-Half;X<=Half;++X)
                    if (Seen[(Y+Half)*(Half*2+1)+X+Half]==2 && Accept(Spot(X,Y))) return true;
            return false;
        }
        bool Reaches(const FVector& Point,double Radius) const
        {
            return Any([&](const FVector& P){ return FVector::Dist2D(P,Point)<Radius; });
        }
    };

    void Audit(UWorld& World)
    {
        auto* PC=World.GetFirstPlayerController();
        auto* Body=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
        if (!Body) { UE_LOG(LogTemp,Error,TEXT("CITY_AUDIT FAIL pawn")); return; }
        const FVector Home=Body->GetActorLocation();
        FCollisionQueryParams Query(SCENE_QUERY_STAT(CityAudit),false,Body);
        for (TActorIterator<AShadyportCar> It(&World);It;++It) Query.AddIgnoredActor(*It);
        for (TActorIterator<AHeistSecurity> It(&World);It;++It) Query.AddIgnoredActor(*It);
        int32 Failures=0,Houses=0;
        const auto Line=[&](bool Ok,const FString& Text)
        {
            if (!Ok) ++Failures;
            UE_LOG(LogTemp,Display,TEXT("CITY_AUDIT %s %s"),Ok ? TEXT("PASS") : TEXT("FAIL"),*Text);
        };
        for (TActorIterator<AShadyportHouse> It(&World);It;++It)
        {
            if (It->SiteId==BahiaHeists::Events::VanSite) continue;
            ++Houses;
            TArray<AShadyportFieldCache*> Boxes;
            FBox Bounds(ForceInit);
            for (TActorIterator<AShadyportFieldCache> Box(&World);Box;++Box)
                if (Box->GetOwner()==*It) { Boxes.Add(*Box); Bounds+=Box->GetActorLocation(); }
            const int32 Expected=BahiaHeists::Containers(It->SiteId);
            if (Boxes.IsEmpty()) { Line(false,FString::Printf(TEXT("site=%d boxes=0/%d"),It->SiteId,Expected)); continue; }
            const bool Street=It->SiteId>=11 && It->SiteId<25;
            // Small houses and street crates are placed 22 cm above the floor, the rest 50 cm.
            const double Feet=Bounds.Min.Z-(It->SiteId<6 || (It->SiteId>=15 && It->SiteId<25) ? 22. : 50.);
            const FFlood Flood(World,FVector(Bounds.GetCenter().X,Bounds.GetCenter().Y,Feet),Street ? 18 : 93,Query);
            FString Missing;
            for (auto* Box:Boxes)
            {
                // The real rule, with the real pawn, from a cell the street leads to.
                const FVector Target=Box->GetActorLocation();
                const bool Reached=Flood.Any([&](const FVector& P)
                {
                    if (FVector::Dist2D(P,Target)>170.) return false;
                    Body->SetActorLocation(P,false,nullptr,ETeleportType::TeleportPhysics);
                    return AShadyportFieldCache::Nearby(*Body)==Box;
                });
                if (!Reached) Missing+=FString::Printf(TEXT("%d "),Box->FurnitureIndex);
            }
            FString Doors;
            if (It->SiteId>=31)
                for (int32 Side=0;Side<2;++Side)
                {
                    const bool Upper=It->SiteId>=35;
                    const FVector Floor=Upper ? FTierFourLayout::Floor(It->SiteId) : FTierThreeLayout::Floor(It->SiteId);
                    const FVector Door=(Upper ? FTierFourLayout::Door(It->SiteId,Side) : FTierThreeLayout::Door(It->SiteId,Side))-Floor;
                    const FTransform Pose=ShadyportMaps::Site(&World,It->SiteId,Floor);
                    for (const double Out:{-110.,110.})
                        if (!Flood.Reaches(Pose.TransformPosition(Door+FVector(0,Out,0)),45.))
                            Doors+=FString::Printf(TEXT("%d%s "),Side,Out<0 ? TEXT("-") : TEXT("+"));
                }
            Line(Boxes.Num()==Expected && Missing.IsEmpty() && Doors.IsEmpty(),FString::Printf(
                TEXT("site=%d %s boxes=%d/%d unreachable=[%s] doors=[%s] at=%s"),It->SiteId,
                UTF8_TO_TCHAR(BahiaHeists::Location(It->SiteId).Name),Boxes.Num(),Expected,*Missing,*Doors,*Bounds.GetCenter().ToCompactString()));
        }
        Line(Houses>0,FString::Printf(TEXT("houses=%d"),Houses));
        Body->SetActorLocation(Home,false,nullptr,ETeleportType::TeleportPhysics);

        for (int32 I=0;I<ShadyportMaps::Counters(&World);++I)
        {
            const FVector Counter=ShadyportMaps::Shop(&World,I).TransformPosition(ShadyportCity::Market);
            const FFlood Shop(World,Counter-FVector(0,0,ShadyportCity::Market.Z-8.),51,Query);
            Line(Shop.Any([&](const FVector& P){ return ShadyportMaps::AtMarket(&World,P); }),
                FString::Printf(TEXT("shop=%d at=%s"),I,*Counter.ToCompactString()));
            const FTransform Quay=ShadyportMaps::Quay(&World,I);
            const FVector Desk=Quay.TransformPosition(ShadyportCity::Exchange),Depot=Quay.TransformPosition(ShadyportCity::Depot);
            const FFlood Dock(World,Quay.TransformPosition(FVector(15250,0,0)),60,Query);
            Line(Dock.Any([&](const FVector& P){ return ShadyportPort::AtQuay(&World,P); }),FString::Printf(TEXT("quay=%d lane"),I));
            Line(Dock.Any([&](const FVector& P){ return ShadyportMaps::AtExchange(&World,P); }),
                FString::Printf(TEXT("quay=%d exchange at=%s"),I,*Desk.ToCompactString()));
            Line(Dock.Any([&](const FVector& P){ return FVector::DistSquared(P,Depot)<FMath::Square(ShadyportCity::Reach); }),
                FString::Printf(TEXT("quay=%d depot at=%s"),I,*Depot.ToCompactString()));
        }
        const FVector Dispatch=ShadyportMaps::Dispatch(&World);
        const FFlood Office(World,Dispatch-FVector(0,0,91),30,Query);
        Line(Office.Any([&](const FVector& P){ return FVector::DistSquared(P,Dispatch)<FMath::Square(ShadyportCity::Reach); }),
            FString::Printf(TEXT("dispatch at=%s"),*Dispatch.ToCompactString()));
        for (int32 Stop=0;Stop<int32(UE_ARRAY_COUNT(BahiaHeists::Events::Parking));++Stop)
        {
            const FTransform At=ShadyportMaps::Parking(&World,Stop);
            const bool Free=!World.OverlapBlockingTestByChannel(At.TransformPosition(FVector(-100,0,120)),At.GetRotation(),
                ECC_Pawn,FCollisionShape::MakeBox(FVector(380,115,117)),Query);
            const FFlood Around(World,At.GetLocation(),36,Query);
            Line(Free && Around.Reaches(At.TransformPosition(FVector(-420,0,0)),60.),
                FString::Printf(TEXT("van=%s free=%d"),ShadyportMaps::ParkingName(&World,Stop),int32(Free)));
        }
        if (auto* Events=AHeistEvents::Find(&World))
            for (int32 I=0;I<BahiaHeists::Events::Count;++I)
            {
                Events->AdminStart(I);
                FVector Point=FVector::ZeroVector;
                const FString Text=Events->Summary();
                const bool Marked=Events->Marker(Point);
                Line(!Text.IsEmpty(),FString::Printf(TEXT("event=%d marker=%d %s | %s"),I,int32(Marked),*Point.ToCompactString(),*Text));
            }
        else Line(false,TEXT("events missing"));
        Body->SetActorLocation(Home,false,nullptr,ETeleportType::TeleportPhysics);
        UE_LOG(LogTemp,Display,TEXT("CITY_AUDIT DONE map=%s houses=%d failures=%d"),*World.GetMapName(),Houses,Failures);
    }
}

void ShadyportCityAudit::Run(UWorld& World)
{
    if (World.GetNetMode()!=NM_Standalone || !FParse::Param(FCommandLine::Get(),TEXT("CityAudit"))) return;
    FTimerHandle Timer;
    World.GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(&World,[&World]()
    {
        Audit(World);
        FPlatformMisc::RequestExit(false);
    }),4.f,false);
}
#endif
