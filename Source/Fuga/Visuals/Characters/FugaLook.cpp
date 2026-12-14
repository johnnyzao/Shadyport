#include "FugaLook.h"
#include "FugaPeople.h"
#include "FugaRunnerAppearance.h"
#include "FugaWardrobe.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"

namespace
{
    const TCHAR* const SkinTints[] = {TEXT("F0B798"), TEXT("F8D5B6"), TEXT("E9BD98"),
        TEXT("F1AEA2"), TEXT("DFA684"), TEXT("FADECF")};
    const TCHAR* const HairTints[] = {TEXT("855739"), TEXT("B5A483"), TEXT("654032"),
        TEXT("B55B38"), TEXT("DAAC60"), TEXT("A8A3A1")};
    static_assert(UE_ARRAY_COUNT(SkinTints) == FugaLook::FaceChoiceCount);
    static_assert(UE_ARRAY_COUNT(HairTints) == FugaLook::FaceChoiceCount);

    FString ProfileFile()
    {
#if !UE_BUILD_SHIPPING
        if (FParse::Param(FCommandLine::Get(),TEXT("GalleryTest")) || FParse::Param(FCommandLine::Get(),TEXT("WardrobeTest")))
        {
            FString GalleryLogFile;
            FParse::Value(FCommandLine::Get(),TEXT("abslog="),GalleryLogFile);
            return (GalleryLogFile.IsEmpty() ? FPaths::ProjectSavedDir() : FPaths::GetPath(GalleryLogFile))/TEXT("GalleryTest.ini");
        }
#endif
        return FPaths::ProjectSavedDir()/TEXT("Mostruario.ini");
    }

    bool WriteProfile(FConfigFile& Profile,const FString& File)
    {
        // Live sessions use -multiprocess, where FConfigFile::Write can report
        // success without writing. Serialize only our standalone wardrobe profile.
        FString Data;
        Profile.WriteToString(Data,File);
        return !Data.IsEmpty() && FFileHelper::SaveStringToFile(Data,*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }

    // Keep the old sections intact until a first save under the approved avatar.
    FString StoredSection(const FConfigFile& Profile,const FString& Name)
    {
        FString Old;
        Profile.GetString(TEXT("Avatar"), TEXT("Active"), Old);
        return FugaPeople::Supports(Name) && (Old==TEXT("Duarte") || Old==TEXT("Leonor")) ? Old : Name;
    }

    TArray<int32> ReadOutfit(const FConfigFile& Profile, const FString& Name)
    {
        TArray<int32> Values;
        Values.Init(0, FugaWardrobe::SlotCount);
        for (int32 Slot = 0; Slot < Values.Num(); ++Slot)
        {
            Profile.GetInt(*(Name+TEXT(".Cais")), *FString::FromInt(Slot), Values[Slot]);
            Values[Slot] = FMath::Clamp(Values[Slot], 0, FugaWardrobe::Count(Slot) - 1);
        }
        return Values;
    }

    FString FaceSection(const FString& Name)
    {
        return Name + TEXT(".Face");
    }

    TArray<int32> ReadIdentity(const FConfigFile& Profile, const FString& Name)
    {
        const FString Section = FaceSection(StoredSection(Profile,Name));
        TArray<int32> Face;
        Face.Init(0, FugaLook::FaceSlotCount);
        for (int32 Slot = 0; Slot < Face.Num(); ++Slot)
        {
            const bool Morph=FugaPeople::Supports(Name) && Slot==FugaPeople::Shape;
            if (Morph) Face[Slot]=FugaPeople::Neutral;
            const FString Key=Morph ? FString(TEXT("Rosto")) : FString::FromInt(Slot);
            Profile.GetInt(*Section,*Key,Face[Slot]);
            Face[Slot]=FMath::Clamp(Face[Slot],0,FugaPeople::Limit(Name,Slot)-1);
        }
        return Face;
    }

    bool SetFace(FConfigFile& Profile, const FString& Name, const TArray<int32>& Face)
    {
        if (Face.Num() != FugaLook::FaceSlotCount) return false;
        const FString Section = FaceSection(Name);
        for (int32 Slot = 0; Slot < Face.Num(); ++Slot)
        {
            if (Face[Slot]<0 || Face[Slot]>=FugaPeople::Limit(Name,Slot)) return false;
            const bool Morph=FugaPeople::Supports(Name) && Slot==FugaPeople::Shape;
            const FString Key=Morph ? FString(TEXT("Rosto")) : FString::FromInt(Slot);
            Profile.SetString(*Section,*Key,*FString::FromInt(Face[Slot]));
        }
        return true;
    }

    bool SetOutfit(FConfigFile& Profile, const FString& Name, const TArray<int32>& Values)
    {
        if (Values.Num() != FugaWardrobe::SlotCount) return false;
        Profile.SetString(TEXT("Avatar"), TEXT("Active"), *Name);
        for (int32 Slot = 0; Slot < Values.Num(); ++Slot)
        {
            if (Values[Slot] < 0 || Values[Slot] >= FugaWardrobe::Count(Slot)) return false;
            Profile.SetString(*(Name+TEXT(".Cais")), *FString::FromInt(Slot), *FString::FromInt(Values[Slot]));
        }
        return true;
    }
}

bool FugaLook::Supports(const FString& Name)
{
    return FugaPeople::Supports(Name);
}

FString FugaLook::Active()
{
    return FugaPeople::Avatar;
}

TArray<int32> FugaLook::Read(const FString& Name)
{
    FConfigFile Profile;
    Profile.Read(ProfileFile());
    return ReadOutfit(Profile, Name);
}

bool FugaLook::Save(const FString& Name, const TArray<int32>& Values)
{
    if (!Supports(Name)) return false;
    const FString File = ProfileFile();
    FConfigFile Profile;
    Profile.Read(File);
    return SetOutfit(Profile, Name, Values) && WriteProfile(Profile,File);
}

TArray<int32> FugaLook::ReadFace(const FString& Name)
{
    FConfigFile Profile;
    Profile.Read(ProfileFile());
    return ReadIdentity(Profile, Name);
}

bool FugaLook::SaveFace(const FString& Name, const TArray<int32>& Face)
{
    if (!Supports(Name)) return false;
    const FString File = ProfileFile();
    FConfigFile Profile;
    Profile.Read(File);
    return SetFace(Profile, Name, Face) && WriteProfile(Profile,File);
}

bool FugaLook::SaveProfile(const FString& Name, const TArray<int32>& Values, const TArray<int32>& Face)
{
    if (!Supports(Name)) return false;
    const FString File = ProfileFile();
    FConfigFile Profile;
    Profile.Read(File);
    return SetOutfit(Profile, Name, Values) && SetFace(Profile, Name, Face) && WriteProfile(Profile,File);
}

FLinearColor FugaLook::FaceColor(int32 Slot, int32 Choice)
{
    if (Choice >= 0 && Choice < FaceChoiceCount)
    {
        if (Slot == 1) return FLinearColor(FColor::FromHex(SkinTints[Choice]));
        if (Slot == 3) return FLinearColor(FColor::FromHex(HairTints[Choice]));
    }
    return FLinearColor::Transparent;
}

void FugaLook::PreviewFace(USkeletalMeshComponent* Skin, const FString& Name, const TArray<int32>& Values,
    const TArray<int32>& Face)
{
    if (!IsValid(Skin) || !Supports(Name) || Values.Num() != FugaWardrobe::SlotCount) return;
    FugaRunnerAppearance::Apply(*Skin, false, false, false, 0, Values, Face);
}

void FugaLook::Apply(USkeletalMeshComponent* Skin, const FString& Name, const TArray<int32>& Values,
    int32 ChangedSlot)
{
    if (!IsValid(Skin) || !Supports(Name) || Values.Num() != FugaWardrobe::SlotCount) return;
    if (FugaWardrobe::ChangesBody(ChangedSlot))
    {
        PreviewFace(Skin, Name, Values, ReadFace(Name));
    }
    FugaWardrobe::Apply(Skin, Values, ChangedSlot);
}

void FugaLook::Restore(USkeletalMeshComponent* Skin, const FString& Name)
{
    if (Supports(Name)) Apply(Skin, Name, Read(Name));
}

TArray<int32> FugaLook::EquipSolo(USkeletalMeshComponent* Skin, USkeletalMeshComponent* Arms, TArray<int32>& Face)
{
    Face.Reset();
    FConfigFile Profile;
    Profile.Read(ProfileFile());
    const FString Name = Active();
    if (!Skin || !FugaPeople::IsHuman(*Skin)) return {};
    TArray<int32> Values = ReadOutfit(Profile, Name);
    // The city grants backpacks through inventory, independently of fitting.
    if (Values.IsValidIndex(3)) Values[3]=0;
    Face = ReadIdentity(Profile, Name);
    FugaWardrobe::Apply(Skin, Values);
    return Values;
}
