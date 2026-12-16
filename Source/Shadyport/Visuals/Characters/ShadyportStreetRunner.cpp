#include "ShadyportGame.h"
#include "ShadyportStreet.h"
#include "Misc/App.h"

void AShadyportPlayerState::ServerStreet_Implementation(const TArray<uint8>& Look)
{
    // Never forward what a client sends as it is: every field returns to its valid range.
    ShadyportStreet::FLook Valid;
    if (!ShadyportStreet::Unpack(Look,Valid)) return;
    Street=ShadyportStreet::Pack(Valid);
    ForceNetUpdate();
}

void AShadyportCharacter::UpdateStreet(bool bLocal)
{
    auto* PS=GetPlayerState<AShadyportPlayerState>();
    if (bLocal && PS && !bStreetSent)
    {
        bStreetSent=true;
        PS->ServerStreet(ShadyportStreet::Pack(ShadyportStreet::Read()));
    }
    if (GetNetMode()==NM_DedicatedServer || !FApp::CanEverRender()) return;
    const double Now=GetWorld()->GetTimeSeconds();
    if (!StreetSince) StreetSince=Now;
    TArray<uint8> Wanted;
    if (PS) Wanted=PS->Street;
    if (Wanted.IsEmpty())
    {
        // Bots never send a look. A player without one gets the same character after a short wait.
        if (!IsBot() && Now-StreetSince<3.) return;
        Wanted=ShadyportStreet::Pack(ShadyportStreet::Hero((PS ? PS->GetPlayerId() : 0)%ShadyportStreet::Heroes));
    }
    if (Wanted==StreetWorn) return;
    ShadyportStreet::FLook Look;
    if (!ShadyportStreet::Unpack(Wanted,Look)) return;
    StreetWorn=MoveTemp(Wanted);
#if !UE_BUILD_SHIPPING
    FString Codes;
    for (const uint8 Value : StreetWorn) Codes+=FString::Printf(TEXT("%d."),Value);
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_STREET local=%d bot=%d look=%s"),bLocal,IsBot(),*Codes);
#endif
    ShadyportStreet::Wear(*GetMesh(),Look,false);
    if (bLocal) ShadyportStreet::Wear(*Arms,Look,true);
}
