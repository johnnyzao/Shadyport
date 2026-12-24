#if !UE_BUILD_SHIPPING
#include "ShadyportBlock.h"
#include "ShadyportCar.h"
#include "ShadyportCharacter.h"
#include "ShadyportCombatKits.h"
#include "ShadyportFieldProbe.h"
#include "ShadyportShipyard.h"
#include "ShadyportFpsRules.h"
#include "ShadyportConnection.h"
#include "ShadyportKeys.h"
#include "EngineUtils.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/DelayedAutoRegister.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

namespace ShadyportCarReloadNet
{
    TWeakObjectPtr<AShadyportCar> Car;
    int32 Round=0,Step=0,ServerRound=0;
    double Since=0,SetupAt=0;
    int32 ReserveBefore[3]={};
    bool SawReload[3]={};
    int32 Cycles[3]={};
    double LastEnd[3]={};

    bool Prepare(AShadyportCharacter& P,int32 Design)
    {
        auto* PC=CastChecked<AShadyportPlayerController>(P.GetController());
        for (int32 K=0;K<ShadyportCombatKits::Count;++K)
        {
            const auto Pair=ShadyportCombatKits::Choices[K];
            if (Design!=Pair.Primary && Design!=Pair.Sidearm) continue;
            if (!ShadyportFieldProbe::PrepareCombatKit(*PC,P,K)) return false;
            // Start with the other weapon so every selection must travel through the hotbar.
            P.bCompact=!Shipyard::IsPistol(Design);
            P.bHolstered=false;
            return PC->FieldOwnsDesign(Design) && PC->FieldReserve(Design)>=ShadyportFps::Magazine(Design);
        }
        return false;
    }
    struct FTravel
    {
        int32 Samples=0;
        double Minimum=1.e6,Maximum=0,Distance=0;
        FVector Previous=FVector::ZeroVector;
        double Speed=0,Yaw=0,Gain=0,Loss=0,PowerYaw=0,BrakeYaw=0;
        bool Powered=false,Braking=false;
        void Sample(const AShadyportCar& Vehicle)
        {
            const FVector Position=Vehicle.GetActorLocation();
            const double Heading=Vehicle.GetActorRotation().Yaw;
            // Measure the requested bend separately from the return to the straight.
            const bool Steering=Vehicle.Turn*(ServerRound%2 ? 1.f : -1.f)>.5f;
            const bool Power=Steering && Vehicle.Gas>0 && !Vehicle.Brake;
            const bool Brake=Steering && Vehicle.Gas<0 && Vehicle.Brake;
            if (Samples++)
            {
                Distance+=FVector::Dist2D(Position,Previous);
                const double Delta=FMath::FindDeltaAngleDegrees(Yaw,Heading);
                if (Power && Powered)
                {
                    Gain+=Vehicle.Speed-Speed;
                    PowerYaw+=Delta;
                }
                if (Brake && Braking)
                {
                    Loss+=Speed-Vehicle.Speed;
                    BrakeYaw+=Delta;
                }
            }
            Powered=Power;
            Braking=Brake;
            Previous=Position;
            Speed=Vehicle.Speed;
            Yaw=Heading;
            Minimum=FMath::Min(Minimum,double(Vehicle.Speed));
            Maximum=FMath::Max(Maximum,double(Vehicle.Speed));
        }
    };
    FTravel Travel[3];
    struct FOverlap
    {
        double Start=-1,Seconds=0,Metres=0;
        FVector Previous=FVector::ZeroVector;
        void Sample(double Now,const AShadyportCar& Vehicle)
        {
            const FVector Position=Vehicle.GetActorLocation();
            if (Start<0) Start=Now;
            else Metres+=FVector::Dist2D(Position,Previous)*.01;
            Previous=Position;
            Seconds=Now-Start;
        }
    };
    FOverlap Current,Longest;

    void Tick(UWorld* W,ELevelTick,float)
    {
        if (!W || !W->IsGameWorld() || !W->GetGameViewport() || !W->GetGameViewport()->Viewport ||
            !W->GetMapName().EndsWith(TEXT("TestZone"))) return;
        const bool Host=W->GetNetMode()==NM_ListenServer;
        if (!Host && W->GetNetMode()!=NM_Client) return;
        auto* PC=Cast<AShadyportPlayerController>(W->GetFirstPlayerController());
        auto* Me=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
        if (!Me || !PC->IsLocalController() || !PC->FieldReady()) return;
        const double Now=W->GetTimeSeconds();
        static const bool Moving=FParse::Param(FCommandLine::Get(),TEXT("MovingReload"));
        static const bool Corner=FParse::Param(FCommandLine::Get(),TEXT("CornerReload"));
        static const bool All=FParse::Param(FCommandLine::Get(),TEXT("AllCarWeapons"));
        static const int32 Variant=[]()
        {
            int32 Id=AShadyportCar::DefaultCar;
            FParse::Value(FCommandLine::Get(),TEXT("ReloadVehicle="),Id);
            return Id;
        }();
        static const bool Trio=FParse::Param(FCommandLine::Get(),TEXT("ReloadTrio"));
        static const int32 Count=Trio ? 3 : 2;
        static const int32 LocalIndex=[Host]()
        {
            int32 Id=Host ? 0 : 1;
            if (Trio) FParse::Value(FCommandLine::Get(),TEXT("ReloadPlayer="),Id);
            return Id;
        }();
        const int32 Rounds=All ? Shipyard::Count*Count : 2;
        static const bool Mixed=Trio && All && FParse::Param(FCommandLine::Get(),TEXT("MixedReload"));
        const auto Model=[](int32 Index,int32 Player)
        {
            if (Mixed) return (Index/Count+Player*(1<<(Index%Count)))%int32(Shipyard::Count);
            return All ? Index/Count : (Index ? 4 : 1);
        };
        const auto SeatFor=[](int32 Player,int32 Index){ return (Player+Count-Index%Count)%Count; };
        if (Host && ServerRound<Rounds)
        {
            TArray<AShadyportCharacter*> Players;
            Players.Add(Me);
            for (TActorIterator<AShadyportCharacter> It(W);It;++It)
            {
                if (*It==Me || It->IsBot()) continue;
                auto* Remote=Cast<AShadyportPlayerController>(It->GetController());
                if (Remote && Remote->FieldReady() && It->GetPlayerState()) Players.Add(*It);
            }
            if (Players.Num()!=Count) return;
            // The launcher waits for the first guest to join before starting the second.
            if (Trio && Players[1]->GetPlayerState()->GetPlayerId()>Players[2]->GetPlayerState()->GetPlayerId())
                Players.Swap(1,2);
            for (auto* P:Players) P->ShieldUntil=P->Clock()+60;
            if (!SetupAt) SetupAt=Now+5;
            if (Now<SetupAt) return;
            if (!Car.IsValid())
            {
                const FVector Spot=FShadyportBlock::Origin+FVector(Moving ? -6000 : 2094,8175,73);
                Car=W->SpawnActor<AShadyportCar>(Spot,FRotator::ZeroRotator);
                if (!Car.IsValid() || !AShadyportCar::IsFourWheeled(Variant) || !Car->SelectFleetCar(Variant) ||
                    Car->FleetIndex()!=Variant || Car->SeatCount()<Count)
                {
                    UE_LOG(LogTemp,Error,TEXT("SEAT_TEST FAIL spawn"));
                    ServerRound=Rounds;
                    return;
                }
                Car->SetGarageHome(Spot);
                Car->Park();
                Current={};
                Longest={};
                for (int32 I=0;I<Count;++I)
                {
                    auto* P=Players[I];
                    const int32 Target=Model(ServerRound,I);
                    if (All && !Prepare(*P,Target))
                    {
                        UE_LOG(LogTemp,Error,TEXT("SEAT_TEST FAIL kit round=%d player=%d"),ServerRound,I);
                        ServerRound=Rounds;
                        return;
                    }
                    P->Ride=Car.Get();
                    P->RideSeat=SeatFor(I,ServerRound);
                    if (!P->RideSeat) Car->TakeWheel(P);
                    (Shipyard::IsPistol(Target) ? P->SpareCharge : P->Charge)=0;
                    ReserveBefore[I]=CastChecked<AShadyportPlayerController>(P->GetController())->FieldReserve(Target);
                    Cycles[I]=0;
                    LastEnd[I]=0;
                    SawReload[I]=false;
                    Travel[I]={};
                    P->ForceNetUpdate();
                }
                Since=Now;
            }
            int32 Active=0;
            bool Exited=true;
            for (int32 I=0;I<Count;++I)
            {
                auto* P=Players[I];
                Exited&=P->OnFootNow();
                if (P->Ride==Car.Get() && P->RideSeat==SeatFor(I,ServerRound) && P->ReloadUntil>P->Clock() &&
                    P->DesignIndex()==Model(ServerRound,I) && P->Ammo()<P->Capacity() &&
                    (Car->Driver==P)==(P->RideSeat==0))
                {
                    if (LastEnd[I]!=P->ReloadUntil)
                    {
                        if (P->Ammo()==Cycles[I]) ++Cycles[I];
                        LastEnd[I]=P->ReloadUntil;
                    }
                    SawReload[I]|=P->Ammo()==0;
                    ++Active;
                    Travel[I].Sample(*Car);
                }
            }
            if (Trio && Active==Count && Car->Speed>300)
            {
                Current.Sample(Now,*Car);
                if (Current.Seconds>Longest.Seconds) Longest=Current;
            }
            else Current={};
            if (Round>ServerRound && Exited)
            {
                if (Trio)
                    UE_LOG(LogTemp,Display,TEXT("RELOAD_TRIO round=%d shared_s=%.3f shared_m=%.2f"),ServerRound,Longest.Seconds,Longest.Metres);
                for (int32 I=0;I<Count;++I)
                {
                    const int32 Place=SeatFor(I,ServerRound);
                    const int32 Target=Model(ServerRound,I);
                    auto* P=Players[I];
                    const auto& T=Travel[I];
                    if (Moving)
                        UE_LOG(LogTemp,Display,TEXT("RELOAD_ROAD round=%d seat=%d samples=%d min_kmh=%.1f max_kmh=%.1f metres=%.2f"),
                            ServerRound,Place,T.Samples,T.Minimum*.036,T.Maximum*.036,T.Distance*.01);
                    if (Corner)
                        UE_LOG(LogTemp,Display,TEXT("RELOAD_CURVE round=%d seat=%d gain_kmh=%.2f loss_kmh=%.2f power_deg=%.2f brake_deg=%.2f"),
                            ServerRound,Place,T.Gain*.036,T.Loss*.036,T.PowerYaw,T.BrakeYaw);
                    const double Side=ServerRound%2 ? 1. : -1.;
                    const bool Route=(!Moving || (T.Samples>=2 && T.Minimum>300 && T.Distance>300)) &&
                        (!Corner || (T.Gain>20 && T.Loss>20 && Side*T.PowerYaw>1 && Side*T.BrakeYaw>1));
                    UE_LOG(LogTemp,Display,TEXT("RELOAD_ROUTE round=%d seat=%d vehicle=%d valid=%d name=%s"),
                        ServerRound,Place,Car->FleetIndex(),int32(Route),Car->FleetName());
                    const bool Ok=SawReload[I] && Car->FleetIndex()==Variant &&
                        P->Ammo()==P->Capacity() && !P->ReloadUntil &&
                        Cycles[I]==(ShadyportFps::LoadsByShell(Target) ? P->Capacity() : 1) &&
                        P->DesignIndex()==Target && P->Reserve()+P->Ammo()==ReserveBefore[I];
                    UE_LOG(LogTemp,Display,TEXT("SEAT_TEST %s server_%d_%d seat=%d design=%d loaded=%d reserve=%d before=%d cycles=%d weapon=%s"),
                        Ok ? TEXT("ok") : TEXT("FAIL"),ServerRound,I,Place,P->DesignIndex(),P->Ammo(),P->Reserve(),ReserveBefore[I],Cycles[I],Shipyard::Designs[Target].Name);
                }
                Car->Destroy();
                Car.Reset();
                SetupAt=Now+3;
                if (++ServerRound==Rounds) UE_LOG(LogTemp,Display,TEXT("SEAT_TEST done"));
                return;
            }
        }
        if (Round>=Rounds) return;
        const int32 Seat=SeatFor(LocalIndex,Round);
        const int32 Design=Model(Round,LocalIndex);
        double LongestReload=0.;
        if (Mixed)
            for (int32 I=0;I<Count;++I)
            {
                const int32 Gun=Model(Round,I);
                const double Duration=ShadyportFps::ReloadSeconds(Gun)*(ShadyportFps::LoadsByShell(Gun) ? ShadyportFps::Magazine(Gun) : 1);
                LongestReload=FMath::Max(LongestReload,Duration);
            }
        const auto Key=[&](EShadyportAction Action,EInputEvent Event)
        {
            PC->InputKey(FInputKeyEventArgs(W->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                ShadyportKeys::Get(Action),Event,Event==IE_Pressed ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
        };
        const auto Next=[&]{ ++Step; Since=Now; };
        static int32 Before=0;
        static double ReloadPress=0;
        static int32 Manoeuvre=0;
        static bool Coasting=false;
        if (Corner && Seat==0 && Manoeuvre)
        {
            const double Age=Now-ReloadPress;
            const auto Direction=Round%2 ? EShadyportAction::Right : EShadyportAction::Left;
            if (Manoeuvre==1 && Age>=.12)
            {
                Key(Direction,IE_Pressed);
                Manoeuvre=2;
            }
            else if (Manoeuvre==2 && Age>=.48)
            {
                // Both pedals apply the service brake without selecting reverse.
                Key(EShadyportAction::Backward,IE_Pressed);
                Manoeuvre=3;
            }
            else if (Manoeuvre==3 && Age>=(All ? .68 : .76))
            {
                Key(Direction,IE_Released);
                Key(EShadyportAction::Backward,IE_Released);
                // Steer back towards the straight before the longer cycles carry us off the road.
                Manoeuvre=All && (LongestReload>2. || ShadyportFps::LoadsByShell(Design) || ShadyportFps::ReloadSeconds(Design)>2.) ? 4 : 0;
                if (Manoeuvre==4) Key(Round%2 ? EShadyportAction::Left : EShadyportAction::Right,IE_Pressed);
            }
            else if (Manoeuvre==4 && Age>=1.14)
            {
                Key(Round%2 ? EShadyportAction::Left : EShadyportAction::Right,IE_Released);
                Manoeuvre=0;
            }
        }
        // Keep rolling through long shell chains without running out of test road.
        if (All && Seat==0 && Me->Ride && !Manoeuvre && Step>=3 && Step<=6)
        {
            const float Speed=Me->Ride->DriverSpeed();
            if ((!Coasting && Speed>1400) || (Coasting && Speed<1050))
            {
                Coasting=!Coasting;
                Key(EShadyportAction::Forward,Coasting ? IE_Released : IE_Pressed);
            }
        }
        if (Step==0 && Me->Ride && Me->Ride->FleetIndex()==Variant && Me->RideSeat==Seat && Me->Ride->Driver &&
            (Me->Ride->Driver==Me)==(Seat==0) && PC->FieldReserve(Design)>0)
        {
            Before=PC->FieldReserve(Design);
            if (Moving && Seat==0) Key(EShadyportAction::Forward,IE_Pressed);
            Next();
        }
        else if (Step==1 && Now-Since>1 && (!Moving || (Me->Ride && Me->Ride->Speed>450)))
        {
            Before=PC->FieldReserve(Design);
            const auto Slot=Shipyard::IsPistol(Design) ? EShadyportAction::Slot2 : EShadyportAction::Slot1;
            Key(Slot,IE_Pressed);
            Key(Slot,IE_Released);
            Next();
        }
        else if (Step==2 && Me->DesignIndex()==Design && Me->Ammo()==0 && Now-Since>1 && Me->Clock()>=Me->EquipUntil)
        {
            Key(EShadyportAction::Reload,IE_Pressed);
            if (Corner && Seat==0) { ReloadPress=Now; Manoeuvre=1; }
            Next();
        }
        else if (Step==3 && Now-Since>.12)
        {
            Key(EShadyportAction::Reload,IE_Released);
            Next();
        }
        else if (Step==4 && Me->Ride && Me->ReloadUntil>Me->Clock()) Next();
        else if (Step==5 && Me->Ride && !Me->ReloadUntil && Me->Ammo()==Me->Capacity() && Me->Reserve()+Me->Ammo()==Before)
        {
            Key(EShadyportAction::Fire,IE_Pressed);
            Next();
        }
        else if (Step==6 && Now-Since>.3 && (!Mixed || Seat!=0 || Now-ReloadPress>LongestReload+.45))
        {
            Key(EShadyportAction::Fire,IE_Released);
            if (Coasting && Seat==0)
            {
                Key(EShadyportAction::Forward,IE_Pressed);
                Coasting=false;
            }
            if (Moving && Seat==0) Key(EShadyportAction::Backward,IE_Pressed);
            Next();
        }
        else if (Step==7 && Now-Since>.7 && Me->Ride && Me->RideSeat==Seat && Me->Ammo()==Me->Capacity() &&
            (!Moving || FMath::Abs(Me->Ride->Speed)<5))
        {
            if (Moving && Seat==0)
            {
                Key(EShadyportAction::Backward,IE_Released);
                Key(EShadyportAction::Forward,IE_Released);
            }
            Me->UseCar();
            Next();
        }
        else if (Step==8 && Me->OnFootNow() && Now-Since>.6)
        {
            const bool Ok=Me->DesignIndex()==Design && Me->Ammo()==Me->Capacity() && Me->Reserve()+Me->Ammo()==Before;
            UE_LOG(LogTemp,Display,TEXT("SEAT_CLIENT %s owner_%d_%d seat=%d design=%d loaded=%d reserve=%d before=%d"),
                Ok ? TEXT("ok") : TEXT("FAIL"),Round,LocalIndex,Seat,Design,Me->Ammo(),Me->Reserve(),Before);
            ++Round;
            Step=0;
            Since=Now;
        }
        if (Since && Now-Since>25)
        {
            UE_LOG(LogTemp,Error,TEXT("SEAT_TEST FAIL timeout round=%d step=%d seat=%d design=%d ammo=%d reserve=%d before=%d"),
                Round,Step,int32(Me->RideSeat),Me->DesignIndex(),Me->Ammo(),Me->Reserve(),Before);
            Since=Now;
        }
    }

    FDelayedAutoRegisterHelper Start(EDelayedRegisterRunPhase::EndOfEngineInit,[]()
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("VehicleReloadPair"))) FWorldDelegates::OnWorldTickEnd.AddStatic(&Tick);
    });
}
#endif
