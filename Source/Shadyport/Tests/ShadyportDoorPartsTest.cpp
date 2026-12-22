#include "CoreMinimal.h"
#if !UE_BUILD_SHIPPING
#include "ShadyportCar.h"
#include "ShadyportCharacter.h"
#include "ShadyportFleetMeshes.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Crc.h"

// Shadyport.TestDoorParts in the TestZone, also without a window.
// FLEET_MESH prints one line per loaded part, with checksums of the shape and of the glass, to compare two builds.
// DOOR_PARTS seats people in every car with door meshes and follows each leaf: only the right one opens and all end closed.
struct FShadyportDoorPartsTest
{
    static void Meshes()
    {
        static const TCHAR* Slugs[]={TEXT("lambo"),TEXT("wind"),TEXT("spark"),TEXT("auroch"),TEXT("tartan"),TEXT("stern"),TEXT("nightline"),TEXT("kouki"),TEXT("sopra"),TEXT("rennard"),TEXT("proxity"),TEXT("ironhorn")};
        static_assert(UE_ARRAY_COUNT(Slugs)==AShadyportCar::GarageCount);
        for (int32 Model:AShadyportCar::GarageCars)
            for (const TCHAR* Suffix:{TEXT(""),TEXT("Bay")})
            {
                if (*Suffix && !AShadyportCar::IsFourWheeled(Model)) continue;
                TArray<ShadyportFleetMeshes::FPart> Parts;
                const FString Slug=FString(Slugs[Model-AShadyportCar::FirstGarageCar])+Suffix;
                if (!ShadyportFleetMeshes::LoadRaised(Model,*Slug,TEXT("foam"),Parts))
                {
                    UE_LOG(LogTemp,Error,TEXT("FLEET_MESH FAIL load %s"),*Slug);
                    continue;
                }
                for (int32 I=0;I<Parts.Num();++I)
                {
                    const auto& G=*Parts[I].Geometry;
                    int32 Panes[8]={};
                    for (const uint8 Bits:G.PaneBits) for (int32 B=0;B<8;++B) Panes[B]+=Bits>>B&1;
                    UE_LOG(LogTemp,Display,TEXT("FLEET_MESH %s %d %s at=%s faces=%d points=%08x bits=%08x lods=%d panes=%d,%d,%d,%d,%d,%d,%d,%d"),
                        *Slug,I,*Parts[I].Name.ToString(),*Parts[I].Offset.ToString(),G.Faces.Num(),
                        FCrc::MemCrc32(G.Points.GetData(),G.Points.Num()*sizeof(FVector3f)),FCrc::MemCrc32(G.PaneBits.GetData(),G.PaneBits.Num()),
                        G.LowerLODs.Num(),Panes[0],Panes[1],Panes[2],Panes[3],Panes[4],Panes[5],Panes[6],Panes[7]);
                }
            }
    }

    static void Doors(UWorld& World)
    {
        // Who sits where before and after each step. Bits: 1 driver, 2 front passenger, 4 rear passenger.
        struct FCase { const TCHAR* Name; int32 Before,After; bool Left; };
        const FCase Cases[]={
            {TEXT("driver_in"),0,1,false},{TEXT("driver_out"),1,0,false},
            {TEXT("front_in"),1,3,false},{TEXT("front_out"),3,1,false},
            {TEXT("rear_in_right"),3,7,false},{TEXT("rear_out_right"),7,3,false},
            {TEXT("rear_in_left"),3,7,true},{TEXT("rear_out_left"),7,3,true},
            {TEXT("front_and_rear_in"),1,7,false},{TEXT("driver_and_rear_in_left"),0,5,true}
        };
        FActorSpawnParameters Always;
        Always.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        const FVector Centre(0,0,14000);
        int32 Checks=0,Failed=0;
        for (const int32 Model:AShadyportCar::GarageCars)
        {
            if (!AShadyportCar::HasDoorParts(Model)) continue;
            for (const FCase& Case:Cases)
            {
                auto* Car=World.SpawnActor<AShadyportCar>(Centre,FRotator::ZeroRotator,Always);
                AShadyportCharacter* People[3]={};
                for (int32 Seat=0;Seat<3;++Seat)
                {
                    People[Seat]=World.SpawnActor<AShadyportCharacter>(Centre+FVector(300*Seat,1500,0),FRotator::ZeroRotator,Always);
                    if (People[Seat]) { People[Seat]->SetActorTickEnabled(false); People[Seat]->BotNumber=Seat+1; }
                }
                if (Car && Car->SelectFleetCar(Model) && People[0] && People[1] && People[2] && (Car->SeatCount()>2 || !(Case.After&4 || Case.Before&4)))
                {
                    Car->SetActorTickEnabled(false);
                    const auto Seat=[&](int32 Bits)
                    {
                        for (int32 I=0;I<3;++I)
                        {
                            People[I]->RideSeat=uint8(I);
                            People[I]->Ride=Bits>>I&1 ? Car : nullptr;
                        }
                    };
                    constexpr float Dt=1.f/40;
                    Car->bRearAccessLeft=Case.Left;
                    Seat(Case.Before);
                    for (int32 I=0;I<60;++I) Car->MoveFleetParts(Dt);
                    TArray<UStaticMeshComponent*> Leaves;
                    FString Names;
                    for (const auto& Part:Car->FleetParts)
                    {
                        const FString Tag=Part->ComponentTags.IsEmpty() ? FString() : Part->ComponentTags[0].ToString();
                        if (Tag.StartsWith(TEXT("Front")) || Tag.StartsWith(TEXT("Rear"))) { Leaves.Add(Part); Names+=(Names.IsEmpty() ? TEXT("") : TEXT(","))+Tag; }
                    }
                    // A rear passenger uses the rear leaf, or the front one of that side in a two-door car.
                    int32 Expected=0;
                    const int32 Changed=Case.Before^Case.After;
                    if (Changed&1) Expected|=1;
                    if (Changed&2) Expected|=2;
                    if (Changed&4) Expected|=(Case.Left ? 1 : 2)<<(Leaves.Num()==4 ? 2 : 0);
                    Seat(Case.After);
                    int32 Opened=0;
                    bool Inward=false,Boot=false;
                    FString Trace;
                    for (int32 Step=0;Step<=48;++Step)
                    {
                        Car->MoveFleetParts(Dt);
                        for (int32 I=0;I<Leaves.Num();++I)
                        {
                            const double Out=Leaves[I]->GetRelativeRotation().Yaw*(I%2 ? -1. : 1.);
                            if (Out>55.) Opened|=1<<I;
                            Inward|=Out<-.01;
                            if (Step%6==0) Trace+=FString::Printf(TEXT("%s%.2f"),I ? TEXT(",") : TEXT(" "),Leaves[I]->GetRelativeRotation().Yaw);
                        }
                        for (const auto& Part:Car->FleetDoors) Boot|=!Part->GetRelativeRotation().IsNearlyZero(.01);
                    }
                    bool Closed=true;
                    for (const auto* Leaf:Leaves) Closed&=Leaf->GetRelativeRotation().IsNearlyZero(.01);
                    const bool Ok=(Leaves.Num()==2 || Leaves.Num()==4) && Opened==Expected && Closed && !Inward && !Boot;
                    ++Checks;
                    Failed+=!Ok;
                    UE_LOG(LogTemp,Display,TEXT("DOOR_PARTS %s model=%d %s leaves=%s opened=%d expected=%d boot=%d%s"),
                        Ok ? TEXT("ok") : TEXT("FAIL"),Model,Case.Name,*Names,Opened,Expected,int32(Boot),*Trace);
                    Seat(0);
                }
                else if (!Car || Car->FleetIndex()!=Model) { ++Failed; UE_LOG(LogTemp,Error,TEXT("DOOR_PARTS FAIL spawn model=%d"),Model); }
                for (auto* Person:People) if (Person) Person->Destroy();
                if (Car) Car->Destroy();
            }
        }
        UE_LOG(LogTemp,Display,TEXT("DOOR_PARTS_TEST %s checks=%d failed=%d"),Failed || !Checks ? TEXT("FAIL") : TEXT("PASS"),Checks,Failed);
    }

    static void Run(UWorld* World)
    {
        if (!World || World->GetNetMode()!=NM_Standalone || !World->GetMapName().EndsWith(TEXT("TestZone"))) return;
        Meshes();
        Doors(*World);
    }
};

static FAutoConsoleCommandWithWorld DoorPartsTest(TEXT("Shadyport.TestDoorParts"),TEXT("Print the loaded car parts and check which door each occupant opens."),
    FConsoleCommandWithWorldDelegate::CreateStatic(&FShadyportDoorPartsTest::Run));
#endif
