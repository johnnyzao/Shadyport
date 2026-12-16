#pragma once

class AShadyportCharacter;
class AShadyportGameState;
class APlayerController;
namespace ShadyportWalkthrough
{
    void Tick(AShadyportCharacter& Runner);
    void TickLocomotion(AShadyportCharacter& Runner,APlayerController& PC,const AShadyportGameState& GS);
}
