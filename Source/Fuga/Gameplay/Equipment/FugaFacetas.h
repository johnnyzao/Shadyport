#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class AActor;
class UStaticMeshComponent;
class USceneComponent;
class UAudioComponent;

namespace Facetas
{
    // Zero-based view IDs. The replicated selection reserves zero for Estaleiro.
    enum class EClip : uint8 { Draw, Inspect, Left, Right };
    inline bool Attack(EClip Clip) { return Clip==EClip::Left || Clip==EClip::Right; }
    inline double ContactTime(EClip Clip) { return Clip==EClip::Left ? .164 : .281; }
    struct FDesign
    {
        const TCHAR *Name, *Family, *Asset;
        double Draw, Inspect;
        FString Path() const { return FString(TEXT("/Game/Fuga/Facetas/Approved/SM_"))+Asset; }
        double Duration(EClip Action) const
        {
            switch (Action)
            {
            case EClip::Draw: return Draw;
            case EClip::Inspect: return Inspect;
            case EClip::Left: return .49;
            default: return .76;
            }
        }
    };
    inline constexpr FDesign Designs[]={
        {TEXT("Vórtice"),TEXT("Karambit"),TEXT("Vortice"),.72,2.72},
        {TEXT("Dueto"),TEXT("Butterfly"),TEXT("Dueto"),.90,3.48},
        {TEXT("Vazante"),TEXT("Skeleton"),TEXT("Vazante"),.67,3.18}
    };
    inline const FKey Keys[]={EKeys::Eight,EKeys::Nine,EKeys::Zero};
    inline constexpr int32 Count=UE_ARRAY_COUNT(Designs);
    static_assert(Count==UE_ARRAY_COUNT(Keys));
    void Wings(UStaticMeshComponent* Model,bool Duet,bool InView=false);

    // Keep these four finish IDs aligned with FugaContact.
    enum class ETouch : uint8 { Stone, Metal, Glass, Wood, Body, Air };
    ETouch Trace(AActor* Owner,FVector Start,FVector Direction,FVector& Point,AActor** Actor=nullptr);
    void ImpactSound(AActor* Owner,ETouch Kind,int32 Take,FVector Point,bool Local);
    bool SoundBankReady();

    struct FSound
    {
        TWeakObjectPtr<UAudioComponent> Voice;
        void Stop();
        void Pause(bool Paused);
        void Play(AActor* Owner,int32 Index,EClip Clip,int32 Take,bool Local);
    };
    struct FEvent
    {
        uint8 Choice=0, Take=0;
        EClip Action=EClip::Draw;
        double Start=-10.;
        bool Pending=false;
        void Begin(uint8 Id,EClip Clip,double Now);
        bool Due(double Now);
        bool Active(double Now) const;
    };
    void Outside(UStaticMeshComponent* Item,int32 Index,const FEvent& Gesture,double Now);

    struct FView
    {
        int32 Index=INDEX_NONE;
        EClip Clip=EClip::Draw;
        double Started=0;
        FSound Sound;
        FEvent Gesture;
        bool Showing() const { return Index!=INDEX_NONE; }
        void Equip(USceneComponent* Parent,int32 Choice,double Time,bool OwnerOnly,int32 Glove=0,int32 Coat=-1,bool East=false,bool Silent=false);
        bool Play(EClip Action,double Time,bool Silent=false);
        void Pose(double Time,double Phase,double Weight,double Sprint,double Lean,double Dip,bool Reduced,double Fov);
        void Hide();
        bool Ready() const;
    private:
        TWeakObjectPtr<USceneComponent> Root, Palm, Support;
        TWeakObjectPtr<UStaticMeshComponent> Model, Sleeve[2], Cuff[2], Trim[2], Digits[5], Tips[5];
    };
}
