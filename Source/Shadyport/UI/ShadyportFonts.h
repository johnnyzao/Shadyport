#pragma once

#include "CoreMinimal.h"
#include "Fonts/CompositeFont.h"
#include "Misc/Paths.h"

// Project face from Content/Slate/Fonts. Bricolage and Archivo lack ∞ (series caption from ×8),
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
