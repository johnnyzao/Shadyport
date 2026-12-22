#pragma once

#include "CoreMinimal.h"

class AActor;
class USkeletalMeshComponent;

// Street characters of the Wardrobe: physique, face, hair, beard, makeup, marks and tattoos.
// Their assets come from a licensed local pack and stay out of the public repository.
// Available() is false on a checkout without them.
namespace ShadyportStreet
{
    enum EField : int32
    {
        Sex, Body, Face, Skin, Eyes, Brows, Cut, Hair, Tips, Beard, BeardColor,
        Makeup, Shadow, Lips, Mark, InkFace, InkNeck, InkChest, InkBack, InkRight, InkLeft,
        // Append-only. Zero keeps the original look on existing profiles and bots.
        HideHair, HideHeart, HideScar, HideMakeup, HideArm, Count
    };
    using FLook=TStaticArray<int32,Count>;
    struct FOption { const TCHAR* Id; const TCHAR* Name; };

    inline constexpr int32 Heroes=3, InkSets=3, InkAreas=6, Tones=6, HairTones=30;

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
        {TEXT("RavenCurtain"),TEXT("Layered bob")},
        {TEXT("RavenKnot"),TEXT("High bun")},
        {TEXT("RavenCrest"),TEXT("Side crest")}};
    bool RavenCutAvailable(int32 Index);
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
    // Skin and Hair of Hush: 0 is the approved look. Hair also colours his beard and brows.
    inline constexpr int32 HushSkinTones=8, HushHairColours=14;
    FLinearColor HushTone(int32 Field,int32 Choice);
    // Each part needs all its assets on this PC.
    bool HushFaceAvailable();
    bool HushScarsAvailable();
    bool HushColoursAvailable();
    // The preset with any of his cuts, beards, marks and colours.
    bool IsHush(const FLook& Look);
    // Choices of a field for the man. Cut, beard, makeup, marks and ink start with "None".
    inline constexpr int32 RavenFaceCount=8;
    bool RavenFacesAvailable();
    inline constexpr const TCHAR* RavenMeshName=TEXT("SK_Raven");
    FLinearColor RavenSkinGain(int32 FaceIndex,int32 Tone);
    TArray<FOption> Options(int32 Field);
    int32 Limit(int32 Field,int32 ForSex);
    const TCHAR* HeroName(int32 Index);
    FLook Hero(int32 Index);
    const TCHAR* InkSetName(int32 Index);
    void InkSet(FLook& Look,int32 Index);
    const TCHAR* InkAreaName(int32 Area);
    FLinearColor Swatch(int32 Field,int32 Choice);
    // Keeps every value valid.
    void Check(FLook& Look);
    void SetSex(FLook& Look,int32 Value);
    FLook Shuffle();
    double Height(const FLook& Look);

    USkeletalMeshComponent* Spawn(AActor& Owner);
    void Apply(USkeletalMeshComponent& Body,const FLook& Look);
    // Match characters keep the existing skeleton for poses, hits and falls. The street body follows it.
    void Wear(USkeletalMeshComponent& Leader,const FLook& Look);
    void Hide(USkeletalMeshComponent& Leader);
    // A part modelled on the rest pose of a street body copies the driver's bones exactly like the body does.
    void Follow(USkeletalMeshComponent& Part,USkeletalMeshComponent& Leader);
    // Invisible skeleton of every runner. It drives poses, hits and falls.
    inline constexpr const TCHAR* Driver=TEXT("/Game/Shadyport/People/Street/SK_Driver");
    inline const FName WornTag=TEXT("ShadyportStreetWorn");
    TArray<uint8> Pack(const FLook& Look);
    bool Unpack(const TArray<uint8>& Data,FLook& Look);
    FLook Read();
    bool Save(const FLook& Look);
}
