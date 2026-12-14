#include "FugaFacetas.h"
#include "FugaContact.h"
#include "FugaSfx.h"
#include "Components/AudioComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"

namespace Facetas
{
    namespace
    {
        static_assert(uint8(ETouch::Stone)==FugaContact::Stone && uint8(ETouch::Metal)==FugaContact::Metal &&
                      uint8(ETouch::Glass)==FugaContact::Glass && uint8(ETouch::Wood)==FugaContact::Wood);
        constexpr const TCHAR* Finishes[]={TEXT("Stone"),TEXT("Metal"),TEXT("Glass"),TEXT("Wood"),TEXT("Body")};
        USoundWave* Wave(const FString& Name)
        {
            auto* Sample=LoadObject<USoundWave>(nullptr,*(TEXT("/Game/Fuga/Facetas/Approved/Audio/")+Name));
            FugaSfx::Route(Sample);
            return Sample;
        }
        FString Variation(const TCHAR* Base,int32 Take)
        {
            return FString::Printf(TEXT("%s%d"),Base,1+(Take&1));
        }
        FString Cue(int32 Index,EClip Clip,int32 Take)
        {
            if (Attack(Clip)) return Variation(Clip==EClip::Left ? TEXT("SwingL") : TEXT("SwingR"),Take);
            return FString(Designs[Index].Asset)+(Clip==EClip::Draw ? TEXT("Draw") : TEXT("Inspect"));
        }
        float Gain(AActor* Owner,FVector At,bool Local)
        {
            if (!FugaSfx::CanPlay(Owner->GetWorld())) return 0.f;
            if (Local) return .85f;
            auto* PC=Owner->GetWorld()->GetFirstPlayerController();
            if (!PC || !PC->GetPawn()) return 0.f;
            const double Distance=FVector::Distance(PC->GetPawn()->GetActorLocation(),At);
            return .72f*float(1.-FMath::SmoothStep(85.,1490.,Distance));
        }
    }

    bool SoundBankReady()
    {
        for (int32 I=0;I<Count;++I)
            for (auto Clip:{EClip::Draw,EClip::Inspect})
                if (!Wave(Cue(I,Clip,0))) return false;
        for (int32 Take=0;Take<2;++Take)
        {
            for (auto Clip:{EClip::Left,EClip::Right})
                if (!Wave(Cue(0,Clip,Take))) return false;
            for (const auto* Name:Finishes)
                if (!Wave(Variation(Name,Take))) return false;
        }
        return true;
    }

    void FEvent::Begin(uint8 Id,EClip Clip,double Now)
    {
        Choice=Id;
        Action=Clip;
        Start=Now;
        Pending=Attack(Clip);
        if (Pending) Take^=1;
    }

    bool FEvent::Due(double Now)
    {
        if (!Pending || Now-Start<ContactTime(Action)) return false;
        Pending=false;
        return true;
    }

    bool FEvent::Active(double Now) const
    {
        return Choice>0 && Choice<=Count && Now-Start<Designs[Choice-1].Duration(Action);
    }

    ETouch Trace(AActor* Owner,FVector Start,FVector Direction,FVector& Point,AActor** Actor)
    {
        UWorld* World=Owner->GetWorld();
        FHitResult Hit;
        const FVector End=Start+Direction.GetSafeNormal()*151.;
        Point=End;
        if (Actor) *Actor=nullptr;
        if (!World->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,
            FCollisionQueryParams(SCENE_QUERY_STAT(FacetAudio),false,Owner))) return ETouch::Air;
        Point=Hit.ImpactPoint;
        if (Actor) *Actor=Hit.GetActor();
        if (Hit.GetActor() && Hit.GetActor()->IsA<ACharacter>()) return ETouch::Body;
        uint8 Kind=FugaContact::Surface(Hit);
        FugaContact::Dress(World,Hit,Kind);
        Point=Hit.ImpactPoint;
        return ETouch(Kind);
    }

    void FSound::Stop()
    {
        if (Voice.IsValid())
        {
            if (Voice->GetPlayState()==EAudioComponentPlayState::Paused) Voice->Stop();
            else Voice->FadeOut(.025f,0.f);
        }
        Voice.Reset();
    }

    void FSound::Pause(bool Paused)
    {
        if (Voice.IsValid()) Voice->SetPaused(Paused);
    }

    void FSound::Play(AActor* Owner,int32 Index,EClip Clip,int32 Take,bool Local)
    {
        Stop();
        const float Volume=Gain(Owner,Owner->GetActorLocation(),Local);
        if (Volume<=0.f) return;
        auto* Sample=Wave(Cue(Index,Clip,Take));
        if (!Sample) return;
        Voice=Local ? UGameplayStatics::SpawnSound2D(Owner,Sample,Volume) :
            UGameplayStatics::SpawnSoundAttached(Sample,Owner->GetRootComponent(),NAME_None,FVector::ZeroVector,
                EAttachLocation::KeepRelativeOffset,true,Volume);
    }

    void ImpactSound(AActor* Owner,ETouch Kind,int32 Take,FVector Point,bool Local)
    {
        if (uint8(Kind)>=UE_ARRAY_COUNT(Finishes)) return;
        const float Volume=Gain(Owner,Point,Local);
        if (Volume<=0.f) return;
        auto* Sample=Wave(Variation(Finishes[uint8(Kind)],Take));
        if (!Sample) return;
        if (Local) UGameplayStatics::PlaySound2D(Owner,Sample,Volume);
        else UGameplayStatics::PlaySoundAtLocation(Owner,Sample,Point,Volume);
    }
}
