#include "ShadyportSettings.h"
#include "ShadyportVoiceComponent.h"
#include "ShadyportNametags.h"
#include "ShadyportText.h"
#include "ShadyportDisplay.h"
#include "ShadyportVideo.h"
#include "ShadyportHomeMode.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ShadyportSettingsPanel.h"
#include "ShadyportSettingsWidget.h"
#include "ShadyportSettingsWall.h"
#include "ShadyportAdminMenu.h"
#include "ShadyportPremiumStore.h"
#include "ShadyportSCView.h"
#include "ShadyportConnection.h"
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "ShadyportBlock.h"
#include "ShadyportChart.h"
#include "ShadyportHeistMap.h"
#include "ShadyportPings.h"
#include "Kismet/GameplayStatics.h"
#include "ShadyportSfx.h"
#include "AudioDevice.h"
#include "Engine/World.h"
#include "GameFramework/PlayerInput.h"
#include "InputKeyEventArgs.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/DelayedAutoRegister.h"
#include "Misc/Paths.h"

namespace
{
    bool UseMatchSettingsConfig()
    {
#if !UE_BUILD_SHIPPING
        const TCHAR* CommandLine=FCommandLine::Get();
        if (FParse::Param(CommandLine,TEXT("ShadyportWalkthrough")) &&
            !FParse::Param(CommandLine,TEXT("ShadyportSettings"))) return false;
#endif
        return GConfig && !GGameUserSettingsIni.IsEmpty();
    }

    void ApplyMasterVolume(UWorld& World,int32 Percent)
    {
        ShadyportSfx::ApplyMaster(&World,Percent);
    }

    using ShadyportSettings::EShoulderMode;

    EShoulderMode LoadShoulderMode()
    {
        using namespace ShadyportSettings;
        if (!UseMatchSettingsConfig()) return EShoulderMode::Right;
        int32 Mode=INDEX_NONE;
        if (GConfig->GetInt(Section,ShoulderKey,Mode,GGameUserSettingsIni) &&
            Mode>=0 && Mode<ShoulderModeCount) return EShoulderMode(Mode);

        // Previous profiles stored 0=Automatic, 1=Right, 2=Left under ShoulderMode.
        int32 Legacy=INDEX_NONE;
        if (GConfig->GetInt(Section,TEXT("ShoulderMode"),Legacy,GGameUserSettingsIni) && Legacy==2)
            return EShoulderMode::Left;
        return EShoulderMode::Right;
    }

    EShoulderMode CycleShoulder(EShoulderMode Mode,int32 Direction)
    {
        const int32 Count=ShadyportSettings::ShoulderModeCount;
        return EShoulderMode((int32(Mode)+Direction%Count+Count)%Count);
    }

    void SaveShoulderMode(EShoulderMode Mode)
    {
        using namespace ShadyportSettings;
        if (!UseMatchSettingsConfig()) return;
        GConfig->SetInt(Section,ShoulderKey,int32(Mode),GGameUserSettingsIni);
        ShadyportSettings::Commit();
    }

}

namespace
{
    using FStored=TMap<TPair<FString,FName>,FString>;
    FStored Known; // player values as this window last read or wrote them
    bool bProtected=false;

    FStored PlayerValues(const FConfigFile& File)
    {
        FStored Result;
        TArray<FString> Names;
        File.GetKeys(Names);
        for (const FString& Name : Names)
            if (const FConfigSection* Values=Name.StartsWith(TEXT("Shadyport.")) ? File.FindSection(Name) : nullptr)
                for (FConfigSection::TConstIterator It(*Values);It;++It)
                    Result.Add({Name,It.Key()},It.Value().GetSavedValueForWriting());
        return Result;
    }

    // A test without its own -UserDir shares the player's file and must leave it alone.
    bool OwnsFile()
    {
        const TCHAR* Line=FCommandLine::Get();
        FString Folder;
        return FParse::Value(Line,TEXT("UserDir="),Folder) ||
            !(FApp::IsUnattended() || FParse::Param(Line,TEXT("RenderOffscreen")));
    }

    void PutValue(const TPair<FString,FName>& Key,const FString* Value)
    {
        const FString Name=Key.Value.ToString();
        if (Value) GConfig->SetString(*Key.Key,*Name,**Value,GGameUserSettingsIni);
        else GConfig->RemoveKey(*Key.Key,*Name,GGameUserSettingsIni);
    }

    // Servers skip the display subsystem but also save on exit.
    FDelayedAutoRegisterHelper ProtectAtStart(EDelayedRegisterRunPhase::EndOfEngineInit,[](){ ShadyportSettings::Protect(); });
}

void ShadyportSettings::Protect()
{
    if (bProtected || GIsEditor || !GConfig || GGameUserSettingsIni.IsEmpty()) return;
    FConfigFile* File=GConfig->FindConfigFile(GGameUserSettingsIni);
    if (!File) return;
    File->NoSave=true;
    Known=PlayerValues(*File);
    bProtected=true;
}

void ShadyportSettings::Commit()
{
    if (!GConfig || GGameUserSettingsIni.IsEmpty()) return;
    Protect();
    if (!bProtected)
    {
        GConfig->Flush(false,GGameUserSettingsIni);
        return;
    }
    FConfigFile* File=GConfig->FindConfigFile(GGameUserSettingsIni);
    if (!File || !OwnsFile()) return;
    const FStored Mine=PlayerValues(*File);

    // Keep what another window saved in the meantime, except where this one changed the same value.
    FStored Merged;
    FConfigFile Disk;
    const FString Path=FConfigCacheIni::GetDestIniFilename(TEXT("GameUserSettings"),nullptr,*FPaths::GeneratedConfigDir());
    if (FPaths::FileExists(Path)) Disk.Read(Path);
    if (Disk.Num()>0)
    {
        const FStored Theirs=PlayerValues(Disk);
        TSet<TPair<FString,FName>> Keys;
        for (const auto& Entry : Mine) Keys.Add(Entry.Key);
        for (const auto& Entry : Theirs) Keys.Add(Entry.Key);
        const auto Same=[](const FString* A,const FString* B){ return A && B ? A->Equals(*B) : A==B; };
        for (const auto& Key : Keys)
        {
            const FString* Own=Mine.Find(Key);
            const FString* Other=Theirs.Find(Key);
            if (!Same(Own,Known.Find(Key)) || Same(Own,Other)) continue;
            Merged.Add(Key,Own ? *Own : FString());
            PutValue(Key,Other);
        }
    }
    File->NoSave=false;
    const bool bSaved=GConfig->Flush(false,GGameUserSettingsIni);
    File->NoSave=true;
    // This window keeps showing its own values, so a later save does not mistake them for a change.
    for (const auto& Entry : Merged) PutValue(Entry.Key,Mine.Find(Entry.Key));
    if (bSaved) Known=Mine;
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_SETTINGS saved=%d merged=%d"),int32(bSaved),Merged.Num());
}

namespace
{
    struct FAimMultiplier
    {
        const TCHAR* Key;
        float Value=1.f;

        const float Maximum;

        float Clean(float Input) const
        {
            using namespace ShadyportSettings;
            if (!FMath::IsFinite(Input)) return 1.f;
            return ScopeNotch*FMath::RoundToInt(FMath::Clamp(Input,ScopeLeast,Maximum)/ScopeNotch);
        }

        FAimMultiplier(const TCHAR* InKey,float InMaximum) : Key(InKey),Maximum(InMaximum)
        {
            if (UseMatchSettingsConfig()) GConfig->GetFloat(ShadyportSettings::Section,Key,Value,GGameUserSettingsIni);
            Value=Clean(Value);
        }

        bool Set(float Input)
        {
            const float Next=Clean(Input);
            if (FMath::IsNearlyEqual(Next,Value,.001f)) return false;
            Value=Next;
            if (UseMatchSettingsConfig())
                GConfig->SetString(ShadyportSettings::Section,Key,*FString::Printf(TEXT("%.2f"),Value),GGameUserSettingsIni);
            return true;
        }
    };

    FAimMultiplier& AimMultiplier(EShadyportSetting Setting)
    {
        static FAimMultiplier Ads(TEXT("AdsSensitivity"),ShadyportSettings::AdsMost);
        static FAimMultiplier Scope(TEXT("ScopeSensitivity"),ShadyportSettings::ScopeMost);
        return Setting==EShadyportSetting::AdsSensitivity ? Ads : Scope;
    }
}

float ShadyportSettings::AdsSensitivity() { return AimMultiplier(EShadyportSetting::AdsSensitivity).Value; }
float ShadyportSettings::ScopeSensitivity() { return AimMultiplier(EShadyportSetting::ScopeSensitivity).Value; }
bool ShadyportSettings::SetScopeSensitivity(float Value) { return AimMultiplier(EShadyportSetting::ScopeSensitivity).Set(Value); }

void ShadyportSettings::FValues::Load()
{
    if (UseMatchSettingsConfig())
    {
        GConfig->GetFloat(Section,ShadyportSettings::Sensitivity,Sensitivity,GGameUserSettingsIni);
        GConfig->GetBool(Section,ConfirmDelete,bConfirmDelete,GGameUserSettingsIni);
        GConfig->GetBool(Section,Confirmation,bConfirm,GGameUserSettingsIni);
        GConfig->GetInt(Section,ShadyportSettings::Volume,Volume,GGameUserSettingsIni);
        GConfig->GetBool(Section,AimToggle,bAimToggle,GGameUserSettingsIni);
        ShoulderMode=LoadShoulderMode();
        GConfig->GetBool(Section,ShadyportSettings::AutoReload,bAutoReload,GGameUserSettingsIni);
    }
    Fov=ShadyportSettings::FixedFov;
    Sensitivity=FMath::IsFinite(Sensitivity) ? FMath::Clamp(Sensitivity,.03f,.32f) : .12f;
    Volume=FMath::Clamp(Volume,0,100);
}

const TCHAR* ShadyportSettings::FValues::Label(EShadyportSetting Setting)
{
    if (ShadyportNametags::Owns(Setting)) return ShadyportNametags::Label(Setting);
    if (Setting>=EShadyportSetting::VSync) return ShadyportVideo::Label(Setting);
    switch (Setting)
    {
    case EShadyportSetting::Fov: return TEXT("Field of view");
    case EShadyportSetting::Sensitivity: return TEXT("Mouse sensitivity");
    case EShadyportSetting::AdsSensitivity: return TEXT("ADS sensitivity");
    case EShadyportSetting::ScopeSensitivity: return TEXT("Scope sensitivity");
    case EShadyportSetting::ConfirmDelete: return TEXT("Confirm item deletion");
    case EShadyportSetting::Confirmation: return TEXT("Confirmation sound");
    case EShadyportSetting::Volume: return TEXT("Master volume");
    case EShadyportSetting::Environment: return TEXT("Ambience");
    case EShadyportSetting::Weapons: return TEXT("Weapons");
    case EShadyportSetting::Impacts: return TEXT("Impacts");
    case EShadyportSetting::Eliminations: return TEXT("Eliminations");
    case EShadyportSetting::Effects: return TEXT("Other effects");
    case EShadyportSetting::Interface: return TEXT("Interface");
    case EShadyportSetting::Music: return TEXT("Music");
    case EShadyportSetting::AimBehavior: return TEXT("Aim mode");
    case EShadyportSetting::Shoulder: return TEXT("Shoulder");
    case EShadyportSetting::AutoReload: return TEXT("Auto reload");
    case EShadyportSetting::Resolution: return TEXT("Resolution");
    case EShadyportSetting::Borderless: return TEXT("Borderless fullscreen");
    case EShadyportSetting::Language: return TEXT("Language");
    case EShadyportSetting::DrivingCrosshair: return TEXT("Crosshair while driving");
    case EShadyportSetting::VisualSoundEffects: return TEXT("Visual sound effects");
    default: return TEXT("");
    }
}

bool ShadyportSettings::FValues::Enabled(EShadyportSetting Setting) const
{
    if (ShadyportNametags::Owns(Setting)) return ShadyportNametags::Enabled(Setting);
    if (Setting>=EShadyportSetting::VSync) return ShadyportVideo::Enabled(Setting);
    if (Setting==EShadyportSetting::Borderless) return ShadyportDisplay::Borderless();
    if (Setting==EShadyportSetting::AutoReload) return bAutoReload;
    if (Setting==EShadyportSetting::ConfirmDelete) return bConfirmDelete;
    if (Setting==EShadyportSetting::DrivingCrosshair) return DrivingCrosshair();
    if (Setting==EShadyportSetting::VisualSoundEffects) return VisualSoundEffects();
    return Setting==EShadyportSetting::Confirmation && bConfirm;
}

FString ShadyportSettings::FValues::Text(EShadyportSetting Setting) const
{
    if (ShadyportNametags::Owns(Setting)) return ShadyportNametags::Text(Setting);
    if (Setting>=EShadyportSetting::VSync) return ShadyportVideo::Text(Setting);
    if (Setting>=EShadyportSetting::Environment && Setting<=EShadyportSetting::Music)
        return FString::Printf(TEXT("%d%%"),ShadyportSfx::CategoryVolume(Setting));
    switch (Setting)
    {
    case EShadyportSetting::Resolution:
    {
        const FIntPoint Size=ShadyportDisplay::Resolution();
        return FString::Printf(TEXT("%d × %d"),Size.X,Size.Y);
    }
    case EShadyportSetting::Fov: return FString::Printf(TEXT("%.0f°"),Fov);
    case EShadyportSetting::Sensitivity:
    case EShadyportSetting::AdsSensitivity:
    case EShadyportSetting::ScopeSensitivity:
    {
        const FString Value=FString::Printf(TEXT("%.2f"),Setting==EShadyportSetting::Sensitivity ? Sensitivity : AimMultiplier(Setting).Value);
        return ShadyportText::Portuguese() ? Value.Replace(TEXT("."),TEXT(",")) : Value;
    }
    case EShadyportSetting::Language: return ShadyportText::Name(ShadyportText::Current());
    case EShadyportSetting::Volume: return FString::Printf(TEXT("%d%%"),Volume);
    case EShadyportSetting::AimBehavior: return bAimToggle ? TEXT("Toggle") : TEXT("Hold");
    case EShadyportSetting::Shoulder:
        return ShoulderMode==EShoulderMode::Left ? TEXT("Left") : TEXT("Right");
    case EShadyportSetting::VisualSoundEffects:
    {
        constexpr const TCHAR* Styles[]={TEXT("Off"),TEXT("Crosshair"),TEXT("Compass"),TEXT("Icons")};
        static_assert(UE_ARRAY_COUNT(Styles)==int32(ESoundStyle::Count));
        return Styles[int32(SoundStyle())];
    }
    default: return Enabled(Setting) ? TEXT("On") : TEXT("Off");
    }
}

bool ShadyportSettings::FValues::AtLimit(EShadyportSetting Setting,int32 Direction) const
{
    if (ShadyportNametags::Owns(Setting)) return ShadyportNametags::AtLimit(Setting,Direction);
    if (Setting>=EShadyportSetting::VSync) return ShadyportVideo::AtLimit(Setting,Direction);
    if (Setting>=EShadyportSetting::Environment && Setting<=EShadyportSetting::Music)
        return ShadyportSfx::CategoryVolume(Setting)==(Direction<0 ? 0 : 100);
    switch (Setting)
    {
    case EShadyportSetting::Resolution: return ShadyportDisplay::AtLimit(Direction);
    case EShadyportSetting::Fov: return Direction<0 ? Fov<=82.f : Fov>=110.f;
    case EShadyportSetting::Sensitivity: return Direction<0 ? Sensitivity<=.0301f : Sensitivity>=.3199f;
    case EShadyportSetting::AdsSensitivity:
    case EShadyportSetting::ScopeSensitivity:
        return Direction<0 ? AimMultiplier(Setting).Value<=ScopeLeast+.001f : AimMultiplier(Setting).Value>=AimMultiplier(Setting).Maximum-.001f;
    case EShadyportSetting::Volume: return Direction<0 ? Volume<=0 : Volume>=100;
    default: return false;
    }
}

bool ShadyportSettings::FValues::Range(EShadyportSetting Setting,int32& Index,int32& Last) const
{
    if (IsRange(Setting)) return false;
    if (ShadyportNametags::Owns(Setting)) return ShadyportNametags::Range(Setting,Index,Last);
    Last=1;
    switch (Setting)
    {
    case EShadyportSetting::AimBehavior: Index=int32(bAimToggle); return true;
    // From left to right, as on the screen.
    case EShadyportSetting::Shoulder: Index=ShoulderMode==EShoulderMode::Right ? 1 : 0; return true;
    case EShadyportSetting::Language: Index=int32(ShadyportText::Portuguese()); return true;
    case EShadyportSetting::Resolution: ShadyportDisplay::Range(Index,Last); return true;
    case EShadyportSetting::VisualSoundEffects: Index=int32(SoundStyle()); Last=int32(ESoundStyle::Count)-1; return true;
    default: break;
    }
    if (Setting<EShadyportSetting::VSync) return false;
    ShadyportVideo::Range(Setting,Index,Last);
    return Last>1;
}

bool ShadyportSettings::FValues::IsRange(EShadyportSetting Setting)
{
    return Setting==EShadyportSetting::Fov || Setting==EShadyportSetting::Sensitivity || Setting==EShadyportSetting::Volume ||
        Setting==EShadyportSetting::AdsSensitivity || Setting==EShadyportSetting::ScopeSensitivity ||
        (Setting>=EShadyportSetting::Environment && Setting<=EShadyportSetting::Music);
}

float ShadyportSettings::FValues::Fraction(EShadyportSetting Setting) const
{
    switch (Setting)
    {
    case EShadyportSetting::Fov: return FMath::Clamp((Fov-82.f)/28.f,0.f,1.f);
    case EShadyportSetting::Sensitivity: return FMath::Clamp((Sensitivity-.03f)/.29f,0.f,1.f);
    case EShadyportSetting::AdsSensitivity:
    case EShadyportSetting::ScopeSensitivity: {
        const auto& Multiplier=AimMultiplier(Setting);
        return (Multiplier.Value-ScopeLeast)/(Multiplier.Maximum-ScopeLeast);
    }
    case EShadyportSetting::Volume: return Volume*.01f;
    default: return ShadyportSfx::CategoryVolume(Setting)*.01f;
    }
}

bool ShadyportSettings::FValues::Slide(EShadyportSetting Setting,float Fraction,UWorld* World)
{
    if (!IsRange(Setting)) return false;
    Fraction=FMath::Clamp(Fraction,0.f,1.f);
    const int32 Percent=FMath::RoundToInt(Fraction*100.f);
    if (Setting>=EShadyportSetting::Environment && Setting<=EShadyportSetting::Music) return ShadyportSfx::SetCategory(Setting,Percent);
    const bool bStore=UseMatchSettingsConfig();
    if (Setting==EShadyportSetting::Volume)
    {
        if (Percent==Volume) return false;
        Volume=Percent;
        if (World) ApplyMasterVolume(*World,Volume);
        if (bStore) GConfig->SetInt(Section,ShadyportSettings::Volume,Volume,GGameUserSettingsIni);
        return true;
    }
    if (Setting==EShadyportSetting::AdsSensitivity || Setting==EShadyportSetting::ScopeSensitivity)
    {
        auto& Multiplier=AimMultiplier(Setting);
        return Multiplier.Set(FMath::Lerp(ScopeLeast,Multiplier.Maximum,Fraction));
    }
    if (Setting!=EShadyportSetting::Sensitivity) return false;
    const float Next=.01f*(3+FMath::RoundToInt(Fraction*29.f));
    if (FMath::IsNearlyEqual(Next,Sensitivity,.0001f)) return false;
    Sensitivity=Next;
    if (bStore) GConfig->SetString(Section,ShadyportSettings::Sensitivity,*FString::SanitizeFloat(Sensitivity),GGameUserSettingsIni);
    return true;
}


namespace
{
    constexpr TCHAR SoundStyleKey[]=TEXT("VisualSoundStyle");
    ShadyportSettings::ESoundStyle& SoundStyleValue()
    {
        using ShadyportSettings::ESoundStyle;
        static ESoundStyle Value=[]
        {
            int32 Saved=0;
            if (UseMatchSettingsConfig() && !GConfig->GetInt(ShadyportSettings::Section,SoundStyleKey,Saved,GGameUserSettingsIni))
            {
                // Whoever had the first version switched on keeps the arcs.
                bool bArcs=false;
                GConfig->GetBool(ShadyportSettings::Section,TEXT("VisualSoundEffects"),bArcs,GGameUserSettingsIni);
                Saved=int32(bArcs);
            }
            return ESoundStyle(FMath::Clamp(Saved,0,int32(ESoundStyle::Count)-1));
        }();
        return Value;
    }

    constexpr TCHAR DrivingCrosshairKey[]=TEXT("DrivingCrosshair");
    bool& DrivingCrosshairValue()
    {
        static bool bValue=[]
        {
            bool bSaved=true;
            if (UseMatchSettingsConfig()) GConfig->GetBool(ShadyportSettings::Section,DrivingCrosshairKey,bSaved,GGameUserSettingsIni);
            return bSaved;
        }();
        return bValue;
    }
}

ShadyportSettings::ESoundStyle ShadyportSettings::SoundStyle() { return SoundStyleValue(); }

void ShadyportSettings::SetSoundStyle(ESoundStyle Style)
{
    SoundStyleValue()=Style;
    if (UseMatchSettingsConfig()) GConfig->SetInt(Section,SoundStyleKey,int32(Style),GGameUserSettingsIni);
    Save();
}

bool ShadyportSettings::DrivingCrosshair() { return DrivingCrosshairValue(); }

void ShadyportSettings::SetDrivingCrosshair(bool bShow)
{
    DrivingCrosshairValue()=bShow;
    if (UseMatchSettingsConfig()) GConfig->SetBool(Section,DrivingCrosshairKey,bShow,GGameUserSettingsIni);
    Save();
}

bool ShadyportSettings::UsesFile() { return UseMatchSettingsConfig(); }

void ShadyportSettings::Save()
{
    if (UseMatchSettingsConfig()) Commit();
}

bool ShadyportSettings::FValues::Step(EShadyportSetting Setting,int32 Direction,UWorld* World)
{
    if (Setting==EShadyportSetting::VisualSoundEffects)
    {
        const auto Next=ESoundStyle(FMath::Clamp(int32(SoundStyle())+Direction,0,int32(ESoundStyle::Count)-1));
        if (Next==SoundStyle()) return false;
        SetSoundStyle(Next);
        return true;
    }
    if (Setting==EShadyportSetting::AdsSensitivity || Setting==EShadyportSetting::ScopeSensitivity)
    {
        if (!AimMultiplier(Setting).Set(AimMultiplier(Setting).Value+ScopeNotch*Direction)) return false;
        Save();
        return true;
    }
    if (Setting==EShadyportSetting::DrivingCrosshair) { ShadyportSettings::SetDrivingCrosshair(!ShadyportSettings::DrivingCrosshair()); return true; }
    if (ShadyportNametags::Owns(Setting)) return ShadyportNametags::Step(Setting,Direction);
    if (Setting>=EShadyportSetting::VSync) return ShadyportVideo::Step(Setting,Direction);
    if (Setting>=EShadyportSetting::Environment) return ShadyportSfx::StepCategory(Setting,Direction);
    if (Setting==EShadyportSetting::Resolution) return ShadyportDisplay::StepResolution(Direction);
    if (Setting==EShadyportSetting::Borderless) { ShadyportDisplay::ToggleBorderless(); return true; }
    if (Setting==EShadyportSetting::Language) { ShadyportText::Step(Direction); return true; }
    const TCHAR* Name=nullptr;
    FString Value;
    switch (Setting)
    {
    case EShadyportSetting::Fov: return false;
    case EShadyportSetting::Sensitivity:
    {
        const float Next=.01f*FMath::Clamp(FMath::RoundToInt(Sensitivity*100.f)+Direction,3,32);
        if (FMath::IsNearlyEqual(Next,Sensitivity)) return false;
        Sensitivity=Next;
        Name=ShadyportSettings::Sensitivity;
        Value=FString::SanitizeFloat(Sensitivity);
        break;
    }
    case EShadyportSetting::ConfirmDelete:
        bConfirmDelete=!bConfirmDelete;
        Name=ConfirmDelete;
        Value=bConfirmDelete ? TEXT("True") : TEXT("False");
        break;
    case EShadyportSetting::Confirmation:
        bConfirm=!bConfirm;
        Name=Confirmation;
        Value=bConfirm ? TEXT("True") : TEXT("False");
        break;
    case EShadyportSetting::Volume:
    {
        const int32 Next=FMath::Clamp(Volume+5*Direction,0,100);
        if (Next==Volume) return false;
        Volume=Next;
        if (World) ApplyMasterVolume(*World,Volume);
        Name=ShadyportSettings::Volume;
        Value=FString::FromInt(Volume);
        break;
    }
    case EShadyportSetting::Shoulder:
        ShoulderMode=CycleShoulder(ShoulderMode,Direction);
        SaveShoulderMode(ShoulderMode);
        return true;
    case EShadyportSetting::AimBehavior:
        bAimToggle=!bAimToggle;
        Name=AimToggle;
        Value=bAimToggle ? TEXT("True") : TEXT("False");
        break;
    case EShadyportSetting::AutoReload:
        bAutoReload=!bAutoReload;
        Name=ShadyportSettings::AutoReload;
        Value=bAutoReload ? TEXT("True") : TEXT("False");
        break;
    default:
        return false;
    }
    if (UseMatchSettingsConfig())
    {
        GConfig->SetString(Section,Name,*Value,GGameUserSettingsIni);
        ShadyportSettings::Commit();
    }
    return true;
}

void ShadyportSettings::FPerspectiveOptions::Load()
{
    bShoulderFlipped=false;
    if (!UseMatchSettingsConfig()) return;
    ShoulderMode=LoadShoulderMode();
    GConfig->GetBool(Section,AimToggle,bAimToggle,GGameUserSettingsIni);
}

void AShadyportCharacter::LoadMatchSettings()
{
    using namespace ShadyportSettings;
    PerspectiveOptions.Load();
    Shoulder.Restore(PerspectiveOptions.PreferredSide());
    if (UseMatchSettingsConfig())
    {
        GConfig->GetFloat(Section,ShadyportSettings::Sensitivity,Sensitivity,GGameUserSettingsIni);
        GConfig->GetBool(Section,ConfirmDelete,bConfirmDelete,GGameUserSettingsIni);
        GConfig->GetBool(Section,Confirmation,bConfirmSound,GGameUserSettingsIni);
        GConfig->GetInt(Section,Volume,MasterVolume,GGameUserSettingsIni);
        GConfig->GetBool(Section,AutoReload,bAutoReload,GGameUserSettingsIni);
    }
    BaseFov=FixedFov;
    Sensitivity=FMath::IsFinite(Sensitivity) ? FMath::Clamp(Sensitivity,.03f,.32f) : .12f;
    MasterVolume=FMath::Clamp(MasterVolume,0,100);
    ApplyMasterVolume(*GetWorld(),MasterVolume);
}

bool AShadyportCharacter::AdjustMatchSetting(EShadyportSetting Setting,int32 Direction)
{
    using namespace ShadyportSettings;
    if (!IsLocallyControlled() || IsBot()) return false;
    if (Setting==EShadyportSetting::AdsSensitivity || Setting==EShadyportSetting::ScopeSensitivity ||
        Setting==EShadyportSetting::VisualSoundEffects) return FValues().Step(Setting,Direction,GetWorld());
    if (Setting==EShadyportSetting::DrivingCrosshair) { ShadyportSettings::SetDrivingCrosshair(!ShadyportSettings::DrivingCrosshair()); return true; }
    if (ShadyportNametags::Owns(Setting)) return ShadyportNametags::Step(Setting,Direction);
    if (Setting>=EShadyportSetting::VSync) return ShadyportVideo::Step(Setting,Direction);
    if (Setting>=EShadyportSetting::Environment) return ShadyportSfx::StepCategory(Setting,Direction);
    if (Setting==EShadyportSetting::Resolution) return ShadyportDisplay::StepResolution(Direction);
    if (Setting==EShadyportSetting::Borderless) { ShadyportDisplay::ToggleBorderless(); return true; }
    if (Setting==EShadyportSetting::Language) { ShadyportText::Step(Direction); return true; }
    const TCHAR* Name=nullptr;
    FString Value;
    switch (Setting)
    {
    case EShadyportSetting::Fov: return false;
    case EShadyportSetting::Sensitivity:
    {
        const float Next=.01f*FMath::Clamp(FMath::RoundToInt(Sensitivity*100.f)+Direction,3,32);
        if (FMath::IsNearlyEqual(Next,Sensitivity)) return false;
        Sensitivity=Next;
        Name=ShadyportSettings::Sensitivity;
        Value=FString::SanitizeFloat(Sensitivity);
        break;
    }
    case EShadyportSetting::ConfirmDelete:
        bConfirmDelete=!bConfirmDelete;
        Name=ConfirmDelete;
        Value=bConfirmDelete ? TEXT("True") : TEXT("False");
        break;
    case EShadyportSetting::Confirmation:
        bConfirmSound=!bConfirmSound;
        Name=Confirmation;
        Value=bConfirmSound ? TEXT("True") : TEXT("False");
        break;
    case EShadyportSetting::Volume:
    {
        const int32 Next=FMath::Clamp(MasterVolume+5*Direction,0,100);
        if (Next==MasterVolume) return false;
        MasterVolume=Next;
        ApplyMasterVolume(*GetWorld(),MasterVolume);
        Name=Volume;
        Value=FString::FromInt(MasterVolume);
        break;
    }
    case EShadyportSetting::Shoulder:
        PerspectiveOptions.ShoulderMode=CycleShoulder(PerspectiveOptions.ShoulderMode,Direction);
        PerspectiveOptions.bShoulderFlipped=false;
        SaveShoulderMode(PerspectiveOptions.ShoulderMode);
        return true;
    case EShadyportSetting::AimBehavior:
        EndAim();
        PerspectiveOptions.bAimToggle=!PerspectiveOptions.bAimToggle;
        Name=AimToggle;
        Value=PerspectiveOptions.bAimToggle ? TEXT("True") : TEXT("False");
        break;
    case EShadyportSetting::AutoReload:
        bAutoReload=!bAutoReload;
        Name=AutoReload;
        Value=bAutoReload ? TEXT("True") : TEXT("False");
        break;
    default:
        return false;
    }
    if (UseMatchSettingsConfig())
    {
        GConfig->SetString(Section,Name,*Value,GGameUserSettingsIni);
        ShadyportSettings::Commit();
    }
    return true;
}

static bool IsPing(const FKey& Key)
{
    return ShadyportKeys::Is(EShadyportAction::Ping,Key) || ShadyportKeys::Is(EShadyportAction::PingSecond,Key);
}

void AShadyportPlayerController::SetMapOpen(bool bOpen)
{
    bMapOpen=bOpen;
    if (!bOpen) ShadyportHUDCanvas::ResetHeistMap(*this);
    if (bOpen)
    {
        if (auto* PlayerPawn=Cast<AShadyportCharacter>(GetPawn())) PlayerPawn->SuspendMatchInput();
        TArray<FKey> Held;
        EKeys::GetAllKeys(Held);
        for (const FKey& K : Held)
            if (!K.IsAnalog() && IsInputKeyDown(K)) MenuKeys.Add(K);
    }
    FlushPressedKeys();
    bShowMouseCursor=bOpen;
    if (bOpen)
        SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    else SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
}

bool AShadyportPlayerController::InputKey(const FInputKeyEventArgs& Args)
{
    if (IsLocalController() && bRoomOpen)
    {
        if (Args.Event==IE_Pressed || (Args.Event==IE_Repeat && Args.Key==EKeys::BackSpace)) RoomInput(Args.Key);
        return true;
    }
    if (IsLocalController() && ShadyportPremiumStore::IsOpen()) return true;
    if (IsLocalController() && Args.Event==IE_Pressed && ShadyportSCView::Shortcut(*this,Args.Key)) return true;
    auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    if (IsLocalController())
    {
        const FKey& Key=Args.Key;
        if (Args.Event==IE_Released)
            if (auto* Voice=FindComponentByClass<UShadyportVoiceComponent>()) Voice->Release(Key);
        if (Args.Event==IE_Released) CashKey(Key,Args.Event);
        if (Args.Event==IE_Released && Key==EKeys::LeftMouseButton) SettingsRelease();
        if (Args.Event==IE_Released && MenuKeys.Remove(Key)) return true;
        // Consume each wheel notch before hotbar shortcuts or remapped actions see it.
        if (Runner && (Key==EKeys::MouseScrollUp || Key==EKeys::MouseScrollDown) && Runner->ScopeView())
        {
            if (Args.Event==IE_Pressed) Runner->StepScopeZoom(Key==EKeys::MouseScrollUp ? 1 : -1);
            return true;
        }
        if (const auto* GS=GetWorld()->GetGameState<AShadyportGameState>(); GS && GS->Block && GS->Block->Shop.Open())
        {
            if (Args.Event==IE_Pressed || (Args.Event==IE_Repeat && (Key==EKeys::Down || Key==EKeys::Up || Key==EKeys::Left || Key==EKeys::Right)))
            {
                MenuKeys.Add(Key);
                GS->Block->Shop.Input(*this,Key);
            }
            return true;
        }
        if (Admin && Admin->bOpen)
        {
            if (Args.Event==IE_Pressed || (Args.Event==IE_Repeat && (Key==EKeys::Down || Key==EKeys::Up || Key==EKeys::Left || Key==EKeys::Right)))
            {
                MenuKeys.Add(Key);
                Admin->Input(*this,Key);
            }
            return true;
        }
        if (auto* Home=GetWorld()->GetAuthGameMode<AShadyportHomeMode>())
        {
            if (Home->Bunker.Modal()) return Super::InputKey(Args);
            if (Runner && !Trading() && !bSettingsOpen && !bMapOpen && !FieldOpen() &&
                ShadyportKeys::Is(EShadyportAction::Use,Key))
            {
                if (Args.Event==IE_Pressed) Home->Bunker.Use();
                return Super::InputKey(Args);
            }
        }
        if (Args.Event==IE_Pressed && Runner && !Trading() && !bSettingsOpen && !bMapOpen && !FieldOpen() &&
            Key!=EKeys::Enter && ShadyportKeys::Is(EShadyportAction::PushToTalk,Key))
        {
            if (auto* Voice=FindComponentByClass<UShadyportVoiceComponent>()) Voice->Press(Key);
        }
        if (Key==EKeys::Enter && Args.Event==IE_Pressed && Runner && !Trading() &&
            !bSettingsOpen && !bMapOpen && !FieldOpen() && OpenChat()) return true;
        if (AdminMode() && Runner && !Trading() && !bSettingsOpen && !bMapOpen &&
            ShadyportKeys::Is(EShadyportAction::Admin,Key) && Args.Event==IE_Pressed)
        {
            MenuKeys.Add(Key);
            AdminMenu().SetOpen(*this,true);
            return true;
        }
        if (Runner && !Trading() && !bSettingsOpen && !bMapOpen && !FieldOpen() && Args.Event==IE_Pressed)
        {
            const auto* State=GetWorld()->GetGameState<AShadyportGameState>();
            if (AdminMode() && State && !State->Block && ShadyportKeys::Is(EShadyportAction::Flight,Key))
            {
                MenuKeys.Add(Key);
                if (!Runner->Ride && !Runner->Out()) ToggleAdminFlight(*Runner);
                return true;
            }
            if (GetWorld()->GetAuthGameMode<AShadyportHomeMode>() && (ShadyportKeys::Is(EShadyportAction::Menu,Key) || ShadyportKeys::Is(EShadyportAction::Map,Key)))
            {
                UGameplayStatics::OpenLevel(this,TEXT("/Game/Shadyport/Maps/Menu"),true,TEXT("WorldMap"));
                return true;
            }
        }
        // Before the hotbar: with the seat picker open, the number keys choose a seat.
        if (Runner && Runner->Ride && !Trading() && !bSettingsOpen && !bMapOpen && !FieldOpen() &&
            (Args.Event==IE_Pressed || Args.Event==IE_DoubleClick) && Runner->SeatInput(Key))
        {
            MenuKeys.Add(Key);
            return true;
        }
        if (Runner && !Trading() && !bSettingsOpen && !bMapOpen && !FieldOpen() &&
            Args.Event==IE_Pressed && CashKey(Key,Args.Event))
        {
            MenuKeys.Add(Key);
            return true;
        }
        if (Runner && FieldInput(Args,*Runner)) return true;
        if (bMapOpen || (Runner && !FieldOpen() && !Trading() && !bSettingsOpen && ShadyportKeys::Is(EShadyportAction::Map,Key) && Args.Event==IE_Pressed))
        {
            if (Args.Event==IE_Pressed || Args.Event==IE_DoubleClick)
            {
                MenuKeys.Add(Key);
                if (ShadyportKeys::Is(EShadyportAction::Map,Key) || Key==EKeys::Escape) SetMapOpen(!bMapOpen);
                else if (Runner && (IsPing(Key) || Key==EKeys::LeftMouseButton))
                {
                    int32 W=0,H=0;
                    float MX=0,MY=0;
                    GetViewportSize(W,H);
                    const auto* State=GetWorld()->GetGameState<AShadyportGameState>();
                    if (State && W>0 && H>0 && GetMousePosition(MX,MY))
                    {
                        const FShadyportChart Map(W,H,State->Block.IsValid(),State->bCity,State->Block && State->Block->Shop.bLab,GetWorld());
                        if (Map.Bay && Key==EKeys::LeftMouseButton && Args.Event==IE_Pressed &&
                            ShadyportHUDCanvas::ClickHeistMap(Map,*Runner,*this,MX,MY)) return true;
                        FVector Point;
                        if (Map.Unproject(MX,MY,Point)) ShadyportPings::Mark(*Runner,Point);
                        else if (!Map.Dock && Key==EKeys::LeftMouseButton &&
                            MX/Map.Scale>=Map.L+743 && MX/Map.Scale<=Map.L+956 &&
                            MY/Map.Scale>=Map.T+522 && MY/Map.Scale<=Map.T+578) SetMapOpen(false);
                    }
                }
            }
            return true;
        }
        if (Trading())
        {
            if (Args.Event==IE_Pressed || (Args.Event==IE_Repeat && (Key==EKeys::Down || Key==EKeys::Up || Key==EKeys::Left || Key==EKeys::Right)))
            {
                MenuKeys.Add(Key);
                TradeInput(Key);
            }
            return true;
        }
        if (bSettingsOpen || (Runner && ShadyportKeys::Is(EShadyportAction::Menu,Key) && Args.Event==IE_Pressed))
        {
            if (Args.Event==IE_Pressed || Args.Event==IE_DoubleClick) MenuKeys.Add(Key);
            if (!bSettingsOpen) SetSettingsOpen(true);
            else if (Runner && (Args.Event==IE_Pressed || Args.Event==IE_Repeat ||
                (Args.Event==IE_DoubleClick && Key==EKeys::LeftMouseButton)))
                SettingsInput(*Runner,Key,Args.Event==IE_Repeat);
            else if (Key==EKeys::Escape && Args.Event==IE_Pressed) SetSettingsOpen(false);
            return true;
        }
        if (Runner && ShadyportKeys::Is(EShadyportAction::TestZoneRoom,Key) && Args.Event==IE_Pressed && GetNetMode()==NM_Standalone &&
            GetWorld()->GetMapName().EndsWith(TEXT("TestZone")) && GetWorld()->URL.HasOption(TEXT("Kit")))
        {
            RoomInput(Key);
            return true;
        }
        if (Runner && IsPing(Key))
        {
            if (Args.Event==IE_Pressed) ShadyportPings::Aim(*Runner,*this);
            return true;
        }
        if (const auto* GS=GetWorld()->GetGameState<AShadyportGameState>(); GS && GS->bCity && Args.Event==IE_Pressed)
        {
            if (GS->Block && GS->Block->Input(*this,Key)) return true;
            if (ShadyportKeys::Is(EShadyportAction::Leave,Key))
            {
                if (GetNetMode()==NM_ListenServer)
                    CityNotice(TEXT("The host is keeping the city open"),true);
                else UGameplayStatics::OpenLevel(this,TEXT("/Game/Shadyport/Maps/Menu"),true,TEXT("Base"));
                return true;
            }
            const int32 Choice=ShadyportKeys::Is(EShadyportAction::CipherLeft,Key) ? 1 : ShadyportKeys::Is(EShadyportAction::CipherUp,Key) ? 2 :
                ShadyportKeys::Is(EShadyportAction::CipherRight,Key) ? 3 : ShadyportKeys::Is(EShadyportAction::Report,Key) ? 4 : 0;
            if (Choice) { ServerCityAction(Choice); return true; }
        }
        // A held key that was consumed by the menu only resumes on a fresh press.
        if (Args.Event==IE_Pressed) MenuKeys.Remove(Key);
        else if (MenuKeys.Contains(Key)) return true;
    }
    return Super::InputKey(Args);
}

void AShadyportPlayerController::SetSettingsOpen(bool bOpen)
{
    const bool bWas=bSettingsOpen;
    bSettingsOpen=bOpen;
    // The page stays as it is while the door shuts over it.
    if (bOpen) SettingsPanel.Open(ShadyportSettingsPanel::EContext::Match);
    else SettingsPanel.Release();
    if (bOpen!=bWas) ShadyportSettingsPanel::Play(this,bOpen ? TEXT("Latch") : TEXT("Shut"),.33f);
    if (bOpen && IsLocalController() && FApp::CanEverRender())
    {
        if (!SettingsView) SettingsView=CreateWidget<UShadyportSettingsWidget>(this,UShadyportSettingsWidget::StaticClass());
        if (SettingsView && !SettingsView->IsInViewport())
        {
            SettingsView->SetVisibility(ESlateVisibility::HitTestInvisible);
            SettingsView->AddToViewport(50);
        }
    }
    if (bOpen)
    {
        TArray<FKey> Keys;
        EKeys::GetAllKeys(Keys);
        for (const FKey& Key : Keys)
            if (!Key.IsAnalog() && IsInputKeyDown(Key)) MenuKeys.Add(Key);
        if (auto* Runner=Cast<AShadyportCharacter>(GetPawn())) Runner->SuspendMatchInput();
    }
    FlushPressedKeys();
    bShowMouseCursor=bOpen;
    if (bOpen)
        SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    else SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
}

ShadyportSettings::FValues AShadyportPlayerController::MatchPrefs() const
{
    ShadyportSettings::FValues Prefs;
    if (const auto* Runner=Cast<AShadyportCharacter>(GetPawn()))
    {
        Prefs.Fov=Runner->BaseFov;
        Prefs.Sensitivity=Runner->Sensitivity;
        Prefs.bConfirmDelete=Runner->bConfirmDelete;
        Prefs.bConfirm=Runner->bConfirmSound;
        Prefs.Volume=Runner->MasterVolume;
        Prefs.bAimToggle=Runner->PerspectiveOptions.bAimToggle;
        Prefs.ShoulderMode=Runner->PerspectiveOptions.ShoulderMode;
        Prefs.bAutoReload=Runner->bAutoReload;
    }
    return Prefs;
}

void AShadyportPlayerController::SettingsResult(ShadyportSettingsPanel::EResult Result)
{
    using ShadyportSettingsPanel::EResult;
    switch (Result)
    {
    case EResult::Moved:
    case EResult::Changed:
    case EResult::Slid: ShadyportSettingsPanel::Sound(this,SettingsPanel,Result); break;
    case EResult::Back: SetSettingsOpen(false); break;
    case EResult::ExitToMenu:
        // The breaker is seen and heard going off before the match ends.
        ShadyportSettingsPanel::Sound(this,SettingsPanel,Result);
        GetWorldTimerManager().SetTimer(LeavingMatch,this,&AShadyportPlayerController::LeaveMatch,.22f,false);
        break;
    default: break;
    }
}

void AShadyportPlayerController::LeaveMatch()
{
    SetSettingsOpen(false);
    const auto* GS=GetWorld() ? GetWorld()->GetGameState<AShadyportGameState>() : nullptr;
    if (GS && GS->bCity && !GS->Block)
    {
        if (GetNetMode()==NM_ListenServer)
            CityNotice(TEXT("The host is keeping the city open"),true);
        else UGameplayStatics::OpenLevel(this,TEXT("/Game/Shadyport/Maps/Menu"),true,TEXT("Base"));
    }
    else UGameplayStatics::OpenLevel(this,TEXT("/Game/Shadyport/Maps/Menu"));
}

bool AShadyportPlayerController::SettingsStep(int32 Row,int32 Direction)
{
    auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    return Runner && Row>=0 && Row<ShadyportSettingsPanel::SettingCount &&
        Runner->AdjustMatchSetting(ShadyportSettingsPanel::General[Row],Direction);
}

bool AShadyportPlayerController::SettingsSlide(int32 Row,float Fraction)
{
    auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    auto Prefs=MatchPrefs();
    if (!Runner || !Prefs.Slide(ShadyportSettingsPanel::General[Row],Fraction,GetWorld())) return false;
    Runner->BaseFov=Prefs.Fov;
    Runner->Sensitivity=Prefs.Sensitivity;
    Runner->MasterVolume=Prefs.Volume;
    return true;
}

void AShadyportPlayerController::SettingsRelease() { SettingsResult(SettingsPanel.Release()); }

void AShadyportPlayerController::SettingsPoint(FVector2D MenuPosition,bool bClick)
{
    if (!bSettingsOpen) return;
    const auto Prefs=MatchPrefs();
    if (bClick && !SettingsPanel.Dragging() && ShadyportSettingsWall::OnMatchBack(MenuPosition))
    {
        if (auto* Runner=Cast<AShadyportCharacter>(GetPawn())) SettingsInput(*Runner,EKeys::Escape,false);
        else SetSettingsOpen(false);
        return;
    }
    SettingsResult(SettingsPanel.Point(ShadyportSettingsPlane::FromMatch(MenuPosition),bClick,Prefs,[this](int32 Row,int32 Direction){ return SettingsStep(Row,Direction); },
        [this](int32 Row,float Fraction){ return SettingsSlide(Row,Fraction); }));
}

bool AShadyportPlayerController::SettingsMouse(FVector2D& MenuPosition) const
{
    int32 W=0,H=0;
    float MouseX=0,MouseY=0;
    GetViewportSize(W,H);
    if (W<=0 || H<=0 || !GetMousePosition(MouseX,MouseY)) return false;
    MenuPosition=(FVector2D(MouseX,MouseY)-FVector2D(W,H)*.5)/FMath::Min(W/1280.,H/720.)+FVector2D(640,360);
    return true;
}

void AShadyportPlayerController::SettingsInput(AShadyportCharacter& Runner,const FKey& Key,bool bRepeat)
{
    if ((!SettingsPanel.Keys.bCapture || SettingsPanel.Keys.bConfirm) && !bRepeat)
    {
        if (Key==EKeys::LeftMouseButton)
        {
            FVector2D Position;
            if (SettingsMouse(Position)) SettingsPoint(Position,true);
            return;
        }
    }
    const auto Prefs=MatchPrefs();
    SettingsResult(SettingsPanel.Input(Key,bRepeat,Prefs,[this](int32 Row,int32 Direction){ return SettingsStep(Row,Direction); }));
}

void AShadyportPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
    VaultSession.Reset();
    RemoveChat();
    if (Admin && Admin->bOpen) Admin->SetOpen(*this,false);
    if (bMapOpen) SetMapOpen(false);
    if (bSettingsOpen) SetSettingsOpen(false);
    if (SettingsView) SettingsView->RemoveFromParent();
    Super::EndPlay(Reason);
}
