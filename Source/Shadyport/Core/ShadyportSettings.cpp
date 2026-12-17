#include "ShadyportSettings.h"
#include "ShadyportNametags.h"
#include "ShadyportText.h"
#include "ShadyportDisplay.h"
#include "ShadyportVideo.h"
#include "ShadyportHomeMode.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ShadyportSettingsPanel.h"
#include "ShadyportSettingsWidget.h"
#include "ShadyportAdminMenu.h"
#include "ShadyportConnection.h"
#include "ShadyportGame.h"
#include "ShadyportBlock.h"
#include "ShadyportChart.h"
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

    using ShadyportSettings::EPerspectiveMode;

    EPerspectiveMode LoadPerspectiveMode()
    {
        using namespace ShadyportSettings;
        if (!UseMatchSettingsConfig()) return EPerspectiveMode::Automatic;
        int32 Mode=INDEX_NONE;
        if (GConfig->GetInt(Section,PerspectiveKey,Mode,GGameUserSettingsIni) &&
            Mode>=0 && Mode<PerspectiveModeCount) return EPerspectiveMode(Mode);

        // The old switch had no saved choice of fixed view.
        bool bAutomatic=true;
        GConfig->GetBool(Section,TEXT("AutoFirstPerson"),bAutomatic,GGameUserSettingsIni);
        return bAutomatic ? EPerspectiveMode::Automatic : EPerspectiveMode::Third;
    }

    EPerspectiveMode CyclePerspective(EPerspectiveMode Mode,int32 Direction)
    {
        const int32 Count=ShadyportSettings::PerspectiveModeCount;
        return EPerspectiveMode((int32(Mode)+Direction%Count+Count)%Count);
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

    void SavePerspectiveMode(EPerspectiveMode Mode)
    {
        using namespace ShadyportSettings;
        if (!UseMatchSettingsConfig()) return;
        GConfig->SetInt(Section,PerspectiveKey,int32(Mode),GGameUserSettingsIni);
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

void ShadyportSettings::FValues::Load()
{
    if (UseMatchSettingsConfig())
    {
        GConfig->GetFloat(Section,ShadyportSettings::Fov,Fov,GGameUserSettingsIni);
        GConfig->GetFloat(Section,ShadyportSettings::Sensitivity,Sensitivity,GGameUserSettingsIni);
        GConfig->GetBool(Section,Confirmation,bConfirm,GGameUserSettingsIni);
        GConfig->GetInt(Section,ShadyportSettings::Volume,Volume,GGameUserSettingsIni);
        PerspectiveMode=LoadPerspectiveMode();
        GConfig->GetBool(Section,AimToggle,bAimToggle,GGameUserSettingsIni);
        ShoulderMode=LoadShoulderMode();
        GConfig->GetBool(Section,ShadyportSettings::AutoReload,bAutoReload,GGameUserSettingsIni);
    }
    Fov=FMath::IsFinite(Fov) ? FMath::Clamp(Fov,82.f,110.f) : 94.f;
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
    case EShadyportSetting::Confirmation: return TEXT("Confirmation sound");
    case EShadyportSetting::Volume: return TEXT("Master volume");
    case EShadyportSetting::Environment: return TEXT("Ambience");
    case EShadyportSetting::Weapons: return TEXT("Weapons");
    case EShadyportSetting::Impacts: return TEXT("Impacts");
    case EShadyportSetting::Eliminations: return TEXT("Eliminations");
    case EShadyportSetting::Effects: return TEXT("Other effects");
    case EShadyportSetting::Interface: return TEXT("Interface");
    case EShadyportSetting::Perspective: return TEXT("Perspective");
    case EShadyportSetting::AimBehavior: return TEXT("Aim mode");
    case EShadyportSetting::Shoulder: return TEXT("Shoulder");
    case EShadyportSetting::AutoReload: return TEXT("Auto reload");
    case EShadyportSetting::Resolution: return TEXT("Resolution");
    case EShadyportSetting::Borderless: return TEXT("Borderless fullscreen");
    case EShadyportSetting::Language: return TEXT("Language");
    default: return TEXT("");
    }
}

bool ShadyportSettings::FValues::Enabled(EShadyportSetting Setting) const
{
    if (ShadyportNametags::Owns(Setting)) return ShadyportNametags::Enabled(Setting);
    if (Setting>=EShadyportSetting::VSync) return ShadyportVideo::Enabled(Setting);
    if (Setting==EShadyportSetting::Borderless) return ShadyportDisplay::Borderless();
    if (Setting==EShadyportSetting::AutoReload) return bAutoReload;
    return Setting==EShadyportSetting::Confirmation && bConfirm;
}

FString ShadyportSettings::FValues::Text(EShadyportSetting Setting) const
{
    if (ShadyportNametags::Owns(Setting)) return ShadyportNametags::Text(Setting);
    if (Setting>=EShadyportSetting::VSync) return ShadyportVideo::Text(Setting);
    if (Setting>=EShadyportSetting::Environment && Setting<=EShadyportSetting::Interface)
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
    {
        const FString Value=FString::Printf(TEXT("%.2f"),Sensitivity);
        return ShadyportText::Portuguese() ? Value.Replace(TEXT("."),TEXT(",")) : Value;
    }
    case EShadyportSetting::Language: return ShadyportText::Name(ShadyportText::Current());
    case EShadyportSetting::Volume: return FString::Printf(TEXT("%d%%"),Volume);
    case EShadyportSetting::Perspective:
        return PerspectiveMode==EPerspectiveMode::First ? TEXT("First") :
            PerspectiveMode==EPerspectiveMode::Third ? TEXT("Third") : TEXT("Automatic");
    case EShadyportSetting::AimBehavior: return bAimToggle ? TEXT("Toggle") : TEXT("Hold");
    case EShadyportSetting::Shoulder:
        return ShoulderMode==EShoulderMode::Left ? TEXT("Left") : TEXT("Right");
    default: return Enabled(Setting) ? TEXT("On") : TEXT("Off");
    }
}

bool ShadyportSettings::FValues::AtLimit(EShadyportSetting Setting,int32 Direction) const
{
    if (ShadyportNametags::Owns(Setting)) return ShadyportNametags::AtLimit(Setting,Direction);
    if (Setting>=EShadyportSetting::VSync) return ShadyportVideo::AtLimit(Setting,Direction);
    if (Setting>=EShadyportSetting::Environment && Setting<=EShadyportSetting::Interface)
        return ShadyportSfx::CategoryVolume(Setting)==(Direction<0 ? 0 : 100);
    switch (Setting)
    {
    case EShadyportSetting::Resolution: return ShadyportDisplay::AtLimit(Direction);
    case EShadyportSetting::Fov: return Direction<0 ? Fov<=82.f : Fov>=110.f;
    case EShadyportSetting::Sensitivity: return Direction<0 ? Sensitivity<=.0301f : Sensitivity>=.3199f;
    case EShadyportSetting::Volume: return Direction<0 ? Volume<=0 : Volume>=100;
    default: return false;
    }
}

bool ShadyportSettings::FValues::IsRange(EShadyportSetting Setting)
{
    return Setting==EShadyportSetting::Fov || Setting==EShadyportSetting::Sensitivity || Setting==EShadyportSetting::Volume ||
        (Setting>=EShadyportSetting::Environment && Setting<=EShadyportSetting::Interface);
}

float ShadyportSettings::FValues::Fraction(EShadyportSetting Setting) const
{
    switch (Setting)
    {
    case EShadyportSetting::Fov: return FMath::Clamp((Fov-82.f)/28.f,0.f,1.f);
    case EShadyportSetting::Sensitivity: return FMath::Clamp((Sensitivity-.03f)/.29f,0.f,1.f);
    case EShadyportSetting::Volume: return Volume*.01f;
    default: return ShadyportSfx::CategoryVolume(Setting)*.01f;
    }
}

bool ShadyportSettings::FValues::Slide(EShadyportSetting Setting,float Fraction,UWorld* World)
{
    if (!IsRange(Setting)) return false;
    Fraction=FMath::Clamp(Fraction,0.f,1.f);
    const int32 Percent=FMath::RoundToInt(Fraction*100.f);
    if (Setting>=EShadyportSetting::Environment && Setting<=EShadyportSetting::Interface) return ShadyportSfx::SetCategory(Setting,Percent);
    const bool bStore=UseMatchSettingsConfig();
    if (Setting==EShadyportSetting::Volume)
    {
        if (Percent==Volume) return false;
        Volume=Percent;
        if (World) ApplyMasterVolume(*World,Volume);
        if (bStore) GConfig->SetInt(Section,ShadyportSettings::Volume,Volume,GGameUserSettingsIni);
        return true;
    }
    const bool bFov=Setting==EShadyportSetting::Fov;
    float& Value=bFov ? Fov : Sensitivity;
    const float Next=bFov ? 82.f+FMath::RoundToInt(Fraction*28.f) : .01f*(3+FMath::RoundToInt(Fraction*29.f));
    if (FMath::IsNearlyEqual(Next,Value,.0001f)) return false;
    Value=Next;
    if (bStore) GConfig->SetString(Section,bFov ? ShadyportSettings::Fov : ShadyportSettings::Sensitivity,
        *FString::SanitizeFloat(Value),GGameUserSettingsIni);
    return true;
}

bool ShadyportSettings::UsesFile() { return UseMatchSettingsConfig(); }

void ShadyportSettings::Save()
{
    if (UseMatchSettingsConfig()) Commit();
}

bool ShadyportSettings::FValues::Step(EShadyportSetting Setting,int32 Direction,UWorld* World)
{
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
    case EShadyportSetting::Fov:
    {
        const float Next=FMath::Clamp(Fov+4*Direction,82.f,110.f);
        if (Next==Fov) return false;
        Fov=Next;
        Name=ShadyportSettings::Fov;
        Value=FString::SanitizeFloat(Fov);
        break;
    }
    case EShadyportSetting::Sensitivity:
    {
        const float Next=.01f*FMath::Clamp(FMath::RoundToInt(Sensitivity*100.f)+Direction,3,32);
        if (FMath::IsNearlyEqual(Next,Sensitivity)) return false;
        Sensitivity=Next;
        Name=ShadyportSettings::Sensitivity;
        Value=FString::SanitizeFloat(Sensitivity);
        break;
    }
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
    case EShadyportSetting::Perspective:
        PerspectiveMode=CyclePerspective(PerspectiveMode,Direction);
        SavePerspectiveMode(PerspectiveMode);
        return true;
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
    bViewFlipped=false;
    bShoulderFlipped=false;
    if (!UseMatchSettingsConfig()) return;
    ShoulderMode=LoadShoulderMode();
    Mode=LoadPerspectiveMode();
    GConfig->GetBool(Section,AimToggle,bAimToggle,GGameUserSettingsIni);
}

bool ShadyportSettings::FPerspectiveOptions::WantsFirstPerson(bool bAiming)
{
    if (Mode==EPerspectiveMode::Automatic && bAiming!=bAimingAtFlip) bViewFlipped=false;
    const bool bDefaultFirst=Mode==EPerspectiveMode::First || (Mode==EPerspectiveMode::Automatic && bAiming);
    return bDefaultFirst!=bViewFlipped;
}

void ShadyportSettings::FPerspectiveOptions::ToggleView(bool bAiming)
{
    const bool bAutoChanged=Mode==EPerspectiveMode::Automatic && bAiming!=bAimingAtFlip;
    bViewFlipped=bAutoChanged || !bViewFlipped;
    bAimingAtFlip=bAiming;
}

void AShadyportCharacter::LoadMatchSettings()
{
    using namespace ShadyportSettings;
    PerspectiveOptions.Load();
    Perspective.Restore(PerspectiveOptions.WantsFirstPerson(bAiming));
    Shoulder.Restore(PerspectiveOptions.PreferredSide());
    if (UseMatchSettingsConfig())
    {
        GConfig->GetFloat(Section,Fov,BaseFov,GGameUserSettingsIni);
        GConfig->GetFloat(Section,ShadyportSettings::Sensitivity,Sensitivity,GGameUserSettingsIni);
        GConfig->GetBool(Section,Confirmation,bConfirmSound,GGameUserSettingsIni);
        GConfig->GetInt(Section,Volume,MasterVolume,GGameUserSettingsIni);
        GConfig->GetBool(Section,AutoReload,bAutoReload,GGameUserSettingsIni);
    }
    BaseFov=FMath::IsFinite(BaseFov) ? FMath::Clamp(BaseFov,82.f,110.f) : 94.f;
    Sensitivity=FMath::IsFinite(Sensitivity) ? FMath::Clamp(Sensitivity,.03f,.32f) : .12f;
    MasterVolume=FMath::Clamp(MasterVolume,0,100);
    ApplyMasterVolume(*GetWorld(),MasterVolume);
}

bool AShadyportCharacter::AdjustMatchSetting(EShadyportSetting Setting,int32 Direction)
{
    using namespace ShadyportSettings;
    if (!IsLocallyControlled() || IsBot()) return false;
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
    case EShadyportSetting::Fov:
    {
        const float Next=FMath::Clamp(BaseFov+4*Direction,82.f,110.f);
        if (Next==BaseFov) return false;
        BaseFov=Next;
        Name=Fov;
        Value=FString::SanitizeFloat(BaseFov);
        break;
    }
    case EShadyportSetting::Sensitivity:
    {
        const float Next=.01f*FMath::Clamp(FMath::RoundToInt(Sensitivity*100.f)+Direction,3,32);
        if (FMath::IsNearlyEqual(Next,Sensitivity)) return false;
        Sensitivity=Next;
        Name=ShadyportSettings::Sensitivity;
        Value=FString::SanitizeFloat(Sensitivity);
        break;
    }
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
    case EShadyportSetting::Perspective:
        EndAim();
        PerspectiveOptions.Mode=CyclePerspective(PerspectiveOptions.Mode,Direction);
        PerspectiveOptions.bViewFlipped=false;
        SavePerspectiveMode(PerspectiveOptions.Mode);
        return true;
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
    auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    if (IsLocalController())
    {
        const FKey& Key=Args.Key;
        if (Args.Event==IE_Released && Key==EKeys::LeftMouseButton) SettingsRelease();
        if (Args.Event==IE_Released && MenuKeys.Remove(Key)) return true;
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
                        const FShadyportChart Map(W,H,State->Block.IsValid(),State->bCity,State->Block && State->Block->Shop.bLab);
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
                    CityNotice(TEXT("The host is keeping the city open"));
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
    bSettingsOpen=bOpen;
    SettingsPanel.Open(ShadyportSettingsPanel::EContext::Match);
    if (bOpen && IsLocalController() && FApp::CanEverRender())
    {
        if (!SettingsView) SettingsView=CreateWidget<UShadyportSettingsWidget>(this,UShadyportSettingsWidget::StaticClass());
        if (SettingsView && !SettingsView->IsInViewport())
        {
            SettingsView->SetVisibility(ESlateVisibility::HitTestInvisible);
            SettingsView->AddToViewport(50);
        }
    }
    else if (!bOpen && SettingsView) SettingsView->RemoveFromParent();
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
        Prefs.bConfirm=Runner->bConfirmSound;
        Prefs.Volume=Runner->MasterVolume;
        Prefs.PerspectiveMode=Runner->PerspectiveOptions.Mode;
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
    case EResult::Back:
        ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Back);
        SetSettingsOpen(false);
        break;
    case EResult::ExitToMenu:
    {
        SetSettingsOpen(false);
        const auto* GS=GetWorld() ? GetWorld()->GetGameState<AShadyportGameState>() : nullptr;
        if (GS && GS->bCity && !GS->Block)
        {
            if (GetNetMode()==NM_ListenServer)
                CityNotice(TEXT("The host is keeping the city open"));
            else UGameplayStatics::OpenLevel(this,TEXT("/Game/Shadyport/Maps/Menu"),true,TEXT("Base"));
        }
        else UGameplayStatics::OpenLevel(this,TEXT("/Game/Shadyport/Maps/Menu"));
        break;
    }
    default: break;
    }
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
    SettingsResult(SettingsPanel.Point(MenuPosition,bClick,Prefs,[this](int32 Row,int32 Direction){ return SettingsStep(Row,Direction); },
        [this](int32 Row,float Fraction){ return SettingsSlide(Row,Fraction); }));
}

bool AShadyportPlayerController::SettingsMouse(FVector2D& MenuPosition) const
{
    int32 W=0,H=0;
    float MouseX=0,MouseY=0;
    GetViewportSize(W,H);
    if (W<=0 || H<=0 || !GetMousePosition(MouseX,MouseY)) return false;
    MenuPosition=ShadyportSettingsPanel::ToMenu(FVector2D(MouseX,MouseY),FVector2D(W,H));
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
    if (Admin && Admin->bOpen) Admin->SetOpen(*this,false);
    if (bMapOpen) SetMapOpen(false);
    if (bSettingsOpen) SetSettingsOpen(false);
    Super::EndPlay(Reason);
}
