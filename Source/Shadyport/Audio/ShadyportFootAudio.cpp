#include "ShadyportFootAudio.h"
#include "ShadyportSfx.h"
#include "Components/SkeletalMeshComponent.h"
#include "UObject/StrongObjectPtr.h"

struct FShadyportFootSamples
{
    TStrongObjectPtr<USoundWave> Waves[FShadyportFootAudio::Count][2][4];
    FShadyportFootSamples()
    {
        static constexpr const TCHAR* Names[]={TEXT("Walk"),TEXT("Run"),TEXT("Crouch"),TEXT("Jump"),
            TEXT("Land"),TEXT("Slide"),TEXT("Equip"),TEXT("Pack"),TEXT("Stop")};
        static_assert(UE_ARRAY_COUNT(Names)==FShadyportFootAudio::Count);
        for (int32 I=0;I<FShadyportFootAudio::Count;++I)
            for (int32 Floor=0;Floor<2;++Floor)
                for (int32 Take=0;Take<4;++Take)
                {
                    const FString Name=FString::Printf(TEXT("M12_%s_%s_%d"),Names[I],Floor ? TEXT("Sand") : TEXT("Hard"),Take+1);
                    const FString Path=FString::Printf(TEXT("/Game/Shadyport/Audio/Movimento12/%s.%s"),*Name,*Name);
                    auto* Wave=LoadObject<USoundWave>(nullptr,*Path);
                    ShadyportSfx::Route(Wave);
                    Waves[I][Floor][Take].Reset(Wave);
                }
    }
};

void FShadyportFootAudio::Play(const UObject* Owner,ECue Cue,float GainScale)
{
    if (!Bank)
    {
        if (!ShadyportSfx::CanPlay(Owner->GetWorld())) return;
        Bank=MakeShared<FShadyportFootSamples>();
    }
    static constexpr float Gains[]={.18f,.24f,.09f,.44f,.72f,.57f,.68f,.27f,.18f};
    static_assert(UE_ARRAY_COUNT(Gains)==Count);
    // Keep the same variation history across changes of pace and terrain.
    uint8& Last=LastTake[Cue<=Crouch ? Walk : Cue];
    Last=Last ? 1+(Last-1+Variation.RandRange(1,3))%4 : Variation.RandRange(1,4);
    if (auto* Wave=Bank->Waves[Cue][OnSand][Last-1].Get())
    {
        UGameplayStatics::PlaySound2D(Owner,Wave,Gains[Cue]*GainScale);
#if !UE_BUILD_SHIPPING
        static const bool Trace=FParse::Param(FCommandLine::Get(),TEXT("ShadyportAudioProbeMovement"));
        if (Trace) UE_LOG(LogTemp,Display,TEXT("SHADYPORT_MOVE %s gain=%.3f"),*Wave->GetName(),Gains[Cue]*GainScale);
#endif
    }
}

void FShadyportFootAudio::Update(const UObject* Owner,float Dt,float Speed,float Vertical,bool Grounded,bool Quiet,bool Sliding,
    bool Sand,const USkeletalMeshComponent* Legs)
{
    if (Dt<=0) return;
    OnSand=Sand;
    if (!Bank)
    {
        if (!ShadyportSfx::CanPlay(Owner->GetWorld())) return;
        Bank=MakeShared<FShadyportFootSamples>();
    }
    if (!Grounded || Sliding) CanStop=false;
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
        if (Started && !WasGrounded && FallSpeed>175.f)
        {
            Play(Owner,Land,FMath::GetMappedRangeValueClamped(FVector2f(175,850),FVector2f(.52f,.72f),FallSpeed)/.72f);
            Lockout=.15f;
        }
        FallSpeed=0;
    }
    Started=true;
    WasGrounded=Grounded;
    SinceStep+=Dt;
    if (!Grounded || Sliding || Speed<45 || Lockout>0)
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
    // Hidden first-person bodies and non-locomotion clips may have no leg cycle.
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
    const ECue Cue=Quiet ? Crouch : Pace>=.5f ? Run : Walk;
    const float Gain=FMath::Lerp(.18f,.24f,Pace);
    Play(Owner,Cue,Quiet ? 1.f : Gain/(Cue==Run ? .24f : .18f));
#if !UE_BUILD_SHIPPING
    static const bool Probe=FParse::Param(FCommandLine::Get(),TEXT("ShadyportFootProbe"));
    if (Probe) UE_LOG(LogTemp,Display,TEXT("SHADYPORT_FOOT t=%.3f foot=%d ankle=%.1f/%.1f sand=%d take=%d speed=%.1f"),
        Owner->GetWorld()->GetTimeSeconds(),Contact,LastHeight[0],LastHeight[1],int(Sand),LastTake[Walk]-1,Speed);
#endif
}
