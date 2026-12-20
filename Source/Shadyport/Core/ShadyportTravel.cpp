#include "ShadyportTravel.h"
#include "ShadyportProfile.h"

// Contract only. C2 replaces these bodies and keeps the signatures.
bool ShadyportTravel::Allowed(EPlace Place,FString* Reason)
{
    const bool bAllowed=Place!=EPlace::House || ShadyportProfile::Local().bHouse;
    if (!bAllowed && Reason) *Reason=TEXT("Buy the house first");
    return bAllowed;
}

bool ShadyportTravel::Go(UObject*,EPlace) { return false; }

ShadyportTravel::EPlace ShadyportTravel::Start()
{
    return ShadyportProfile::Local().bHouse ? EPlace::House : EPlace::Lobby;
}

bool ShadyportTravel::BuyHouse() { return false; }
