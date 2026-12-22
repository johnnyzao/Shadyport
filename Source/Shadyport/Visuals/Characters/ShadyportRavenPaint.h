#pragma once

#include "ShadyportStreet.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"

namespace RavenPaint
{
    using namespace ShadyportStreet;

    // Stable Makeup indices. With index zero, HideMakeup retains its original meaning.
    struct FStyle { const TCHAR* Name; uint8 ShadowGrey; };
    inline constexpr FStyle Styles[]={
        {TEXT("None"),0}, {TEXT("Switchblade"),20}, {TEXT("Quill"),25},
        {TEXT("Breakwater"),33}, {TEXT("Afterhours"),16}, {TEXT("Masquerade"),24},
        {TEXT("Solstice"),37}, {TEXT("Undertow"),29}
    };
    inline constexpr int32 StyleCount=UE_ARRAY_COUNT(Styles);
    inline constexpr int32 Choices=StyleCount+1;
    inline constexpr const TCHAR* Material=TEXT("/FitLab/M_RavenFacePaint");

    inline FString MaskPath(int32 Index)
    {
        return FString(TEXT("/FitLab/T_Paint_"))+Styles[Index].Name;
    }

    inline bool Installed()
    {
        static const bool Ready=[]{
            if (!RavenLayersAvailable() || !FPackageName::DoesPackageExist(Material)) return false;
            for (int32 I=1;I<StyleCount;++I)
                if (!FPackageName::DoesPackageExist(MaskPath(I))) return false;
            return true;
        }();
        return Ready;
    }

    inline int32 Selected(const FLook& Look)
    {
        return Look[Makeup] ? Look[Makeup]+1 : Look[HideMakeup];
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
        Layer.SetScalarParameterValue(TEXT("ShadowValue"),Grey/255.f);
        Layer.SetVectorParameterValue(TEXT("ShadowTint"),Tint(Shadow,Look[Shadow],Grey));
        Layer.SetVectorParameterValue(TEXT("LipTint"),Tint(Lips,Look[Lips],12));
    }
}
