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
    bool Fit07FEnabled();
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
