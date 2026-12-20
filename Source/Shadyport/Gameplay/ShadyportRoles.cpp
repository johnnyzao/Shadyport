#include "ShadyportRoles.h"
#include "ShadyportAlpha.h"
#include "ShadyportCharacter.h"
#include "ShadyportCity.h"
#include "ShadyportPlayerState.h"
#include "Engine/World.h"

static_assert(ShadyportRoles::PoliceSlots(24)==24 && ShadyportRoles::ArrestReward(50000)==450 && ShadyportRoles::SalaryPay==5000);

namespace { bool bWantsPolice=false; }
bool ShadyportRoles::Enlisted() { return bWantsPolice; }
void ShadyportRoles::SetEnlisted(bool bEnlisted) { bWantsPolice=bEnlisted; }

// Contract only. B1 replaces these bodies and keeps the signatures.
bool ShadyportRoles::FreeRules(const UWorld* World)
{
    static const FName TestZone(TEXT("/Game/Shadyport/Maps/TestZone"));
    return World && World->GetOutermost()->GetFName()==TestZone;
}

bool ShadyportRoles::CanUseWeapons(const AShadyportCharacter& Runner)
{
    const auto* State=Runner.GetPlayerState<AShadyportPlayerState>();
    return FreeRules(Runner.GetWorld()) || (State && State->Profile!=ShadyportCity::Civil);
}

bool ShadyportRoles::CanRob(const AShadyportCharacter& Runner)
{
    const auto* State=Runner.GetPlayerState<AShadyportPlayerState>();
    return FreeRules(Runner.GetWorld()) || (State && Masked(*State));
}

bool ShadyportRoles::Masked(const AShadyportPlayerState& State) { return State.Profile==ShadyportCity::Thief; }
bool ShadyportRoles::PutMask(AShadyportCharacter&) { return false; }
void ShadyportRoles::Harmed(AShadyportCharacter&,AShadyportCharacter&,bool) {}
