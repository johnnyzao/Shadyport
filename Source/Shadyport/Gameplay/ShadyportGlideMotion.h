#pragma once

#include "Engine/NetSerialization.h"
#include "GameFramework/RootMotionSource.h"
#include "ShadyportGlideMotion.generated.h"

USTRUCT()
struct FShadyportGlideMotion : public FRootMotionSource
{
    GENERATED_BODY()

    FShadyportGlideMotion();
    FVector_NetQuantizeNormal Direction=FVector::ZeroVector;
    float EntrySpeed=0;
    float ExitSpeed=0;
    float BrakeDelay=0;

    virtual FRootMotionSource* Clone() const override;
    virtual UScriptStruct* GetScriptStruct() const override;
    virtual bool MatchesAndHasSameState(const FRootMotionSource* Other) const override;
    virtual bool UpdateStateFrom(const FRootMotionSource* Other,bool bMarkForSimulatedCatchup=false) override;
    virtual bool NetSerialize(FArchive& Ar,UPackageMap* Map,bool& bOutSuccess) override;
    virtual void PrepareRootMotion(float SimulationTime,float MovementTickTime,
        const ACharacter& Character,const UCharacterMovementComponent& Movement) override;
};

template<>
struct TStructOpsTypeTraits<FShadyportGlideMotion> : TStructOpsTypeTraitsBase2<FShadyportGlideMotion>
{
    enum { WithNetSerializer=true, WithCopy=true };
};
