#include "ShadyportCashCadence.h"
#include "ShadyportBodyMesh.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "AnimationRuntime.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"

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
    static_assert(sizeof(FKeyPose)==14);

    // Distance from the runner to the stack, for the near and far recordings of each height.
    constexpr double Near[]={60.,68.,78.},Span[]={9.,4.,4.},Reach[]={60.,70.,80.};
    constexpr double Beside=16.;
    int32 RowOf(const FVector& Spot) { return FMath::Clamp(FMath::RoundToInt(Spot.Z/9.),0,2); }
    FTransform Flip(const FTransform& In)
    {
        const FVector P=In.GetLocation();
        const FQuat Q=In.GetRotation();
        return FTransform(FQuat(Q.X,-Q.Y,-Q.Z,Q.W),FVector(-P.X,P.Y,P.Z),In.GetScale3D());
    }

    // Near and far stacks, at each of the three heights. Track 0 is the stack, the bones follow.
    struct FClip
    {
        static constexpr int32 Rows=3,Variants=Rows*2;
        TArray<FName> Bones;
        TArray<int32> Partner;
        TArray<FKeyPose> Keys;
        int32 Frames=0;

        bool Load()
        {
            TArray<uint8> Bytes;
            if (!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Shadyport/Motion/DinheiroOmbro.bin")))) return false;
            FMemoryReader R(Bytes);
            ANSICHAR Magic[4]={};
            uint32 Version=0,Count=0,Total=0,Kinds=0;
            float Hz=0,Seconds=0,Grab=0,Release=0,Hidden=0;
            R.Serialize(Magic,4);
            R<<Version<<Count<<Total<<Kinds<<Hz<<Seconds<<Grab<<Release<<Hidden;
            if (R.IsError() || FMemory::Memcmp(Magic,"CASH",4) || Version!=1 || !Count || Count>256 || Total<2 || Total>1024 || Kinds!=Variants ||
                !FMath::IsNearlyEqual(double(Seconds),Duration,.001) || !FMath::IsNearlyEqual(double(Grab),Take*Duration,.001) ||
                !FMath::IsNearlyEqual(double(Release),Drop*Duration,.001)) return false;
            for (uint32 I=0;I<Count;++I)
            {
                uint16 Length=0;
                ANSICHAR Raw[96]={};
                R<<Length;
                if (!Length || Length>=sizeof(Raw)) return false;
                R.Serialize(Raw,Length);
                if (R.IsError()) return false;
                Bones.Add(FName(ANSI_TO_TCHAR(Raw)));
            }
            for (const FName Bone:Bones)
            {
                FString Other=Bone.ToString();
                if (Other.EndsWith(TEXT("_l"))) Other=Other.LeftChop(2)+TEXT("_r");
                else if (Other.EndsWith(TEXT("_r"))) Other=Other.LeftChop(2)+TEXT("_l");
                Partner.Add(Bones.IndexOfByKey(FName(*Other)));
                if (Partner.Last()==INDEX_NONE) return false;
            }
            Frames=Total;
            Keys.SetNumUninitialized(Variants*Frames*(Bones.Num()+1));
            if (R.TotalSize()-R.Tell()!=int64(Keys.Num())*sizeof(FKeyPose)) return false;
            R.Serialize(Keys.GetData(),Keys.Num()*sizeof(FKeyPose));
            return !R.IsError();
        }
        static const FClip* Get()
        {
            static const FClip* Clip=[]() -> const FClip*
            {
                auto* Loaded=new FClip;
                if (Loaded->Load()) return Loaded;
                UE_LOG(LogTemp,Error,TEXT("CashCadence: invalid or missing Shadyport/Motion/DinheiroOmbro.bin"));
                delete Loaded;
                return nullptr;
            }();
            return Clip;
        }
    };

    struct FSample
    {
        const FClip& Clip;
        int32 Index,Row;
        double Alpha,Far;
        FSample(const FClip& InClip,double T,const FVector& Spot) : Clip(InClip)
        {
            const double Frame=FMath::Clamp(T,0.,1.)*(Clip.Frames-1);
            Index=FMath::Min(FMath::FloorToInt(Frame),Clip.Frames-2);
            Alpha=Frame-Index;
            Row=RowOf(Spot);
            Far=FMath::Clamp((Spot.X-Stand(Spot,false).X-Near[Row])/Span[Row],0.,1.);
        }
        FTransform At(int32 Track) const
        {
            const int32 Width=Clip.Bones.Num()+1;
            auto Read=[&](int32 Variant)
            {
                const FKeyPose* Key=&Clip.Keys[(Variant*Clip.Frames+Index)*Width+Track];
                FTransform Out;
                Out.Blend(Key->Decode(),Key[Width].Decode(),Alpha);
                return Out;
            };
            FTransform Out;
            Out.Blend(Read(Row*2),Read(Row*2+1),Far);
            return Out;
        }
    };

    double Phase(const AShadyportCharacter& Runner)
    {
        const auto* PC=Cast<AShadyportPlayerController>(Runner.GetController());
        if (!PC || PC->GetPawn()!=&Runner || !PC->bCashTaking || PC->CashWeight<=0 || !PC->CashAmount) return -1.;
        return FMath::Clamp((Runner.GetWorld()->GetTimeSeconds()-PC->CashStart)/Duration,0.,1.);
    }

    bool Held(const AShadyportCharacter& Runner)
    {
        const auto* PC=Cast<AShadyportPlayerController>(Runner.GetController());
        return PC && PC->bCashHeld && PC->CashBalance>0;
    }
    FVector Spot(const AShadyportCharacter& Runner)
    {
        const auto* PC=Cast<AShadyportPlayerController>(Runner.GetController());
        const auto& At=ShadyportCashRules::Spots[PC ? FMath::Clamp(PC->CashSlot,0,ShadyportCashRules::Slots) : 0];
        return FVector(At.X,At.Y,At.Z);
    }
    void ChooseHand(const AShadyportCharacter& Runner)
    {
        if (auto* Body=Cast<UShadyportBodyMesh>(Runner.GetMesh())) Body->bCashMirror=Body->HandMirror()>.5f && !Body->bMotionFree;
    }
    bool Mirrored(const AShadyportCharacter& Runner)
    {
        const auto* Body=Cast<UShadyportBodyMesh>(Runner.GetMesh());
        return Body && Body->bCashMirror;
    }
    FVector2D Stand(const FVector& Spot,bool bMirror)
    {
        // 58 cm keeps the capsule clear of the table edge.
        return FVector2D(FMath::Min(-58.,Spot.X-Reach[RowOf(Spot)]),Spot.Y+(bMirror ? -Beside : Beside));
    }
    FTransform Bundle(double T,const FVector& Spot,bool bMirror)
    {
        const auto* Clip=FClip::Get();
        if (!Clip) return FTransform::Identity;
        const FTransform Out=FSample(*Clip,T,Spot).At(0);
        return bMirror ? Flip(Out) : Out;
    }
    FTransform Carry(double T,const FVector& Spot,const FVector& Seat,const FVector* Mouth,bool bMirror)
    {
        FTransform Out=Bundle(T,Spot,bMirror);
        Out.AddToTranslation((Seat-Bundle(0.,Spot,bMirror).GetLocation())*(1.-FMath::SmoothStep(.36,.50,T)));
        if (Mouth) Out.AddToTranslation((*Mouth-Bundle(Stowed,Spot,bMirror).GetLocation())*FMath::SmoothStep(Drop,Drop+.16,T));
        return Out;
    }
    double Blend(double T) { return FMath::SmoothStep(0.,.09,T)*(1.-FMath::SmoothStep(.91,1.,T)); }

    double Follow(double T) { return FMath::SmoothStep(.17,.28,T)*(1.-FMath::SmoothStep(Drop,Drop+.03,T)); }

    void Apply(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,double T,double Floor,const FVector& Spot,bool bMirror)
    {
        // Solved on the joints of SK_Ladrao. Rotations are component-space changes from bind,
        // so neither the FBX bone roll nor the game root is baked twice.
        const auto* Clip=FClip::Get();
        if (!Clip) return;
        const FSample Sample(*Clip,T,Spot);
        const double Weight=Blend(T);
        const int32 Chest=Ref.FindBoneIndex(TEXT("spine_05")),Collar=Ref.FindBoneIndex(bMirror ? TEXT("clavicle_l") : TEXT("clavicle_r"));
        if (!Pose.IsValidIndex(Chest) || !Pose.IsValidIndex(Collar)) return;
        TArray<TPair<int32,FTransform>,TInlineAllocator<64>> Holding;
        for (int32 I=0;I<Pose.Num();++I)
            if (I==Collar || Ref.BoneIsChildOf(I,Collar)) Holding.Emplace(I,Pose[I].GetRelativeTransform(Pose[Chest]));
        for (int32 I=0;I<Clip->Bones.Num();++I)
        {
            const int32 Bone=Ref.FindRawBoneIndex(Clip->Bones[I]);
            if (!Pose.IsValidIndex(Bone)) continue;
            const FTransform Rest=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Bone);
            FTransform Target=Sample.At((bMirror ? Clip->Partner[I] : I)+1);
            if (bMirror) Target=Flip(Target);
            Target.SetRotation((Target.GetRotation()*Rest.GetRotation()).GetNormalized());
            Target.AddToTranslation(FVector(0,0,Floor));
            Target.SetScale3D(Pose[Bone].GetScale3D());
            Pose[Bone].BlendWith(Target,Weight);
        }
        for (const auto& [Bone,Local]:Holding) Pose[Bone]=Local*Pose[Chest];
    }
}
