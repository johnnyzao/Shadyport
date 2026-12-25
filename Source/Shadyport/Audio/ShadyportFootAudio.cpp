#include "ShadyportFootAudio.h"
#include "ShadyportSfx.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"
#include "Sound/SoundAttenuation.h"
#include "UObject/StrongObjectPtr.h"

struct FShadyportFootSamples
{
    TStrongObjectPtr<USoundWave> Waves[FShadyportFootAudio::Count][2][FShadyportFootAudio::MaxTakes];
    FShadyportFootSamples()
    {
        static constexpr const TCHAR* Names[]={TEXT("Run"),TEXT("Sprint"),TEXT("Crouch"),TEXT("Jump"),
            TEXT("Land"),TEXT("Stop"),TEXT("Equip"),TEXT("Pack")};
        static_assert(UE_ARRAY_COUNT(Names)==FShadyportFootAudio::Count);
        for (int32 I=0;I<FShadyportFootAudio::Count;++I)
            for (int32 Floor=0;Floor<2;++Floor)
                for (int32 Take=0;Take<FShadyportFootAudio::Takes(FShadyportFootAudio::ECue(I));++Take)
                {
                    const int32 Version=I<=FShadyportFootAudio::Stop ? 13 : 12;
                    // The weapon swap is one quiet click, the same on every floor.
                    const bool bSwap=I==FShadyportFootAudio::Equip;
                    const FString Name=bSwap ? FString::Printf(TEXT("Swap_Key_%d"),Take+1) :
                        FString::Printf(TEXT("M%d_%s_%s_%d"),Version,Names[I],Floor ? TEXT("Sand") : TEXT("Hard"),Take+1);
                    const FString Path=bSwap ? FString::Printf(TEXT("/Game/Shadyport/Audio/WeaponSwap/%s.%s"),*Name,*Name) :
                        FString::Printf(TEXT("/Game/Shadyport/Audio/Movement%d/%s.%s"),Version,*Name,*Name);
                    auto* Wave=LoadObject<USoundWave>(nullptr,*Path);
                    ShadyportSfx::Route(Wave);
                    Waves[I][Floor][Take].Reset(Wave);
                }
    }

    // Every character shares one bank.
    static TSharedPtr<FShadyportFootSamples> Get()
    {
        static TWeakPtr<FShadyportFootSamples> Shared;
        auto Samples=Shared.Pin();
        if (!Samples) Shared=Samples=MakeShared<FShadyportFootSamples>();
        return Samples;
    }
};

// Direction only. The gain already carries the distance to the listener's body, not to the camera behind it.
static USoundAttenuation* FootSpace()
{
    static TStrongObjectPtr<USoundAttenuation> Space;
    if (!Space.IsValid())
    {
        Space.Reset(NewObject<USoundAttenuation>(GetTransientPackage(),NAME_None,RF_Transient));
        Space->Attenuation.bAttenuate=false;
        Space->Attenuation.bSpatialize=true;
    }
    return Space.Get();
}

static float RemoteFootGain(float Distance,float Range)
{
    // The player's own steps are a quiet bed. A step that gives someone away has to stand above it.
    constexpr float Presence=2.5f;
    return Presence*FMath::Clamp(1.f-Distance/Range,0.f,1.f);
}

static float LandingScale(float Speed)
{
    return FMath::GetMappedRangeValueClamped(FVector2f(FShadyportFootAudio::LandingThreshold,850),FVector2f(.52f,.72f),Speed)/.72f;
}

void FShadyportFootAudio::RemoteLanding(const AActor& Runner,float Speed,bool Sand,float Distance,float Range)
{
    const TGuardValue<float> Gain(RemoteGain,RemoteFootGain(Distance,Range));
    const TGuardValue<bool> Surface(OnSand,Sand);
    if (RemoteGain>0.f) Play(&Runner,Land,LandingScale(Speed));
    Lockout=.15f;
}

void FShadyportFootAudio::UpdateRemote(const AActor& Runner,float Dt,float Speed,bool Quiet,
    const USkeletalMeshComponent* Legs,float Distance,float Range)
{
    RemoteGain=RemoteFootGain(Distance,Range);
    if (RemoteGain>0.f) Update(&Runner,Dt,Speed,0.f,true,Quiet,false,Legs);
    RemoteGain=0;
}

void FShadyportFootAudio::Play(const UObject* Owner,ECue Cue,float GainScale)
{
    if (!Bank)
    {
        if (!ShadyportSfx::CanPlay(Owner->GetWorld())) return;
        Bank=FShadyportFootSamples::Get();
    }
    static constexpr float Gains[]={.040f,.053f,.022f,.035f,.079f,.040f,.17f,.27f};
    static_assert(UE_ARRAY_COUNT(Gains)==Count);
    // Keep the same variation history across changes of pace and terrain.
    uint8& Last=LastTake[Cue<=Crouch ? Run : Cue];
    const int32 Total=Takes(Cue);
    Last=Last ? 1+(Last-1+Variation.RandRange(1,Total-1))%Total : Variation.RandRange(1,Total);
    if (auto* Wave=Bank->Waves[Cue][OnSand][Last-1].Get())
    {
        // From a semitone down to half a semitone up, so no two footfalls match.
        const float Pitch=Cue<=Stop ? FMath::Pow(2.f,Variation.FRandRange(-100.f,50.f)/1200.f) : 1.f;
        if (RemoteGain>0.f)
        {
            const auto* Runner=CastChecked<ACharacter>(Owner);
            const FVector Feet=Runner->GetActorLocation()-FVector(0,0,Runner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
            GainScale*=RemoteGain;
            UGameplayStatics::PlaySoundAtLocation(Owner,Wave,Feet,FRotator::ZeroRotator,Gains[Cue]*GainScale,Pitch,0.f,FootSpace());
        }
        else UGameplayStatics::PlaySound2D(Owner,Wave,Gains[Cue]*GainScale,Pitch);
#if !UE_BUILD_SHIPPING
        static const bool Trace=FParse::Param(FCommandLine::Get(),TEXT("ShadyportAudioProbeMovement"));
        if (Trace) UE_LOG(LogTemp,Display,TEXT("SHADYPORT_MOVE %s gain=%.3f"),*Wave->GetName(),Gains[Cue]*GainScale);
#endif
    }
}

void FShadyportFootAudio::Update(const UObject* Owner,float Dt,float Speed,float Vertical,bool Grounded,bool Quiet,
    bool Sand,const USkeletalMeshComponent* Legs)
{
    if (Dt<=0) return;
    OnSand=Sand;
    if (!Bank)
    {
        if (!ShadyportSfx::CanPlay(Owner->GetWorld())) return;
        Bank=FShadyportFootSamples::Get();
    }
    if (!Grounded) CanStop=false;
    if (CanStop && Speed<45.f)
    {
        if (SinceStep<.8f) Play(Owner,Stop);
        CanStop=false;
    }
    Lockout=FMath::Max(0.f,Lockout-Dt);
    if (!Grounded)
    {
        if (WasGrounded && Vertical>100.f) Play(Owner,Jump);
        FallSpeed=FMath::Max(FallSpeed,-Vertical);
    }
    else
    {
        if (Started && !WasGrounded && FallSpeed>LandingThreshold)
        {
            Play(Owner,Land,LandingScale(FallSpeed));
            Lockout=.15f;
        }
        FallSpeed=0;
    }
    Started=true;
    WasGrounded=Grounded;
    SinceStep+=Dt;
    if (!Grounded || Speed<45 || Lockout>0)
    {
        Lifted[0]=Lifted[1]=false;
        SinceLift=1.f;
        Phase=0;
        return;
    }
    const float Pace=FMath::Clamp((Speed-340.f)/340.f,0.f,1.f);
    int32 Contact=INDEX_NONE;
    SinceLift+=Dt;
    if (Legs)
    {
        // Component space removes capsule bob, ramps and changes of eye height.
        static const FName Feet[]={TEXT("foot_l"),TEXT("foot_r")};
        for (int32 I=0;I<2;++I)
        {
            const float Height=Legs->GetSocketTransform(Feet[I],RTS_Component).GetLocation().Z;
            // The procedural crouch only lifts the ankle from about 6 to 10 cm.
            const bool Low=Quiet && Height<12.f && LastHeight[I]<12.f;
            if (Height>(Low ? 8.f : 19.f) && Height>LastHeight[I]+.05f) Lifted[I]=true;
            if (Lifted[I])
            {
                SinceLift=0;
                if (Height<(Low ? 6.9f : 15.f) && Height<LastHeight[I])
                {
                    Lifted[I]=false;
                    Contact=I;
                }
            }
            LastHeight[I]=Height;
        }
    }
    // Non-locomotion clips may have no leg cycle.
    if (SinceLift>.48f)
    {
        Phase+=FMath::Min(Dt,.1f)*FMath::Min(1.f,Speed/230.f)/FMath::Lerp(.45f,.29f,Pace);
        if (Phase<1.f) return;
    }
    else if (Contact==INDEX_NONE) return;
    Phase=0;
    if (SinceStep<.145f) return;
    SinceStep=0;
    CanStop=true;
    // Halfway between the run (440) and the sprint (640).
    Play(Owner,Quiet ? Crouch : Speed>=540.f ? Sprint : Run);
#if !UE_BUILD_SHIPPING
    static const bool Probe=FParse::Param(FCommandLine::Get(),TEXT("ShadyportFootProbe"));
    if (Probe) UE_LOG(LogTemp,Display,TEXT("SHADYPORT_FOOT t=%.3f foot=%d ankle=%.1f/%.1f sand=%d take=%d speed=%.1f"),
        Owner->GetWorld()->GetTimeSeconds(),Contact,LastHeight[0],LastHeight[1],int(Sand),LastTake[Run]-1,Speed);
#endif
}
