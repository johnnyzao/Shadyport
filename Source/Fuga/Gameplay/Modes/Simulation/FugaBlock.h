#pragma once
#include "CoreMinimal.h"
#include "FugaBlockShop.h"

class AFugaGameMode;
class AFugaGameState;
class AFugaPlayerController;
class AFugaCharacter;
class AFugaCar;
namespace FugaHUDCanvas { struct FClay; }

// Local Doca 09. The game state owns every run, including autonomous visits.
struct FFugaBlock
{
    inline static const FVector Origin{0,36000,0};
    inline static const FVector Card=Origin+FVector(-1000,800,95);
    inline static const FVector Vault=Origin+FVector(1000,800,65);
    inline static const FVector Dispatch=Origin+FVector(-1650,1250,95);
    inline static const FVector Depot=Origin+FVector(1850,1250,95);
    inline static const FVector Ferry=Origin+FVector(2550,650,95);
    // Pátio da Foz targets keep the ids after the five street bots.
    static constexpr int32 LabFirst=6, LabLast=17;
    static constexpr double LabRoam=220;
    struct FAgent
    {
        TWeakObjectPtr<AFugaCharacter> Pawn;
        bool bParcel=false,bCard=false;
        int32 Cipher=0,Decoded=0;
        double NextReport=0,NextAction=0;
        FVector Goal=FVector::ZeroVector;
    };
    FAgent Agents[LabLast+1];
    FFugaBlockShop Shop;
    TWeakObjectPtr<AFugaCar> Cars[3];
    double TrafficAt=0,PatrolAt=0,EnterAt=0,StepAt=0,NoticeUntil=0;
    bool bPaused=false,bCollision=false,bReady=false;
    float WalkAcceleration=2048.f;
    int32 Crashes=0,Falls=0,Arrests=0,Hauls=0,Deliveries=0,Reports=0;
    FString Bulletin;
    FVector Spawn(int32 Id) const;
    void Begin(AFugaGameMode& GM);
    void Reset(AFugaGameMode& GM,bool Cycle);
    void Traffic(AFugaGameMode& GM,bool Force);
    void Step(AFugaGameMode& GM);
    void Walk(AFugaCharacter& Bot);
    void Roam(AFugaCharacter& Bot);
    void Announce(UWorld* World,const FString& Line);
    void Reward(AFugaGameMode& GM,uint8 Profile);
    void ReportCrime(UWorld* World);
    bool Input(AFugaPlayerController& PC,const FKey& Key);
    void Draw(const FugaHUDCanvas::FClay& B,const AFugaPlayerController& PC,const AFugaCharacter& P,
              const AFugaGameState& GS,float Width,float Height) const;
    bool Aboard(FVector P) const
    {
        const FVector D=P-Ferry;
        return FMath::Abs(D.X)<300 && FMath::Abs(D.Y)<310 && FMath::Abs(D.Z)<60;
    }
};
