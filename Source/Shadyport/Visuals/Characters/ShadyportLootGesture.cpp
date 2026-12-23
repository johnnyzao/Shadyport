#include "ShadyportLootGesture.h"
#include "ShadyportBodyMesh.h"
#include "ShadyportCaldera.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportFieldGrid.h"
#include "ShadyportShipyard.h"
#include "ShadyportTradeRules.h"
#include "ShadyportWearPack.h"
#include "AnimationRuntime.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"

namespace ShadyportLootGesture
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

    FTransform Flip(const FTransform& In)
    {
        const FVector P=In.GetLocation();
        const FQuat Q=In.GetRotation();
        return FTransform(FQuat(Q.X,-Q.Y,-Q.Z,Q.W),FVector(-P.X,P.Y,P.Z),In.GetScale3D());
    }

    // Track 0 is the object in the hand, the bones follow.
    struct FClip
    {
        TArray<FName> Bones;
        TArray<int32> Partner;
        TArray<FKeyPose> Keys;
        int32 Frames=0;

        bool Load()
        {
            TArray<uint8> Bytes;
            if (!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Shadyport/Motion/ShoulderCash.bin")))) return false;
            FMemoryReader R(Bytes);
            ANSICHAR Magic[4]={};
            uint32 Version=0,Count=0,Total=0,Kinds=0;
            float Hz=0,Seconds=0,Grab=0,Release=0,Hidden=0;
            R.Serialize(Magic,4);
            R<<Version<<Count<<Total<<Kinds<<Hz<<Seconds<<Grab<<Release<<Hidden;
            if (R.IsError() || FMemory::Memcmp(Magic,"CASH",4) || Version!=1 || !Count || Count>256 || Total<2 || Total>1024 || Kinds!=1 ||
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
            Keys.SetNumUninitialized(Frames*(Bones.Num()+1));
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
                UE_LOG(LogTemp,Error,TEXT("LootGesture: invalid or missing Shadyport/Motion/ShoulderCash.bin"));
                delete Loaded;
                return nullptr;
            }();
            return Clip;
        }
    };

    struct FSample
    {
        const FClip& Clip;
        int32 Index;
        double Alpha;
        bool bMirror;
        FSample(const FClip& InClip,double T,bool bInMirror) : Clip(InClip),bMirror(bInMirror)
        {
            const double Frame=FMath::Clamp(T,0.,1.)*(Clip.Frames-1);
            Index=FMath::Min(FMath::FloorToInt(Frame),Clip.Frames-2);
            Alpha=Frame-Index;
        }
        FTransform Track(int32 At) const
        {
            const int32 Width=Clip.Bones.Num()+1;
            const FKeyPose* Key=&Clip.Keys[Index*Width+At];
            FTransform Out;
            Out.Blend(Key->Decode(),Key[Width].Decode(),Alpha);
            return bMirror ? Flip(Out) : Out;
        }
        // Rotations are recorded as component-space changes from bind, so neither the FBX bone roll
        // nor the game root is baked twice.
        FTransform Bone(int32 I,const FReferenceSkeleton& Ref,int32 Bone,double Floor) const
        {
            FTransform Out=Track((bMirror ? Clip.Partner[I] : I)+1);
            Out.SetRotation((Out.GetRotation()*FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Bone).GetRotation()).GetNormalized());
            Out.AddToTranslation(FVector(0,0,Floor));
            return Out;
        }
    };

    UStaticMesh* Model(uint8 Kind,int32 Count,const FVector& At)
    {
        using namespace ShadyportTrade;
        const auto Load=[](const TCHAR* Path) { return LoadObject<UStaticMesh>(nullptr,Path,nullptr,LOAD_NoWarn|LOAD_Quiet); };
        UStaticMesh* Mesh=nullptr;
        if (ShadyportFieldGrid::IsWeapon(Kind)) Mesh=Load(*Shipyard::Designs[Kind-ShadyportFieldGrid::WeaponBase].MeshPath());
        else if (ShadyportFieldGrid::IsUtility(Kind)) Mesh=Caldera::Model(Kind-ShadyportFieldGrid::UtilityBase);
        else switch (Kind)
        {
        case ShadyportFieldGrid::Cash:
            Mesh=Load(Count>=ShadyportFieldGrid::CashStack ? TEXT("/Game/Shadyport/Equipment/Cash/SM_CashBrick") : TEXT("/Game/Shadyport/Equipment/Cash/SM_CashStack"));
            break;
        case Plate: Mesh=Load(TEXT("/Game/Shadyport/Equipment/ArmorPlate/SM_ArmorPlate")); break;
        case Cocaine: Mesh=Load(TEXT("/Game/Shadyport/Equipment/Cocaine/SM_Cocaine")); break;
        case MedicKit: Mesh=Load(TEXT("/Game/Shadyport/Equipment/MedicKit/SM_MedicKit_Closed")); break;
        case Pills: Mesh=Load(TEXT("/Game/Shadyport/Equipment/Pills/SM_Pills")); break;
        case RepairKit: Mesh=Load(TEXT("/Game/Shadyport/Equipment/RepairKit/HD/SM_RepairKit_Case")); break;
        case 112:
        {
            // Places on a board are 19 cm apart, so neighbours differ.
            static const TCHAR* const Bottles[]={TEXT("Whisky"),TEXT("Wine"),TEXT("Rum"),TEXT("Gin"),TEXT("Flask")};
            const int32 Place=FMath::RoundToInt32((At.X+At.Y)/19.)+2*FMath::RoundToInt32(At.Z/36.);
            Mesh=Load(*FString::Printf(TEXT("/Game/Shadyport/Environments/Interiors/SM_ShelfGoods_%s"),Bottles[(Place%5+5)%5]));
            break;
        }
        case 113: Mesh=Load(TEXT("/Game/Shadyport/Environments/Interiors/SM_ShelfGoods_Tin")); break;
        case 114: Mesh=Load(TEXT("/Game/Shadyport/Environments/Interiors/SM_ShelfGoods_Perfume")); break;
        case 119: Mesh=Load(TEXT("/Game/Shadyport/Environments/Interiors/SM_ShelfGoods_Carton")); break;
        case Syringe: Mesh=Load(TEXT("/Game/Shadyport/Equipment/Syringe/SM_Syringe")); break;
        }
        if (!Mesh) Mesh=Load(TEXT("/Game/Shadyport/Equipment/LootSack/SM_LootSack"));
        return Mesh ? Mesh : Load(TEXT("/Game/Shadyport/Equipment/Duffel/SM_Duffel_Drop"));
    }

    double Now(const AShadyportCharacter& Runner) { return Runner.GetWorld()->GetTimeSeconds(); }
    constexpr double Fade=.12;

    // Both hands belong to something else.
    bool Busy(const AShadyportCharacter& Runner)
    {
        return Runner.Out() || Runner.Downed() || Runner.Ride || !Runner.OnFootNow() || Runner.HasCase() || Runner.Utility ||
            Runner.ShowConsumeGesture() || Runner.Drinking() || Runner.ReloadUntil>Runner.Clock();
    }
    void Clear(FShadyportLootThrow& Loot)
    {
        if (auto* Object=Loot.Object.Get()) Object->DestroyComponent();
        Loot.Object.Reset();
        if (Loot.Item.Sweep) ShadyportShelfSweep::GiveBack(*Loot.Item.Sweep);
    }
    void Forget(FShadyportLootThrow& Loot)
    {
        if (Loot.Next && Loot.Next->Sweep) ShadyportShelfSweep::GiveBack(*Loot.Next->Sweep);
        Loot.Next.Reset();
    }
    double Length(const FShadyportLootThrow& Loot) { return Loot.Item.Sweep ? ShadyportShelfSweep::Seconds(*Loot.Item.Sweep) : Duration; }
    // The upper body goes with the hips, and the clip turns those ahead as the legs join in.
    double Heading(const FShadyportLootThrow& Loot,double Turned) { return Turned*(1.-Loot.Legs); }
    void Begin(AShadyportCharacter& Runner,const FShadyportLootThrow::FItem& Item)
    {
        auto& Loot=Runner.Loot;
        Clear(Loot);
        auto* Body=Cast<UShadyportBodyMesh>(Runner.GetMesh());
        if (!Body) return;
        Loot.Item=Item;
        Loot.Start=Now(Runner);
        Loot.Cancelled=-1;
        // The free hand is chosen once and stays the same until the gesture ends.
        Loot.bMirror=Body->HandMirror()>.5f && !Body->bMotionFree;
        if (Loot.Item.Sweep) ShadyportShelfSweep::Begin(*Loot.Item.Sweep,Runner,Loot.bMirror);
        auto* Object=NewObject<UStaticMeshComponent>(&Runner);
        Object->SetMobility(EComponentMobility::Movable);
        Object->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Object->SetGenerateOverlapEvents(false);
        Object->SetCanEverAffectNavigation(false);
        Object->SetOwnerNoSee(Body->bOwnerNoSee);
        Object->SetVisibility(false);
        if (Loot.Item.Sweep) Object->SetCastShadow(false);
        Object->SetStaticMesh(Loot.Item.Mesh.Get());
        Object->SetupAttachment(Body);
        Object->RegisterComponent();
        Loot.Object=Object;
    }
    void Play(AShadyportCharacter& Runner,uint8 Kind,int32 Count,const FTransform& Home,bool bInside)
    {
        if (Runner.GetNetMode()==NM_DedicatedServer || !FApp::CanEverRender() || !FClip::Get() || Busy(Runner)) return;
        FShadyportLootThrow::FItem Item;
        Item.Mesh=Model(Kind,Count,Home.GetLocation());
        Item.Home=Home;
        Item.bInside=bInside;
        if (!Item.Mesh.IsValid()) return;
        const double T=Phase(Runner);
        if (T>=0. && T<1. && Runner.Loot.Cancelled<0)
        {
            Forget(Runner.Loot);
            Runner.Loot.Next=Item;
        }
        else Begin(Runner,Item);
    }
    void PlayShelf(AShadyportCharacter& Runner,AShadyportFieldCache& Shelf,const TArray<uint8>& Places)
    {
        if (Runner.GetNetMode()==NM_DedicatedServer || !FApp::CanEverRender() || !FClip::Get() || Busy(Runner)) return;
        auto& Loot=Runner.Loot;
        const bool bWaits=Loot.Start>=0 && Loot.Cancelled<0;
        FShadyportLootThrow::FItem Item;
        Item.Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Equipment/LootSack/SM_LootSack_Open"),nullptr,LOAD_NoWarn|LOAD_Quiet);
        if (!Item.Mesh.IsValid()) return;
        Item.Sweep=ShadyportShelfSweep::Make(Runner,Shelf,Places,bWaits ? FMath::Max(0.,Length(Loot)-(Now(Runner)-Loot.Start)) : 0.);
        if (!Item.Sweep) return;
        if (bWaits)
        {
            Forget(Loot);
            Loot.Next=Item;
        }
        else Begin(Runner,Item);
    }
    void Cancel(AShadyportCharacter& Runner)
    {
        auto& Loot=Runner.Loot;
        Forget(Loot);
        if (Loot.Start<0 || Loot.Cancelled>=0) return;
        Loot.Cancelled=Now(Runner);
        Clear(Loot);
    }
    void StopShelf(AShadyportCharacter& Runner)
    {
        if (Runner.Loot.Next && Runner.Loot.Next->Sweep) Forget(Runner.Loot);
        if (Runner.Loot.Item.Sweep) Cancel(Runner);
    }
    void Update(AShadyportCharacter& Runner,float Dt)
    {
        auto& Loot=Runner.Loot;
        if (Loot.Start<0) return;
        if (Busy(Runner)) Cancel(Runner);
        // Legs and hips only join in while the runner stands. On the move the upper body does it alone.
        const bool bStands=!Runner.bIsCrouched && Runner.GetVelocity().Size()<25.;
        Loot.Legs=Loot.Start==Now(Runner) ? float(bStands) : FMath::FInterpConstantTo(Loot.Legs,float(bStands),Dt,7.f);
        if (Loot.Item.Sweep && Loot.Cancelled<0) ShadyportShelfSweep::Tend(*Loot.Item.Sweep,Runner,Now(Runner)-Loot.Start,Dt);
        if (Loot.Cancelled>=0 ? Now(Runner)-Loot.Cancelled<Fade : Now(Runner)-Loot.Start<Length(Loot)) return;
        Clear(Loot);
        Loot.Item.Sweep.Reset();
        Loot.Start=Loot.Cancelled=-1;
        if (Loot.Next)
        {
            const FShadyportLootThrow::FItem Item=*Loot.Next;
            Loot.Next.Reset();
            Begin(Runner,Item);
        }
    }
    double Phase(const AShadyportCharacter& Runner)
    {
        const auto& Loot=Runner.Loot;
        if (Loot.Start<0) return -1.;
        const double T=Now(Runner)-Loot.Start;
        return FMath::Clamp((Loot.Item.Sweep ? ShadyportShelfSweep::ClipTime(*Loot.Item.Sweep,T) : T)/Duration,0.,1.);
    }
    bool Waiting(const AShadyportCharacter& Runner)
    {
        const auto* PC=Cast<AShadyportPlayerController>(Runner.GetController());
        return Runner.Loot.Next.IsSet() || (PC && PC->bCashHeld && PC->CashBalance>0);
    }
    FQuat Turn(const UStaticMesh& Mesh)
    {
        const FVector Size=Mesh.GetBoundingBox().GetSize();
        return Size.Y>Size.X ? FQuat(FVector::UpVector,UE_DOUBLE_HALF_PI) : FQuat::Identity;
    }

    void Apply(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const AShadyportCharacter& Runner,double Floor,double Turned)
    {
        const auto* Clip=FClip::Get();
        const double T=Phase(Runner);
        if (!Clip || T<0.) return;
        const auto& Loot=Runner.Loot;
        const FSample Sample(*Clip,T,Loot.bMirror);
        double Weight=FMath::SmoothStep(0.,.09,T)*(1.-FMath::SmoothStep(.91,1.,T));
        if (Loot.Cancelled>=0) Weight*=1.-FMath::Clamp((Now(Runner)-Loot.Cancelled)/Fade,0.,1.);
        const int32 Chest=Ref.FindBoneIndex(TEXT("spine_05")),Collar=Ref.FindBoneIndex(Loot.bMirror ? TEXT("clavicle_l") : TEXT("clavicle_r"));
        const int32 Hips=Ref.FindBoneIndex(TEXT("pelvis")),Waist=Ref.FindBoneIndex(TEXT("spine_01")),HipKey=Clip->Bones.IndexOfByKey(FName(TEXT("pelvis")));
        if (!Pose.IsValidIndex(Chest) || !Pose.IsValidIndex(Collar) || !Pose.IsValidIndex(Hips) || Waist==INDEX_NONE || HipKey==INDEX_NONE) return;
        TArray<TPair<int32,FTransform>,TInlineAllocator<64>> Holding;
        for (int32 I=0;I<Pose.Num();++I)
            if (I==Collar || Ref.BoneIsChildOf(I,Collar)) Holding.Emplace(I,Pose[I].GetRelativeTransform(Pose[Chest]));
        // The torso bends from wherever the hips are.
        const FTransform ClipHips=Sample.Bone(HipKey,Ref,Hips,Floor);
        FTransform Base=Pose[Hips];
        Base.SetScale3D(FVector::OneVector);
        Base.BlendWith(ClipHips,Loot.Legs);
        for (int32 I=0;I<Clip->Bones.Num();++I)
        {
            const int32 Bone=Ref.FindRawBoneIndex(Clip->Bones[I]);
            if (!Pose.IsValidIndex(Bone)) continue;
            const bool bUpper=Bone==Waist || Ref.BoneIsChildOf(Bone,Waist);
            FTransform Target=Sample.Bone(I,Ref,Bone,Floor);
            if (bUpper) Target=Target.GetRelativeTransform(ClipHips)*Base;
            Target.SetScale3D(Pose[Bone].GetScale3D());
            Pose[Bone].BlendWith(Target,bUpper ? Weight : Weight*Loot.Legs);
        }
        for (const auto& [Bone,Local]:Holding) Pose[Bone]=Local*Pose[Chest];
        if (Loot.Item.Sweep)
            ShadyportShelfSweep::Apply(Pose,*Loot.Item.Sweep,Runner,Now(Runner)-Loot.Start,Heading(Loot,Turned),
                Loot.Cancelled<0 ? 1. : 1.-FMath::Clamp((Now(Runner)-Loot.Cancelled)/Fade,0.,1.));
    }

    // Moves a box out of the head, the neck, the torso and the free arm, whatever its size and the pose. Sizes in cm.
    FVector KeepOut(FVector Centre,const FQuat& Facing,const FVector& Half,TArrayView<const FTransform> Pose,const FReferenceSkeleton& Ref,bool bMirror)
    {
        const auto At=[&](const TCHAR* Bone)
        {
            const int32 I=Ref.FindBoneIndex(Bone);
            return Pose.IsValidIndex(I) ? Pose[I].GetLocation() : FVector::ZeroVector;
        };
        const FVector Neck=At(TEXT("neck_01")),Head=At(TEXT("head")),Up=(Head-Neck).GetSafeNormal();
        const FVector Left=At(TEXT("upperarm_l")),Right=At(TEXT("upperarm_r"));
        const FVector Waist=At(TEXT("spine_03")),Chest=At(TEXT("spine_05"));
        const FVector Back=((Chest-Waist)^(Right-Left)).GetSafeNormal()*6.;
        const struct { FVector From,To; double Radius; } Parts[]={
            {Waist,Chest,14.5},
            {Waist+Back,(Chest+Neck)*.5+Back,14.5},
            {Left,Right,9.},
            {bMirror ? Right : Left,At(bMirror ? TEXT("lowerarm_r") : TEXT("lowerarm_l")),6.5},
            {Neck,Head,8.},
            {Head+Up*3.,Head+Up*12.,11.}};
        for (int32 Pass=0;Pass<5;++Pass)
            for (const auto& Part:Parts)
            {
                const FVector Away=Centre-FMath::ClosestPointOnSegment(Centre,Part.From,Part.To);
                const double Distance=Away.Size();
                if (Distance<.1) continue;
                const FVector Side=Facing.UnrotateVector(Away/Distance).GetAbs();
                Centre+=Away/Distance*FMath::Max(0.,Part.Radius+(Side|Half)+1.-Distance);
            }
        return Centre;
    }

    void Place(TArrayView<const FTransform> Pose,const FReferenceSkeleton& Ref,const AShadyportCharacter& Runner,double Floor,double Turned)
    {
        const auto& Loot=Runner.Loot;
        const auto* Clip=FClip::Get();
        auto* Object=Loot.Object.Get();
        const double T=Phase(Runner);
        const UStaticMesh* Mesh=Object ? Object->GetStaticMesh().Get() : nullptr;
        const int32 Chest=Ref.FindBoneIndex(TEXT("spine_05")),ChestKey=Clip ? Clip->Bones.IndexOfByKey(FName(TEXT("spine_05"))) : INDEX_NONE;
        if (!Mesh || !Pose.IsValidIndex(Chest) || ChestKey==INDEX_NONE) return;
        const double Since=Now(Runner)-Loot.Start;
        const bool bShow=(Loot.Item.Sweep ? Since>ShadyportShelfSweep::Appears : T>=Leave) && T<Stowed;
        if (Object->IsVisible()!=bShow) Object->SetVisibility(bShow);
        if (!bShow) return;
        // The recorded path goes with the chest, so it stays in the hand while the runner moves.
        FTransform Breast=Pose[Chest];
        Breast.SetScale3D(FVector::OneVector);
        const auto Path=[&](double At)
        {
            const FSample Sample(*Clip,At,Loot.bMirror);
            FTransform Out=Sample.Track(0);
            Out.AddToTranslation(FVector(0,0,Floor));
            return Out.GetRelativeTransform(Sample.Bone(ChestKey,Ref,Chest,Floor))*Breast;
        };
        const FTransform World=Object->GetAttachParent()->GetComponentTransform();
        // The bag never hangs exactly where it did when the path was recorded.
        const auto ToMouth=[&]()
        {
            FVector Mouth;
            return ShadyportWearPack::Mouth(Runner,Mouth) ?
                (World.InverseTransformPosition(Mouth)-Path(Stowed).GetLocation())*FMath::SmoothStep(Drop,Drop+.16,T) : FVector::ZeroVector;
        };
        if (Loot.Item.Sweep)
        {
            ShadyportShelfSweep::Place(Pose,*Loot.Item.Sweep,Runner,Since,Heading(Loot,Turned),Path(T).GetLocation()+ToMouth(),*Object);
            return;
        }
        const FBox Box=Mesh->GetBoundingBox();
        const FQuat Lay=Turn(*Mesh);
        FVector Size=Box.GetSize();
        if (Size.Y>Size.X) Swap(Size.X,Size.Y);
        // Largest object the hand carries, in centimetres: across, forward and up. Anything bigger shrinks to fit.
        // It is smaller by the time it passes between the hand and the head.
        const auto Within=[&](const FVector& Room)
        {
            return FMath::Min(1.,FMath::Min3(Room.X/FMath::Max(.1,Size.X),Room.Y/FMath::Max(.1,Size.Y),Room.Z/FMath::Max(.1,Size.Z)));
        };
        const double Fit=FMath::Lerp(Within(FVector(36,18,17)),Within(FVector(22,12,12)),FMath::SmoothStep(Take,Take+.18/Duration,T));
        const FTransform Hand=Path(T);
        // It shrinks again on the way into the bag.
        const double Fall=FMath::SmoothStep(Drop+.10/Duration,Drop+.32/Duration,T);
        // Tall objects hang from the palm.
        FVector Centre=Hand.GetLocation()+Hand.GetRotation().RotateVector(FVector(0,0,FMath::Min(0.,4.5-Size.Z*Fit*.5)*(1.-Fall)));
        FQuat Facing=Hand.GetRotation()*Lay;
        double Scale=Fit*(1.-.55*Fall);
        Centre+=ToMouth();
        const double Free=FMath::SmoothStep(Take,Take+.10/Duration,T)*(1.-FMath::SmoothStep(.88/Duration,.96/Duration,T));
        if (Free>0.) Centre=FMath::Lerp(Centre,KeepOut(Centre,Facing,Box.GetSize()*Scale*.5,Pose,Ref,Loot.bMirror),Free);
        const double Jump=FMath::SmoothStep(Leave,Take,T);
        if (Jump<1.)
        {
            const FTransform Home=Loot.Item.Home.GetRelativeTransform(World);
            Centre=FMath::Lerp(Home.GetLocation(),Centre,Jump);
            Facing=FQuat::Slerp(Home.GetRotation(),Facing,Jump);
            Scale=FMath::Lerp(Loot.Item.bInside ? Fit*.35 : 1.,Scale,Jump);
        }
        Object->SetRelativeTransform(FTransform(Facing,Centre-Facing.RotateVector(Box.GetCenter()*Scale),FVector(Scale)));
    }
}
