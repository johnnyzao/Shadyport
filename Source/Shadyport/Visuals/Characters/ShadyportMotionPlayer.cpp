#include "ShadyportMotionPlayer.h"
#include "ShadyportConsume.h"
#include "ShadyportCharacter.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Serialization/MemoryReader.h"
#include <atomic>

namespace Gesture11
{
    struct FClip
    {
        float Duration=0;
        int32 Frames=0;
        TArray<float> Data;
        // Average rotation of each track, the centre the upper body settles around.
        TArray<FQuat> Mean;
    };

    // Where a library's air clips are cut, in seconds of its own clips. The defaults are Gesture 11's.
    // Jump and RunningJump reach the apex at half their span and touch down at its end.
    struct FAirTiming
    {
        double JumpTakeoff=.355, JumpSpan=.59, FallSpan=.76;
        double RunTakeoff=.71, RunSpan=.14+6./13., RunLand=.85+6./13., RunEnd=1.8+6./13., RunCommit=1.48;
        double LandEnd=.68, LandCommit=.13;
        // A looping fall holds a drop longer than a jump instead of freezing on its last frame,
        // and its clips are separate takes: they cross-fade instead of continuing each other.
        bool bFallLoops=false;
    };

    // One clip after its header: samples at 60 Hz, pelvis translation then local rotations.
    bool ReadClip(FMemoryReader& Reader,FClip& Clip,int32 Width,uint32 Bones)
    {
        Reader << Clip.Duration << Clip.Frames;
        if (!(Clip.Duration>0 && Clip.Duration<=5) || Clip.Frames<2 || Clip.Frames>302) return false;
        Clip.Data.SetNumUninitialized(Width*Clip.Frames);
        Reader.Serialize(Clip.Data.GetData(),Clip.Data.Num()*sizeof(float));
        if (Reader.IsError()) return false;
        for (float V:Clip.Data) if (!FMath::IsFinite(V)) return false;
        for (int32 J=0;J<Clip.Frames;++J)
        {
            const float* P=Clip.Data.GetData()+J*Width;
            if (FMath::Abs(P[0]-FMath::Min(J/60.f,Clip.Duration))>.0001f) return false;
            for (int32 K=5;K<Width;K+=4)
                if (!FQuat(P[K],P[K+1],P[K+2],P[K+3]).IsNormalized()) return false;
        }
        Clip.Mean.SetNum(Bones);
        for (uint32 K=0;K<Bones;++K)
        {
            const float* F=Clip.Data.GetData()+5+4*K;
            const FQuat First(F[0],F[1],F[2],F[3]);
            FVector4 Sum(0,0,0,0);
            for (int32 J=0;J<Clip.Frames;++J)
            {
                const float* Q=F+J*Width;
                const double Sign=First.X*Q[0]+First.Y*Q[1]+First.Z*Q[2]+First.W*Q[3]<0 ? -1. : 1.;
                Sum+=FVector4(Q[0],Q[1],Q[2],Q[3])*Sign;
            }
            Clip.Mean[K]=FQuat(Sum.X,Sum.Y,Sum.Z,Sum.W).GetNormalized();
        }
        return true;
    }

    struct FLibrary
    {
        TArray<FName> Names;
        TArray<bool> Quiet;
        FClip Clips[SlotCount];
        int32 Width=0;
        bool Valid=false;

        FLibrary()
        {
            if (!(Valid=Load()))
                UE_LOG(LogTemp,Error,TEXT("Gesture11: invalid or missing motion library"));
        }

        bool Load()
        {
            TArray<uint8> Bytes;
            if (!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Shadyport/Motion/Gesto11.bin")))) return false;
            FMemoryReader Reader(Bytes);
            uint32 Magic=0,Version=0,Bones=0,Num=0;
            float Hz=0;
            Reader << Magic << Version << Bones << Num << Hz;
            if (Magic!=0x42313147 || Version!=1 || !Bones || Bones>512 || Num!=Count || Hz!=60) return false;
            Width=5+4*Bones;
            for (uint32 I=0;I<Bones;++I)
            {
                uint16 Length=0;
                Reader << Length;
                ANSICHAR Name[128]={};
                if (!Length || Length>=sizeof(Name)) return false;
                Reader.Serialize(Name,Length);
                if (Reader.IsError()) return false;
                const FName Key(ANSI_TO_TCHAR(Name));
                if (Names.Contains(Key)) return false;
                Names.Add(Key);
                static const FName Settle[]={TEXT("spine_03"),TEXT("spine_04"),TEXT("spine_05"),TEXT("neck_01"),
                    TEXT("neck_02"),TEXT("head"),TEXT("clavicle_l"),TEXT("clavicle_r")};
                bool bQuiet=false;
                for (const FName& S:Settle) bQuiet|=S==Key;
                Quiet.Add(bQuiet);
            }
            for (int32 I=0;I<SlotCount;++I)
            {
                if (!IsClip(I)) continue;
                FClip& Clip=Clips[I];
                int32 Id=-1;
                Reader << Id;
                if (Id!=I || !ReadClip(Reader,Clip,Width,Bones)) return false;
            }
            UE_LOG(LogTemp,Display,TEXT("Gesture11: loaded %d clips, %d tracks at 60 Hz"),Count,Names.Num());
            return Reader.AtEnd();
        }

        // Calm keeps that share of the clip's sway on the upper spine, neck and collars: the head
        // and shoulders stay readable instead of rocking with every breath or stride.
        void Sample(const FClip& Clip,double Time,const TArray<int32>& Map,int32 Hips,TArray<FTransform>& Pose,double Calm=1.) const
        {
            const int32 Index=FMath::Clamp(FMath::FloorToInt(Time*60.),0,Clip.Frames-2);
            const float* A=Clip.Data.GetData()+Width*Index;
            const float* B=A+Width;
            const double T=FMath::Clamp((Time-A[0])/FMath::Max(1.e-8,double(B[0]-A[0])),0.,1.);
            // Jump height comes from CharacterMovement, never add it twice.
            Pose[Hips].SetTranslation(FMath::Lerp(FVector(A[1],A[2],A[3]-A[4]),FVector(B[1],B[2],B[3]-B[4]),T));
            for (int32 I=0;I<Map.Num();++I)
            {
                const int32 K=5+4*I;
                const FQuat From(A[K],A[K+1],A[K+2],A[K+3]),To(B[K],B[K+1],B[K+2],B[K+3]);
                FQuat Q=FQuat::Slerp(From,To,T).GetNormalized();
                if (Calm<1. && Quiet[I]) Q=FQuat::Slerp(Clip.Mean[I],Q,Calm).GetNormalized();
                Pose[Map[I]].SetRotation(Q);
            }
        }
    };

    const FLibrary& Library()
    {
        static const FLibrary Data;
        return Data;
    }

    // Alternative air clips for comparison (Salto A/B): jump, fall, landing and running jump baked
    // from another source onto the same tracks as Gesture 11, with their own cut points.
    // Content/Shadyport/Motion/SaltoGASP.bin: 'GASP', version 1, the Gesture 11 track names in order,
    // ten cut points and the looping flag, then the clips (id, duration, frames, samples).
    struct FOverlay
    {
        FClip Clips[SlotCount];
        bool Has[SlotCount]={};
        FAirTiming Air;
        FDateTime Stamp;

        static FString Path() { return FPaths::ProjectContentDir()/TEXT("Shadyport/Motion/SaltoGASP.bin"); }

        bool Load(const FLibrary& Base)
        {
            TArray<uint8> Bytes;
            if (!Base.Valid || !FFileHelper::LoadFileToArray(Bytes,*Path())) return false;
            Stamp=IFileManager::Get().GetTimeStamp(*Path());
            FMemoryReader Reader(Bytes);
            uint32 Magic=0,Version=0,Bones=0,Num=0;
            float Hz=0;
            Reader << Magic << Version << Bones << Num << Hz;
            if (Magic!=0x50534147 || Version!=1 || Bones!=uint32(Base.Names.Num()) || !Num || Num>4 || Hz!=60) return false;
            for (uint32 I=0;I<Bones;++I)
            {
                uint16 Length=0;
                Reader << Length;
                ANSICHAR Name[128]={};
                if (!Length || Length>=sizeof(Name)) return false;
                Reader.Serialize(Name,Length);
                if (Reader.IsError() || FName(ANSI_TO_TCHAR(Name))!=Base.Names[I]) return false;
            }
            float Cut[10]={};
            uint32 Loops=0;
            for (float& C:Cut) { Reader << C; if (!FMath::IsFinite(C) || C<0 || C>5) return false; }
            Reader << Loops;
            Air.JumpTakeoff=Cut[0]; Air.JumpSpan=Cut[1]; Air.FallSpan=Cut[2]; Air.RunTakeoff=Cut[3]; Air.RunSpan=Cut[4];
            Air.RunLand=Cut[5]; Air.RunEnd=Cut[6]; Air.RunCommit=Cut[7]; Air.LandEnd=Cut[8]; Air.LandCommit=Cut[9];
            Air.bFallLoops=Loops!=0;
            for (uint32 I=0;I<Num;++I)
            {
                int32 Id=-1;
                Reader << Id;
                if ((Id!=Jump && Id!=Fall && Id!=Land && Id!=RunningJump) || Has[Id]) return false;
                if (!ReadClip(Reader,Clips[Id],Base.Width,Bones)) return false;
                Has[Id]=true;
            }
            return !Reader.IsError() && Reader.AtEnd();
        }
    };

    // Loaded overlays are never freed: a pose being sampled keeps its clip while a new file replaces it.
    std::atomic<const FOverlay*> LiveOverlay{nullptr};

#if !UE_BUILD_SHIPPING
    TAutoConsoleVariable<int32> CVarJump(TEXT("Shadyport.Jump"),1,
        TEXT("Air clips: 1 SaltoGASP.bin (approved 2026-12-18, default), 0 the old Gesture 11 for comparison. Toggling to 1 reloads a changed file."));
#endif

    // Called once per update on the game thread.
    bool Alternate()
    {
        static bool bWas=false;
#if UE_BUILD_SHIPPING
        const bool bOn=true;
#else
        static bool bParsed=false;
        if (!bParsed)
        {
            bParsed=true;
            if (FParse::Param(FCommandLine::Get(),TEXT("JumpGASP"))) CVarJump->Set(1,ECVF_SetByCommandline);
        }
        const bool bOn=CVarJump.GetValueOnGameThread()==1;
#endif
        if (bOn && !bWas)
        {
            const FOverlay* Current=LiveOverlay.load();
            if (!Current || IFileManager::Get().GetTimeStamp(*FOverlay::Path())!=Current->Stamp)
            {
                static TArray<TUniquePtr<FOverlay>> Kept;
                TUniquePtr<FOverlay> Fresh=MakeUnique<FOverlay>();
                if (Fresh->Load(Library()))
                {
                    LiveOverlay.store(Fresh.Get());
                    Kept.Add(MoveTemp(Fresh));
                    UE_LOG(LogTemp,Display,TEXT("Jump A/B: loaded %s"),*FOverlay::Path());
                }
                else UE_LOG(LogTemp,Warning,TEXT("Jump A/B: %s missing or invalid, keeping Gesture 11"),*FOverlay::Path());
            }
        }
        bWas=bOn;
        return bOn && LiveOverlay.load()!=nullptr;
    }

    // Alternative ground loops for comparison (Locomocao A/B): one stride per gait from the Game Animation
    // Sample, baked onto the Gesture 11 tracks by Tools/Atelier/BakeLocomotionGASP.py, each starting on the
    // left foot's plant and carrying the speed of its source so the cadence can follow the capsule.
    // Content/Shadyport/Motion/LocomocaoGASP.bin: 'GASL', version 1, the Gesture 11 track names in order,
    // then the clips (id, source speed in cm/s, duration, frames, samples).
    enum : int32 { LowBack=SlotCount, LowFL, LowFR, LowBL, LowBR, GroundCount };
    static_assert(LowBack==28, "Keep BakeLocomocaoGASP slots aligned");
    bool IsLowClip(int32 Id)
    {
        return (Id>=Crouch && Id<=LowRight) || (Id>=LowBack && Id<GroundCount);
    }
    struct FGroundOverlay
    {
        FClip Clips[GroundCount];
        float Speed[GroundCount]={};
        bool Has[GroundCount]={};
        FDateTime Stamp;

        static FString Path() { return FPaths::ProjectContentDir()/TEXT("Shadyport/Motion/LocomocaoGASP.bin"); }
        static bool Allowed(int32 Id)
        {
            return (Id>=Idle && Id<=LowRight) || Id==TurnLeft || Id==TurnRight || Id==DiagonalLeft || Id==DiagonalRight || Id==RunBack;
        }

        bool Load(const FLibrary& Base, bool LowOnly=false, bool SlideOnly=false)
        {
            const FString File=SlideOnly ? FPaths::ProjectContentDir()/TEXT("Shadyport/Motion/SlideGASP.bin") : LowOnly ? FPaths::ProjectContentDir()/TEXT("Shadyport/Motion/CrouchGASP.bin") : Path();
            TArray<uint8> Bytes;
            if (!Base.Valid || !FFileHelper::LoadFileToArray(Bytes,*File)) return false;
            Stamp=IFileManager::Get().GetTimeStamp(*File);
            FMemoryReader Reader(Bytes);
            uint32 Magic=0,Version=0,Bones=0,Num=0;
            float Hz=0;
            Reader << Magic << Version << Bones << Num << Hz;
            if (Magic!=0x4C534147 || Version!=1 || Bones!=uint32(Base.Names.Num()) || !Num || Num>GroundCount || (LowOnly && Num!=9) || (SlideOnly && Num!=1) || Hz!=60) return false;
            for (uint32 I=0;I<Bones;++I)
            {
                uint16 Length=0;
                Reader << Length;
                ANSICHAR Name[128]={};
                if (!Length || Length>=sizeof(Name)) return false;
                Reader.Serialize(Name,Length);
                if (Reader.IsError() || FName(ANSI_TO_TCHAR(Name))!=Base.Names[I]) return false;
            }
            for (uint32 I=0;I<Num;++I)
            {
                int32 Id=-1;
                float From=0;
                Reader << Id << From;
                if (!(SlideOnly ? Id==FrontSlide : LowOnly ? IsLowClip(Id) : IsClip(Id) && Allowed(Id)) || Has[Id] || !FMath::IsFinite(From) || From<0 || From>2000) return false;
                if (!ReadClip(Reader,Clips[Id],Base.Width,Bones)) return false;
                Speed[Id]=From;
                Has[Id]=true;
            }
            return !Reader.IsError() && Reader.AtEnd();
        }
    };

    static TAutoConsoleVariable<int32> SlideStudy(TEXT("Shadyport.SlideGASP"),0,
        TEXT("Slide transitions and waist tracking, with GASP for unarmed front slides. 0 original, 1 study."));
    const FClip* FrontTake()
    {
        static FGroundOverlay Bank;
        if (!Bank.Has[FrontSlide])
        {
            FGroundOverlay Fresh;
            if (!Fresh.Load(Library(),false,true)) return nullptr;
            Bank=MoveTemp(Fresh);
            UE_LOG(LogTemp,Display,TEXT("SlideGASP: ready, %d frames"),Bank.Clips[FrontSlide].Frames);
        }
        return &Bank.Clips[FrontSlide];
    }

    // Keep the gallery and the repair study independent of the crouch-only bank.
    const FGroundOverlay* LowBank=nullptr;
    bool UseLow=false;
    void UpdateLow()
    {
#if UE_BUILD_SHIPPING
        constexpr bool Requested=true;
#else
        static TAutoConsoleVariable<int32> Enable(TEXT("Shadyport.CrouchGASP"),1,
            TEXT("Eight-way crouch. Set to 0 to compare with the previous crouch."));
        const bool Requested=Enable.GetValueOnGameThread()!=0;
#endif
        static bool Was=false;
        if (Requested && !Was && !LowBank)
        {
            static FGroundOverlay Bank;
            Bank=FGroundOverlay();
            if (Bank.Load(Library(),true)) LowBank=&Bank;
            UE_LOG(LogTemp,Display,TEXT("CrouchGASP: %s"),LowBank ? TEXT("loaded 9 clips") : TEXT("missing or invalid"));
        }
        Was=Requested;
        UseLow=Requested && LowBank;
    }

    std::atomic<const FGroundOverlay*> LiveGround{nullptr};
    // Locomocao A/B state for this frame, shared by every body: the toggle is global.
    bool GGround=false;

#if !UE_BUILD_SHIPPING
    TAutoConsoleVariable<int32> CVarRepair(TEXT("Shadyport.RepairGASP"),1,
        TEXT("Repair: GASP stance with two tool contacts. 0 keeps the original Clay Graph gesture."));
    TAutoConsoleVariable<int32> CVarLocomotion(TEXT("Shadyport.Locomotion"),0,
        TEXT("Ground loops: 1 LocomocaoGASP.bin (Game Animation Sample, under review), 0 the approved Gesture 11. Toggling to 1 reloads a changed file."));
#endif

    // Called once per update on the game thread. Development only until the player approves it.
    bool GroundAlternate(bool bRepair)
    {
        static bool bWas=false;
#if UE_BUILD_SHIPPING
        constexpr bool bOn=false;
#else
        static bool bParsed=false;
        if (!bParsed)
        {
            bParsed=true;
            if (FParse::Param(FCommandLine::Get(),TEXT("LocomotionGASP"))) CVarLocomotion->Set(1,ECVF_SetByCommandline);
        }
        const bool bOn=CVarLocomotion.GetValueOnGameThread()==1;
#endif
        const bool bLoad=bOn || bRepair;
        if (bLoad && !bWas)
        {
            const FGroundOverlay* Current=LiveGround.load();
            if (!Current || IFileManager::Get().GetTimeStamp(*FGroundOverlay::Path())!=Current->Stamp)
            {
                static TArray<TUniquePtr<FGroundOverlay>> Kept;
                TUniquePtr<FGroundOverlay> Fresh=MakeUnique<FGroundOverlay>();
                if (Fresh->Load(Library()))
                {
                    LiveGround.store(Fresh.Get());
                    Kept.Add(MoveTemp(Fresh));
                    UE_LOG(LogTemp,Display,TEXT("Locomotion A/B: loaded %s"),*FGroundOverlay::Path());
                }
                else UE_LOG(LogTemp,Warning,TEXT("Locomotion A/B: %s missing or invalid, keeping Gesture 11"),*FGroundOverlay::Path());
            }
        }
        bWas=bLoad;
        return bOn && LiveGround.load()!=nullptr;
    }

    const FClip& ClipOf(int32 Id,bool bAlt,bool bGround=false)
    {
        // A departing diagonal still needs its samples when switching back during a stride.
        if (LowBank && IsLowClip(Id) && (UseLow || Id>=LowBack)) return LowBank->Clips[Id];
        const FGroundOverlay* Ground=bGround ? LiveGround.load() : nullptr;
        if (Ground && Ground->Has[Id]) return Ground->Clips[Id];
        const FOverlay* Overlay=bAlt ? LiveOverlay.load() : nullptr;
        return Overlay && Overlay->Has[Id] ? Overlay->Clips[Id] : Library().Clips[Id];
    }

    // Source speed of a ground loop, 0 when the clip keeps the fixed Gesture 11 cadence.
    double SpeedOf(int32 Id,bool bGround)
    {
        if (LowBank && IsLowClip(Id) && (UseLow || Id>=LowBack)) return LowBank->Speed[Id];
        const FGroundOverlay* Ground=bGround ? LiveGround.load() : nullptr;
        return Ground && Ground->Has[Id] ? Ground->Speed[Id] : 0.;
    }

    const FAirTiming& TimingOf(bool bAlt)
    {
        static const FAirTiming Approved;
        const FOverlay* Overlay=bAlt ? LiveOverlay.load() : nullptr;
        return Overlay ? Overlay->Air : Approved;
    }

    int32 Ground(const FVector& V,bool Low,double YawRate)
    {
        const double Speed=V.Size2D();
        if (Speed<8.)
        {
            if (Low) return Crouch;
            if (FMath::Abs(YawRate)>35.) return YawRate<0 ? TurnLeft : TurnRight;
            return Idle;
        }
        const bool bLeft=V.Y<0;
        if (Low && UseLow)
        {
            // Eight equal sectors, after the stance and mirror transforms.
            if (FMath::Abs(V.Y)<.3826834324*Speed) return V.X<0 ? LowBack : LowWalk;
            if (FMath::Abs(V.X)<.3826834324*Speed) return bLeft ? LowLeft : LowRight;
            if (V.X<0) return bLeft ? LowBL : LowBR;
            return bLeft ? LowFL : LowFR;
        }
        if (Low) return FMath::Abs(V.Y)>FMath::Abs(V.X) ? (bLeft ? LowLeft : LowRight) : LowWalk;
        if (FMath::Abs(V.Y)>.9*Speed) return bLeft ? Left : Right;
        if (V.X<0) return Speed>330. ? RunBack : Back;
        if (FMath::Abs(V.Y)>.38*Speed) return bLeft ? DiagonalLeft : DiagonalRight;
        return Speed>650. ? Sprint : Speed>330. ? Run : Walk;
    }

    bool IsGait(int32 Id)
    {
        return (Id>=Walk && Id<=Right) || (Id!=Crouch && IsLowClip(Id)) || Id==DiagonalLeft || Id==DiagonalRight || Id==RunBack;
    }
}

#if !UE_BUILD_SHIPPING
#include "ShadyportCarryLayers.h"
#endif

bool ShadyportConsume::RepairGASP()
{
#if UE_BUILD_SHIPPING
    return true;
#else
    static const bool Forced=FParse::Param(FCommandLine::Get(),TEXT("RepairGASP"));
    return Forced || Gesture11::CVarRepair.GetValueOnAnyThread()==1;
#endif
}

FVector ShadyportConsume::RepairShift(float Phase)
{
    using namespace Gesture11;
    const auto* Tracks=LiveGround.load();
    if (!Tracks || !Tracks->Has[Idle] || !Tracks->Has[Crouch]) return FVector::ZeroVector;
    // Sample matching instants of the two Neutral takes. Only a shallow part of
    // the crouch fits above the bumper. The feet are solved back to their supports.
    const auto Hips=[Phase](const FClip& Clip)
    {
        const double At=Phase*Clip.Duration;
        const int32 Width=Library().Width;
        const float* A=Clip.Data.GetData()+Width*FMath::Clamp(FMath::FloorToInt(At*60.),0,Clip.Frames-2);
        const float* B=A+Width;
        const double T=FMath::Clamp((At-A[0])/FMath::Max(1.e-8,double(B[0]-A[0])),0.,1.);
        return FMath::Lerp(FVector(A[1],A[2],A[3]),FVector(B[1],B[2],B[3]),T);
    };
    const double S=Phase*6.;
    const double Load=FMath::SmoothStep(.1,.95,S)*(1.-FMath::SmoothStep(5.25,5.92,S));
    const double Change=FMath::SmoothStep(3.05,3.55,S);
    const FVector Delta=Hips(Tracks->Clips[Crouch])-Hips(Tracks->Clips[Idle]);
    return Load*FVector(Delta.X-2.*Change,.28*Delta.Y,(.085+.025*Change)*Delta.Z);
}

bool FShadyportMotionPlayer::CrouchStudy() const
{
    return Gesture11::UseLow && !bStudy;
}

double FShadyportMotionPlayer::Stride() const
{
    return Gesture11::IsGait(Current) ? Time/Gesture11::ClipOf(Current,bAlt,Gesture11::GGround).Duration : -1.;
}

void FShadyportMotionPlayer::Update(const AShadyportCharacter& Actor,EShadyportLowMove Move,double Elapsed,float Dt,const FStance& Stance)
{
    using namespace Gesture11;
    const auto& Data=Library();
    if (!Data.Valid || !Actor.OnFootNow()) { *this=FShadyportMotionPlayer(); return; }
#if !UE_BUILD_SHIPPING
    ShadyportCarryLayers::Update(Actor,Dt);
#endif
    bAlt=Alternate();
    UpdateLow();
    GGround=GroundAlternate(ShadyportConsume::RepairGASP());
    const FAirTiming& Cut=TimingOf(bAlt);
    auto ClipAt=[this](int32 Id)->const FClip& {
        if (Id==FrontSlide && bSlideAlt) return *FrontTake();
        return ClipOf(Id,bAlt,GGround);
    };
#if !UE_BUILD_SHIPPING
    // Reproduce any gallery action on the actual avatar without a gameplay trigger.
    static int32 Study=[](){ int32 Id=-1; FParse::Value(FCommandLine::Get(),TEXT("Gesture11Clip="),Id); return Id; }();
    if (IsClip(Study) && Actor.IsLocallyControlled() && Actor.GetNetMode()==NM_Standalone)
    {
        bSlideAlt=false;
        Heading=0.;
        Current=Study;
        Time=FMath::Fmod(Time+Dt,double(ClipAt(Study).Duration));
        Blend=.16;
        bStudy=true;
        return;
    }
#endif
    const auto* Movement=Actor.GetCharacterMovement();
    const FVector Velocity=Actor.GetVelocity();
    const double Yaw=Stance.Facing;
    const double Rate=Current==INDEX_NONE ? 0. : FRotator::NormalizeAxis(Yaw-LastYaw)/FMath::Max(.001f,Dt);
    LastYaw=Yaw;
    FVector V=FRotator(0,Yaw,0).UnrotateVector(Velocity);
    // While the body turns to its path the feet run forwards. Reading the sideways drift of
    // the turn as a strafe used to cross seven clips in one reversal.
    if (!Stance.Strafing) V=FVector(Velocity.Size2D(),0,0);
    if (Stance.Mirrored) V.Y=-V.Y;
    int32 Next=Ground(V,Actor.bIsCrouched,Stance.Mirrored ? -Rate : Rate);
    // A reversal crosses zero speed and every sector in between. Change gait only once it lasts,
    // but leave a standstill and change height at once.
    Held=Next==Wanted ? Held+Dt : 0.;
    Wanted=Next;
    const bool bLow=IsLowClip(Current);
    if (IsGait(Current) && bLow==Actor.bIsCrouched && Held<.1) Next=Current;
    BackwardLow=UseLow ? 0. : FMath::FInterpConstantTo(BackwardLow,Next==LowWalk && V.X<0 ? 1. : 0.,double(Dt),6.25);
    double Start=0;
    bool Continuous=false;
    const bool Air=Movement->IsFalling();
    const bool Slide=Move!=EShadyportLowMove::None;
    const bool WasSlide=Current>=FrontSlide && Current<=RightSlide;
    // A mocap loop plays at the capsule's pace, so the planted foot does not skate. Within a band:
    // past it the stride would read as a different gait.
    const double Source=IsGait(Current) ? SpeedOf(Current,GGround) : 0.;
    const double Cadence=Source>0. ? FMath::Clamp(Velocity.Size2D()/Source,.75,1.4) : 1.;
    const double Age=Time+Dt*Cadence;
    Heading=0.;
    if (Movement->IsFlying()) Next=Glide;
    else if (Air)
    {
        if (!bFalling)
        {
            bRunningJump=Velocity.Z>0 && Velocity.Size2D()>330.;
            bDropped=false;
        }
        // Falling past jump speed (a roof, a ledge) holds the fall loop where the library has one,
        // and that drop lands on the landing clip instead of the running jump's own touchdown.
        bDropped|=Cut.bFallLoops && Velocity.Z<-1.05*Movement->JumpZVelocity;
        if (bRunningJump && !bDropped)
        {
            Next=RunningJump;
            Start=Cut.RunTakeoff;
        }
        // A library with its own descent keeps the jump down to the floor; only a drop loops the fall.
        else if (Velocity.Z>0. || (Cut.bFallLoops && !bDropped)) { Next=Jump; Start=Cut.JumpTakeoff; }
        else { Next=Fall; Continuous=!Cut.bFallLoops && Current==Jump; }
    }
    else if (Slide || (WasSlide && Age<ClipAt(Current).Duration && Velocity.Size2D()<330.))
    {
        const bool bToLeft=(Move==EShadyportLowMove::SlideLeft)!=Stance.Mirrored;
        Next=Slide ? (Move==EShadyportLowMove::SlideFront ? FrontSlide : bToLeft ? LeftSlide : RightSlide) : Current;
        if (Slide)
        {
            // Latch the take for the entire impulse and recovery, including equipment changes.
            if (Current!=Next || LastSlide<0. || Elapsed<LastSlide)
            {
                bSlideStudy=SlideStudy.GetValueOnGameThread()!=0;
                bSlideAlt=bSlideStudy && Next==FrontSlide && Stance.FreeHands && FrontTake();
            }
            Start=(bSlideAlt ? .15 : Next==FrontSlide ? .23 : .265)+FMath::Max(0.,Elapsed);
            if (Current!=Next || LastSlide<0. || Elapsed<LastSlide)
                SlideHeading=Velocity.Rotation().Yaw+(Next==FrontSlide ? 0. : (Next==LeftSlide)!=Stance.Mirrored ? 90. : -90.);
        }
        Heading=FRotator::NormalizeAxis(SlideHeading-Yaw)*(Stance.Mirrored ? -1. : 1.);
    }
    else if (bFalling)
    {
        Next=bRunningJump && !bDropped ? RunningJump : Land;
        Start=Next==RunningJump ? Cut.RunLand : 0.;
        // Gesture 11's segments continue each other. Separate takes cross-fade, unless the same clip goes on.
        Continuous=!Cut.bFallLoops || Next==Current;
    }
    else if (Current==RunningJump && Age<Cut.RunEnd && (Age<Cut.RunCommit || Next==Run)) Next=RunningJump;
    else if (Current==Land && Age<Cut.LandEnd && (Age<Cut.LandCommit || Next==Idle)) Next=Land;
    // Gesture 11's start and stop belong to its own walk; the mocap loops cross-fade straight to and from the idle.
    else if (!GGround && Next==Walk && (Current==Idle || (Current==StartStop && Age<.86))) Next=StartStop;
    else if (!GGround && Next==Idle && Current==Walk) { Next=StartStop; Start=2.98; }
    else if (!GGround && Next==Idle && Current==StartStop && Time>=2.98 && Age<3.84) Next=StartStop;

    const bool Restart=Slide && (Elapsed<LastSlide || (WasSlide && LastSlide<0.));
    LastSlide=Slide ? Elapsed : -1.;
    if (Current!=Next || Restart || (bFalling && !Air) || (!bFalling && Air))
    {
        // Carry the normalized stride across gaits, as the approved gallery does.
        if (IsGait(Current) && IsGait(Next) && !Restart) Start=Stride()*ClipAt(Next).Duration;
        // A settled gait fades out still playing. Anything else (a fade already under way, a one-shot)
        // keeps the last pose, as before.
        bSlideExit=bSlideStudy && WasSlide && !Slide && !Air && !Movement->IsFlying();
        const bool bLive=IsGait(Current) && (IsGait(Next) || (bSlideStudy && Slide)) && !Restart && Blend>=.16 && !Local.IsEmpty();
        Leaving=bLive ? Current : INDEX_NONE;
        LeavingTime=Age;
        Previous=Local;
        Blend=Continuous || Local.IsEmpty() ? .16 : 0.;
        Current=Next;
        Time=Start;
    }
    else
    {
        Time=Age;
        LeavingTime+=Dt*Cadence;
    }
    if (Leaving!=INDEX_NONE) LeavingTime=FMath::Fmod(LeavingTime,double(ClipAt(Leaving).Duration));
    bFalling=Air;
    if (Slide) Time=Start;
    // The apex and touchdown must follow the actual vertical velocity, even on a ledge.
    if (Air && (Next==RunningJump || Next==Jump || Next==Fall))
    {
        const double Phase=FMath::Clamp(.5-.5*Velocity.Z/FMath::Max(1.,double(Movement->JumpZVelocity)),0.,1.);
        if (Next==RunningJump) Time=Cut.RunTakeoff+Phase*Cut.RunSpan;
        else if (Next==Jump) Time=Cut.JumpTakeoff+Phase*Cut.JumpSpan;
        // A looping fall just plays on.
        else if (!Cut.bFallLoops) Time=(Phase-.5)*Cut.FallSpan;
    }

    const double Duration=ClipAt(Next).Duration;
    const bool OneShot=Slide || WasSlide || Next==Jump || (Next==Fall && !Cut.bFallLoops) || Next==Land || Next==RunningJump;
    Time=OneShot ? FMath::Min(Time,Duration) : FMath::Fmod(Time,Duration);
    // Blend is the shared 160 ms clock. Stretch it only for the slide boundaries.
    const double Fade=!bSlideStudy ? .16 : bSlideExit ? .235 : Slide ? (Next==FrontSlide ? .18 : .205) : .16;
    Blend=FMath::Min(.16,Blend+Dt*(.16/Fade));
}

bool FShadyportMotionPlayer::Sample(const USkeletalMesh& Mesh,bool Equipped)
{
    using namespace Gesture11;
    if (Current==INDEX_NONE) return false;
    const auto& Data=Library();
    const auto& Ref=Mesh.GetRefSkeleton();
    if (Skeleton.Get()!=&Mesh)
    {
        Skeleton=&Mesh;
        Previous.Reset();
        Indices.Reset();
        Pelvis=Ref.FindBoneIndex(TEXT("pelvis"));
        Spine=Ref.FindBoneIndex(TEXT("spine_01"));
        bReady=Pelvis>0 && Spine>Pelvis;
        for (const FName Name:Data.Names)
        {
            const int32 Index=Ref.FindBoneIndex(Name);
            Indices.Add(Index);
            if (Index<0) bReady=false;
        }
        if (!bReady) UE_LOG(LogTemp,Error,TEXT("Gesture11: incompatible skeleton %s"),*Mesh.GetName());
    }
    if (!bReady) return false;
#if !UE_BUILD_SHIPPING
    static bool bChecked=false;
    if (!bChecked && FParse::Param(FCommandLine::Get(),TEXT("ShadyportMotionCheck")))
    {
        bChecked=true;
        FShadyportMotionPlayer Probe;
        Probe.Blend=.16;
        Probe.bRaw=true;
        int32 Frames=0;
        double Cm=0., Degrees=0.;
        TArray<FTransform> Sample=Ref.GetRefBonePose();
        for (int32 Id=0;Id<SlotCount;++Id)
        {
            if (!IsClip(Id)) continue;
            Probe.Current=Id;
            const auto& Clip=Data.Clips[Id];
            for (int32 J=0;J<Clip.Frames;++J)
            {
                const float* P=Clip.Data.GetData()+Data.Width*J;
                Probe.Time=P[0];
                if (!Probe.Apply(Mesh,Sample,true,0.)) return false;
                const FVector Expected(P[1],P[2],P[3]-P[4]);
                Cm=FMath::Max(Cm,FVector::Distance(Sample[Pelvis].GetLocation(),Expected));
                for (int32 K=0;K<Indices.Num();++K)
                {
                    const int32 I=Indices[K];
                    const FQuat Q=Sample[Ref.GetParentIndex(I)].GetRotation().Inverse()*Sample[I].GetRotation();
                    const float* B=P+5+K*4;
                    Degrees=FMath::Max(Degrees,FMath::RadiansToDegrees(Q.AngularDistance(FQuat(B[0],B[1],B[2],B[3]).GetNormalized())));
                }
                ++Frames;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Gesture11 parity %s mesh=%s clips=%d frames=%d max_cm=%.6f max_deg=%.6f"),
            Cm<.01 && Degrees<.01 ? TEXT("PASS") : TEXT("FAIL"),*Mesh.GetName(),Count,Frames,Cm,Degrees);
    }
#endif
    Local=Ref.GetRefBonePose();
    const double Calm=bRaw || Current!=Idle ? 1. : .35;
    Data.Sample(Current==FrontSlide && bSlideAlt ? *FrontTake() : ClipOf(Current,bAlt,GGround),Time,Indices,Pelvis,Local,Calm);
    if (bSlideStudy && Current>=FrontSlide && Current<=RightSlide && !bRaw && !bStudy)
    {
        // Blend the directed pose itself. Previous then retains the actual heading on exit.
        // Remove the take's own vertical twist as the sights take over, preserving hip tilt.
        FTransform& Hips=Local[Pelvis];
        const FQuat Relative=Hips.GetRotation()*Ref.GetRefBonePose()[Pelvis].GetRotation().Inverse();
        const double Twist=FRotator::NormalizeAxis(FMath::RadiansToDegrees(2.*FMath::Atan2(Relative.Z,Relative.W)));
        // AimWeight fades out during a slide. Bind to the equipped torso instead.
        const double Lead=FRotator::NormalizeAxis(Twist+Heading);
        const double Turn=Equipped ? 12.*FMath::Sin(FMath::DegreesToRadians(Lead))-Twist : Heading;
        const FQuat Yaw(FVector::UpVector,FMath::DegreesToRadians(Turn));
        Hips.SetRotation(Yaw*Hips.GetRotation());
        Hips.SetTranslation(Yaw.RotateVector(Hips.GetTranslation()));
    }
    if (bStudy)
    {
        const FClip& Clip=ClipOf(Current,bAlt,GGround);
        const int32 J=FMath::Min(FMath::FloorToInt(Time*60.),Clip.Frames-2);
        const float* P=Clip.Data.GetData()+Data.Width*J;
        const double Alpha=FMath::Clamp((Time-P[0])/FMath::Max(1.e-8,double(P[Data.Width]-P[0])),0.,1.);
        Local[Pelvis].AddToTranslation(FVector(0,0,FMath::Lerp(double(P[4]),double(P[Data.Width+4]),Alpha)));
    }
    if (Blend<.16 && Leaving!=INDEX_NONE && Previous.Num()==Local.Num())
    {
        Previous=Ref.GetRefBonePose();
        Data.Sample(ClipOf(Leaving,bAlt,GGround),LeavingTime,Indices,Pelvis,Previous,Leaving!=Idle ? 1. : .35);
    }
    if (Blend<.16 && Previous.Num()==Local.Num())
    {
        const double Alpha=FMath::SmoothStep(0.,.16,Blend);
        for (int32 I=0;I<Local.Num();++I)
        {
            const FTransform Target=Local[I];
            Local[I].Blend(Previous[I],Target,Alpha);
        }
    }
    // The browser translates the whole rig, including IK helpers parented directly to root.
    const FVector Offset=Local[Pelvis].GetLocation()-Ref.GetRefBonePose()[Pelvis].GetLocation();
    for (int32 I=1;I<Local.Num();++I)
        if (I!=Pelvis && Ref.GetParentIndex(I)==0) Local[I].AddToTranslation(Offset);
    return true;
}

void FShadyportMotionPlayer::ApplyUpper(const FReferenceSkeleton& Ref,TArrayView<FTransform> Pose,double Weight) const
{
    if (Weight<=0. || !bReady || Local.Num()!=Pose.Num() || Ref.GetNum()!=Pose.Num()) return;
    TArray<FTransform,TInlineAllocator<128>> Parts;
    Parts.SetNum(Pose.Num());
    for (int32 I=Spine;I<Pose.Num();++I)
        if (I==Spine || Ref.BoneIsChildOf(I,Spine)) Parts[I]=Pose[I].GetRelativeTransform(Pose[Ref.GetParentIndex(I)]);
    for (int32 I=Spine;I<Pose.Num();++I)
    {
        if (I!=Spine && !Ref.BoneIsChildOf(I,Spine)) continue;
        // Offsets stay with the body, so the limbs keep their length.
        Parts[I].SetRotation(FQuat::Slerp(Parts[I].GetRotation(),Local[I].GetRotation(),Weight).GetNormalized());
        Pose[I]=Parts[I]*Pose[Ref.GetParentIndex(I)];
    }
}

bool FShadyportMotionPlayer::Apply(const USkeletalMesh& Mesh,TArrayView<FTransform> Pose,bool FreeHands,double Floor)
{
    const auto& Ref=Mesh.GetRefSkeleton();
    if (Pose.Num()!=Ref.GetNum() || !Sample(Mesh,!FreeHands)) return false;
    // Keep equipment in its authored orientation above the waist.
    const FTransform Original=Pose[Pelvis];
    Pose[0]=Local[0];
    for (int32 I=1;I<Pose.Num();++I)
    {
        if (!FreeHands && (I==Spine || Ref.BoneIsChildOf(I,Spine))) continue;
        Pose[I]=Local[I]*Pose[Ref.GetParentIndex(I)];
        if (I==Pelvis)
        {
            if (!bSlideStudy && Heading!=0.)
            {
                const FQuat Yaw(FVector::UpVector,FMath::DegreesToRadians(Heading));
                Pose[I].SetRotation(Yaw*Pose[I].GetRotation());
                Pose[I].SetTranslation(Yaw.RotateVector(Pose[I].GetTranslation()));
            }
            Pose[I].AddToTranslation(FVector(0,0,Floor));
        }
    }
    if (!FreeHands)
    {
        const FVector Delta=Pose[Pelvis].GetLocation()-Original.GetLocation();
        for (int32 I=Spine;I<Pose.Num();++I)
            if (I==Spine || Ref.BoneIsChildOf(I,Spine)) Pose[I].AddToTranslation(Delta);
    }
    return true;
}
