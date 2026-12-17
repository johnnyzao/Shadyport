#pragma once

#include "CoreMinimal.h"

// Squad tickets from the guild service: base64url(JSON) "." base64url(Ed25519 signature of the first part).
// The room checks them offline with the service's public key, so a host inside Tailscale needs no Internet.
namespace ShadyportGuildTicket
{
    struct FSquad
    {
        // Tag and Emblem (ShadyportGuildEmblem::Encode code) are signed with the rest.
        FString Squad, Guild, Tag, Emblem;
        int32 Side=0;
        TArray<FString> Players;
        int64 Expires=0;
    };

    // PublicKey: the base64url Ed25519 key of the service (UShadyportGuild::PublicKey).
    // Checks the signature, the expiry, that Player is listed and that Profile matches the squad side.
    // Returns an empty string on success, otherwise the reason to refuse the login.
    FString Verify(const FString& Ticket,const FString& Player,int32 Profile,const FString& PublicKey,int64 Now,FSquad& Out);

    // The key that this game trusts: from Saved/Shadyport/Guild.json.
    FString TrustedKey();
}
