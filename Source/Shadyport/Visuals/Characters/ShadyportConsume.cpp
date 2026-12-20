#include "ShadyportConsume.h"
#include "ShadyportMedkit.h"
#include "HAL/IConsoleManager.h"
#include "ShadyportPlateMotion.h"
#include "ShadyportTradeRules.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

namespace
{
    #include "ShadyportPlateAnimData.inl"

    FPlateKey SamplePlate(float Phase)
    {
        const float Scaled=FMath::Clamp(Phase,0.f,1.f)*24.f;
        const int32 A=FMath::Min(23,FMath::FloorToInt(Scaled));
        const float T=Scaled-float(A);
        const FPlateKey& K0=PlateKeys[A];
        const FPlateKey& K1=PlateKeys[A+1];
        const auto Lerp=[T](float X,float Y){ return X+(Y-X)*T; };
        return {
            Lerp(K0.Lx,K1.Lx),Lerp(K0.Ly,K1.Ly),Lerp(K0.Lz,K1.Lz),
            Lerp(K0.Rx,K1.Rx),Lerp(K0.Ry,K1.Ry),Lerp(K0.Rz,K1.Rz),
            Lerp(K0.LPx,K1.LPx),Lerp(K0.LPy,K1.LPy),Lerp(K0.LPz,K1.LPz),
            Lerp(K0.RPx,K1.RPx),Lerp(K0.RPy,K1.RPy),Lerp(K0.RPz,K1.RPz),
            Lerp(K0.Bow,K1.Bow),Lerp(K0.Twist,K1.Twist),
            Lerp(K0.HeadPitch,K1.HeadPitch),Lerp(K0.HeadYaw,K1.HeadYaw),
            Lerp(K0.RFx,K1.RFx),Lerp(K0.RFy,K1.RFy),Lerp(K0.RFz,K1.RFz),
            Lerp(K0.LFx,K1.LFx),Lerp(K0.LFy,K1.LFy),Lerp(K0.LFz,K1.LFz),
            Lerp(K0.RightGrip,K1.RightGrip),
            Lerp(K0.VOx,K1.VOx),Lerp(K0.VOy,K1.VOy),Lerp(K0.VOz,K1.VOz),
            Lerp(K0.VPitch,K1.VPitch),Lerp(K0.VYaw,K1.VYaw),Lerp(K0.VRoll,K1.VRoll)
        };
    }

    float Ease(float A,float B,float X) { return FMath::SmoothStep(A,B,X); }
    // A rhythmic beat that rests at zero, for strikes, bites and presses.
    float Beat(double Age,double Hertz) { return float(.5-.5*FMath::Cos(2.*PI*Hertz*Age)); }

    #include "ShadyportRepairAnimData.inl"

    // The baked repair clip is 6.0 s; the phase stretches it over the 6.5 s Mareta use as well.
    FRepairKey SampleRepair(float Phase)
    {
        const float Scaled=FMath::Clamp(Phase,0.f,1.f)*float(RepairKeyCount-1);
        const int32 A=FMath::Min(RepairKeyCount-2,FMath::FloorToInt(Scaled));
        const float T=Scaled-float(A);
        const FRepairKey& K0=RepairKeys[A];
        const FRepairKey& K1=RepairKeys[A+1];
        const auto Lerp=[T](float X,float Y){ return X+(Y-X)*T; };
        return {
            Lerp(K0.Lx,K1.Lx),Lerp(K0.Ly,K1.Ly),Lerp(K0.Lz,K1.Lz),
            Lerp(K0.Rx,K1.Rx),Lerp(K0.Ry,K1.Ry),Lerp(K0.Rz,K1.Rz),
            Lerp(K0.Bow,K1.Bow),Lerp(K0.Twist,K1.Twist),
            Lerp(K0.HeadPitch,K1.HeadPitch),Lerp(K0.HeadYaw,K1.HeadYaw),
            Lerp(K0.RFx,K1.RFx),Lerp(K0.RFy,K1.RFy),Lerp(K0.RFz,K1.RFz),
            Lerp(K0.LFx,K1.LFx),Lerp(K0.LFy,K1.LFy),Lerp(K0.LFz,K1.LFz)
        };
    }
    // The stance under the gesture keeps the chest turned off the bonnet and the head back on it;
    // the clip was authored square to the car, so the chest is squared first and the head brought back.
    constexpr float RepairSquare=28.f;
    constexpr float RepairHeadBack=-26.f;
    // The same stance folds the chin onto the chest under the bow: lift it before the clip looks down.
    constexpr float RepairChinUp=-40.f;
}

namespace ShadyportConsume
{
EGesture For(int32 Item)
{
    using namespace ShadyportTrade;
    switch (Item)
    {
    case Plate: return EGesture::Plate;
    case Cocaine: return EGesture::Snort;
    case Fonte: return EGesture::Drink;
    case Conserva: return EGesture::Eat;
    // Pills: the right hand keeps the bottle at the chest, the left takes the pills to the mouth.
    case Pills: return EGesture::Eat;
    case MedicKit: return EGesture::Kit;
    case RepairKit: return EGesture::Repair;
    case Syringe: return EGesture::Inject;
    default: return Wear(Item) ? EGesture::Vest : EGesture::None;
    }
}

bool ShotCancels(int32 Item) { return Item==ShadyportTrade::Plate || Item==ShadyportTrade::MedicKit; }

float Progress(double Start,double End,double Now)
{
    return End>Start ? FMath::Clamp(float((Now-Start)/(End-Start)),0.f,1.f) : 1.f;
}

static TAutoConsoleVariable<int32> PlateVariant(TEXT("Shadyport.PlateB"),2,
    TEXT("Plate gesture: 0 original, 1 Arco, 2 Palma."));
bool PlateB() { return PlateVariant.GetValueOnAnyThread()==1; }
bool PlatePalma() { return PlateVariant.GetValueOnAnyThread()==2; }

constexpr double StowSeconds=.28, SeatSeconds=1.64, DrawSeconds=.2;

bool HasBeats(int32 Item)
{
    using namespace ShadyportTrade;
    return (Item==Plate && PlatePalma()) || (Item==MedicKit && ShadyportMedkit::KitOmbro()) ||
        Item==RepairKit || Item==Cocaine || Wear(Item);
}

double StowTime(int32 Item) { return Item==ShadyportTrade::Cocaine ? .4 : StowSeconds; }

EBeat GestureBeat(int32 Item,double Start,double End,double Now)
{
    if (!HasBeats(Item) || Now>=End) return EBeat::Hands;
    return Now<Start+StowTime(Item) ? EBeat::Stow : Now>=End-DrawSeconds ? EBeat::Draw : EBeat::Hands;
}

float HandProgress(int32 Item,double Start,double End,double Now)
{
    if (!HasBeats(Item)) return Progress(Start,End,Now);
    if (Item==ShadyportTrade::MedicKit)
    {
        // Seconds of the 5 s clip: both latches are shut at 4.54 and the case is away before 4.9.
        constexpr double Shut=4.54, Away=4.9, Treat=.885;
        const double At=FMath::Clamp((Now-Start-StowSeconds)/FMath::Max(.1,End-Start-StowSeconds-DrawSeconds),0.,1.);
        return float((At<Treat ? Shut*At/Treat : FMath::Lerp(Shut,Away,(At-Treat)/(1.-Treat)))/5.);
    }
    const double Age=Now-Start;
    if (Item==ShadyportTrade::Cocaine)
    {
        // The sniff keeps its second, 1.2 of the 3.2 s clip. The study spends its first .45 s on the plain run:
        // it starts after that, so the hand goes from the holster straight to the bag, at the recorded pace.
        const double Scale=(End-Start)/3.2, Nose=1.2*Scale;
        const double At=Age<Nose ? FMath::Lerp(.42,1.2,FMath::Clamp((Age-StowTime(Item))/FMath::Max(.05,Nose-StowTime(Item)),0.,1.)) : Age/Scale;
        return FMath::Clamp(float(At/3.2),0.f,1.f);
    }
    if (Item!=ShadyportTrade::Plate)
    {
        const double At=FMath::Clamp((Age-StowSeconds)/FMath::Max(.1,End-Start-StowSeconds-DrawSeconds),0.,1.);
        if (Item!=ShadyportTrade::RepairKit) return float(At);
        // Seconds of the 6 s repair: the approach and the way out keep their pace and the five strokes give the time.
        // Assets/Partilhados/Audio/GestoArma/montar.py follows the same clock.
        constexpr double First=.96, Last=5.17, Reach=.92/5.52, Leave=4.72/5.52;
        return float((At<Reach ? First*At/Reach : At<Leave ? FMath::Lerp(First,Last,(At-Reach)/(Leave-Reach)) :
            FMath::Lerp(Last,6.,(At-Leave)/(1.-Leave)))/6.);
    }
    const double At=Age<SeatSeconds ? FMath::Max(0.,Age-StowSeconds)*SeatSeconds/(SeatSeconds-StowSeconds) : Age;
    return Progress(Start,End,Start+At);
}

FArc PlateArc(float Phase)
{
    // Shape-preserving Hermite tangents stop at reversals, not at every key.
    static constexpr FArc Keys[]={
        {0.,  -18., 32., -7.,   0., 0.,   0., 0.,.42,0.},
        {.25,-29.5, 20.,-32.,-21.8, 5.,-2.85,10.,.84,7.9},
        {.49, -33., 39., -3.,-41.3, 3.,-11.4,4.,.83,5.5},
        {.83,-19.5, 35., 27.,-28.6, 2.,-8.55,1.,.85,5.2},
        {1.04,-6.4,25.7, 33., -5.2, 6., -.95,12.,.77,6.6},
        {1.20,-4.5,24.4, 25.,   0., 6.,   0.,16.,.71,9.4},
        {1.34,-4.5,23.4, 17.,   0., 5.,   0.,6.,.55,8.6},
        {1.46,-4.5,23.5, 13.,   0., 7.,   0.,2.,.30,10.2},
        {1.56, -5.,23.4,  9.,   0., 9.,   0.,5.,.22,12.7},
        {1.66,-7.7, 26.,  8.,   0., 6.,   0.,1.,.21,5.7},
        {1.79,-17., 31., -7.,   0., 1.,   0.,0.,.30,0.},
        {2.,  -18., 32., -7.,   0., 0.,   0.,0.,.42,0.}
    };
    const double T=2.*FMath::Clamp(double(Phase),0.,1.);
    int32 I=0;
    while (I+2<UE_ARRAY_COUNT(Keys) && T>Keys[I+1].Time) ++I;
    const double Span=Keys[I+1].Time-Keys[I].Time;
    const double U=(T-Keys[I].Time)/Span;
    const auto Curve=[&](double FArc::*Field)
    {
        const auto Slope=[&](int32 J){ return (Keys[J+1].*Field-Keys[J].*Field)/(Keys[J+1].Time-Keys[J].Time); };
        const auto Tangent=[&](int32 J)
        {
            if (!J || J+1>=UE_ARRAY_COUNT(Keys)) return 0.;
            const double A=Slope(J-1),B=Slope(J);
            return A*B>0. ? 2.*A*B/(A+B) : 0.;
        };
        return FMath::CubicInterp(Keys[I].*Field,Span*Tangent(I),Keys[I+1].*Field,Span*Tangent(I+1),U);
    };
    return {T,Curve(&FArc::Left),Curve(&FArc::Forward),Curve(&FArc::Up),Curve(&FArc::Roll),
        Curve(&FArc::Bow),Curve(&FArc::Twist),Curve(&FArc::Look),Curve(&FArc::Grip),Curve(&FArc::Clearance)};
}

float Blend(double Start,double End,double Now)
{
    // Short uses (one second drinks) still reach the full pose.
    const double In=FMath::Min(.22,(End-Start)*.2), Out=FMath::Min(.18,(End-Start)*.15);
    if (End<=Start) return 0.f;
    return float(FMath::SmoothStep(0.,In,Now-Start)*(1.-FMath::SmoothStep(End-Out,End,Now)));
}

float HandBlend(int32 Item,double Start,double End,double Now)
{
    return HasBeats(Item) ? float(FMath::SmoothStep(0.,.22,Now-Start-StowTime(Item))) : Blend(Start,End,Now);
}

double ShotPause(int32 Item) { return HasBeats(Item) && !ShotCancels(Item) ? ShotHold+StowTime(Item) : ShotHold; }

FBody Body(EGesture Gesture,float Phase,double Age)
{
    FBody Out;
    switch (Gesture)
    {
    case EGesture::Plate:
    {
        if (PlateB())
        {
            const FArc K=PlateArc(Phase);
            const double Brace=FMath::SmoothStep(.04,.72,K.Time)*(1.-FMath::SmoothStep(1.66,1.88,K.Time));
            const double Edge=FMath::SmoothStep(.83,1.04,K.Time)*(1.-FMath::SmoothStep(1.56,1.66,K.Time));
            Out.Right=FVector(K.Left-3.3*Edge,K.Forward+K.Clearance,K.Up);
            Out.Left=FMath::Lerp(FVector(17,37,-4),FVector(24,22,10),Brace);
            Out.Bow=float(K.Bow);
            Out.Twist=float(K.Twist);
            Out.HeadPitch=float(K.Look);
            Out.RightGrip=float(K.Grip);
            Out.RightFingers=FQuat(FVector::RightVector,FMath::DegreesToRadians(-K.Roll)).RotateVector(FVector(.54,-.1,-.74));
            Out.LeftFingers=FVector(-.75,-.35,.21);
            break;
        }
        // Original 2 s Clay Graph study.
        const FPlateKey K=SamplePlate(Phase);
        Out.Left=FVector(K.Lx,K.Ly,K.Lz);
        Out.Right=FVector(K.Rx,K.Ry,K.Rz);
        Out.LeftPole=FVector(K.LPx,K.LPy,K.LPz);
        Out.RightPole=FVector(K.RPx,K.RPy,K.RPz);
        Out.Bow=K.Bow;
        Out.Twist=K.Twist;
        Out.HeadPitch=K.HeadPitch;
        Out.HeadYaw=K.HeadYaw;
        Out.RightGrip=K.RightGrip;
        Out.RightFingers=FVector(K.RFx,K.RFy,K.RFz);
        Out.LeftFingers=FVector(K.LFx,K.LFy,K.LFz);
        break;
    }
    case EGesture::Drink:
    {
        const float Raise=Ease(0.f,.38f,Phase)*(1.f-Ease(.82f,1.f,Phase));
        Out.Left=FVector(21.f,6.f,-52.f);
        Out.Right=FMath::Lerp(FVector(-14.f,26.f,-30.f),FVector(-3.f,14.f,15.f),Raise);
        Out.Bow=-7.f*Raise;
        Out.RightFingers=FMath::Lerp(FVector(1,.2f,0),FVector(.8f,0,.6f),Raise);
        break;
    }
    case EGesture::Eat:
    {
        // The right hand keeps the tin at the chest; the left brings each bite to the mouth.
        const float Bite=Beat(Age,1.5)*(1.f-Ease(.88f,1.f,Phase));
        Out.Right=FVector(-4.f,27.f,-19.f);
        Out.Left=FMath::Lerp(FVector(9.f,25.f,-15.f),FVector(3.f,14.f,13.f),Bite);
        Out.Bow=4.f-3.f*Bite;
        Out.RightFingers=FVector(1,0,.3f);
        break;
    }
    case EGesture::Kit:
    {
        // Open the kit low in front, press the dressing to the left arm, close it again.
        const float Treat=Ease(.22f,.32f,Phase)*(1.f-Ease(.78f,.88f,Phase));
        const float Fiddle=1.5f*FMath::Sin(float(Age)*11.f)*(1.f-Treat);
        const float Press=Treat*Beat(Age,1.1)*3.f;
        Out.Left=FMath::Lerp(FVector(12.f,36.f,-42.f+Fiddle),FVector(21.f,12.f,-44.f),Treat);
        Out.Right=FMath::Lerp(FVector(-12.f,36.f,-42.f-Fiddle),FVector(15.f,9.f+Press,-17.f),Treat);
        Out.Bow=16.f-6.f*Treat;
        Out.RightFingers=FMath::Lerp(FVector(0,1,-1),FVector(1,0,0),Treat);
        break;
    }
    case EGesture::Repair:
    {
        // agy's Clay Graph clip (Anim_RepararCarro_ClayGraph.usda): the left hand braces on the front of the
        // car, the right one works the screwdriver in the engine bay in five strokes while the chest leans in.
        const FRepairKey K=SampleRepair(Phase);
        // The bracing hand sits a little wider and further out than on Clay Graph's mannequin, whose hips go back
        // and down with the lean; here the hips stay put and the left arm would press on the ribs.
        Out.Left=FVector(K.Lx+9.f,K.Ly+7.f,K.Lz);
        Out.Right=FVector(K.Rx,K.Ry,K.Rz);
        if (RepairGASP())
        {
            const float S=6.f*Phase;
            const float Work=Ease(.25f,.95f,S)*(1.f-Ease(5.25f,5.82f,S));
            const float Second=Ease(3.1f,3.6f,S);
            const float Lift=4.f*Second*(1.f-Second);
            const float Check=Ease(4.85f,5.05f,S)*(1.f-Ease(5.05f,5.32f,S));
            // Clear the rising hood, then lift the driver across to a second fastener.
            const float Clear=Ease(.05f,.38f,S)*(1.f-Ease(.45f,.97f,S));
            Out.Right+=FVector(2.f*Second*Work,Work*(5.f+3.f*Second)-6.f*Clear,Work*(4.f+7.f*Lift)+9.f*Clear);
            Out.Left+=FVector(-Work*(4.f*Second+3.f*Check),6.f*Work,Work*(4.f+3.f*Check)+6.f*Clear);
        }
        // Elbows open to the sides, clear of the ribs.
        Out.LeftPole=FVector(1.f,-.45f,-.8f);
        Out.RightPole=FVector(-1.f,-.45f,-.8f);
        Out.Bow=K.Bow;
        // The clip's chest turns 20° each way with the strokes; at full size the turn to the right presses
        // the bracing arm into the ribs, while the turn to the left keeps the working arm off them.
        Out.Twist=RepairSquare+(K.Twist>0.f ? K.Twist : .6f*K.Twist);
        if (RepairGASP()) Out.Twist=FMath::Min(Out.Twist,33.f);
        Out.HeadPitch=RepairChinUp+K.HeadPitch;
        if (RepairGASP()) Out.HeadPitch=FMath::Clamp(Out.HeadPitch-23.f,-46.f,-23.f);
        Out.HeadYaw=RepairHeadBack+K.HeadYaw;
        if (RepairGASP()) Out.HeadYaw*=.38f;
        Out.RightGrip=.85f;
        // The fingers carry on the line of the arm, shoulder to hand: the clip's own finger directions belong to its
        // higher elbows and would bend the game's wrists sideways past 25°.
        Out.RightFingers=(Out.Right-FVector(-18.f,-3.f,0.f)).GetSafeNormal();
        Out.LeftFingers=((Out.Left-FVector(18.f,-3.f,0.f)).GetSafeNormal()+Out.LeftFingers.GetSafeNormal()).GetSafeNormal();
        break;
    }
    case EGesture::Vest:
    {
        const float Down=Ease(.35f,.8f,Phase), Tug=Ease(.8f,.95f,Phase);
        for (int32 Side=0;Side<2;++Side)
        {
            const float X=Side==0 ? 1.f : -1.f;
            // Holds the collar in front of the chest, clear of the face, and pulls it down to the waist.
            const FVector Hand=FMath::Lerp(FVector(X*14.f,23.f,-7.f),FVector(X*15.f,25.f,-30.f),Down)+FVector(0,0,-7.f*Tug);
            (Side==0 ? Out.Left : Out.Right)=Hand;
            (Side==0 ? Out.LeftFingers : Out.RightFingers)=FMath::Lerp(FVector(-X*.35f,.45f,.85f),FVector(-X*.3f,1.f,-.25f),Down);
        }
        Out.Bow=4.f;
        break;
    }
    case EGesture::Inject:
    {
        // Standing fallback; the knocked body has its own keys in ShadyportDownPose.inl.
        const float Stab=Ease(.29f,.34f,Phase)*(1.f-Ease(.76f,.82f,Phase));
        Out.Left=FVector(21.f,6.f,-52.f);
        Out.Right=FMath::Lerp(FVector(-10.f,24.f,-20.f),FVector(-22.f,8.f,-62.f),Stab);
        Out.Bow=10.f*Stab;
        Out.HeadPitch=-20.f*Stab;
        Out.RightGrip=1.f;
        Out.RightFingers=FVector(.3f,1,0);
        break;
    }
    case EGesture::Snort:
    {
        // Fallback hand targets of "Costas da mão"; the recorded clip (ShadyportSnortClip) takes over the body.
        const float Tap=Ease(.16f,.3f,Phase)*(1.f-Ease(.4f,.46f,Phase));
        const float Nose=Ease(.36f,.42f,Phase)*(1.f-Ease(.5f,.62f,Phase));
        Out.Left=FMath::Lerp(FVector(8.f,24.f,-30.f),FVector(4.f,14.f,12.f),Nose);
        Out.Right=FMath::Lerp(FVector(-10.f,28.f,-22.f),Out.Left+FVector(-4.f,4.f,8.f),Tap);
        Out.HeadPitch=-8.f*Nose;
        Out.RightGrip=1.f;
        Out.LeftFingers=FVector(-.6f,.6f,-.2f);
        break;
    }
    default: break;
    }
    return Out;
}

FView View(EGesture Gesture,float Phase,double Age)
{
    FView Out;
    switch (Gesture)
    {
    case EGesture::Plate:
    {
        const FPlateKey K=SamplePlate(Phase);
        Out.Offset=FVector(K.VOx,K.VOy,K.VOz);
        Out.Turn=FRotator(K.VPitch,K.VYaw,K.VRoll);
        break;
    }
    case EGesture::Drink:
    {
        const float Raise=Ease(0.f,.38f,Phase)*(1.f-Ease(.82f,1.f,Phase));
        Out.Offset=FVector(-7.f*Raise,-9.f*Raise,8.f*Raise);
        Out.Turn=FRotator(32.f*Raise,0,-12.f*Raise);
        break;
    }
    case EGesture::Eat:
    {
        const float Bite=Beat(Age,1.5)*(1.f-Ease(.88f,1.f,Phase));
        Out.Offset=FVector(-4.f*Bite,-6.f,4.f*Bite+3.f);
        Out.Turn=FRotator(18.f*Bite,0,8.f);
        break;
    }
    case EGesture::Kit:
    {
        const float Treat=Ease(.22f,.32f,Phase)*(1.f-Ease(.78f,.88f,Phase));
        Out.Offset=FVector(2.f,-4.f-3.f*Treat,3.f+3.f*Treat-1.5f*Treat*Beat(Age,1.1));
        Out.Turn=FRotator(-15.f+8.f*Treat,0,20.f*Treat);
        break;
    }
    case EGesture::Repair:
    {
        // The arms follow the clip: down into the bay as the chest leans in, across with each stroke.
        const FRepairKey K=SampleRepair(Phase);
        const float Lean=FMath::Clamp((K.Bow-10.f)/28.f,0.f,1.f);
        const float Stroke=FMath::Clamp((K.Rx+22.f)/22.f,0.f,1.f);
        Out.Offset=FVector(6.f+2.f*Lean,-2.f+3.f*Stroke,-7.f-3.f*Lean+2.f*Stroke);
        Out.Turn=FRotator(-24.f-6.f*Lean+5.f*Stroke,0,-8.f*Stroke);
        break;
    }
    case EGesture::Inject:
    {
        // Into the frame to show the syringe, out of it at the bottom for the stab, flicked away to the right.
        const float Show=Ease(.08f,.2f,Phase)*(1.f-Ease(.28f,.33f,Phase));
        const float Stab=Ease(.29f,.34f,Phase)*(1.f-Ease(.76f,.82f,Phase));
        const float Toss=Ease(.82f,.88f,Phase)*(1.f-Ease(.9f,.97f,Phase));
        const float Hidden=1.f-Ease(.04f,.14f,Phase)*(1.f-Ease(.9f,.98f,Phase));
        const float Shiver=Ease(.33f,.36f,Phase)*(1.f-Ease(.42f,.5f,Phase))*float(FMath::Sin(Age*2.*PI*9.));
        Out.Offset=FVector(5.f*Show-3.f*Stab,-4.f*Show+12.f*Toss,7.f*Show-17.f*Stab+3.f*Toss-28.f*Hidden+.8f*Shiver);
        Out.Turn=FRotator(16.f*Show-30.f*Stab,6.f*Toss,-18.f*Show+34.f*Toss);
        break;
    }
    case EGesture::Snort:
    {
        // "Costas da mão" over 3.2 s: the bag comes up into the lower frame (0.6-1.3 s), the left fist
        // rises to the nose under the camera (1.16-1.5 s), the head jerks (1.54 s) and the right hand
        // rubs the nose (1.78-1.92 s). The hands stay in the lower half so the road ahead stays visible.
        const float Show=Ease(.14f,.22f,Phase)*(1.f-Ease(.34f,.4f,Phase));
        const float Nose=Ease(.34f,.39f,Phase)*(1.f-Ease(.47f,.53f,Phase));
        const float Jerk=Ease(.47f,.49f,Phase)*(1.f-Ease(.5f,.57f,Phase));
        const float Rub=Ease(.53f,.56f,Phase)*(1.f-Ease(.6f,.67f,Phase));
        Out.Offset=FVector(3.f*Show-6.f*Nose-3.f*Rub,-2.f*Show-7.f*Nose-2.f*Rub,1.f*Show+6.f*Nose+3.f*Rub-4.f*Jerk);
        Out.Turn=FRotator(14.f*Show+22.f*Nose+9.f*Rub+5.f*Jerk,0,-12.f*Show+10.f*Nose-5.f*Rub);
        break;
    }
    case EGesture::Vest:
        Out.Offset=FVector(-3.f,-5.f,9.f-10.f*Ease(.1f,.5f,Phase)*(1.f-Ease(.85f,1.f,Phase)));
        break;
    default: break;
    }
    return Out;
}

bool Dress(UStaticMeshComponent* Holder,int32 Item)
{
    if (!Holder) return false;
    using namespace ShadyportTrade;
    struct FLook { const TCHAR* Shape; const TCHAR* Paint; FVector Scale; FVector Place; FRotator Turn; };
    static const TCHAR* Cube=TEXT("/Engine/BasicShapes/Cube.Cube");
    static const TCHAR* Round=TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
    FLook Look;
    switch (Item)
    {
    // Sizes in metres of the 1 m basic shapes; placed in the grip so the palm closes on the article.
    case Plate:
    {
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Equipment/ArmorPlate/SM_ArmorPlate.SM_ArmorPlate"));
        Holder->SetStaticMesh(Mesh);
        // Preserve the nylon, webbing and thread materials.
        Holder->EmptyOverrideMaterials();
        if (!Mesh) return false;
        const FBox Bounds=Mesh->GetBoundingBox();
        const FVector PlateSize=Bounds.GetSize();
        const double Scale=25./FMath::Max(1.,PlateSize.Z);
        const FQuat Turn=FRotator(0,PlateSize.X<PlateSize.Y ? 82. : -8.,0).Quaternion();
        Holder->SetRelativeScale3D(FVector(Scale));
        Holder->SetRelativeLocationAndRotation(FVector(2,-4,6)-Turn.RotateVector(Bounds.GetCenter()*Scale),Turn);
        return true;
    }
    case Cocaine:
        // The approved "Do bolso" bag (4 x 5 cm, zip on +Z), pinched by its top corner. On the body
        // UpdateConsume moves it each frame to the hand_r place recorded from the study (Cheirar.bin).
        if (auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Equipment/Cocaine/SM_Cocaine.SM_Cocaine")))
        {
            Holder->SetStaticMesh(Mesh);
            Holder->EmptyOverrideMaterials();
            Holder->SetRelativeScale3D(FVector(1));
            Holder->SetRelativeLocationAndRotation(FVector(2,0,2.2),FRotator(0,0,0));
            return true;
        }
        Look={Cube,TEXT("M_foam"),FVector(.04,.006,.05),FVector(2,0,2.2),FRotator(0,0,0)}; break;
    case Fonte:    Look={Round,TEXT("M_sea"),FVector(.085,.085,.19),FVector(3,0,6),FRotator(0,0,0)}; break;
    case Conserva: Look={Round,TEXT("M_steel"),FVector(.075,.075,.10),FVector(3,0,4),FRotator(0,0,0)}; break;
    case MedicKit:
        // The HD case closed (Assets/Equipment/Medical): 26 x 21 x 9 cm, stood on its side like the old placeholder
        // block, the thin side across the palm. The red block stays as fallback.
        if (auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Equipment/MedicKit/SM_MedicKit_Closed.SM_MedicKit_Closed")))
        {
            Holder->SetStaticMesh(Mesh);
            Holder->EmptyOverrideMaterials();
            Holder->SetRelativeScale3D(FVector(1));
            Holder->SetRelativeLocationAndRotation(FVector(3,-2,6),FRotator(0,0,90));
            return true;
        }
        Look={Cube,TEXT("M_red"),FVector(.20,.07,.14),FVector(3,-2,6),FRotator(0,0,0)}; break;
    case Pills:
        // The HD bottle (87 mm, centred, cap on +Z) upright in the grip, where the tin sits.
        if (auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Equipment/Pills/SM_Pills.SM_Pills")))
        {
            Holder->SetStaticMesh(Mesh);
            Holder->EmptyOverrideMaterials();
            Holder->SetRelativeScale3D(FVector(1));
            Holder->SetRelativeLocationAndRotation(FVector(3,0,4),FRotator(0,0,0));
            return true;
        }
        Look={Round,TEXT("M_amber"),FVector(.058,.058,.087),FVector(3,0,4),FRotator(0,0,0)}; break;
    case RepairKit:
        // The kit's screwdriver (Assets/Equipment/RepairKit/exportar_hd.py): 24 cm standing in Z, the palm on the
        // bottom of the handle and the blade above the fist; the steel bar stays as fallback.
        if (auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Equipment/RepairKit/HD/SM_RepairKit.SM_RepairKit")))
        {
            Holder->SetStaticMesh(Mesh);
            Holder->EmptyOverrideMaterials();
            Holder->SetRelativeScale3D(FVector(1));
            Holder->SetRelativeLocationAndRotation(FVector(2,0,10),FRotator(0,0,0));
            return true;
        }
        Look={Cube,TEXT("M_steel"),FVector(.035,.035,.24),FVector(2,0,10),FRotator(0,0,0)}; break;
    // Placed each frame by AimSyringe.
    case Syringe:
        // The modelled syringe (length along X, needle at +X); the amber cylinder stays as fallback.
        if (auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Equipment/Syringe/SM_Syringe.SM_Syringe")))
        {
            Holder->SetStaticMesh(Mesh);
            Holder->EmptyOverrideMaterials();
            Holder->SetRelativeScale3D(FVector(1));
            return true;
        }
        Look={Round,TEXT("M_amber"),FVector(.022,.022,.13),FVector(0,0,0),FRotator(0,0,0)}; break;
    default:
        Holder->SetStaticMesh(nullptr);
        return false;
    }
    Holder->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Look.Shape));
    const FString Paint=FString::Printf(TEXT("/Game/Shadyport/Art/Palette/%s.%s"),Look.Paint,Look.Paint);
    if (auto* Material=LoadObject<UMaterialInterface>(nullptr,*Paint)) Holder->SetMaterial(0,Material);
    Holder->SetRelativeLocationAndRotation(Look.Place,Look.Turn);
    Holder->SetRelativeScale3D(Look.Scale);
    return true;
}

bool SyringeHeld(float Phase)
{
    // The Caído study: drawn from the pocket at 0.75 s of 4, tossed aside at 3.25 s.
    return Phase>=.75f/4.f && Phase<3.25f/4.f;
}

void AimSyringe(UStaticMeshComponent* Holder,const USkeletalMeshComponent& Hand)
{
    if (!Holder || !Holder->GetStaticMesh() || Hand.GetBoneIndex(TEXT("pinky_01_r"))==INDEX_NONE) return;
    const FTransform Socket=Hand.GetSocketTransform(TEXT("HandGrip_R"));
    const FVector Wrist=Hand.GetBoneLocation(TEXT("hand_r")), Middle=Hand.GetBoneLocation(TEXT("middle_01_r"));
    const FVector Index=Hand.GetBoneLocation(TEXT("index_01_r")), Pinky=Hand.GetBoneLocation(TEXT("pinky_01_r"));
    const FVector Across=(Pinky-Index).GetSafeNormal(), Along=(Middle-Wrist).GetSafeNormal();
    if (Across.IsNearlyZero() || Along.IsNearlyZero()) return;
    const FVector Palm=FVector::CrossProduct(Along,Across).GetSafeNormal();
    // The fist closes a little beyond the knuckles, on the palm side.
    const FVector Fist=Middle+Along*1.5+Palm*3.5;
    constexpr double Length=13.;
    const FVector Centre=Fist+Across*(Length*.5-4.);
    const FVector Axis=Socket.InverseTransformVectorNoScale(Across);
    // SM_Syringe lies along X with the needle on the pinky side; the fallback cylinder stands along Z.
    const bool Modelled=Holder->GetStaticMesh()->GetName()==TEXT("SM_Syringe");
    Holder->SetRelativeLocationAndRotation(Socket.InverseTransformPositionNoScale(Centre),FQuat::FindBetweenNormals(Modelled ? FVector::ForwardVector : FVector::UpVector,Axis));
}
}
