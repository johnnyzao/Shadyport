#pragma once

#include "CoreMinimal.h"

class UTextRenderComponent;
class UWorld;

// Player-facing text. The source is written in English and ShadyportPortuguese.inl holds European Portuguese.
// Text is translated where it is drawn, so arrays, formatted lines and server notices stay in English
// and each player reads them in the language of that window. Missing entries show the English source.
namespace ShadyportText
{
    enum class ELanguage : uint8 { English, Portuguese, Count };

    ELanguage Current();
    inline bool Portuguese() { return Current()==ELanguage::Portuguese; }
    // Each language is listed by its own name.
    const TCHAR* Name(ELanguage Language);
    // Applies the choice to every open screen and saves it with the other settings.
    void Step(int32 Direction);

    // "Fire##utility" separates two meanings of one English word. The suffix is never shown.
    FString Show(const FString& Source);

    // World lettering remembers its English source, so it can follow a language change.
    void Sign(UTextRenderComponent& Text,const TCHAR* Source);
}
