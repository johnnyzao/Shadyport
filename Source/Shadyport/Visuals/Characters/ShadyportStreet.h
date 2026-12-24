#pragma once

#include "CoreMinimal.h"

class AActor;
class USkeletalMeshComponent;

// The two characters of the game, Hush and Raven: face, hair, beard, makeup, marks and tattoos.
// The assets of Hush stay out of the public repository. Without them he is drawn as Raven.
// Available() is false without any of the two.
namespace ShadyportStreet
{
    enum EField : int32
    {
        Sex, Body, Face, Skin, Eyes, Brows, Cut, Hair, Tips, Beard, BeardColor,
        Makeup, Shadow, Lips, Mark, InkFace, InkNeck, InkChest, InkBack, InkRight, InkLeft,
        // Body and InkFace to InkLeft belonged to retired characters. They stay at zero and keep their places.
        // Append-only. Zero keeps the original look on existing profiles and bots.
        HideHair, HideHeart, HideScar, HideMakeup, HideArm,
        // Body tattoos: one design for each zone, and three places for the face.
        BodyInk, FaceTattoo=BodyInk+10, Count=FaceTattoo+3
    };
    using FLook=TStaticArray<int32,Count>;
    struct FOption { const TCHAR* Id; const TCHAR* Name; };

    inline constexpr int32 Heroes=2, Tones=6;

    bool Available();
    bool HushAvailable();
    bool RavenAvailable();
    bool RavenLayersAvailable();
    bool RavenArmAvailable();
    inline constexpr const TCHAR* HushName=TEXT("Hush");
    inline constexpr const TCHAR* RavenName=TEXT("Raven");
    // Stable packet indices. HideHair is independent of the selected cut.
    inline constexpr FOption RavenCuts[]={
        {TEXT("Groom_Raven_Wolfcut"),TEXT("Wolf cut")},
        {TEXT("RavenBuzz"),TEXT("Buzz cut")},
        {TEXT("RavenSweep"),TEXT("Swept back")},
        {TEXT("RavenMullet"),TEXT("Punk mullet")},
        {TEXT("RavenKnot"),TEXT("High bun")},
        {TEXT("RavenBoxer"),TEXT("Boxer braids")},
        {TEXT("RavenStubble"),TEXT("Shadow shave")}};
    bool RavenCutAvailable(int32 Index);
    // The cut fitted to her own head when it is installed, or the one made on the old head.
    FString RavenCutPath(int32 Index);
    // Hush stores Cut 0 for no hair and Cut N for entry N-1. The order is part of the packet.
    inline constexpr FOption HushCuts[]={
        {TEXT("HushCrop"),TEXT("Crop")},
        {TEXT("HushSwept"),TEXT("Swept back")},
        {TEXT("HushParted"),TEXT("Side part")},
        {TEXT("HushBuzz"),TEXT("Buzz cut")},
        {TEXT("HushUndercut"),TEXT("Undercut")},
        {TEXT("HushClassic"),TEXT("Classic")},
        {TEXT("HushMohawk"),TEXT("Mohawk")},
        {TEXT("HushMop"),TEXT("Bowl cut")},
        {TEXT("HushMiddle"),TEXT("Middle part")},
        {TEXT("HushKnot"),TEXT("Top knot")}};
    bool HushCutAvailable(int32 Index);
    FString HushCutPath(int32 Index);
    // Beard and Mark follow the same rule: 0 for none and N for entry N-1.
    inline constexpr FOption HushBeards[]={
        {TEXT("Stubble"),TEXT("Stubble")},
        {TEXT("Short"),TEXT("Short beard")},
        {TEXT("Full"),TEXT("Full beard")},
        {TEXT("Circle"),TEXT("Circle beard")},
        {TEXT("Anchor"),TEXT("Anchor beard")},
        {TEXT("VanDyke"),TEXT("Van Dyke")},
        {TEXT("Horseshoe"),TEXT("Horseshoe")},
        {TEXT("Moustache"),TEXT("Moustache")}};
    // His own marks. None of them sits where a beard covers it.
    inline constexpr FOption HushScars[]={
        {TEXT("Slash"),TEXT("Knife slash")},
        {TEXT("Across"),TEXT("Nose cut")},
        {TEXT("Cross"),TEXT("Cross")},
        {TEXT("Bullet"),TEXT("Bullet scar")},
        {TEXT("Graze"),TEXT("Graze")},
        {TEXT("Wire"),TEXT("Barbed wire")},
        {TEXT("Boxer"),TEXT("Boxer")},
        {TEXT("Pocks"),TEXT("Pockmarks")},
        {TEXT("Bite"),TEXT("Bite")},
        {TEXT("Tally"),TEXT("Tally marks")},
        {TEXT("Throat"),TEXT("Throat scar")}};
    // Skin, Hair and Eyes of Hush: 0 is the approved look. Beard and brows take the colour of the hair while theirs is at 0.
    // BeardColor follows the rule of Tips: N for hair colour N-1.
    inline constexpr int32 HushSkinTones=8, HushHairColours=24, HushEyeColours=7, HushBrowColours=8, HushFaceCount=8;
    FLinearColor HushTone(int32 Field,int32 Choice);
    // Each part needs all its assets on this PC.
    bool HushFaceAvailable();
    bool HushScarsAvailable();
    bool HushColoursAvailable();
    // Face 0 is the approved one. The others are shapes in his mesh, each with its own set of beards.
    bool HushTypesAvailable();
    // His tattoos, highlights, eye and brow colours were imported together. The shirt covers his chest and back.
    bool HushTattoosAvailable();
    // Tips follows the rule of Raven: 0 for none and N for hair colour N-1.
    bool HushTipsAvailable(const FLook& Look);
    bool IsHush(const FLook& Look);
    inline constexpr int32 RavenFaceCount=8;
    bool RavenFacesAvailable();
    // Eyes, Brows and Hair of Raven: 0 is the approved look, the same on every face.
    inline constexpr int32 RavenEyeColours=7, RavenBrowColours=7, RavenHairColours=24;
    // Tips is her second hair colour, in fine threads: 0 for none and N for hair colour N-1. Shaved cuts have no locks for it.
    bool RavenTipsAvailable(const FLook& Look);
    // Zones of the body tattoos in the order of the fields. Zero is none in every one of them.
    namespace EZone { enum : int32 { ArmL, ArmR, LegL, LegR, Torso, Back, Neck, Head, HandL, HandR, Count }; }
    static_assert(EZone::Count==FaceTattoo-BodyInk);
    inline constexpr int32 ZoneTattoos=5, FaceTattoos=9, FacePlaces=ShadyportStreet::Count-FaceTattoo;
    bool RavenTattoosAvailable();
    // The heart of Raven takes one of the three places of the face.
    int32 FaceTattooCount(const FLook& Look);
    // The eye and brow sheet that takes a colour.
    bool RavenColoursAvailable();
    FLinearColor RavenTone(int32 Field,int32 Choice);
    // Model F is Raven and model M is Hush. F is also the default body.
    inline constexpr const TCHAR* RavenMeshName=TEXT("SK_Model_F");
    inline constexpr const TCHAR* HushMeshName=TEXT("SK_Model_M");
    FLinearColor RavenSkinGain(int32 Tone);
    // Number of choices of a field.
    int32 Limit(int32 Field,int32 ForSex);
    const TCHAR* HeroName(int32 Index);
    // The look each one starts with: 0 is Hush and 1 is Raven, like the Sex field.
    FLook Hero(int32 Index);
    // Skin, eyeshadow and lipstick of Raven.
    FLinearColor Swatch(int32 Field,int32 Choice);
    // Keeps every value valid.
    void Check(FLook& Look);
    void SetSex(FLook& Look,int32 Value);
    double Height(const FLook& Look);

    USkeletalMeshComponent* Spawn(AActor& Owner);
    void Apply(USkeletalMeshComponent& Body,const FLook& Look);
    // Match characters keep the existing skeleton for poses, hits and falls. The street body follows it.
    void Wear(USkeletalMeshComponent& Leader,const FLook& Look);
    void Hide(USkeletalMeshComponent& Leader);
    // A part modelled on the rest pose of a street body copies the driver's bones exactly like the body does.
    void Follow(USkeletalMeshComponent& Part,USkeletalMeshComponent& Leader);
    // Model F, never drawn, is the skeleton of every runner. It drives poses, hits and falls.
    inline constexpr const TCHAR* Driver=TEXT("/Game/Shadyport/People/Street/SK_Model_F");
    inline const FName WornTag=TEXT("ShadyportStreetWorn");
    TArray<uint8> Pack(const FLook& Look);
    bool Unpack(const TArray<uint8>& Data,FLook& Look);
    FLook Read();
    // The look a character was last left with, also while the other one is worn. Otherwise its preset.
    FLook LastLook(int32 Index);
    bool Save(const FLook& Look);
}
