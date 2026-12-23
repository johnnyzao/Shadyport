#include "ShadyportRecord.h"
#include "ShadyportSavedLine.h"

namespace
{
    TShadyportSavedLine<ShadyportRecord::FFile> Saved(TEXT("PoliceFile-v1.txt"),TEXT("Record"));
}

const ShadyportRecord::FFile& ShadyportRecord::Current() { return Saved.Get(); }
void ShadyportRecord::Reload() { Saved.Reload(); }
bool ShadyportRecord::Change(TFunctionRef<bool(FFile&)> Apply) { return Saved.Change(Apply); }
