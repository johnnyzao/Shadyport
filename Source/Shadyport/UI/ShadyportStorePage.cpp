#include "ShadyportGallery.h"
#include "ShadyportBooking.h"
#include "ShadyportMenuScene.h"
#include "ShadyportPremiumStore.h"
#include "ShadyportSCView.h"
#include "ShadyportSfx.h"
#include "Kismet/GameplayStatics.h"

// STORE in the main menu. The case is ShadyportStoreCase; My base, the wardrobe and the administrator keep the flat Store.
void AShadyportGallery::OpenStore(int32 Finish,bool bAtOnce)
{
    if (!Basement || Basement->Missing()) { ShadyportPremiumStore::Open(*this,Finish<0 ? 0 : 10+Finish); return; }
    ShadyportStoreCase::Open(Store,Finish,bAtOnce);
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_STORE open finish=%d"),Store.Finish);
}

void AShadyportGallery::StoreTick(float Dt)
{
    if (bBase || View!=EGalleryView::Menu || Booking || IsMenuLoading()) return;
    ShadyportStoreCase::Tick(Store,Dt);
    // The measured level of the approved preview against the room of the game.
    constexpr float Gain=.45f, LampGain=.225f;
    for (int32 I=0;I<Store.Cues.Num();)
    {
        auto& Cue=Store.Cues[I];
        if ((Cue.Wait-=Dt)>0) { ++I; continue; }
        const FString Name=Cue.Take==INDEX_NONE ? FString(TEXT("Cave_"))+Cue.Name : FString::Printf(TEXT("Cave_Store%s%d"),Cue.Name,Cue.Take+1);
        if (ShadyportSfx::CanPlay(GetWorld()))
            if (auto* Wave=ShadyportSfx::Load(*Name)) UGameplayStatics::PlaySound2D(this,Wave,Cue.Take==INDEX_NONE ? LampGain : Gain);
        Store.Cues.RemoveAt(I);
    }
    if (Store.Trial<0) return;
    const int32 Id=Store.Trial;
    Store.Trial=INDEX_NONE;
    ShadyportSCView::Trial(*this,Id);
}
