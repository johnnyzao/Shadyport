#include "ShadyportGuildTicket.h"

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
    static const FString Invalid=TEXT("The squad pass is not valid. Enter the Bay again from the guild page.");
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
    if (Squad.Players.IsEmpty() || Squad.Players.Num()>3) return Invalid;
    if (Now>Squad.Expires) return TEXT("The squad pass has expired. The leader can start the visit again.");
    if (!Squad.Players.Contains(Player)) return TEXT("You are not in this squad.");
    if (Profile!=Squad.Side) return Squad.Side==1 ? TEXT("This squad plays police.") : TEXT("This squad plays thieves.");
    Out=MoveTemp(Squad);
    return FString();
}

FString ShadyportGuildTicket::TrustedKey()
{
    FString Text,Key;
    TSharedPtr<FJsonObject> Json;
    if (FFileHelper::LoadFileToString(Text,*FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Shadyport"),TEXT("Guild.json"))) &&
        FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Json) && Json.IsValid())
        Json->TryGetStringField(TEXT("key"),Key);
    return Key;
}
