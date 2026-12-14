#include "FugaPanelAudio.h"
#include "FugaContact.h"
#include "FugaSfx.h"
#include "TimerManager.h"

namespace
{
    enum EImpactBank : int32 { Window, Sheet, Rubber, Lens, SolidMetal, Timber, Masonry, Rock, BankCount };
    struct FImpactSet
    {
        const TCHAR* Stem;
        int32 Count;
        float Gain;
        bool Original;
    };
    constexpr FImpactSet MaterialSets[]={
        {TEXT("Glass"),4,1.f,true}, {TEXT("Panel"),4,.55f,false},
        {TEXT("Tyre"),4,2.f,true}, {TEXT("Lamp"),4,.78f,false},
        {TEXT("Metal"),2,.72f,false}, {TEXT("Wood"),3,.76f,false},
        {TEXT("Brick"),3,.95f,false}, {TEXT("Stone"),3,.95f,false}
    };
    static_assert(UE_ARRAY_COUNT(MaterialSets)==BankCount);

    int32 GroupFor(uint8 Surface,bool Tyre,bool Lamp,bool CarPanel)
    {
        if (Lamp) return Lens;
        if (Tyre) return Rubber;
        switch (Surface)
        {
        case FugaContact::Glass: return Window;
        case FugaContact::Metal: return CarPanel ? Sheet : SolidMetal;
        case FugaContact::Wood: return Timber;
        case FugaContact::Stone: return Rock;
        case FugaContact::Brick: return Masonry;
        default: return INDEX_NONE;
        }
    }
}

void UFugaPanelAudio::Prepare()
{
    if (!Samples.IsEmpty() || !FugaSfx::CanPlay(GetWorld())) return;
    static_assert(UE_ARRAY_COUNT(Remaining)==BankCount && UE_ARRAY_COUNT(Previous)==BankCount);
    Samples.SetNum(BankCount*4);
    for (int32 Group=0;Group<BankCount;++Group)
    {
        const auto& Set=MaterialSets[Group];
        for (int32 I=0;I<Set.Count;++I)
        {
            const FString Path=FString::Printf(TEXT("%s%s%d.%s%d"),
                Set.Original ? TEXT("/Game/Fuga/Audio/PaineisV4/") : TEXT("/Game/Fuga/Audio/Materiais11/"),
                Set.Stem,I+1,Set.Stem,I+1);
            auto* Wave=LoadObject<USoundWave>(nullptr,*Path);
            FugaSfx::Route(Wave);
            Samples[Group*4+I]=Wave;
        }
    }
}

int32 UFugaPanelAudio::Next(int32 Group)
{
    // Exhaust the available takes, avoiding a repeat across the cycle boundary.
    uint8& Mask=Remaining[Group];
    const int32 Size=MaterialSets[Group].Count;
    if (!Mask) Mask=uint8((1<<Size)-1);
    int32 Choices[4],Count=0;
    for (int32 I=0;I<Size;++I)
        if ((Mask & (1<<I)) && I!=Previous[Group]) Choices[Count++]=I;
    const int32 Pick=Choices[Variation.RandRange(0,Count-1)];
    Previous[Group]=Pick;
    Mask&=~(1<<Pick);
    return Group*4+Pick;
}

void UFugaPanelAudio::NoteLocalShot(UWorld* World)
{
    if (auto* Bank=World->GetSubsystem<UFugaPanelAudio>())
        Bank->LastShotTime=World->GetTimeSeconds();
}

bool UFugaPanelAudio::Play(const UObject* Owner,uint8 Surface,bool Tyre,bool Lamp,bool CarPanel)
{
    const int32 Group=GroupFor(Surface,Tyre,Lamp,CarPanel);
    if (Group==INDEX_NONE) return false;
    auto* World=Owner->GetWorld();
    if (!FugaSfx::CanPlay(World)) return false;
    auto* Bank=World->GetSubsystem<UFugaPanelAudio>();
    if (!Bank) return false;
    Bank->Prepare();
    const int32 Index=Bank->Next(Group);
    auto* Wave=Bank->Samples[Index].Get();
    if (!Wave) return false;
    // Keep the existing spacing of vehicle contacts. Glass is immediate everywhere.
    const bool Spaced=Group==Sheet || Group==Rubber || Group==Lens;
    const float Delay=Spaced ? float(Bank->LastShotTime+.055-World->GetTimeSeconds()) : 0.f;
    const float Gain=MaterialSets[Group].Gain;
    if (Delay>0.f)
    {
        FTimerHandle Timer;
        World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(Bank,[Bank,Index,Gain]()
        {
            UGameplayStatics::PlaySound2D(Bank->GetWorld(),Bank->Samples[Index].Get(),Gain);
        }),Delay,false);
    }
    else UGameplayStatics::PlaySound2D(Owner,Wave,Gain);
#if !UE_BUILD_SHIPPING
    static const bool Probe=FParse::Param(FCommandLine::Get(),TEXT("FugaPanelProbe")) ||
        FParse::Param(FCommandLine::Get(),TEXT("FugaMaterialsProbe"));
    if (Probe) UE_LOG(LogTemp,Display,TEXT("FUGA_PANEL_AUDIO %s"),*Wave->GetName());
#endif
    return true;
}
