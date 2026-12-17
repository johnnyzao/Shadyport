#include "ShadyportGlassBurst.h"
#include "ShadyportFleetMeshes.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture2D.h"
#include "Components/StaticMeshComponent.h"

UShadyportGlassBurst::UShadyportGlassBurst()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=true;
    SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetGenerateOverlapEvents(false);
    SetCanEverAffectNavigation(false);
    SetCastShadow(false);
}

void UShadyportGlassBurst::Start(USceneComponent& Parent,const TArray<uint8>& Bits,
    const TArray<FIntVector>& Faces,const TArray<FVector3f>& Points,uint8 Bit,FVector Origin)
{
    using namespace UE::Geometry;
    const bool Front=Bit==1;
    auto* Glass=ShadyportFleetMeshes::WindowMaterial();
    if (!Glass) return;
    SetDeferredCollisionUpdatesEnabled(true,false);
    SetupAttachment(&Parent);
    const FTransform Pose=Parent.GetComponentTransform();
    const FVector Up=Pose.InverseTransformVector(FVector::UpVector).GetSafeNormal();
    const double Unit=1./FMath::Max(.001,Pose.GetScale3D().GetAbsMax());
    FRandomStream Random(317+Bit);
    FBox Box(ForceInit);
    for (int32 I=0;I<Bits.Num();++I)
        if (Bits[I]==Bit)
        {
            const auto F=Faces[I];
            Box+=FVector(Points[F.X]); Box+=FVector(Points[F.Y]); Box+=FVector(Points[F.Z]);
        }
    if (!Box.IsValid) return;
    const double Height=FMath::Max(Unit,Box.GetExtent().Dot(Up.GetAbs()));
    FDynamicMesh3 Mesh;
    Mesh.EnableAttributes();
    Mesh.Attributes()->EnableMaterialID();
    // Keep triangles on the actual curved (and possibly dented) pane.
    auto Add=[&](FVector A,FVector B,FVector C,double Delay,double Life,FVector V,bool Glint)
    {
        const int32 Id=Mesh.AppendVertex(A);
        Mesh.AppendVertex(B);
        Mesh.AppendVertex(C);
        const int32 T=Mesh.AppendTriangle(Id,Id+1,Id+2);
        Mesh.Attributes()->GetMaterialID()->SetValue(T,Glint?1:0);
        Chips.Add({A,B,C,V,Random.VRand(),Delay,Life,Random.FRandRange(-24.f,24.f)});
    };
    auto Split=[&](auto& Self,FVector A,FVector B,FVector C,int Depth)->void
    {
        const double AB=(A-B).SizeSquared(),BC=(B-C).SizeSquared(),CA=(C-A).SizeSquared();
        if (Depth<10 && FMath::Max3(AB,BC,CA)>FMath::Square(Unit*14.))
        {
            if (BC>AB && BC>=CA) { Swap(A,B); Swap(B,C); }
            else if (CA>AB && CA>BC) { Swap(A,C); Swap(B,C); }
            const FVector M=FMath::Lerp(A,B,double(Random.FRandRange(.41f,.59f)));
            Self(Self,A,M,C,Depth+1);
            Self(Self,M,B,C,Depth+1);
            return;
        }
        const FVector P=(A+B+C)/3.;
        const double Rim=FMath::Clamp(FMath::Abs((P-Box.GetCenter()).Dot(Up))/Height,0.,1.);
        const double Delay=(Front ? FMath::Min(.112,(P-Origin).Size()*.00125/Unit) :
            .022+.114*FMath::Pow(Rim,4.))+Random.FRand()*.017;
        Add(A,B,C,Delay,.042,Unit*(Front ? (P-Origin).GetSafeNormal()*36. : Up*(-44.)),false);
    };
    for (int32 I=0;I<Bits.Num();++I)
        if (Bits[I]==Bit)
        {
            const auto F=Faces[I];
            Split(Split,FVector(Points[F.X]),FVector(Points[F.Y]),FVector(Points[F.Z]),0);
        }

    // Small catching edges at the strike or along the top and bottom seals.
    const int32 Count=Chips.Num();
    if (!Count) return;
    for (int32 I=0;I<(Front?9:24);++I)
    {
        FVector P=Origin;
        if (!Front)
        {
            double Best=-DBL_MAX;
            for (int32 J=0;J<16;++J)
            {
                const auto& Chip=Chips[Random.RandRange(0,Count-1)];
                const FVector Candidate=(Chip.A+Chip.B+Chip.C)/3.;
                const double Score=Candidate.Dot(Up)*(I%2?1.:-1.);
                if (Score>Best) { Best=Score; P=Candidate; }
            }
        }
        const FVector D=Random.VRand(),Edge=D*Unit*Random.FRandRange(.38f,1.08f);
        const FVector V=Unit*(Front ? D*62. : D*18.-Up*22.);
        Add(P-Edge,P+Edge,P+Random.VRand()*Unit*.64,Front?0.:Random.FRand()*.085,
            .14+Random.FRand()*.14,V,true);
    }
    SetMaterial(0,Glass);
    auto* Pass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent"));
    auto* Shine=UMaterialInstanceDynamic::Create(Pass,this);
    Shine->SetTextureParameterValue(TEXT("SlateUI"),LoadObject<UTexture2D>(nullptr,TEXT("/Engine/EngineResources/WhiteSquareTexture")));
    Shine->SetVectorParameterValue(TEXT("BackColor"),FLinearColor::Transparent);
    Shine->SetVectorParameterValue(TEXT("TintColorAndOpacity"),FLinearColor(.62f,.81f,.94f,.48f));
    SetMaterial(1,Shine);
    SetMesh(MoveTemp(Mesh));
    RegisterComponent();
    if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportGlassNet")))
        UE_LOG(LogTemp,Display,TEXT("GLASS_FX bit=%d triangles=%d"),Bit,Count);
}

void UShadyportGlassBurst::TickComponent(float Dt,ELevelTick TickType,FActorComponentTickFunction* TickFunction)
{
    Super::TickComponent(Dt,TickType,TickFunction);
    Age+=Dt;
    if (Age>=.37 || !GetAttachParent()) { DestroyComponent(); return; }
    auto* Mesh=GetMesh();
    const FVector Gravity=GetComponentTransform().InverseTransformVector(FVector(0,0,-490.));
    int32 Id=0;
    for (const auto& Chip:Chips)
    {
        const double T=FMath::Clamp(Age-Chip.Delay,0.,Chip.Life);
        const FVector Mid=(Chip.A+Chip.B+Chip.C)/3.;
        const FVector P=Mid+Chip.Velocity*T+Gravity*T*T;
        const FQuat Q(Chip.Axis,Chip.Spin*T);
        const double Scale=1.-T/Chip.Life;
        for (const FVector& V:{Chip.A,Chip.B,Chip.C})
            Mesh->SetVertex(Id++,P+Q.RotateVector(V-Mid)*Scale);
    }
    FastNotifyPositionsUpdated();
}
