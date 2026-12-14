#pragma once
#include "CoreMinimal.h"
#include "FugaHitFeedback.h"
#include "FugaFootAudio.h"
#include "FugaFacetas.h"
#include "FugaFpsRules.h"
#include "FugaPerspective.h"
#include "FugaSettings.h"

namespace FugaRangePlay
{
    using FugaFps::ETrigger;
    enum class EReload : uint8 { Full, Step };
    struct FProfile
    {
        const TCHAR* Class;
        EReload Reload;
        int32 Capacity;
        float ReloadSeconds, EmptyDelay;
        float PlateSeconds, SightGap;
    };

    inline constexpr FProfile Profiles[]={
        {TEXT("Rifle contínua"),EReload::Full,12,1.15f,.28f,.42f,7.3f},
        {TEXT("Compacta semiautomática"),EReload::Full,8,.92f,.23f,.72f,6.6f},
        {TEXT("Shotgun de leque"),EReload::Step,4,.55f,.15f,1.25f,8.0f},
        {TEXT("Rifle de precisão"),EReload::Full,5,1.49f,.31f,1.55f,9.3f},
        {TEXT("Carabina de rajada"),EReload::Full,9,1.33f,.23f,.43f,8.1f},
        {TEXT("Automática ligeira"),EReload::Full,16,.81f,.19f,.32f,7.5f},
        {TEXT("Pulso triplo"),EReload::Step,3,.73f,.21f,1.83f,8.2f}
    };

    inline constexpr int32 SlotCount=UE_ARRAY_COUNT(Profiles)+Facetas::Count;
    static_assert(SlotCount==10);
    inline int32 Digit(int32 Slot) { return (Slot+1)%10; }
}

struct FFugaRangeStock
{
    int32 Loaded=0, Reserve=0;
    double ReadyAt=0;
};

struct FFugaRangeTrail
{
    TWeakObjectPtr<class UStaticMeshComponent> Mesh;
    FVector Start=FVector::ZeroVector, End=FVector::ZeroVector;
    float Left=0;
};

// Local gallery session, destroyed when the player leaves Treino.
struct FFugaRange
{
    static constexpr int32 TileCount=5;
    TArray<int32> Models, FacetItems;
    Facetas::FView Facet;
    int32 Current() const
    {
        return Facet.Showing() ? Models.Num()+Facet.Index : Hand.IsValid() ? Index : INDEX_NONE;
    }
    TWeakObjectPtr<AActor> Tiles[TileCount];
    TWeakObjectPtr<AActor> Hand, Dummy;
    FFugaHitFeedback Feedback;
    bool Zones=false;
    int32 HeadHits=0, BodyHits=0, LastZone=0;
    TSharedPtr<struct FFugaRangeHands> Hands;
    TSharedPtr<struct FFugaRangeWorldView> WorldView;
    FugaPerspective::FState Perspective;
    FugaSettings::FPerspectiveOptions PerspectiveOptions;
    bool bTogglePerspective=false, bThirdPersonVisible=false;
    TWeakObjectPtr<class UStaticMeshComponent> Tag;
    FFugaRangeTrail Trails[8];
    int32 TrailCursor=0, Sequence=0;
    float Aim=0, Run=0, BaseFov=84.f;
    float ScopeAim() const { return bThirdPersonVisible ? 0.f : Aim; }
    float SightHeight=0, MuzzleLength=0, Settle=0;
    int32 Pendant=0;
    uint64 AccessorySet=0;
    bool EditingKit=false;
    int32 KitRow=0, KitColumn=0;
    uint8 ActiveKit() const;
    int32 Capacity(int32 Model) const;
    float Down[TileCount]={}, FallLength[TileCount]={};
    float Duck=0, Slide=0, Lean=0, Sway=0, Follow=0, MoveSpread=0, KickScale=.085f;
    FFugaFootAudio FootAudio;
    double SlideEnd=-1;
    FVector SlideDirection=FVector::ZeroVector;
    bool DuckHeld=false;
    float Stride=0, Motion=0, Pulse=0, Flash=0, ReloadPose=0;
    double Time=0, NextAction=0, ReloadStart=0, ReloadStop=0, EquippedAt=0;
    int32 Hits=0, Attempts=0, Chain=0, Best=0, Index=0, Plates=0, Burst=0;
    int32 SoundSet=0, ReloadTake=0;
    int32 Study=0, Fixture=0, Frames=0, ReplayStep=INDEX_NONE, Variation=0;
    double ReplayAt=0, HoldUntil=0, NoticeUntil=0;
    FString Notice;
    double FrameSeconds=0;
    bool Paused=false, Moving=false, TriggerDown=false, AimDown=false;
    bool Blind=false, Muted=false, Exterior=false, Distant=false;
    bool ReloadCue=false, StudyAvailable=false;
    void Show(const FString& Value)
    {
        Notice=Value;
        NoticeUntil=Time+1.6;
    }
    TWeakObjectPtr<class UAudioComponent> HandlingSound;
    FFugaRangeStock Stock[UE_ARRAY_COUNT(FugaRangePlay::Profiles)];
    FFugaRangeStock& Supply() { return Stock[Index]; }
    const FFugaRangeStock& Supply() const { return Stock[Index]; }
    const FugaRangePlay::FProfile& Profile() const { return FugaRangePlay::Profiles[Index]; }
    void ResetScore()
    {
        Feedback.Reset();
        Hits=Attempts=Chain=Best=Plates=HeadHits=BodyHits=LastZone=0;
        Motion=Pulse=Flash=Follow=0;
        for (auto& Timer:Down) Timer=0;
        for (auto& Trail:Trails) Trail.Left=0;
    }
};
