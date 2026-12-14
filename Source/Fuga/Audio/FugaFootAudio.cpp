#include "FugaFootAudio.h"
#include "FugaSfx.h"
#include "Components/SkeletalMeshComponent.h"
#include "UObject/StrongObjectPtr.h"

struct FFugaFootSamples
{
    TArray<TStrongObjectPtr<USoundWave>> Waves;
    FFugaFootSamples()
    {
        for (const TCHAR* Name : {TEXT("Step1"),TEXT("Step2"),TEXT("Step3"),TEXT("Step4"),TEXT("Jump"),TEXT("Land"),
            TEXT("Hard1"),TEXT("Hard2"),TEXT("Hard3"),TEXT("Hard4")})
            Waves.Emplace(FugaSfx::Load(Name));
    }
};

void FFugaFootAudio::Update(const UObject* Owner,float Dt,float Speed,float Vertical,bool Grounded,bool Quiet,bool Sliding,
    bool Sand,const USkeletalMeshComponent* Legs)
{
    if (Dt<=0) return;
    if (!Bank)
    {
        if (!FugaSfx::CanPlay(Owner->GetWorld())) return;
        Bank=MakeShared<FFugaFootSamples>();
    }
    auto Play=[this,Owner](int32 Index,float Gain)
    {
        if (auto* Wave=Bank->Waves[Index].Get()) UGameplayStatics::PlaySound2D(Owner,Wave,Gain);
    };
    Lockout=FMath::Max(0.f,Lockout-Dt);
    if (!Grounded)
    {
        if (WasGrounded && Vertical>100.f) Play(4,.44f);
        FallSpeed=FMath::Max(FallSpeed,-Vertical);
    }
    else
    {
        if (Started && !WasGrounded && FallSpeed>175.f)
        {
            Play(5,FMath::GetMappedRangeValueClamped(FVector2f(175,850),FVector2f(.52f,.72f),FallSpeed));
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
    const float Run=FMath::Clamp((Speed-340.f)/340.f,0.f,1.f);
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
        Phase+=FMath::Min(Dt,.1f)*FMath::Min(1.f,Speed/230.f)/FMath::Lerp(.45f,.29f,Run);
        if (Phase<1.f) return;
    }
    else if (Contact==INDEX_NONE) return;
    Phase=0;
    if (SinceStep<.145f) return;
    SinceStep=0;
    LastStep=(LastStep+Variation.RandRange(1,3))%4;
    Play((Sand ? 0 : 6)+LastStep,Quiet ? .09f : FMath::Lerp(.18f,.24f,Run));
#if !UE_BUILD_SHIPPING
    static const bool Probe=FParse::Param(FCommandLine::Get(),TEXT("FugaFootProbe"));
    if (Probe) UE_LOG(LogTemp,Display,TEXT("FUGA_FOOT t=%.3f foot=%d ankle=%.1f/%.1f sand=%d take=%d speed=%.1f"),
        Owner->GetWorld()->GetTimeSeconds(),Contact,LastHeight[0],LastHeight[1],int(Sand),LastStep,Speed);
#endif
}
