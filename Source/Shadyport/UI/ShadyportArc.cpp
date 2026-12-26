#include "ShadyportArc.h"
#include "ShadyportHUD.h"
#include "ShadyportCharacter.h"
#include "ShadyportCar.h"
#include "ShadyportSettings.h"
#include "ShadyportVideo.h"
#include "ShadyportDrumCanvas.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "ImageUtils.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "ShadyportFootAudio.h"
#endif

namespace
{
    using ECue=EShadyportCue;
    constexpr bool IsEngineCue(ECue Type)
    {
        return Type==ECue::Car || Type==ECue::Motorcycle;
    }

    // 30 m plus 25 cm per km/h, capped at 120 km/h. Throttle never moves the threshold.
    float VisualReach(ECue Type,float AudioReach,float SpeedCmPerSecond=0.f)
    {
        if (Type==ECue::Steps) return AudioReach*2.f/3.f;
        if (IsEngineCue(Type)) return FMath::Min(6000.f,3000.f+.9f*FMath::Abs(SpeedCmPerSecond));
        return AudioReach;
    }
    float HoldReach(ECue Type,float Reach)
    {
        return IsEngineCue(Type) ? FMath::Min(6000.f,Reach+200.f) : Reach;
    }
    constexpr float Period[]={.51f,1.35f,.74f,.41f,1.6f,1.6f,1.6f,1.6f,1.6f,
        1.6f,1.6f,1.6f,1.6f,1.6f};
    constexpr float Lifetime[]={.36f,.32f,.32f,.85f,1.35f,1.35f,1.35f,1.35f,1.35f,
        1.35f,1.f,1.f,1.35f,1.35f};
    constexpr int32 Priority[]={1,2,2,5,7,6,3,4,8,4,3,1,4,3};
    constexpr float Cell=1.f/int32(ECue::Count);
    static_assert(UE_ARRAY_COUNT(Lifetime)==int32(ECue::Count) &&
        UE_ARRAY_COUNT(Period)==int32(ECue::Count) && UE_ARRAY_COUNT(Priority)==int32(ECue::Count));
    constexpr uint8 Icons[]={
#include "ShadyportArcIcons.inl"
    };
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadyportArcRangeTest,"Shadyport.HUD.SoundRange",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FShadyportArcRangeTest::RunTest(const FString&)
{
    TestEqual(TEXT("Crouched steps are local only"),FShadyportFootAudio::Reach(true,300.),0.f);
    TestEqual(TEXT("Walk"),VisualReach(ECue::Steps,FShadyportFootAudio::Reach(false,340.)),800.f);
    TestEqual(TEXT("Run"),VisualReach(ECue::Steps,FShadyportFootAudio::Reach(false,540.)),1200.f);
    for (ECue Type : {ECue::Car,ECue::Motorcycle})
    {
        for (float Audio : {6500.f,15000.f})
        {
            TestEqual(TEXT("Crawling"),VisualReach(Type,Audio,100.f),3090.f);
            TestEqual(TEXT("Reverse"),VisualReach(Type,Audio,-100.f),3090.f);
            TestEqual(TEXT("20 km/h"),VisualReach(Type,Audio,20.f/.036f),3500.f,.01f);
            TestEqual(TEXT("80 km/h"),VisualReach(Type,Audio,80.f/.036f),5000.f,.01f);
            TestEqual(TEXT("120 km/h"),VisualReach(Type,Audio,120.f/.036f),6000.f,.01f);
            TestEqual(TEXT("Speed cap"),VisualReach(Type,Audio,5000.f),6000.f);
        }
        TestEqual(TEXT("Exit margin"),HoldReach(Type,3500.f),3700.f);
        TestEqual(TEXT("Exit cap"),HoldReach(Type,5900.f),6000.f);
    }
    TestEqual(TEXT("No step margin"),HoldReach(ECue::Steps,800.f),800.f);
    TestEqual(TEXT("Gunfire unchanged"),VisualReach(ECue::Gunfire,4900.f),4900.f);
    return true;
}
#endif

void FShadyportArc::Emit(const AActor& Actor, ECue Type, FVector At, float AudioReach)
{
    if (!ShadyportSettings::VisualSoundEffects()) return;
    UWorld* World=Actor.GetWorld();
    auto* PC=World->GetFirstPlayerController();
    auto* Player=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
    if (!Player || Player==&Actor || Player->Ride.Get()==&Actor || Player->Out()) return;
    const float Speed=IsEngineCue(Type) ? CastChecked<AShadyportCar>(&Actor)->Speed : 0.f;
    const float Reach=VisualReach(Type,AudioReach,Speed);
    const float ExitReach=HoldReach(Type,Reach);
    const double DistanceSq=FVector::DistSquared(Player->GetActorLocation(),At);
#if !UE_BUILD_SHIPPING
    static const bool PassProbe=FParse::Param(FCommandLine::Get(),TEXT("ShadyportArcProbe"));
    if (PassProbe && IsEngineCue(Type))
        UE_LOG(LogTemp,Display,TEXT("ARC_PASS frame=%llu time=%.4f meters=%.3f speed=%.1f limit=%.2f"),
            GFrameCounter,World->GetTimeSeconds(),FMath::Sqrt(DistanceSq)/100.,Speed,Reach/100.f);
#endif
    if (DistanceSq>=FMath::Square(ExitReach)) return;
    // What the player opens or breaks is within arm's reach and needs no direction.
    if ((Type==ECue::Glass || Type==ECue::Door || Type==ECue::Drawer) &&
        DistanceSq<FMath::Square(250.)) return;
    auto* HUD=Cast<AShadyportHUD>(PC->GetHUD());
    if (!HUD) return;
    auto& Arcs=HUD->SoundArcs;
    const double Now=World->GetTimeSeconds();
    for (auto& Cue : Arcs)
    {
        if (Cue.Source.Get()!=&Actor) continue;
        // Footfalls and engines repeat, so they run beside the shots, doors and crashes of the same source.
        if (Cue.Kind!=Type && (Cue.Kind<=ECue::Motorcycle || Type<=ECue::Motorcycle)) continue;
        if (DistanceSq>=FMath::Square(Reach) && Now-Cue.Last>=Lifetime[int32(Type)]) return;
        // A wreck keeps its blast when the same collision also reports the crash.
        if (Priority[int32(Cue.Kind)]>Priority[int32(Type)] && Now-Cue.Last<Lifetime[int32(Cue.Kind)]) return;
        if (Cue.Kind!=Type || Now-Cue.Last>Lifetime[int32(Type)]) Cue.Start=Now;
        Cue.Kind=Type;
        Cue.Last=Now;
        Cue.Point=At;
        Cue.Range=ExitReach;
        return;
    }
    if (DistanceSq>=FMath::Square(Reach)) return;
    // Bound the queue even while a menu hides the HUD.
    if (Arcs.Num()>=64)
    {
        int32 Oldest=0;
        for (int32 I=1;I<Arcs.Num();++I)
            if (Arcs[I].Last<Arcs[Oldest].Last) Oldest=I;
        Arcs.RemoveAtSwap(Oldest);
    }
    Arcs.Add(FShadyportArc{TWeakObjectPtr<const AActor>(&Actor),Type,At,Now,Now,ExitReach});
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
    using ShadyportSettings::ESoundStyle;
    const ESoundStyle Style=ShadyportSettings::SoundStyle();
    // The boxes follow the compass, which grows with the HUD scale.
    const float Unit=FMath::Min(Width/1600.f,Height/900.f)*(Style==ESoundStyle::Compass ? ShadyportVideo::HudScale() : 1.f);
    const FVector2D Centre(Width*.5f,Height*.5f);
    const ShadyportHUDCanvas::FDrum Board{{{{*this,*Canvas,Unit},nullptr,nullptr}}};
    // Always white, like the silhouettes of the hotbar. Only the line and the arrow mark shots and explosions.
    const auto Icon=[&](int32 Index,FVector2D Mid,float Size,float Alpha)
    {
        const FVector2D Corner=Mid-FVector2D(Size*.5f,Size*.5f);
        DrawTexture(ArcIcons,Corner.X,Corner.Y+1.5f*Unit,Size,Size,Index*Cell,0,Cell,1,FLinearColor(0,0,0,Alpha*.55f));
        DrawTexture(ArcIcons,Corner.X,Corner.Y,Size,Size,Index*Cell,0,Cell,1,FLinearColor(1,1,1,Alpha));
    };
    // Small triangle with a dark rim. Mid is in pixels and Degrees turns clockwise from up.
    const auto Arrow=[&](FVector2D Mid,float Degrees,float Size,FLinearColor Ink)
    {
        const FVector2D Up=FVector2D(0,-1).GetRotated(Degrees),Side(-Up.Y,Up.X);
        const auto Draw=[&](float R,FLinearColor C)
        {
            const FVector2D At=Mid/Unit;
            Board.Fan({At+Up*R,At+Side*R*.95f-Up*R*.6f,At-Side*R*.95f-Up*R*.6f},C,C);
        };
        Draw(Size+2.5f,FLinearColor(0,0,0,Ink.A*.7f));
        Draw(Size,Ink);
    };
    // One side of the arc as a single strip. DrawLine ignores opacity, and separate strokes show their joints.
    // It thins and fades away from the icon, and Soft is the width of its transparent edges.
    const auto Ribbon=[&](float Angle,int32 Side,float Soft,FLinearColor Colour,float Drop)
    {
        constexpr int32 Steps=24;
        struct FStation { FVector2D At[4]; FLinearColor Tint[4]; };
        FCanvasTriangleItem Item(Centre,Centre,Centre,GWhiteTexture);
        Item.BlendMode=SE_BLEND_Translucent;
        Item.TriangleList.Reset(Steps*6);
        const auto Station=[&](int32 N)
        {
            const float T=float(N)/Steps;
            const float Radians=FMath::DegreesToRadians(Angle+Side*(9.5f+19.f*T));
            const FVector2D Out(FMath::Sin(Radians),-FMath::Cos(Radians));
            const float Half=FMath::Lerp(1.8f,.4f,T);
            const FLinearColor Core=Colour.CopyWithNewOpacity(Colour.A*(1.f-T*T)*FMath::Min(1.f,T*Steps*.5f));
            const FLinearColor Clear=Colour.CopyWithNewOpacity(0);
            const auto At=[&](float Offset) { return Centre+(Out*(192.f+Offset)+FVector2D(0,Drop))*Unit; };
            return FStation{{At(-Half-Soft),At(-Half),At(Half),At(Half+Soft)},{Clear,Core,Core,Clear}};
        };
        FStation A=Station(0);
        for (int32 N=1;N<=Steps;++N)
        {
            const FStation B=Station(N);
            const auto Add=[&](int32 I,const FStation& Third,int32 K)
            {
                auto& Tri=Item.TriangleList.AddDefaulted_GetRef();
                Tri.V0_Pos=A.At[I]; Tri.V1_Pos=B.At[I+1]; Tri.V2_Pos=Third.At[K];
                Tri.V0_UV=Tri.V1_UV=Tri.V2_UV=FVector2D::ZeroVector;
                Tri.V0_Color=A.Tint[I]; Tri.V1_Color=B.Tint[I+1]; Tri.V2_Color=Third.Tint[K];
            };
            for (int32 I=0;I<3;++I) { Add(I,A,I+1); Add(I,B,I); }
            A=B;
        }
        Canvas->DrawItem(Item);
    };
    int32 Behind[2]={};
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
        const bool bBack=Style==ESoundStyle::Compass && FMath::Abs(Angle)>90.f;
        // Two sounds from behind fit at each end of the compass.
        if (bBack && Behind[Angle>0]==2) continue;
        Angles.Add(Angle);
        const int32 Index=int32(Cue.Kind);
        const float Age=float(Time-Cue.Start);
        const float Distance=float(Delta.Size())/Cue.Range;
        const float Fade=FMath::Min(Index<=int32(ECue::Motorcycle) ? 1.f : FMath::Min(1.f,Age/.12f),
            (Lifetime[Index]-float(Time-Cue.Last))/FMath::Min(.38f,Lifetime[Index]));
        const float Alpha=Fade*(.95f-.45f*Distance);
#if !UE_BUILD_SHIPPING
        static const bool Probe=FParse::Param(FCommandLine::Get(),TEXT("ShadyportArcProbe"));
        if (Probe) UE_LOG(LogTemp,Display,TEXT("SHADYPORT_ARC type=%d angle=%.1f alpha=%.3f distance=%.2f frame=%llu"),Index,Angle,Alpha,Distance,GFrameCounter);
#endif
        FLinearColor Ink=FLinearColor::FromSRGBColor(Cue.Kind==ECue::Gunfire ? FColor(255,148,26) :
            Cue.Kind==ECue::Explosion ? FColor(255,48,48) : FColor::White);
        Ink.A=Alpha;
        const auto Point=[&](float Degrees,float Radius=192.f)
        {
            const float Radians=FMath::DegreesToRadians(Degrees);
            return Centre+FVector2D(FMath::Sin(Radians),-FMath::Cos(Radians))*(Radius*Unit);
        };
        if (Style==ESoundStyle::Compass)
        {
            constexpr float Side=38.f,Y=119.f;
            const float Turn=Angle<0 ? -1.f : 1.f;
            // 13 units for every 3.75 degrees, as in CompassRose. What is behind waits at the shorter side.
            const int32 Order=bBack ? Behind[Angle>0]++ : 0;
            const float X=Centre.X/Unit+(bBack ? Turn*(352.f+44.f*Order) : Angle*13.f/3.75f);
            Board.Panel(X-Side*.5f,Y-Side*.5f,Side,Side,FLinearColor::FromSRGBColor(FColor(23,21,20)).CopyWithNewOpacity(.5f*Fade),3);
            // The line fills as the sound gets closer.
            Board.Box(X-Side*.5f,Y+Side*.5f-2,Side*(1.f-Distance),2,Ink.CopyWithNewOpacity(.85f*Fade));
            Icon(Index,FVector2D(X,Y-1)*Unit,31.f*Unit,.95f*Fade);
            if (bBack && Order==0) Arrow(FVector2D(X,Y+30)*Unit,Turn*90.f,5,Ink.CopyWithNewOpacity(Fade));
            if (Angles.Num()==8) break;
            continue;
        }
        if (Style==ESoundStyle::Icons)
        {
            const float Size=32.f+20.f*(1.f-Distance);
            Icon(Index,Point(Angle,200),Size*Unit,.92f*Fade);
            Arrow(Point(Angle,200+Size*.5f+7),Angle,5.5f,Ink.CopyWithNewOpacity(.92f*Fade));
            if (Angles.Num()==8) break;
            continue;
        }
        for (int32 Side : {-1,1})
        {
            Ribbon(Angle,Side,3.f,FLinearColor(0,0,0,Ink.A*.45f),1.f);
            Ribbon(Angle,Side,1.1f,Ink,0.f);
        }
        const float Wave=.5f+.5f*FMath::Cos(Age*2.f*PI/Period[Index]);
        // The silhouettes need more presence than the line to be read far away.
        Icon(Index,Point(Angle),38.f*Unit*(1.f+.085f*Wave)*(1.09f-.3f*Distance),Fade*(.95f-.4f*Distance));
        if (Angles.Num()==8) break;
    }
}
