#pragma once
#include "CoreMinimal.h"
#include "ShadyportBlockShop.h"

class AShadyportGameMode;
class AShadyportGameState;
class AShadyportPlayerController;
class AShadyportCharacter;
class AShadyportCar;
namespace ShadyportHUDCanvas { struct FClay; }

// Local Doca 09. The game state owns every run, including autonomous visits.
struct FShadyportBlock
{
    inline static const FVector Origin{0,36000,0};
    inline static const FVector Card=Origin+FVector(-1000,800,95);
    inline static const FVector Vault=Origin+FVector(1000,800,65);
    inline static const FVector Dispatch=Origin+FVector(-1650,1250,95);
    inline static const FVector Depot=Origin+FVector(1850,1250,95);
    inline static const FVector Ferry=Origin+FVector(2550,650,95);
    // TestZone targets keep the ids after the five street bots.
    static constexpr int32 LabFirst=6, LabLast=17;
    static constexpr double LabRoam=220;
    struct FAgent
    {
        TWeakObjectPtr<AShadyportCharacter> Pawn;
        bool bParcel=false,bCard=false;
        int32 Cipher=0,Decoded=0;
        double NextReport=0,NextAction=0;
        FVector Goal=FVector::ZeroVector;
    };
    FAgent Agents[LabLast+1];
    // Run-over rig in the TestZone (ShadyportRunOverRig.cpp), beside the entrance.
    // Shunt lane: your car, a parked car and someone standing just ahead of it.
    // Open lane: someone standing alone, level with the first. Offsets from Origin.
    static constexpr int32 RigFirst=LabLast+1, RigLast=LabLast+2;
    inline static const FVector RigStart{-9000,-3000,73};
    inline static const FVector RigParked{-5000,-3000,73};
    inline static const FVector RigOpen{0,-4200,0};
    inline static const FVector TargetAccess=Origin+FVector(6550,0,100);
    TWeakObjectPtr<AShadyportCharacter> RigBots[RigLast-RigFirst+1];
    TWeakObjectPtr<AShadyportCar> RigCars[2];
    double RigIdleAt=0;
    static FVector RigPost(int32 Id);
    void BuildRig(AShadyportGameMode& GM);
    void ResetRig(AShadyportGameMode& GM);
    bool HoldRig(AShadyportCharacter& Bot);
    void TendRig(UWorld& World);
    // Furniture under test, in front of the TestZone entrance and facing it. It closes and refills when you walk away.
    inline static const FVector FurniturePost{-4720,210,0};
    TWeakObjectPtr<class AShadyportFieldCache> Furniture;
    void TendFurniture(AShadyportGameMode& GM,const AShadyportCharacter& Runner);
    // Furniture of the town, one piece spawned per frame. Each closes and refills when you walk away.
    TArray<TWeakObjectPtr<class AShadyportFieldCache>> TownFurniture;
    void TendTown(AShadyportGameMode& GM,const AShadyportCharacter& Runner);
    FShadyportBlockShop Shop;
    TWeakObjectPtr<AShadyportCar> Cars[3];
    double TrafficAt=0,PatrolAt=0,EnterAt=0,StepAt=0,NoticeUntil=0;
    bool bPaused=false,bCollision=false,bReady=false;
    bool bPracticeBuilt=false;
    float WalkAcceleration=2048.f;
    int32 Crashes=0,Falls=0,Arrests=0,Hauls=0,Deliveries=0,Reports=0;
    FString Bulletin;
    FVector Spawn(int32 Id) const;
    void Begin(AShadyportGameMode& GM);
    int32 NextTarget=LabFirst;
    void BuildBots(AShadyportGameMode& GM,bool bOneTarget=false);
    void EnsurePractice(AShadyportGameMode& GM);
    void Reset(AShadyportGameMode& GM,bool Cycle);
    void Traffic(AShadyportGameMode& GM,bool Force);
    void Step(AShadyportGameMode& GM);
    void Walk(AShadyportCharacter& Bot);
    void Roam(AShadyportCharacter& Bot);
    bool SquadFollow(AShadyportCharacter& Bot);
    void Announce(UWorld* World,const FString& Line);
    void Reward(AShadyportGameMode& GM,uint8 Profile);
    void ReportCrime(UWorld* World);
    void GoToTargets(AShadyportPlayerController& PC);
    bool Input(AShadyportPlayerController& PC,const FKey& Key);
    void Draw(const ShadyportHUDCanvas::FClay& B,const AShadyportPlayerController& PC,const AShadyportCharacter& P,
              const AShadyportGameState& GS,float Width,float Height) const;
    bool Aboard(FVector P) const
    {
        const FVector D=P-Ferry;
        return FMath::Abs(D.X)<300 && FMath::Abs(D.Y)<310 && FMath::Abs(D.Z)<60;
    }
};
