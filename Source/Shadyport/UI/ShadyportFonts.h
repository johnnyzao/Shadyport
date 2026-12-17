#pragma once

#include "CoreMinimal.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"
#include "Misc/Paths.h"

// Project face from Content/Slate/Fonts. Barlow and Archivo lack ∞ (series caption from ×8),
// so that code point comes from a one-glyph Roboto Black subset.
inline TSharedRef<FCompositeFont> ShadyportFace(const TCHAR* File)
{
    const FString Dir=FPaths::ProjectContentDir()/TEXT("Slate/Fonts");
    auto Face=MakeShared<FCompositeFont>(NAME_None,Dir/File,EFontHinting::Auto,EFontLoadingPolicy::LazyLoad);
    FCompositeSubFont& Symbols=Face->SubTypefaces.AddDefaulted_GetRef();
    Symbols.CharacterRanges.Add(FInt32Range(FInt32Range::BoundsType::Inclusive(0x221E),FInt32Range::BoundsType::Inclusive(0x221E)));
    Symbols.Typeface.AppendFont(NAME_None,Dir/TEXT("ShadyportSymbols.ttf"),EFontHinting::Auto,EFontLoadingPolicy::LazyLoad);
    return Face;
}

// Contentor: Archivo Black for page titles, Barlow Condensed for anything read at a glance
// (buttons, names, prices, ammunition) and Barlow for sentences. Tools/build_fonts.py prepares the files.
namespace ShadyportType
{
    enum class EFace : uint8 { Text, Label, Title };

    inline EFace Face(FName Weight)
    {
        return Weight==FName("Black") ? EFace::Title : Weight==FName("Bold") ? EFace::Label : EFace::Text;
    }
    // Keeps the three faces at the same apparent height for one nominal size.
    inline float Fit(EFace Face) { return Face==EFace::Label ? 1.12f : Face==EFace::Text ? 1.05f : 1.f; }

    inline FSlateFontInfo Font(EFace Face,float Points)
    {
        static const TSharedRef<FCompositeFont> Faces[]={
            ShadyportFace(TEXT("Barlow-Medium.ttf")),ShadyportFace(TEXT("BarlowCondensed-Bold.ttf")),ShadyportFace(TEXT("ArchivoBlack.ttf"))};
        return FSlateFontInfo(Faces[int32(Face)],Points*Fit(Face));
    }
    // Menu rows were placed from the top of a Roboto line. Distance up to keep the capitals where they were.
    inline float Lift(EFace Face,float Points)
    {
        return Points*(Face==EFace::Label ? .133f : Face==EFace::Text ? .077f : -.05f);
    }
    // FString::ToUpper leaves accented letters in lower case.
    inline FString Upper(const FString& Value) { return FText::FromString(Value).ToUpper().ToString(); }
}
