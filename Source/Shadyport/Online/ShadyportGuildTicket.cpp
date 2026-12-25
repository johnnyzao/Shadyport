#include "ShadyportGuildTicket.h"
#include "ShadyportPlayerState.h"
#include "ShadyportConnection.h"
#include "ShadyportGameMode.h"
#include "ShadyportGameState.h"
#include "ShadyportGuildEmblem.h"
#include "ShadyportChatComponent.h"
#include "ShadyportGuild.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"

#include "Dom/JsonObject.h"
#include "Misc/Base64.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#define UI UI_ST
THIRD_PARTY_INCLUDES_START
#include <openssl/evp.h>
THIRD_PARTY_INCLUDES_END
#undef UI

namespace
{
    bool Decode(const FString& Text,TArray<uint8>& Out)
    {
        if (Text.IsEmpty() || Text.Len()>2048) return false;
        for (TCHAR C : Text) if (!FChar::IsAlnum(C) && C!='-' && C!='_') return false;
        return FBase64::Decode(Text,Out,EBase64Mode::UrlSafe);
    }

    bool CheckSignature(const FString& Body,const TArray<uint8>& Signature,const TArray<uint8>& Key)
    {
        if (Signature.Num()!=64 || Key.Num()!=32) return false;
        EVP_PKEY* PKey=EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519,nullptr,Key.GetData(),Key.Num());
        if (!PKey) return false;
        EVP_MD_CTX* Context=EVP_MD_CTX_new();
        const FTCHARToUTF8 Bytes(*Body);
        const bool bOk=Context && EVP_DigestVerifyInit(Context,nullptr,nullptr,nullptr,PKey)==1 &&
            EVP_DigestVerify(Context,Signature.GetData(),Signature.Num(),reinterpret_cast<const uint8*>(Bytes.Get()),Bytes.Length())==1;
        EVP_MD_CTX_free(Context);
        EVP_PKEY_free(PKey);
        return bOk;
    }
}

FString ShadyportGuildTicket::Verify(const FString& Ticket,const FString& Player,int32 Profile,const FString& PublicKey,int64 Now,FSquad& Out)
{
    static const FString Invalid=TEXT("The squad pass is not valid. Enter the city again from the guild page.");
    FString Body,SignatureText;
    if (!Ticket.Split(TEXT("."),&Body,&SignatureText)) return Invalid;
    TArray<uint8> Signature,Key,Json;
    if (!Decode(SignatureText,Signature) || !Decode(PublicKey,Key) || !Decode(Body,Json)) return Invalid;
    if (!CheckSignature(Body,Signature,Key)) return Invalid;

    TSharedPtr<FJsonObject> Payload;
    const FString Text(FUTF8ToTCHAR(reinterpret_cast<const ANSICHAR*>(Json.GetData()),Json.Num()));
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Payload) || !Payload.IsValid()) return Invalid;
    int32 Version=0;
    if (!Payload->TryGetNumberField(TEXT("v"),Version) || Version!=1) return Invalid;
    FSquad Squad;
    if (!Payload->TryGetStringField(TEXT("s"),Squad.Squad) || !Payload->TryGetNumberField(TEXT("d"),Squad.Side) ||
        !Payload->TryGetStringArrayField(TEXT("p"),Squad.Players) || !Payload->TryGetNumberField(TEXT("e"),Squad.Expires))
        return Invalid;
    Payload->TryGetStringField(TEXT("g"),Squad.Guild);
    Payload->TryGetStringField(TEXT("t"),Squad.Tag);
    Payload->TryGetStringField(TEXT("m"),Squad.Emblem);
    if (Squad.Side<0 || Squad.Side>2 || Squad.Players.IsEmpty() || Squad.Players.Num()>3) return Invalid;
    if (Now>Squad.Expires) return TEXT("The squad pass has expired. The leader can start the visit again.");
    if (!Squad.Players.Contains(Player)) return TEXT("You are not in this squad.");
    if (Profile!=Squad.Side) return Squad.Side==2 ? TEXT("This squad plays civilians.") : Squad.Side==1 ? TEXT("This squad plays police.") : TEXT("This squad plays thieves.");
    Out=MoveTemp(Squad);
    return FString();
}

FString ShadyportGuildTicket::TrustedKey()
{
    FString Text,Key;
    TSharedPtr<FJsonObject> Json;
    if (FFileHelper::LoadFileToString(Text,*UShadyportGuild::IdentityFile()) &&
        FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Json) && Json.IsValid())
        Json->TryGetStringField(TEXT("key"),Key);
    return Key;
}

void AShadyportPlayerState::ServerSocialChallenge_Implementation()
{
    const double Now=FPlatformTime::Seconds();
    if (Now-ChallengeAt<5 || IsABot()) return;
    ChallengeAt=Now;
    SocialChallenge=FGuid::NewGuid().ToString(EGuidFormats::Digits);
    ForceNetUpdate();
}

void AShadyportPlayerState::ServerSocialProof_Implementation(const FString& Ticket)
{
    if (SocialChallenge.IsEmpty() || Ticket.Len()>2300 || IsABot()) return;
    const FString Nonce=SocialChallenge;
    SocialChallenge.Reset();
    auto* Mode=GetWorld()->GetAuthGameMode<AShadyportGameMode>();
    auto* GS=GetWorld()->GetGameState<AShadyportGameState>();
    if (!Mode || !GS) return;
    const auto* Service=GetGameInstance()->GetSubsystem<UShadyportGuild>();
    FString Body,SignatureText;
    TArray<uint8> Signature,Key,Json;
    if (!Service || !Ticket.Split(TEXT("."),&Body,&SignatureText) || !Decode(SignatureText,Signature) ||
        !Decode(Service->PublicKey,Key) || !Decode(Body,Json) || !CheckSignature(Body,Signature,Key)) return;
    TSharedPtr<FJsonObject> Payload;
    const FString Text(FUTF8ToTCHAR(reinterpret_cast<const ANSICHAR*>(Json.GetData()),Json.Num()));
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Payload) || !Payload) return;
    FString Id,Alias,Number,Guild,Tag,Emblem,Challenge;
    int64 Expires=0;
    int32 Version=0;
    if (!Payload->TryGetNumberField(TEXT("v"),Version) || Version!=2 ||
        !Payload->TryGetStringField(TEXT("c"),Challenge) || Challenge!=Nonce ||
        !Payload->TryGetNumberField(TEXT("e"),Expires) || Expires<=FDateTime::UtcNow().ToUnixTimestamp() ||
        !Payload->TryGetStringField(TEXT("id"),Id) || Id.IsEmpty() ||
        !Payload->TryGetStringField(TEXT("alias"),Alias) || !Payload->TryGetStringField(TEXT("tag"),Number) ||
        (!ExpectedPlayer.IsEmpty() && ExpectedPlayer!=Id) || (!SocialPlayerId.IsEmpty() && SocialPlayerId!=Id)) return;
    if (const auto* PC=Cast<AShadyportPlayerController>(GetOwner()); PC && !PC->GarageAccount.IsEmpty() && PC->GarageAccount!=Id) return;
    for (const APlayerState* Entry:GS->PlayerArray)
        if (const auto* Other=Cast<AShadyportPlayerState>(Entry); Other && Other!=this && Other->SocialPlayerId==Id) return;
    Payload->TryGetStringField(TEXT("g"),Guild);
    Payload->TryGetStringField(TEXT("t"),Tag);
    Payload->TryGetStringField(TEXT("m"),Emblem);
    ProofUntil=FPlatformTime::Seconds()+90;
    SocialPlayerId=Id;
    if (auto* PC=Cast<AShadyportPlayerController>(GetOwner())) Mode->ResolveGarageVisit(*PC);
    SocialName=Alias+TEXT("#")+Number;
    bGuildSigned=true;
    GuildTag.Reset(); GuildLook=-1;
    if (!Guild.IsEmpty() && ShadyportGuildEmblem::ValidTag(Tag))
    {
        ShadyportGuildEmblem::FDesign Design;
        if (!Emblem.IsEmpty()) ShadyportGuildEmblem::Decode(Emblem,Design);
        GuildTag=Tag;
        GuildLook=int32(ShadyportGuildEmblem::PackLook(Design));
    }
    if (AActor* Controller=GetOwner())
        if (auto* Chat=Controller->FindComponentByClass<UShadyportChatComponent>()) Chat->SetVerifiedGuild(Guild);
    if (!PendingSquad.IsEmpty())
    {
        if (Guild==PendingGuild && !Guild.IsEmpty() && Profile==SquadProfile)
            Mode->JoinGuildSquad(*this,PendingSquad,Tag,Emblem);
        PendingSquad.Reset(); PendingGuild.Reset();
    }
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_SOCIAL verified=1 guild=%d squad=%d profile=%d"),int32(!Guild.IsEmpty()),Squad,int32(Profile));
}
