#include "FugaConsume.h"
#include "FugaPlateMotion.h"
#include "FugaTradeRules.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

namespace
{
    float Ease(float A,float B,float X) { return FMath::SmoothStep(A,B,X); }
    // A rhythmic beat that rests at zero, for strikes, bites and presses.
    float Beat(double Age,double Hertz) { return float(.5-.5*FMath::Cos(2.*PI*Hertz*Age)); }
}

namespace FugaConsume
{
EGesture For(int32 Item)
{
    using namespace FugaTrade;
    switch (Item)
    {
    case Plate: return EGesture::Plate;
    case Dobra: return EGesture::Wrap;
    case Cafe: case Fonte: return EGesture::Drink;
    case Conserva: return EGesture::Eat;
    case Posto: return EGesture::Kit;
    case Estiva: return EGesture::Repair;
    default: return Wear(Item) ? EGesture::Vest : EGesture::None;
    }
}

float Progress(double Start,double End,double Now)
{
    return End>Start ? FMath::Clamp(float((Now-Start)/(End-Start)),0.f,1.f) : 1.f;
}

float Blend(double Start,double End,double Now)
{
    // Short uses (one second drinks) still reach the full pose.
    const double In=FMath::Min(.22,(End-Start)*.2), Out=FMath::Min(.18,(End-Start)*.15);
    if (End<=Start) return 0.f;
    return float(FMath::SmoothStep(0.,In,Now-Start)*(1.-FMath::SmoothStep(End-Out,End,Now)));
}

FBody Body(EGesture Gesture,float Phase,double Age)
{
    FBody Out;
    switch (Gesture)
    {
    case EGesture::Plate:
    {
        // Grasp at the waist, align the upper edge and push down into the vest.
        const auto Motion=PlateMotion(Phase);
        const float Lift=Motion.Lift,Draw=Motion.Draw,Slide=Motion.Slide,Press=Motion.Press;
        const float Height=-49.f+34.f*Lift-25.f*Slide;
        const float Depth=35.f-13.f*Draw-4.f*Press;
        Out.Left=FVector(12.f,Depth-3.f,Height+3.f+6.f*Slide+5.f*Motion.Release);
        Out.Right=FVector(-11.f+5.f*Slide,Depth,Height+5.f*Motion.Release);
        Out.Bow=4.f+5.f*Draw+2.f*Press;
        Out.RightFingers=FVector(.15f,1.f,-.25f-.55f*Slide);
        break;
    }
    case EGesture::Wrap:
    {
        // The left forearm crosses the body; the right hand winds the bandage round it.
        const double Turn=2.*PI*2.2*Age;
        Out.Left=FVector(5.f,30.f,-27.f);
        Out.Right=Out.Left+FVector(-13.f,8.f*float(FMath::Cos(Turn)),8.f*float(FMath::Sin(Turn)));
        Out.Bow=9.f;
        Out.RightFingers=FVector(1,0,0);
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
        const float Strike=FMath::Max(0.f,float(FMath::Sin(2.*PI*2.4*Age)));
        Out.Left=FVector(11.f,46.f,-57.f);
        Out.Right=FVector(-8.f,48.f,-52.f+10.f*Strike);
        Out.Bow=24.f;
        Out.RightFingers=FVector(0,1,-.3f);
        break;
    }
    case EGesture::Vest:
    {
        const float Down=Ease(.35f,.8f,Phase), Tug=Ease(.8f,.95f,Phase);
        for (int32 Side=0;Side<2;++Side)
        {
            const float X=Side==0 ? 1.f : -1.f;
            const FVector Hand=FMath::Lerp(FVector(X*17.f,3.f,7.f),FVector(X*14.f,22.f,-30.f),Down)+FVector(0,0,-9.f*Tug);
            (Side==0 ? Out.Left : Out.Right)=Hand;
        }
        Out.Bow=4.f;
        Out.RightFingers=FVector(0,.3f,1);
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
        const auto Motion=PlateMotion(Phase);
        const float Lift=Motion.Lift,Draw=Motion.Draw,Slide=Motion.Slide,Release=Motion.Release,Press=Motion.Press;
        // Keep the edge below the lens. The empty hands return only after insertion.
        Out.Offset=FVector(7.f-10.f*Draw+4.f*Release-3.f*Press,5.f-14.f*Lift+4.f*Release,
            -33.f+29.f*Lift-29.f*Slide+8.f*Release);
        Out.Turn=FRotator(-5.f*Slide,7.f*(1.f-Lift),-8.f+10.f*Lift-5.f*Slide);
        break;
    }
    case EGesture::Wrap:
    {
        const double Turn=2.*PI*2.2*Age;
        Out.Offset=FVector(0,-5.f+2.5f*float(FMath::Cos(Turn)),8.f+2.5f*float(FMath::Sin(Turn)));
        Out.Turn=FRotator(-6.f,10.f*float(FMath::Cos(Turn)),18.f*float(FMath::Sin(Turn)));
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
        const float Strike=FMath::Max(0.f,float(FMath::Sin(2.*PI*2.4*Age)));
        Out.Offset=FVector(6.f,-2.f,-7.f+4.f*Strike);
        Out.Turn=FRotator(-24.f+12.f*Strike,0,0);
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
    using namespace FugaTrade;
    struct FLook { const TCHAR* Shape; const TCHAR* Paint; FVector Scale; FVector Place; FRotator Turn; };
    static const TCHAR* Cube=TEXT("/Engine/BasicShapes/Cube.Cube");
    static const TCHAR* Round=TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
    FLook Look;
    switch (Item)
    {
    // Sizes in metres of the 1 m basic shapes; placed in the grip so the palm closes on the article.
    case Plate:
    {
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Fuga/Equipamento/Carvao/SM_Carvao.SM_Carvao"));
        Holder->SetStaticMesh(Mesh);
        // Keep all original material slots, including the lettering.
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
    case Dobra:    Look={Round,TEXT("M_foam"),FVector(.06,.06,.08),FVector(2,0,3),FRotator(0,0,90)}; break;
    case Cafe:     Look={Round,TEXT("M_amber"),FVector(.075,.075,.10),FVector(3,0,4),FRotator(0,0,0)}; break;
    case Fonte:    Look={Round,TEXT("M_sea"),FVector(.085,.085,.19),FVector(3,0,6),FRotator(0,0,0)}; break;
    case Conserva: Look={Round,TEXT("M_steel"),FVector(.075,.075,.10),FVector(3,0,4),FRotator(0,0,0)}; break;
    case Posto:    Look={Cube,TEXT("M_red"),FVector(.20,.07,.14),FVector(3,-2,6),FRotator(0,0,0)}; break;
    case Estiva:   Look={Cube,TEXT("M_steel"),FVector(.035,.035,.24),FVector(2,0,10),FRotator(0,0,0)}; break;
    default:
        Holder->SetStaticMesh(nullptr);
        return false;
    }
    Holder->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Look.Shape));
    const FString Paint=FString::Printf(TEXT("/Game/Fuga/Art/Palette/%s.%s"),Look.Paint,Look.Paint);
    if (auto* Material=LoadObject<UMaterialInterface>(nullptr,*Paint)) Holder->SetMaterial(0,Material);
    Holder->SetRelativeLocationAndRotation(Look.Place,Look.Turn);
    Holder->SetRelativeScale3D(Look.Scale);
    return true;
}
}
