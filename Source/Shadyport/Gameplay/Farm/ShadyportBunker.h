#pragma once

#include "CoreMinimal.h"
#include "ShadyportFarmStations.h"
#include "ShadyportFarmPanel.h"

class AHUD;
class AShadyportPlayerController;
class UCanvas;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;

// Owned by the private HomeMode. No persistent references across level travel.
struct FShadyportBunker
{
    void Tick(AShadyportPlayerController& PC,float Dt);
    void Draw(AHUD& HUD,UCanvas& Canvas,AShadyportPlayerController& PC);
    bool Contains(FVector Position) const;
    bool Modal() const { return Panel.IsOpen() || Passage>0.f; }
    void Use() { bUse=true; }

private:
    ShadyportFarm::FStations Layout;
    ShadyportFarm::FFocus Focus;
    FShadyportFarmPanel Panel;
    bool bUse=false,bReady=false,bReported=false,bDescending=false;
    float Passage=0,NoticeSeconds=0;
    FString Notice;
    ShadyportFarm::Time LastRead=-1;
    TWeakObjectPtr<AActor> Entrance,Room,Fixtures,Stock;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Plants[6];
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Rotors;
    int32 Structure=-1;
    uint64 Stages=MAX_uint64;
    int Stored[9]{},OnBench=-1,Fill=-1;

    void BuildEntrance(UWorld& World);
    void BuildRoom(UWorld& World);
    void LeaveRoom();
    void Refresh(UWorld& World,const ShadyportFarm::State& Farm);
    void Transition(AShadyportPlayerController& PC,float Dt);
    void Interact(AShadyportPlayerController& PC,ShadyportFarm::Store& Farm,ShadyportFarm::Time Now);
};
