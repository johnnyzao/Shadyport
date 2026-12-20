#pragma once

struct FShadyportChart;
class AShadyportCharacter;
class AShadyportPlayerController;

namespace ShadyportHUDCanvas
{
    struct FBruma;
    void ResetHeistMap(const AShadyportPlayerController& PC);
    bool ClickHeistMap(const FShadyportChart& Chart,const AShadyportCharacter& Player,
        AShadyportPlayerController& PC,float MouseX,float MouseY);
    void DrawHeistMap(const FBruma& B,const FShadyportChart& Chart,
        const AShadyportCharacter& Player,const AShadyportPlayerController& PC);
}
