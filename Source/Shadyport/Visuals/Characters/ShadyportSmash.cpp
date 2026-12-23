#include "ShadyportSmash.h"
#include "ShadyportBodyMesh.h"
#include "ShadyportCharacter.h"
#include "ShadyportGlass.h"
#include "AnimationRuntime.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"

namespace ShadyportSmash
{
    // Seconds: into the gesture, let go, and taken by a shot or another action.
    constexpr double Arrive=.1,LetGo=.14,Taken=.08;
    // The clip is back in the pose of the game this long before the piece opens.
    constexpr double Free=.06;

    struct FKeyPose
    {
        int16 X,Y,Z,QX,QY,QZ,QW;
        FTransform Decode() const { return FTransform(FQuat(QX,QY,QZ,QW).GetNormalized(),FVector(X,Y,Z)*.01); }
    };
    static_assert(sizeof(FKeyPose)==14);

    struct FTake
    {
        uint32 Body=0,Model=0,Low=0,Frames=0;
        float Hold=0;
        // Where the elbow lands, in component space.
        FVector3f Blow=FVector3f::ZeroVector;
        // Track 0 is the way the hips go, the bones follow.
        TArray<FKeyPose> Keys;
    };
    struct FClip
    {
        TArray<FName> Bones;
        // The bone of the other side. None for the weapon arm, which is not recorded.
        TArray<FName> Partner;
        TArray<FTake> Takes;
        float Hz=0;

        bool Load()
        {
            TArray<uint8> Bytes;
            if (!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Shadyport/Motion/Smash.bin")))) return false;
            FMemoryReader R(Bytes);
            ANSICHAR Magic[4]={};
            uint32 Version=0,Count=0,Total=0;
            R.Serialize(Magic,4);
            R<<Version<<Count<<Total<<Hz;
            if (R.IsError() || FMemory::Memcmp(Magic,"SMSH",4) || Version!=1 || !Count || Count>256 || !Total || Total>64 || Hz<10.f) return false;
            for (uint32 I=0;I<Count;++I)
            {
                uint16 Length=0;
                ANSICHAR Raw[96]={};
                R<<Length;
                if (!Length || Length>=sizeof(Raw)) return false;
                R.Serialize(Raw,Length);
                if (R.IsError()) return false;
                FString Name=ANSI_TO_TCHAR(Raw);
                Bones.Add(FName(*Name));
                if (Name.EndsWith(TEXT("_l"))) Name=Name.LeftChop(2)+TEXT("_r");
                Partner.Add(FName(*Name));
            }
            for (uint32 I=0;I<Total;++I)
            {
                auto& Take=Takes.AddDefaulted_GetRef();
                R<<Take.Body<<Take.Model<<Take.Low<<Take.Frames<<Take.Hold<<Take.Blow.X<<Take.Blow.Y<<Take.Blow.Z;
                const int64 Size=int64(Take.Frames)*(Bones.Num()+1)*sizeof(FKeyPose);
                if (R.IsError() || Take.Frames<2 || Take.Frames>2048 || Size>R.TotalSize()-R.Tell()) return false;
                Take.Keys.SetNumUninitialized(int32(Take.Frames)*(Bones.Num()+1));
                R.Serialize(Take.Keys.GetData(),Size);
            }
            return !R.IsError() && R.Tell()==R.TotalSize();
        }
        static const FClip* Get()
        {
            static const FClip* Clip=[]() -> const FClip*
            {
                auto* Loaded=new FClip;
                if (Loaded->Load()) return Loaded;
                UE_LOG(LogTemp,Error,TEXT("Smash: invalid or missing Shadyport/Motion/Smash.bin"));
                delete Loaded;
                return nullptr;
            }();
            return Clip;
        }
        // One blow or two, by the same rule as the glass.
        const FTake* Find(bool bHush,int32 Model,bool bLow,double Length) const
        {
            const FTake* Best=nullptr;
            for (const auto& Take:Takes)
                if (Take.Body==uint32(bHush) && Take.Model==uint32(Model) && Take.Low==uint32(bLow) &&
                    (!Best || (Length>=ShadyportGlass::Twice ? Take.Hold>Best->Hold : Take.Hold<Best->Hold))) Best=&Take;
            return Best;
        }
    };

    // Counted from the end, so the blow lands when the glass breaks, whatever is left of the wait.
    double Time(const AShadyportCharacter& Runner,const FTake& Take)
    {
        const auto& Smash=Runner.Smash;
        return Smash.Cut>=0. ? Smash.Held : FMath::Clamp(double(Take.Hold)-(Smash.End-Runner.Clock()),0.,double(Take.Hold));
    }
    double Ease(double A,double B,double X) { return FMath::SmoothStep(A,B,X); }
    // One at each blow, for the last centimetres to the glass.
    double Near(const FTake& Take,double T)
    {
        double Out=0;
        for (double Blow=Take.Hold-ShadyportGlass::Last;Blow>.3;Blow-=ShadyportGlass::Again)
            Out=FMath::Max(Out,Ease(Blow-.16,Blow-.01,T)*(1.-Ease(Blow+.04,Blow+.2,T)));
        return Out;
    }

    bool Active(const AShadyportCharacter& Runner) { return Runner.Smash.Start>=0. && Runner.Smash.Weight>0.f; }
    double Lead(const FVector& Way,bool bMirror)
    {
        return (bMirror ? -1. : 1.)*FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(ShadyportGlass::Aside/FMath::Max(1.,Way.Size2D()),0.,.9)));
    }

    void Update(AShadyportCharacter& Runner,float Dt)
    {
        auto& Smash=Runner.Smash;
        const bool bAsked=Runner.UnlockGlass && Runner.UnlockStart>0.;
        if (!bAsked && Smash.Start<0.) return;
        auto* Body=Cast<UShadyportBodyMesh>(Runner.GetMesh());
        const auto* Clip=FClip::Get();
        const double Now=Runner.Clock();
        const auto Stop=[&Smash]
        {
            Smash.Start=Smash.Cut=-1;
            Smash.Weight=0.f;
            Smash.bOwns=false;
        };
        // The whole body belongs to something else.
        if (!Body || !Clip || Runner.Out() || Runner.Downed() || Runner.Ride || !Runner.OnFootNow() || Runner.HasCase() || Body->IsSimulatingPhysics())
        {
            Stop();
            return;
        }
        const double ShotAt=Runner.ShownShotAt();
        // The hands belong to something else.
        const bool bBusy=Runner.ReloadUntil>Now || Runner.Utility || Body->Throw.Active() || Runner.Consuming || Runner.Patient;
        const bool bStands=Runner.GetVelocity().Size()<25.;
        if (bAsked && Runner.UnlockStart!=Smash.Seen && Smash.Weight<=0.f && !bBusy && Now-ShotAt>.3)
        {
            Smash.Seen=Runner.UnlockStart;
            // Joined too late for a blow, it only sees the glass break.
            if (Runner.UnlockEnd-Now>=Shortest-.12)
            {
                Stop();
                Smash.Start=Now;
                Smash.End=Runner.UnlockEnd;
                Smash.Model=Runner.UnlockGlass;
                Smash.bMirror=Body->HandMirror()>.5f && !Body->bMotionFree;
                Smash.Low=Runner.bIsCrouched ? 1.f : 0.f;
                Smash.Legs=bStands ? 1.f : 0.f;
            }
        }
        if (Smash.Start<0.) return;
        Smash.Low=FMath::FInterpConstantTo(Smash.Low,Runner.bIsCrouched ? 1.f : 0.f,Dt,1.f/.2f);
        // Hips and knees only join in while the runner stands.
        Smash.Legs=FMath::FInterpConstantTo(Smash.Legs,bStands ? 1.f : 0.f,Dt,7.f);
        const bool bOver=Now>=Smash.End-Free;
        if (Smash.Cut<0. && !bOver)
        {
            const bool bEnded=!bAsked || Runner.UnlockStart!=Smash.Seen,bShot=ShotAt>Smash.Start && Now-ShotAt<.3;
            if (bEnded || bShot || bBusy)
            {
                if (const auto* Take=Clip->Find(Body->Throw.bHush,Smash.Model,Smash.Low>.5f,Smash.End-Smash.Seen)) Smash.Held=Time(Runner,*Take);
                Smash.Cut=Now;
            }
        }
        Smash.bOwns=Smash.Cut<0. && !bOver;
        Smash.Weight=FMath::FInterpConstantTo(Smash.Weight,Smash.bOwns ? 1.f : 0.f,Dt,float(1./(Smash.bOwns ? Arrive : bBusy || Now-ShotAt<.3 ? Taken : LetGo)));
        if (!Smash.bOwns && Smash.Weight<=0.f) Stop();
    }

    // The clip as this skeleton reads it, for each free arm.
    struct FRig
    {
        TWeakObjectPtr<const USkeletalMesh> Mesh;
        TArray<int32> Key[2],Parent;
        TArray<FQuat> Ref;
        int32 Hips=INDEX_NONE,Waist=INDEX_NONE,Chest=INDEX_NONE;
        // Upper arm of the weapon: the right one, and the left one when mirrored.
        int32 Arm[2];
        // Thigh, calf and foot.
        int32 Leg[2][3];
        bool bValid=false;
    };
    const FRig& Rig(const USkeletalMesh& Mesh,const FClip& Clip)
    {
        static FRig Rig;
        const auto& Bones=Mesh.GetRefSkeleton();
        if (Rig.Mesh.Get()==&Mesh && Rig.Parent.Num()==Bones.GetNum()) return Rig;
        Rig=FRig();
        Rig.Mesh=&Mesh;
        for (int32 I=0;I<Bones.GetNum();++I)
        {
            Rig.Key[0].Add(Clip.Bones.IndexOfByKey(Bones.GetBoneName(I)));
            Rig.Key[1].Add(Clip.Partner.IndexOfByKey(Bones.GetBoneName(I)));
            Rig.Parent.Add(Bones.GetParentIndex(I));
            Rig.Ref.Add(FAnimationRuntime::GetComponentSpaceTransformRefPose(Bones,I).GetRotation());
        }
        const auto Find=[&Bones](const TCHAR* Name) { return Bones.FindBoneIndex(Name); };
        Rig.Hips=Find(TEXT("pelvis"));
        Rig.Waist=Find(TEXT("spine_01"));
        Rig.Chest=Find(TEXT("spine_05"));
        Rig.Arm[0]=Find(TEXT("upperarm_r"));
        Rig.Arm[1]=Find(TEXT("upperarm_l"));
        static const TCHAR* const Legs[2][3]={{TEXT("thigh_l"),TEXT("calf_l"),TEXT("foot_l")},{TEXT("thigh_r"),TEXT("calf_r"),TEXT("foot_r")}};
        Rig.bValid=Rig.Hips!=INDEX_NONE && Rig.Waist!=INDEX_NONE && Rig.Chest!=INDEX_NONE && Rig.Arm[0]!=INDEX_NONE && Rig.Arm[1]!=INDEX_NONE;
        for (int32 S=0;S<2;++S)
            for (int32 I=0;I<3;++I)
            {
                Rig.Leg[S][I]=Find(Legs[S][I]);
                Rig.bValid=Rig.bValid && Rig.Leg[S][I]!=INDEX_NONE;
            }
        for (const auto& Keys:Rig.Key)
            for (const int32 Bone:{Rig.Hips,Rig.Waist,Rig.Chest}) Rig.bValid=Rig.bValid && Keys[Bone]!=INDEX_NONE;
        if (!Rig.bValid) UE_LOG(LogTemp,Error,TEXT("Smash: %s misses bones of the gesture"),*Mesh.GetName());
        return Rig;
    }

    struct FSample
    {
        const FTake& Take;
        int32 Width,Index;
        double Alpha;
        bool bMirror;
        FSample(const FTake& InTake,int32 Bones,double Hz,double T,bool bInMirror) : Take(InTake),Width(Bones+1),bMirror(bInMirror)
        {
            const double Frame=FMath::Clamp(T*Hz,0.,double(Take.Frames-1));
            Index=FMath::Min(int32(Frame),int32(Take.Frames)-2);
            Alpha=Frame-Index;
        }
        FTransform Track(int32 At) const
        {
            FTransform Out;
            Out.Blend(Take.Keys[Index*Width+At].Decode(),Take.Keys[(Index+1)*Width+At].Decode(),Alpha);
            if (!bMirror) return Out;
            const FVector P=Out.GetLocation();
            const FQuat Q=Out.GetRotation();
            return FTransform(FQuat(Q.X,-Q.Y,-Q.Z,Q.W),FVector(-P.X,P.Y,P.Z));
        }
    };

    void Turn(TArray<FTransform>& Pose,const FReferenceSkeleton& Ref,int32 Joint,const FQuat& By)
    {
        const FVector Pivot=Pose[Joint].GetLocation();
        for (int32 I=Joint;I<Pose.Num();++I)
            if (I==Joint || Ref.BoneIsChildOf(I,Joint))
            {
                Pose[I].SetLocation(Pivot+By.RotateVector(Pose[I].GetLocation()-Pivot));
                Pose[I].SetRotation((By*Pose[I].GetRotation()).GetNormalized());
            }
    }
    // The hips go and both feet stay where they were.
    void Sink(TArray<FTransform>& Pose,const FReferenceSkeleton& Ref,const FRig& Bones,const FVector& Way,const FVector& Ahead)
    {
        FVector Knee[2],Foot[2];
        FQuat Sole[2];
        for (int32 S=0;S<2;++S)
        {
            Knee[S]=Pose[Bones.Leg[S][1]].GetLocation();
            Foot[S]=Pose[Bones.Leg[S][2]].GetLocation();
            Sole[S]=Pose[Bones.Leg[S][2]].GetRotation();
        }
        for (int32 I=Bones.Hips;I<Pose.Num();++I)
            if (I==Bones.Hips || Ref.BoneIsChildOf(I,Bones.Hips)) Pose[I].AddToTranslation(Way);
        for (int32 S=0;S<2;++S)
        {
            const int32* Leg=Bones.Leg[S];
            const auto At=[&Pose](int32 Bone) { return Pose[Bone].GetLocation(); };
            const FVector Top=At(Leg[0]),Line=Foot[S]-Top;
            const double A=FVector::Distance(At(Leg[1]),Top),B=FVector::Distance(At(Leg[2]),At(Leg[1]));
            const double Long=FMath::Clamp(Line.Size(),10.,(A+B)*.998);
            const FVector Axis=Line.GetSafeNormal(),Out=(FVector::VectorPlaneProject(Knee[S]+Ahead*9.-Top,Axis)).GetSafeNormal();
            const double Along=(A*A-B*B+Long*Long)/(2.*Long);
            const FVector Bend=Top+Axis*Along+Out*FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
            Turn(Pose,Ref,Leg[0],FQuat::FindBetweenVectors(At(Leg[1])-Top,Bend-Top));
            Turn(Pose,Ref,Leg[1],FQuat::FindBetweenVectors(At(Leg[2])-At(Leg[1]),Top+Axis*Long-At(Leg[1])));
            Turn(Pose,Ref,Leg[2],Sole[S]*Pose[Leg[2]].GetRotation().Inverse());
        }
    }

    void Apply(TArray<FTransform>& Pose,const USkeletalMesh& Mesh,AShadyportCharacter& Runner,double Turned)
    {
        const auto& Smash=Runner.Smash;
        const auto* Clip=FClip::Get();
        if (!Clip || Smash.Weight<=0.f) return;
        const FRig& Bones=Rig(Mesh,*Clip);
        const int32 Num=Pose.Num();
        if (!Bones.bValid || Num!=Bones.Parent.Num()) return;
        auto* Body=CastChecked<UShadyportBodyMesh>(Runner.GetMesh());
        const auto& Ref=Mesh.GetRefSkeleton();
        const double Length=Smash.End-Smash.Seen;
        const FTake* Takes[2]={Clip->Find(Body->Throw.bHush,Smash.Model,false,Length),Clip->Find(Body->Throw.bHush,Smash.Model,true,Length)};
        if (!Takes[0] || !Takes[1]) return;
        const TArray<int32>& Keys=Bones.Key[Smash.bMirror ? 1 : 0];
        const double Low=Ease(0.,1.,Smash.Low),T=Time(Runner,*Takes[0]);
        const FSample High(*Takes[0],Clip->Bones.Num(),Clip->Hz,T,Smash.bMirror),Down(*Takes[1],Clip->Bones.Num(),Clip->Hz,T,Smash.bMirror);
        const auto Track=[&](int32 At)
        {
            if (Low<=0.) return High.Track(At);
            if (Low>=1.) return Down.Track(At);
            FTransform Out;
            Out.Blend(High.Track(At),Down.Track(At),Low);
            return Out;
        };
        // Rotations are recorded as component-space changes from bind, so no bone roll is baked in.
        TArray<FTransform,TInlineAllocator<128>> Solved;
        Solved.SetNum(Num);
        for (int32 I=0;I<Num;++I)
            if (const int32 Key=Keys[I];Key!=INDEX_NONE)
            {
                Solved[I]=Track(Key+1);
                Solved[I].SetRotation((Solved[I].GetRotation()*Bones.Ref[I]).GetNormalized());
            }

        const double Weight=Ease(0.,1.,Smash.Weight);
        TArray<FTransform,TInlineAllocator<128>> Live;
        Live.Append(Pose);
        const FQuat Facing(FVector::UpVector,FMath::DegreesToRadians(Turned));
        if (const double Legs=Weight*Smash.Legs;Legs>.001)
        {
            // The recorded way of the hips, and the few centimetres between where the runner stands and where the study did.
            const FVector Blow=FMath::Lerp(FVector(Takes[0]->Blow),FVector(Takes[1]->Blow),Low);
            const FVector Glass=Facing.UnrotateVector(Body->GetComponentTransform().InverseTransformPosition(Runner.UnlockAt));
            const FVector Miss(FMath::Clamp(Glass.X-(Smash.bMirror ? -Blow.X : Blow.X),-5.,5.),FMath::Clamp(Glass.Y-Blow.Y,-6.,10.),0);
            const FVector Way=Track(0).GetLocation()+Miss*Near(*Takes[0],T);
            Sink(Pose,Ref,Bones,Facing.RotateVector(Way*Legs),Facing.RotateVector(FVector::RightVector));
        }

        // Mixed joint by joint from the waist up, so nothing changes length. The weapon arm is not in the clip and follows the chest.
        TArray<bool,TInlineAllocator<128>> Upper;
        Upper.Init(false,Num);
        const auto Plain=[](FTransform In) { In.SetScale3D(FVector::OneVector); return In; };
        for (int32 I=Bones.Waist;I<Num;++I)
        {
            const int32 Parent=Bones.Parent[I];
            Upper[I]=I==Bones.Waist || (Parent>=0 && Upper[Parent]);
            if (!Upper[I]) continue;
            const FVector Scale=Pose[I].GetScale3D();
            FTransform To=Plain(Live[I]).GetRelativeTransform(Plain(Live[Parent]));
            if (Keys[I]!=INDEX_NONE && Keys[Parent]!=INDEX_NONE)
            {
                const FTransform From=To;
                To.Blend(From,Solved[I].GetRelativeTransform(Solved[Parent]),Weight);
            }
            Pose[I]=To*Plain(Pose[Parent]);
            Pose[I].NormalizeRotation();
            Pose[I].SetScale3D(Scale);
        }
        // The weapon turns with the chest but never leans with it, so the raised barrel stays out of the furniture.
        const FQuat Moved=Pose[Bones.Chest].GetRotation()*Live[Bones.Chest].GetRotation().Inverse();
        const FQuat Yaw=FQuat(0,0,Moved.Z,Moved.W).GetNormalized();
        const int32 Arm=Bones.Arm[Smash.bMirror ? 1 : 0];
        Turn(Pose,Ref,Arm,(Yaw*Live[Arm].GetRotation()*Pose[Arm].GetRotation().Inverse()).GetNormalized());
    }
}
