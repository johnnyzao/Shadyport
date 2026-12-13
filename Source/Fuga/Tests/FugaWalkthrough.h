#pragma once

class AFugaCharacter;
class AFugaGameState;
class APlayerController;
namespace FugaWalkthrough
{
    void Tick(AFugaCharacter& Runner);
    void TickLocomotion(AFugaCharacter& Runner,APlayerController& PC,const AFugaGameState& GS);
}
