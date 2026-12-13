#include "FugaGlideMotion.h"

FFugaGlideMotion::FFugaGlideMotion()
{
    Priority=10;
    AccumulateMode=ERootMotionAccumulateMode::Override;
    Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
    // Keep the exit velocity across the last full tick when the glide ends mid-frame.
    Settings.SetFlag(ERootMotionSourceSettingsFlags::DisablePartialEndTick);
    FinishVelocityParams.Mode=ERootMotionFinishVelocityMode::ClampVelocity;
}

FRootMotionSource* FFugaGlideMotion::Clone() const { return new FFugaGlideMotion(*this); }
UScriptStruct* FFugaGlideMotion::GetScriptStruct() const { return StaticStruct(); }

bool FFugaGlideMotion::MatchesAndHasSameState(const FRootMotionSource* Other) const
{
    if (!FRootMotionSource::MatchesAndHasSameState(Other)) return false;
    const auto& Motion=static_cast<const FFugaGlideMotion&>(*Other);
    return Direction.Equals(Motion.Direction,.001) && FMath::IsNearlyEqual(EntrySpeed,Motion.EntrySpeed,1.f) &&
        ExitSpeed==Motion.ExitSpeed && BrakeDelay==Motion.BrakeDelay;
}

bool FFugaGlideMotion::UpdateStateFrom(const FRootMotionSource* Other,bool bMarkForSimulatedCatchup)
{
    if (!FRootMotionSource::UpdateStateFrom(Other,bMarkForSimulatedCatchup)) return false;
    const auto& Motion=static_cast<const FFugaGlideMotion&>(*Other);
    Direction=Motion.Direction;
    EntrySpeed=Motion.EntrySpeed;
    ExitSpeed=Motion.ExitSpeed;
    BrakeDelay=Motion.BrakeDelay;
    FinishVelocityParams.ClampVelocity=ExitSpeed;
    return true;
}

bool FFugaGlideMotion::NetSerialize(FArchive& Ar,UPackageMap* Map,bool& bOutSuccess)
{
    if (!FRootMotionSource::NetSerialize(Ar,Map,bOutSuccess) || !bOutSuccess) return false;
    if (!Direction.NetSerialize(Ar,Map,bOutSuccess) || !bOutSuccess) return false;
    Ar << EntrySpeed << ExitSpeed << BrakeDelay;
    FinishVelocityParams.ClampVelocity=ExitSpeed;
    bOutSuccess=!Ar.IsError();
    return bOutSuccess;
}

void FFugaGlideMotion::PrepareRootMotion(float SimulationTime,float MovementTickTime,
    const ACharacter&,const UCharacterMovementComponent&)
{
    RootMotionParams.Clear();
    if (SimulationTime<=0.f || MovementTickTime<=UE_SMALL_NUMBER || Duration<=BrakeDelay) return;

    // Integrate the eased velocity over the actual simulation interval, including corrections and substeps.
    const float BrakeLength=Duration-BrakeDelay;
    const auto EntryContribution=[this,BrakeLength](float Time)
    {
        const float Progress=FMath::Clamp((Time-BrakeDelay)/BrakeLength,0.f,1.f);
        return FMath::Min(Time,BrakeDelay)+BrakeLength*Progress*(1.f-FMath::Square(Progress)*(1.f-.5f*Progress));
    };
    const float Before=GetTime();
    const float After=Before+SimulationTime;
    const float Distance=ExitSpeed*SimulationTime+(EntrySpeed-ExitSpeed)*(EntryContribution(After)-EntryContribution(Before));
    RootMotionParams.Set(FTransform(Direction*(Distance/MovementTickTime)));
    SetTime(After);
}
