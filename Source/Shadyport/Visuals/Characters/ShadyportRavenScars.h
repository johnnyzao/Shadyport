#pragma once

#include "ShadyportStreet.h"
#include "Misc/PackageName.h"

namespace RavenScars
{
    using namespace ShadyportStreet;
    inline constexpr const TCHAR* Names[]={
        TEXT("None"), TEXT("Brow cut"), TEXT("Branched"), TEXT("White eye"),
        TEXT("Nose bridge"), TEXT("Lip cut"), TEXT("Stitches"), TEXT("Burn scar"),
        TEXT("Temple"), TEXT("Shrapnel"), TEXT("Jawline")
    };
    inline constexpr int32 Choices=UE_ARRAY_COUNT(Names);
    inline constexpr int32 BrowCut=1, WhiteEye=3;

    inline FString MaskPath(int32 Index)
    {
        return FString::Printf(TEXT("/Game/Shadyport/People/Street/Textures/T_Raven_Scar_%02d"),Index);
    }

    inline bool Installed()
    {
        static const bool Ready=[]{
            if (!RavenLayersAvailable()) return false;
            for (int32 I=1;I<Choices;++I)
                if (!FPackageName::DoesPackageExist(MaskPath(I))) return false;
            return true;
        }();
        return Ready;
    }

    // Mark zero keeps both legacy combinations. New marks hide the baked scar on older clients.
    inline int32 Selected(const FLook& Look)
    {
        return Look[HideScar] ? Look[Mark] : WhiteEye;
    }

    inline FLook Select(FLook Look,int32 Index)
    {
        Look[HideScar]=int32(Index!=WhiteEye);
        Look[Mark]=Index==WhiteEye ? 0 : Index;
        return Look;
    }
}
