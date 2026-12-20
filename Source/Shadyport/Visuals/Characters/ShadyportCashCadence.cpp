#include "ShadyportCashCadence.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "AnimationRuntime.h"
#include "ShadyportSkinSample.h"
#include "Engine/World.h"

namespace ShadyportCashCadence
{
    struct FKeyPose
    {
        int16 X,Y,Z,QX,QY,QZ,QW;
        FTransform Decode() const
        {
            return FTransform(FQuat(QX,QY,QZ,QW).GetNormalized(),FVector(X,Y,Z)*.01);
        }
    };
    #include "ShadyportCashKeys.inl"

    struct FSample
    {
        int32 Index;
        double Alpha;
        explicit FSample(double T)
        {
            constexpr int32 Last=UE_ARRAY_COUNT(Keys)-1;
            const double Frame=FMath::Clamp(T,0.,1.)*Last;
            Index=FMath::Min(FMath::FloorToInt(Frame),Last-1);
            Alpha=Frame-Index;
        }
        FTransform At(int32 Track) const
        {
            FTransform Out;
            Out.Blend(Keys[Index][Track].Decode(),Keys[Index+1][Track].Decode(),Alpha);
            return Out;
        }
    };

    double Phase(const AShadyportCharacter& Runner)
    {
        const auto* PC=Cast<AShadyportPlayerController>(Runner.GetController());
        if (!PC || PC->GetPawn()!=&Runner || PC->CashDirection>=0 || PC->CashWeight<=0 || !PC->CashAmount) return -1.;
        return FMath::Clamp((Runner.GetWorld()->GetTimeSeconds()-PC->CashStart)/Duration,0.,1.);
    }

    FTransform Bundle(double T) { return FSample(T).At(0); }
    // The street outfit needs extra space around the ribcage during the tuck.
    static FVector BagClearance(double T)
    {
        return FVector(-4.,0,0)*FMath::SmoothStep(.39,.49,T)*(1.-FMath::SmoothStep(.87,.97,T));
    }
    FTransform Duffel(double T)
    {
        FTransform Bag=FSample(T).At(1);
        Bag.AddToTranslation(BagClearance(T));
        return Bag;
    }
    FVector FGripSurface::Correction(const USkeletalMeshComponent& Worn,const FReferenceSkeleton& Ref,
        TArrayView<FTransform> Pose,const FTransform& Box,double Height)
    {
        const auto* Mesh=Worn.GetSkeletalMeshAsset();
        if (!Mesh) return FVector::ZeroVector;
        if (Source.Get()!=Mesh)
        {
            const auto* Data=ShadyportSkinSample::Lod(Worn);
            TArray<FVector3f> Points;
            if (!Data || !ShadyportSkinSample::Bind(Worn,Points)) return FVector::ZeroVector;
            const auto& Own=Mesh->GetRefSkeleton();
            const auto& Weights=*Worn.GetSkinWeightBuffer(0);
            const int32 Wrist=Own.FindBoneIndex(TEXT("hand_l"));
            if (Wrist<0) return FVector::ZeroVector;
            Vertices.Reset();
            Influences.Reset();
            TArray<FTransform> Rest;
            TArray<int32> Driver;
            for (int32 I=0;I<Own.GetNum();++I)
            {
                const int32 Bone=Ref.FindBoneIndex(Own.GetBoneName(I));
                Driver.Add(Bone);
                FTransform Bind=FAnimationRuntime::GetComponentSpaceTransformRefPose(Own,I);
                if (Bone>=0) Bind.SetRotation(FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Bone).GetRotation());
                Rest.Add(Bind);
            }
            for (int32 V=0;V<Points.Num();++V)
            {
                const int32 Major=ShadyportSkinSample::Dominant(*Data,Weights,V);
                if (Major<0 || (Major!=Wrist && !Own.BoneIsChildOf(Major,Wrist))) continue;
                int32 Section=0,Local=0;
                Data->GetSectionFromVertexIndex(V,Section,Local);
                const int32 Start=Influences.Num();
                double Total=0.;
                for (uint32 K=0;K<Weights.GetMaxBoneInfluences();++K)
                {
                    const double W=Weights.GetBoneWeight(V,K);
                    if (W<=0.) continue;
                    const int32 I=Data->RenderSections[Section].BoneMap[Weights.GetBoneIndex(V,K)];
                    if (Driver[I]<0) continue;
                    Influences.Add(FInfluence{Driver[I],Rest[I].InverseTransformPosition(FVector(Points[V])),W});
                    Total+=W;
                }
                if (!Total) continue;
                for (int32 I=Start;I<Influences.Num();++I) Influences[I].Weight/=Total;
                Vertices.Add(FVertex{Start,Influences.Num()-Start});
            }
            Source=Mesh;
        }
        if (Vertices.IsEmpty()) return FVector::ZeroVector;
        TArray<FVector> Skin;
        Skin.Reserve(Vertices.Num());
        for (const FVertex& V:Vertices)
        {
            FVector P=FVector::ZeroVector;
            for (int32 I=V.First;I<V.First+V.Count;++I)
            {
                const auto& Bind=Influences[I];
                P+=Pose[Bind.Bone].TransformPosition(Bind.Local)*Bind.Weight;
            }
            Skin.Add(Box.InverseTransformPosition(P));
        }
        const FVector Extent(3.5,7.5,Height*.5);
        FVector Shift=FVector::ZeroVector;
        for (int32 Pass=0;Pass<8;++Pass)
        {
            double Best=1.e6;
            FVector Normal=FVector::ZeroVector;
            for (const FVector& Point:Skin)
            {
                const FVector P=Point+Shift;
                const FVector D=P.GetAbs()-Extent;
                const FVector Outside=D.ComponentMax(FVector::ZeroVector);
                const double Distance=D.GetMax()>0. ? Outside.Size() : D.GetMax();
                if (Distance>=Best) continue;
                Best=Distance;
                Normal=Outside.GetSafeNormal();
                if (Distance<=0.) Normal[D.X>=D.Y && D.X>=D.Z ? 0 : D.Y>=D.Z ? 1 : 2]=1.;
                Normal*=P.GetSignVector();
            }
            const double Error=Best+FMath::Min(.22,Height*.25);
            if (FMath::Abs(Error)<.05) break;
            Shift=(Shift-Normal*Error).GetClampedToMaxSize(8.);
        }
        return Box.TransformVectorNoScale(Shift);
    }
    double Blend(double T) { return FMath::SmoothStep(0.,.09,T)*(1.-FMath::SmoothStep(.91,1.,T)); }

    void Apply(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,double T,double Floor)
    {
        // Cadência B is already solved on SK_Ladrao. Rotations are component-space
        // changes from bind, so neither the FBX bone roll nor the game root is baked twice.
        const FSample Sample(T);
        const double Weight=Blend(T);
        const int32 Right=Ref.FindBoneIndex(TEXT("upperarm_r")),Left=Ref.FindBoneIndex(TEXT("upperarm_l"));
        for (int32 I=0;I<int32(UE_ARRAY_COUNT(Tracks));++I)
        {
            const int32 Bone=Ref.FindRawBoneIndex(Tracks[I]);
            if (!Pose.IsValidIndex(Bone)) continue;
            const FTransform Rest=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Bone);
            FTransform Target=Sample.At(I+2);
            Target.SetRotation((Target.GetRotation()*Rest.GetRotation()).GetNormalized());
            Target.AddToTranslation(FVector(0,0,Floor));
            if (Right>=0 && (Bone==Right || Ref.BoneIsChildOf(Bone,Right))) Target.AddToTranslation(BagClearance(T));
            if (Left>=0 && (Bone==Left || Ref.BoneIsChildOf(Bone,Left)))
                Target.AddToTranslation(FVector(1.6,1.3,0)*FMath::SmoothStep(.55,.61,T));
            Target.SetScale3D(Pose[Bone].GetScale3D());
            Pose[Bone].BlendWith(Target,Weight);
        }
    }
}
