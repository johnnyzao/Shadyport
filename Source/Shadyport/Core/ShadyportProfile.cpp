#include "ShadyportProfile.h"

// Contract only. A1 replaces these bodies and keeps the signatures.
FShadyportProfile ShadyportProfile::Fresh()
{
    FShadyportProfile Profile;
    FShadyportFieldItem Pouch;
    Pouch.Id=1;
    Pouch.Kind=ShadyportFieldGrid::PouchBase+1;
    Pouch.Cell=ShadyportFieldGrid::PouchMount;
    Profile.Equipment.Add(Pouch);
    return Profile;
}

FString ShadyportProfile::Encode(const FShadyportProfile&) { return {}; }
bool ShadyportProfile::Decode(const FString&,FShadyportProfile&) { return false; }

FShadyportProfile& ShadyportProfile::Local()
{
    static FShadyportProfile Profile=Fresh();
    return Profile;
}

bool ShadyportProfile::Save() { return false; }

FShadyportProfile ShadyportProfile::Settle(const FShadyportProfile& Before,const FShadyportProfile& Now,EEnd End)
{
    return End==EEnd::Failure ? Before : Now;
}
