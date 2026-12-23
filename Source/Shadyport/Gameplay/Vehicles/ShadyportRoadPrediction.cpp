#include "ShadyportCar.h"
#include "ShadyportCharacter.h"
#include "ShadyportRoadStep.h"
#include "ShadyportGameState.h"
#include "Engine/World.h"

namespace
{
    constexpr double MaxReplaySeconds=.65;
    bool NewerCommand(uint32 A,uint32 B)
    {
        return A && (!B || int32(A-B)>0);
    }
}

uint32 AShadyportCar::QueueRoadInput(int8 Pedal,int8 Steer,bool Hand,int8 Pitch)
{
    if (++RoadSerial==0) ++RoadSerial;
    const double Now=GetWorld()->GetTimeSeconds();
    while (PendingRoad.Num()>=32 || (!PendingRoad.IsEmpty() && Now-PendingRoad[0].At>MaxReplaySeconds))
        PendingRoad.RemoveAt(0,1,EAllowShrinking::No);
    PendingRoad.Add(FShadyportRoadCommand{Now,RoadSerial,Pedal,Steer,Pitch,Hand});
    return RoadSerial;
}

void AShadyportCharacter::ServerRoadInput_Implementation(AShadyportCar* Vehicle,uint32 Command,
    int8 Pedal,int8 Steer,bool Hand,int8 Pitch)
{
    if (!IsValid(Vehicle) || Ride!=Vehicle || Vehicle->Driver!=this || !Vehicle->Running() || Out()) return;
    FShadyportRoadAck Ack;
    if (!Vehicle->AcceptRoadInput(Command,Ack)) return;
    ServerDrive_Implementation(Pedal,Steer,Hand,Pitch);
    if (Ack.Command) ClientRoadAck(Vehicle,Ack);
}

bool AShadyportCar::AcceptRoadInput(uint32 Command,FShadyportRoadAck& Ack)
{
    if (!NewerCommand(Command,AcceptedRoad)) return false;
    AcceptedRoad=Command;
    // Input never supplies a transform, physics step or client clock to the server.
    const double Now=GetWorld()->GetTimeSeconds();
    if (Now-LastRoadReply<.029) return true;
    LastRoadReply=Now;
    Ack.Command=Command;
    const auto* GS=GetWorld()->GetGameState<AShadyportGameState>();
    Ack.Supported=GS && GS->Elapsed()>=0 && Now>=DriveReadyAt && bFullSupport &&
        !bOpen && !bAirborne && !bTumbling && !bOnRoof && ImpactAge>.2f && ContactVelocity.IsNearlyZero(5.f) &&
        RoadState.Pit<=0;
    Ack.Position=GetActorLocation();
    Ack.Yaw=GetActorRotation().Yaw;
    Ack.Speed=Speed;
    Ack.Rack=Rack;
    Ack.Slip=Slip;
    Ack.Spin=DriveMotion.Spin;
    Ack.Lift=WheelieDrive;
    Ack.Lock=RoadState.Lock;
    Ack.Shift=RoadState.Shift;
    Ack.Cooldown=RoadState.Cooldown;
    Ack.Ax=RoadState.Ax;
    Ack.Ay=RoadState.Ay;
    Ack.Gear=RoadState.Gear;
    Ack.Rolling=RoadState.Rolling;
    Ack.Burnout=RoadState.Burnout;
    for (int32 I=0;I<6;++I)
    {
        Ack.WheelSpeed[I]=RoadState.WheelSpeed[I];
        Ack.Load[I]=RoadState.Load[I];
    }
    return true;
}

void AShadyportCharacter::ClientRoadAck_Implementation(AShadyportCar* Vehicle,const FShadyportRoadAck& Ack)
{
    if (IsValid(Vehicle) && Ride==Vehicle && Vehicle->Driver==this) Vehicle->ReceiveRoadAck(Ack);
}

void AShadyportCar::ReceiveRoadAck(const FShadyportRoadAck& Ack)
{
    if (!NewerCommand(Ack.Command,Checkpoint.Command)) return;
    const int32 Index=PendingRoad.IndexOfByPredicate([&](const auto& Item){return Item.Number==Ack.Command;});
    if (Index==INDEX_NONE) return;
    // Retain the acknowledged control as the held input until the next edge.
    PendingRoad.RemoveAt(0,Index,EAllowShrinking::No);
    Checkpoint=Ack;
    Reconcile=true;
}

void AShadyportCar::AdvanceForecast(const FShadyportRoadCommand& Input,double Until)
{
    float Left=Until-Forecast.At;
    if (Left<=0) return;
    Forecast.At=Until;
    const auto Flats=TyreFlats();
    const auto Tune=DriveTune();
    if (IsMotorcycle())
    {
        const bool Lift=Input.Pedal>=0 && !Input.Brake && Input.Pitch>0 && !Flats.Rear() && !Flats.Front();
        Forecast.Lift=ShadyportBike::LiftStep(Forecast.Lift,Left,Forecast.Speed,Lift);
    }
    while (Left>1.e-6f)
    {
        const float Step=FMath::Min(Left,IsMotorcycle() ? 1.f/120.f :
            FMath::Min(1.f/120.f,14.f/FMath::Max(1.f,FMath::Abs(Forecast.Speed))));
        Left-=Step;
        Forecast.Yaw+=ShadyportRoad::Advance(Forecast.Wheels,Step,Input.Pedal*ShadyportDriving::Power(Integrity),
            Input.Steer,Input.Brake,Forecast.Speed,Forecast.Rack,Forecast.Slip,Tune,Forecast.Motion,Flats,
            FleetVariant,ShadyportBike::LiftWeight(Forecast.Lift));
        Forecast.Position+=FRotator(0,Forecast.Yaw+Forecast.Slip,0).Vector()*Forecast.Speed*Step;
    }
}

void AShadyportCar::UpdateRoadPrediction(float Dt)
{
    if (HasAuthority()) return;
    CorrectionCm=0;
    const double Now=GetWorld()->GetTimeSeconds();
    if (!Driver || !Driver->IsLocallyControlled() || Driver->Ride!=this)
    {
        PendingRoad.Reset();
        Predicting=Reconcile=false;
        Checkpoint.Command=0;
        return;
    }
    if (PendingRoad.IsEmpty() || PendingRoad[0].Number!=Checkpoint.Command ||
        Now-PendingRoad[0].At>MaxReplaySeconds || Now-PendingRoad.Last().At>.15 ||
        !Checkpoint.Supported || !bFullSupport || bOpen || !Running() || ImpactAge<=.2f ||
        FVector::DistSquared2D(Checkpoint.Position,GetActorLocation())>FMath::Square(1500.))
    {
        Predicting=Reconcile=false;
        return;
    }
    if (!Reconcile && !Predicting) return;
    if (Predicting) AdvanceForecast(PendingRoad.Last(),Now);
    if (Reconcile)
    {
        Reconcile=false;
        const FVector Previous=Forecast.Position;
        const float Heading=Forecast.Yaw;
        const auto& A=Checkpoint;
        Forecast={};
        Forecast.At=PendingRoad[0].At;
        Forecast.Position=A.Position;
        Forecast.Yaw=A.Yaw;
        Forecast.Speed=A.Speed;
        Forecast.Rack=A.Rack;
        Forecast.Slip=A.Slip;
        Forecast.Motion.Spin=A.Spin;
        Forecast.Lift=A.Lift;
        auto& Q=Forecast.Wheels;
        Q.Lock=A.Lock;
        Q.Shift=A.Shift;
        Q.Cooldown=A.Cooldown;
        Q.Ax=A.Ax;
        Q.Ay=A.Ay;
        Q.Gear=A.Gear;
        Q.Rolling=A.Rolling;
        Q.Burnout=A.Burnout;
        for (int32 I=0;I<6;++I)
        {
            Q.WheelSpeed[I]=A.WheelSpeed[I];
            Q.Load[I]=A.Load[I];
        }
        for (int32 I=0;I<PendingRoad.Num();++I)
            AdvanceForecast(PendingRoad[I],PendingRoad.IsValidIndex(I+1) ? PendingRoad[I+1].At : Now);
        const FVector Delta=Previous-Forecast.Position;
        CorrectionCm=Predicting ? Delta.Size2D() : 0;
        if (Predicting && CorrectionCm<250.f)
        {
            Correction=(Correction+Delta).GetClampedToMaxSize2D(150.);
            YawCorrection=FMath::Clamp(YawCorrection+float(FRotator::NormalizeAxis(Heading-Forecast.Yaw)),-12.f,12.f);
        }
        else { Correction=FVector::ZeroVector; YawCorrection=0; }
        Predicting=true;
    }
    // Decay only the reconciliation error. New steering and braking are immediate.
    const float Decay=FMath::Exp(-16.f*Dt);
    Correction*=Decay;
    YawCorrection*=Decay;
    const FVector Origin=GetActorLocation();
    FVector Target=Forecast.Position+Correction;
    Target.Z=Origin.Z;
    const float Heading=Forecast.Yaw+YawCorrection;
    // Keep the visual chassis on this side of static walls during the round trip.
    if (FVector::DistSquared2D(Origin,Target)>100.)
    {
        FHitResult Hit;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(RoadPrediction),false,this);
        Query.AddIgnoredActor(Driver);
        FVector Extent=CollisionExtent()*.9;
        Extent.Z=FMath::Min(Extent.Z,24.);
        const auto Sweep=[&]
        {
            return GetWorld()->SweepSingleByChannel(Hit,Origin,Target,FRotator(0,Heading,0).Quaternion(),
                ECC_WorldStatic,FCollisionShape::MakeBox(Extent),Query);
        };
        bool bBlocked=Sweep();
        // People never hold the car on the server either.
        for (int32 Passed=0;bBlocked && Passed<32 && Cast<APawn>(Hit.GetActor());++Passed)
        {
            Query.AddIgnoredActor(Hit.GetActor());
            bBlocked=Sweep();
        }
        if (bBlocked)
            Target=Hit.bStartPenetrating ? Origin : Hit.Location;
    }
    Smooth=Target;
    SmoothYaw=FRotator::NormalizeAxis(Heading);
}
