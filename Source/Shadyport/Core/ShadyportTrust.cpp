#include "ShadyportTrust.h"
#include "ShadyportSavedLine.h"

namespace
{
    TShadyportSavedLine<ShadyportTrust::FContact> Saved(TEXT("Trust-v1.txt"),TEXT("Trust"));
}

const ShadyportTrust::FContact& ShadyportTrust::Ksum() { return Saved.Get(); }
void ShadyportTrust::Reload() { Saved.Reload(); }
bool ShadyportTrust::Change(TFunctionRef<bool(FContact&)> Apply) { return Saved.Change(Apply); }
