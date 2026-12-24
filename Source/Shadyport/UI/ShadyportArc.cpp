#include "ShadyportArc.h"
#include "ShadyportHUD.h"
#include "ShadyportCharacter.h"
#include "ShadyportCar.h"
#include "ShadyportSettings.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "ImageUtils.h"

namespace
{
    using ECue=EShadyportCue;
    constexpr float Period[]={.51f,1.35f,.74f,.41f,1.6f,1.6f,1.6f,1.6f,1.6f};
    constexpr float Lifetime[]={.36f,.32f,.32f,.85f,1.35f,1.35f,1.35f,1.35f,1.35f};
    constexpr int32 Priority[]={1,2,2,5,7,6,3,4,8};
    constexpr float Cell=1.f/int32(ECue::Count);
    static_assert(UE_ARRAY_COUNT(Lifetime)==int32(ECue::Count) &&
        UE_ARRAY_COUNT(Period)==int32(ECue::Count) && UE_ARRAY_COUNT(Priority)==int32(ECue::Count));
    constexpr uint8 Icons[]={
#include "ShadyportArcIcons.inl"
    };
}

void FShadyportArc::Emit(const AActor& Actor, ECue Type, FVector At, float Reach)
{
    if (!ShadyportSettings::VisualSoundEffects()) return;
    UWorld* World=Actor.GetWorld();
    auto* PC=World->GetFirstPlayerController();
    auto* Player=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
    if (!Player || Player==&Actor || Player->Ride.Get()==&Actor || Player->Out() ||
        FVector::DistSquared(Player->GetActorLocation(),At)>=FMath::Square(Reach)) return;
    auto* HUD=Cast<AShadyportHUD>(PC->GetHUD());
    if (!HUD) return;
    auto& Arcs=HUD->SoundArcs;
    const double Now=World->GetTimeSeconds();
    for (auto& Cue : Arcs)
    {
        if (Cue.Source.Get()!=&Actor) continue;
        // A running shooter can emit footfalls and gunfire at the same time.
        if (Cue.Kind!=Type && (Cue.Kind==ECue::Steps || Type==ECue::Steps)) continue;
        if (Cue.Kind!=Type || Now-Cue.Last>Lifetime[int32(Type)]) Cue.Start=Now;
        Cue.Kind=Type;
        Cue.Last=Now;
        Cue.Point=At;
        Cue.Range=Reach;
        return;
    }
    // Bound the queue even while a menu hides the HUD.
    if (Arcs.Num()>=64)
    {
        int32 Oldest=0;
        for (int32 I=1;I<Arcs.Num();++I)
            if (Arcs[I].Last<Arcs[Oldest].Last) Oldest=I;
        Arcs.RemoveAtSwap(Oldest);
    }
    Arcs.Add(FShadyportArc{TWeakObjectPtr<const AActor>(&Actor),Type,At,Now,Now,Reach});
}

void AShadyportHUD::DrawSoundArcs(const APawn& Listener,float Width,float Height)
{
    const double Time=GetWorld()->GetTimeSeconds();
    const FVector Origin=Listener.GetActorLocation();
    SoundArcs.RemoveAll([&](const FShadyportArc& Cue)
    {
        return Time-Cue.Last>=Lifetime[int32(Cue.Kind)] || Time<Cue.Last ||
            FVector::DistSquared(Origin,Cue.Point)>=FMath::Square(Cue.Range);
    });
    if (SoundArcs.IsEmpty()) return;
    if (!ArcIcons) ArcIcons=FImageUtils::ImportBufferAsTexture2D(TArrayView64<const uint8>(Icons));
    if (!ArcIcons) return;

    FVector Eye;
    FRotator View;
    GetOwningPlayerController()->GetPlayerViewPoint(Eye,View);
    const float Unit=FMath::Min(Width/1600.f,Height/900.f);
    const FVector2D Centre(Width*.5f,Height*.5f);
    // Keep a single readable symbol per direction. Threats take precedence.
    SoundArcs.Sort([&](const FShadyportArc& A,const FShadyportArc& B)
    {
        if (A.Kind!=B.Kind) return Priority[int32(A.Kind)]>Priority[int32(B.Kind)];
        return FVector::DistSquared(A.Point,Origin)<FVector::DistSquared(B.Point,Origin);
    });
    TArray<float,TInlineAllocator<8>> Angles;
    for (const auto& Cue : SoundArcs)
    {
        const FVector Delta=Cue.Point-Origin;
        if (Delta.SizeSquared2D()<1.) continue;
        const float Angle=FRotator::NormalizeAxis(Delta.Rotation().Yaw-View.Yaw);
        if (Angles.ContainsByPredicate([Angle](float Other)
            { return FMath::Abs(FMath::FindDeltaAngleDegrees(Angle,Other))<13.f; })) continue;
        Angles.Add(Angle);
        const int32 Index=int32(Cue.Kind);
        const float Age=float(Time-Cue.Start);
        const float Distance=float(Delta.Size())/Cue.Range;
        const float Fade=FMath::Min(Index<=int32(ECue::Motorcycle) ? 1.f : FMath::Min(1.f,Age/.12f),
            (Lifetime[Index]-float(Time-Cue.Last))/FMath::Min(.38f,Lifetime[Index]));
        const float Alpha=.72f*Fade*(1.f-Distance);
#if !UE_BUILD_SHIPPING
        static const bool Probe=FParse::Param(FCommandLine::Get(),TEXT("ShadyportArcProbe"));
        if (Probe) UE_LOG(LogTemp,Display,TEXT("SHADYPORT_ARC type=%d angle=%.1f alpha=%.3f distance=%.2f"),Index,Angle,Alpha,Distance);
#endif
        FLinearColor Ink=FLinearColor::FromSRGBColor(Cue.Kind==ECue::Gunfire ? FColor(255,148,26) :
            Cue.Kind==ECue::Explosion ? FColor(255,48,48) : FColor::White);
        Ink.A=Alpha;
        const auto Point=[&](float Degrees)
        {
            const float Radians=FMath::DegreesToRadians(Degrees);
            return Centre+FVector2D(FMath::Sin(Radians),-FMath::Cos(Radians))*(192.f*Unit);
        };
        for (int32 Side : {-1,1})
        {
            FVector2D A=Point(Angle+Side*8.f);
            for (int32 N=0;N<16;++N)
            {
                const FVector2D B=Point(Angle+Side*(8.f+19.f*(N+1)/16.f));
                FLinearColor Stroke=Ink;
                Stroke.A*=1.f-N/17.f;
                const float Weight=(4.5f-.22f*N)*.8f*Unit;
                DrawLine(A.X,A.Y+Unit,B.X,B.Y+Unit,FLinearColor(0,0,0,Stroke.A*.75f),Weight+Unit);
                DrawLine(A.X,A.Y,B.X,B.Y,Stroke,Weight);
                A=B;
            }
        }
        const float Wave=.5f+.5f*FMath::Cos(Age*2.f*PI/Period[Index]);
        const float Size=31.f*Unit*(1.f+.085f*Wave)*(1.09f-.3f*Distance);
        const FVector2D Corner=Point(Angle)-FVector2D(Size*.5f,Size*.5f);
        DrawTexture(ArcIcons,Corner.X,Corner.Y+1.5f*Unit,Size,Size,Index*Cell,0,Cell,1,FLinearColor(0,0,0,Alpha));
        DrawTexture(ArcIcons,Corner.X,Corner.Y,Size,Size,Index*Cell,0,Cell,1,Ink);
        if (Angles.Num()==8) break;
    }
}
