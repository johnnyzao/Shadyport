#pragma once

#include "ShadyportStreet.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"

namespace RavenPaint
{
    using namespace ShadyportStreet;

    // Stable Makeup indices. With index zero, HideMakeup retains its original meaning.
    // A full-colour paint brings its own colours and takes no eyeshadow or lipstick.
    struct FStyle { const TCHAR* Name; uint8 ShadowGrey; const TCHAR* Colour=nullptr; };
    inline constexpr FStyle Styles[]={
        {TEXT("None"),0}, {TEXT("Clown"),0,TEXT("Clown")}, {TEXT("Crowbar"),0,TEXT("Crowbar")},
        {TEXT("Breakwater"),33}, {TEXT("Grease"),0,TEXT("Grease")}, {TEXT("Masquerade"),24},
        {TEXT("Half skull"),0,TEXT("HalfSkull")}, {TEXT("Undertow"),29},
        {TEXT("Censor bar"),0,TEXT("CensorBar")}, {TEXT("Fingerprint"),0,TEXT("Fingerprint")}
    };
    inline constexpr int32 StyleCount=UE_ARRAY_COUNT(Styles);
    inline constexpr int32 Choices=StyleCount+1;

    inline FString MaskPath(int32 Index)
    {
        return FString(TEXT("/Game/Shadyport/People/Street/Textures/T_Raven_Paint_"))+(Styles[Index].Colour ? Styles[Index].Colour : Styles[Index].Name);
    }
    inline bool FullColour(const FLook& Look) { return Styles[Look[Makeup]].Colour!=nullptr; }

    inline bool Installed()
    {
        static const bool Ready=[]{
            if (!RavenLayersAvailable()) return false;
            for (int32 I=1;I<StyleCount;++I)
                if (!FPackageName::DoesPackageExist(MaskPath(I))) return false;
            return true;
        }();
        return Ready;
    }

    // Choice zero was a paint baked into a retired skin. The list starts at None.
    inline int32 First() { return 1; }

    inline int32 Selected(const FLook& Look)
    {
        return Look[Makeup] ? Look[Makeup]+1 : FMath::Max(Look[HideMakeup],First());
    }

    inline FLook Select(FLook Look,int32 Choice)
    {
        Look[Makeup]=FMath::Max(0,Choice-1);
        Look[HideMakeup]=int32(Choice!=0);
        return Look;
    }

    inline FLinearColor Colour(int32 Field,int32 Index)
    {
        return Index ? Swatch(Field,Index-1) : FLinearColor::FromSRGBColor(FColor(16,16,16));
    }

    inline FLinearColor Tint(int32 Field,int32 Index,uint8 Grey)
    {
        if (!Index) return FLinearColor::White;
        const float Base=FLinearColor::FromSRGBColor(FColor(Grey,Grey,Grey)).R;
        const auto C=Colour(Field,Index);
        return FLinearColor(C.R/Base,C.G/Base,C.B/Base);
    }

    inline void SetParameters(UMaterialInstanceDynamic& Layer,const FLook& Look,UTexture2D* Mask)
    {
        const uint8 Grey=Styles[Look[Makeup]].ShadowGrey;
        Layer.SetTextureParameterValue(TEXT("PaintMask"),Mask);
        if (FullColour(Look)) return;
        // On her own skin the untinted shadow is a little lighter, as approved. A chosen colour is exact.
        Layer.SetScalarParameterValue(TEXT("ShadowValue"),Grey/255.f*(Look[Shadow] ? 1.f : 1.2f));
        Layer.SetVectorParameterValue(TEXT("ShadowTint"),Tint(Shadow,Look[Shadow],Grey));
        Layer.SetVectorParameterValue(TEXT("LipTint"),Tint(Lips,Look[Lips],12));
    }
}
