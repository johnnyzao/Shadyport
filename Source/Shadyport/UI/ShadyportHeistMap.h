#pragma once

struct FShadyportChart;
class AShadyportCharacter;
class AShadyportPlayerController;

namespace ShadyportHUDCanvas
{
    struct FHaze;
    void ResetHeistMap(const AShadyportPlayerController& PC);
    bool ClickHeistMap(const FShadyportChart& Chart,const AShadyportCharacter& Player,
        AShadyportPlayerController& PC,float MouseX,float MouseY);
    void DrawHeistMap(const FHaze& B,const FShadyportChart& Chart,
        const AShadyportCharacter& Player,const AShadyportPlayerController& PC);
}
