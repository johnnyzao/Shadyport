#include "FugaSettings.h"
#include "FugaDisplay.h"
#include "FugaVideo.h"
#include "FugaHomeMode.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "FugaSettingsPanel.h"
#include "FugaSettingsWidget.h"
#include "FugaAdminMenu.h"
#include "FugaConnection.h"
#include "FugaGame.h"
#include "FugaBlock.h"
#include "FugaChart.h"
#include "FugaPings.h"
#include "Kismet/GameplayStatics.h"
#include "FugaSfx.h"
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
        if (FParse::Param(CommandLine,TEXT("FugaWalkthrough")) &&
            !FParse::Param(CommandLine,TEXT("FugaSettings"))) return false;
#endif
        return GConfig && !GGameUserSettingsIni.IsEmpty();
    }

    void ApplyMasterVolume(UWorld& World,int32 Percent)
    {
        FugaSfx::ApplyMaster(&World,Percent);
    }

    using FugaSettings::EPerspectiveMode;

    EPerspectiveMode LoadPerspectiveMode()
    {
        using namespace FugaSettings;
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
        const int32 Count=FugaSettings::PerspectiveModeCount;
        return EPerspectiveMode((int32(Mode)+Direction%Count+Count)%Count);
    }

    using FugaSettings::EShoulderMode;

    EShoulderMode LoadShoulderMode()
    {
        using namespace FugaSettings;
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
        const int32 Count=FugaSettings::ShoulderModeCount;
        return EShoulderMode((int32(Mode)+Direction%Count+Count)%Count);
    }

    void SaveShoulderMode(EShoulderMode Mode)
    {
        using namespace FugaSettings;
        if (!UseMatchSettingsConfig()) return;
        GConfig->SetInt(Section,ShoulderKey,int32(Mode),GGameUserSettingsIni);
        FugaSettings::Commit();
    }

    void SavePerspectiveMode(EPerspectiveMode Mode)
    {
        using namespace FugaSettings;
        if (!UseMatchSettingsConfig()) return;
        GConfig->SetInt(Section,PerspectiveKey,int32(Mode),GGameUserSettingsIni);
        FugaSettings::Commit();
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
            if (const FConfigSection* Values=Name.StartsWith(TEXT("Fuga.")) ? File.FindSection(Name) : nullptr)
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
    FDelayedAutoRegisterHelper ProtectAtStart(EDelayedRegisterRunPhase::EndOfEngineInit,[](){ FugaSettings::Protect(); });
}

void FugaSettings::Protect()
{
    if (bProtected || GIsEditor || !GConfig || GGameUserSettingsIni.IsEmpty()) return;
    FConfigFile* File=GConfig->FindConfigFile(GGameUserSettingsIni);
    if (!File) return;
    File->NoSave=true;
    Known=PlayerValues(*File);
    bProtected=true;
}

void FugaSettings::Commit()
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
    UE_LOG(LogTemp,Display,TEXT("FUGA_SETTINGS saved=%d merged=%d"),int32(bSaved),Merged.Num());
}

void FugaSettings::FValues::Load()
{
    if (UseMatchSettingsConfig())
    {
        GConfig->GetFloat(Section,FugaSettings::Fov,Fov,GGameUserSettingsIni);
        GConfig->GetFloat(Section,FugaSettings::Sensitivity,Sensitivity,GGameUserSettingsIni);
        GConfig->GetBool(Section,Confirmation,bConfirm,GGameUserSettingsIni);
        GConfig->GetInt(Section,FugaSettings::Volume,Volume,GGameUserSettingsIni);
        PerspectiveMode=LoadPerspectiveMode();
        GConfig->GetBool(Section,AimToggle,bAimToggle,GGameUserSettingsIni);
        ShoulderMode=LoadShoulderMode();
        GConfig->GetBool(Section,FugaSettings::AutoReload,bAutoReload,GGameUserSettingsIni);
    }
    Fov=FMath::IsFinite(Fov) ? FMath::Clamp(Fov,82.f,110.f) : 94.f;
    Sensitivity=FMath::IsFinite(Sensitivity) ? FMath::Clamp(Sensitivity,.03f,.32f) : .12f;
    Volume=FMath::Clamp(Volume,0,100);
}

const TCHAR* FugaSettings::FValues::Label(EFugaSetting Setting)
{
    if (Setting>=EFugaSetting::VSync) return FugaVideo::Label(Setting);
    switch (Setting)
    {
    case EFugaSetting::Fov: return TEXT("Campo de visão");
    case EFugaSetting::Sensitivity: return TEXT("Sensibilidade do rato");
    case EFugaSetting::Confirmation: return TEXT("Som de confirmação");
    case EFugaSetting::Volume: return TEXT("Volume geral");
    case EFugaSetting::Environment: return TEXT("Ambiente");
    case EFugaSetting::Weapons: return TEXT("Armas");
    case EFugaSetting::Impacts: return TEXT("Impactos");
    case EFugaSetting::Eliminations: return TEXT("Eliminações");
    case EFugaSetting::Effects: return TEXT("Outros efeitos");
    case EFugaSetting::Interface: return TEXT("Interface");
    case EFugaSetting::Perspective: return TEXT("Perspetiva");
    case EFugaSetting::AimBehavior: return TEXT("Modo de mira");
    case EFugaSetting::Shoulder: return TEXT("Ombro");
    case EFugaSetting::AutoReload: return TEXT("Recarga automática");
    case EFugaSetting::Resolution: return TEXT("Resolução");
    case EFugaSetting::Borderless: return TEXT("Janela em ecrã inteiro");
    default: return TEXT("");
    }
}

bool FugaSettings::FValues::Enabled(EFugaSetting Setting) const
{
    if (Setting>=EFugaSetting::VSync) return FugaVideo::Enabled(Setting);
    if (Setting==EFugaSetting::Borderless) return FugaDisplay::Borderless();
    if (Setting==EFugaSetting::AutoReload) return bAutoReload;
    return Setting==EFugaSetting::Confirmation && bConfirm;
}

FString FugaSettings::FValues::Text(EFugaSetting Setting) const
{
    if (Setting>=EFugaSetting::VSync) return FugaVideo::Text(Setting);
    if (Setting>=EFugaSetting::Environment && Setting<=EFugaSetting::Interface)
        return FString::Printf(TEXT("%d%%"),FugaSfx::CategoryVolume(Setting));
    switch (Setting)
    {
    case EFugaSetting::Resolution:
    {
        const FIntPoint Size=FugaDisplay::Resolution();
        return FString::Printf(TEXT("%d × %d"),Size.X,Size.Y);
    }
    case EFugaSetting::Fov: return FString::Printf(TEXT("%.0f°"),Fov);
    case EFugaSetting::Sensitivity: return FString::Printf(TEXT("%.2f"),Sensitivity).Replace(TEXT("."),TEXT(","));
    case EFugaSetting::Volume: return FString::Printf(TEXT("%d%%"),Volume);
    case EFugaSetting::Perspective:
        return PerspectiveMode==EPerspectiveMode::First ? TEXT("Primeira") :
            PerspectiveMode==EPerspectiveMode::Third ? TEXT("Terceira") : TEXT("Automática");
    case EFugaSetting::AimBehavior: return bAimToggle ? TEXT("Alternar") : TEXT("Segurar");
    case EFugaSetting::Shoulder:
        return ShoulderMode==EShoulderMode::Left ? TEXT("Esquerdo") : TEXT("Direito");
    default: return Enabled(Setting) ? TEXT("Ativado") : TEXT("Desativado");
    }
}

bool FugaSettings::FValues::AtLimit(EFugaSetting Setting,int32 Direction) const
{
    if (Setting>=EFugaSetting::VSync) return FugaVideo::AtLimit(Setting,Direction);
    if (Setting>=EFugaSetting::Environment && Setting<=EFugaSetting::Interface)
        return FugaSfx::CategoryVolume(Setting)==(Direction<0 ? 0 : 100);
    switch (Setting)
    {
    case EFugaSetting::Resolution: return FugaDisplay::AtLimit(Direction);
    case EFugaSetting::Fov: return Direction<0 ? Fov<=82.f : Fov>=110.f;
    case EFugaSetting::Sensitivity: return Direction<0 ? Sensitivity<=.0301f : Sensitivity>=.3199f;
    case EFugaSetting::Volume: return Direction<0 ? Volume<=0 : Volume>=100;
    default: return false;
    }
}

bool FugaSettings::FValues::IsRange(EFugaSetting Setting)
{
    return Setting==EFugaSetting::Fov || Setting==EFugaSetting::Sensitivity || Setting==EFugaSetting::Volume ||
        (Setting>=EFugaSetting::Environment && Setting<=EFugaSetting::Interface);
}

float FugaSettings::FValues::Fraction(EFugaSetting Setting) const
{
    switch (Setting)
    {
    case EFugaSetting::Fov: return FMath::Clamp((Fov-82.f)/28.f,0.f,1.f);
    case EFugaSetting::Sensitivity: return FMath::Clamp((Sensitivity-.03f)/.29f,0.f,1.f);
    case EFugaSetting::Volume: return Volume*.01f;
    default: return FugaSfx::CategoryVolume(Setting)*.01f;
    }
}

bool FugaSettings::FValues::Slide(EFugaSetting Setting,float Fraction,UWorld* World)
{
    if (!IsRange(Setting)) return false;
    Fraction=FMath::Clamp(Fraction,0.f,1.f);
    const int32 Percent=FMath::RoundToInt(Fraction*100.f);
    if (Setting>=EFugaSetting::Environment && Setting<=EFugaSetting::Interface) return FugaSfx::SetCategory(Setting,Percent);
    const bool bStore=UseMatchSettingsConfig();
    if (Setting==EFugaSetting::Volume)
    {
        if (Percent==Volume) return false;
        Volume=Percent;
        if (World) ApplyMasterVolume(*World,Volume);
        if (bStore) GConfig->SetInt(Section,FugaSettings::Volume,Volume,GGameUserSettingsIni);
        return true;
    }
    const bool bFov=Setting==EFugaSetting::Fov;
    float& Value=bFov ? Fov : Sensitivity;
    const float Next=bFov ? 82.f+FMath::RoundToInt(Fraction*28.f) : .01f*(3+FMath::RoundToInt(Fraction*29.f));
    if (FMath::IsNearlyEqual(Next,Value,.0001f)) return false;
    Value=Next;
    if (bStore) GConfig->SetString(Section,bFov ? FugaSettings::Fov : FugaSettings::Sensitivity,
        *FString::SanitizeFloat(Value),GGameUserSettingsIni);
    return true;
}

bool FugaSettings::UsesFile() { return UseMatchSettingsConfig(); }

void FugaSettings::Save()
{
    if (UseMatchSettingsConfig()) Commit();
}

bool FugaSettings::FValues::Step(EFugaSetting Setting,int32 Direction,UWorld* World)
{
    if (Setting>=EFugaSetting::VSync) return FugaVideo::Step(Setting,Direction);
    if (Setting>=EFugaSetting::Environment) return FugaSfx::StepCategory(Setting,Direction);
    if (Setting==EFugaSetting::Resolution) return FugaDisplay::StepResolution(Direction);
    if (Setting==EFugaSetting::Borderless) { FugaDisplay::ToggleBorderless(); return true; }
    const TCHAR* Name=nullptr;
    FString Value;
    switch (Setting)
    {
    case EFugaSetting::Fov:
    {
        const float Next=FMath::Clamp(Fov+4*Direction,82.f,110.f);
        if (Next==Fov) return false;
        Fov=Next;
        Name=FugaSettings::Fov;
        Value=FString::SanitizeFloat(Fov);
        break;
    }
    case EFugaSetting::Sensitivity:
    {
        const float Next=.01f*FMath::Clamp(FMath::RoundToInt(Sensitivity*100.f)+Direction,3,32);
        if (FMath::IsNearlyEqual(Next,Sensitivity)) return false;
        Sensitivity=Next;
        Name=FugaSettings::Sensitivity;
        Value=FString::SanitizeFloat(Sensitivity);
        break;
    }
    case EFugaSetting::Confirmation:
        bConfirm=!bConfirm;
        Name=Confirmation;
        Value=bConfirm ? TEXT("True") : TEXT("False");
        break;
    case EFugaSetting::Volume:
    {
        const int32 Next=FMath::Clamp(Volume+5*Direction,0,100);
        if (Next==Volume) return false;
        Volume=Next;
        if (World) ApplyMasterVolume(*World,Volume);
        Name=FugaSettings::Volume;
        Value=FString::FromInt(Volume);
        break;
    }
    case EFugaSetting::Perspective:
        PerspectiveMode=CyclePerspective(PerspectiveMode,Direction);
        SavePerspectiveMode(PerspectiveMode);
        return true;
    case EFugaSetting::Shoulder:
        ShoulderMode=CycleShoulder(ShoulderMode,Direction);
        SaveShoulderMode(ShoulderMode);
        return true;
    case EFugaSetting::AimBehavior:
        bAimToggle=!bAimToggle;
        Name=AimToggle;
        Value=bAimToggle ? TEXT("True") : TEXT("False");
        break;
    case EFugaSetting::AutoReload:
        bAutoReload=!bAutoReload;
        Name=FugaSettings::AutoReload;
        Value=bAutoReload ? TEXT("True") : TEXT("False");
        break;
    default:
        return false;
    }
    if (UseMatchSettingsConfig())
    {
        GConfig->SetString(Section,Name,*Value,GGameUserSettingsIni);
        FugaSettings::Commit();
    }
    return true;
}

void FugaSettings::FPerspectiveOptions::Load()
{
    bViewFlipped=false;
    bShoulderFlipped=false;
    if (!UseMatchSettingsConfig()) return;
    ShoulderMode=LoadShoulderMode();
    Mode=LoadPerspectiveMode();
    GConfig->GetBool(Section,AimToggle,bAimToggle,GGameUserSettingsIni);
}

bool FugaSettings::FPerspectiveOptions::WantsFirstPerson(bool bAiming)
{
    if (Mode==EPerspectiveMode::Automatic && bAiming!=bAimingAtFlip) bViewFlipped=false;
    const bool bDefaultFirst=Mode==EPerspectiveMode::First || (Mode==EPerspectiveMode::Automatic && bAiming);
    return bDefaultFirst!=bViewFlipped;
}

void FugaSettings::FPerspectiveOptions::ToggleView(bool bAiming)
{
    const bool bAutoChanged=Mode==EPerspectiveMode::Automatic && bAiming!=bAimingAtFlip;
    bViewFlipped=bAutoChanged || !bViewFlipped;
    bAimingAtFlip=bAiming;
}

void AFugaCharacter::LoadMatchSettings()
{
    using namespace FugaSettings;
    PerspectiveOptions.Load();
    Perspective.Restore(PerspectiveOptions.WantsFirstPerson(bAiming));
    Shoulder.Restore(PerspectiveOptions.PreferredSide());
    if (UseMatchSettingsConfig())
    {
        GConfig->GetFloat(Section,Fov,BaseFov,GGameUserSettingsIni);
        GConfig->GetFloat(Section,FugaSettings::Sensitivity,Sensitivity,GGameUserSettingsIni);
        GConfig->GetBool(Section,Confirmation,bConfirmSound,GGameUserSettingsIni);
        GConfig->GetInt(Section,Volume,MasterVolume,GGameUserSettingsIni);
        GConfig->GetBool(Section,AutoReload,bAutoReload,GGameUserSettingsIni);
    }
    BaseFov=FMath::IsFinite(BaseFov) ? FMath::Clamp(BaseFov,82.f,110.f) : 94.f;
    Sensitivity=FMath::IsFinite(Sensitivity) ? FMath::Clamp(Sensitivity,.03f,.32f) : .12f;
    MasterVolume=FMath::Clamp(MasterVolume,0,100);
    ApplyMasterVolume(*GetWorld(),MasterVolume);
}

bool AFugaCharacter::AdjustMatchSetting(EFugaSetting Setting,int32 Direction)
{
    using namespace FugaSettings;
    if (!IsLocallyControlled() || IsBot()) return false;
    if (Setting>=EFugaSetting::VSync) return FugaVideo::Step(Setting,Direction);
    if (Setting>=EFugaSetting::Environment) return FugaSfx::StepCategory(Setting,Direction);
    if (Setting==EFugaSetting::Resolution) return FugaDisplay::StepResolution(Direction);
    if (Setting==EFugaSetting::Borderless) { FugaDisplay::ToggleBorderless(); return true; }
    const TCHAR* Name=nullptr;
    FString Value;
    switch (Setting)
    {
    case EFugaSetting::Fov:
    {
        const float Next=FMath::Clamp(BaseFov+4*Direction,82.f,110.f);
        if (Next==BaseFov) return false;
        BaseFov=Next;
        Name=Fov;
        Value=FString::SanitizeFloat(BaseFov);
        break;
    }
    case EFugaSetting::Sensitivity:
    {
        const float Next=.01f*FMath::Clamp(FMath::RoundToInt(Sensitivity*100.f)+Direction,3,32);
        if (FMath::IsNearlyEqual(Next,Sensitivity)) return false;
        Sensitivity=Next;
        Name=FugaSettings::Sensitivity;
        Value=FString::SanitizeFloat(Sensitivity);
        break;
    }
    case EFugaSetting::Confirmation:
        bConfirmSound=!bConfirmSound;
        Name=Confirmation;
        Value=bConfirmSound ? TEXT("True") : TEXT("False");
        break;
    case EFugaSetting::Volume:
    {
        const int32 Next=FMath::Clamp(MasterVolume+5*Direction,0,100);
        if (Next==MasterVolume) return false;
        MasterVolume=Next;
        ApplyMasterVolume(*GetWorld(),MasterVolume);
        Name=Volume;
        Value=FString::FromInt(MasterVolume);
        break;
    }
    case EFugaSetting::Perspective:
        EndAim();
        PerspectiveOptions.Mode=CyclePerspective(PerspectiveOptions.Mode,Direction);
        PerspectiveOptions.bViewFlipped=false;
        SavePerspectiveMode(PerspectiveOptions.Mode);
        return true;
    case EFugaSetting::Shoulder:
        PerspectiveOptions.ShoulderMode=CycleShoulder(PerspectiveOptions.ShoulderMode,Direction);
        PerspectiveOptions.bShoulderFlipped=false;
        SaveShoulderMode(PerspectiveOptions.ShoulderMode);
        return true;
    case EFugaSetting::AimBehavior:
        EndAim();
        PerspectiveOptions.bAimToggle=!PerspectiveOptions.bAimToggle;
        Name=AimToggle;
        Value=PerspectiveOptions.bAimToggle ? TEXT("True") : TEXT("False");
        break;
    case EFugaSetting::AutoReload:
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
        FugaSettings::Commit();
    }
    return true;
}

static bool IsPing(const FKey& Key)
{
    return FugaKeys::Is(EFugaAction::Ping,Key) || FugaKeys::Is(EFugaAction::PingSecond,Key);
}

void AFugaPlayerController::SetMapOpen(bool bOpen)
{
    bMapOpen=bOpen;
    if (bOpen)
    {
        if (auto* PlayerPawn=Cast<AFugaCharacter>(GetPawn())) PlayerPawn->SuspendMatchInput();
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

bool AFugaPlayerController::InputKey(const FInputKeyEventArgs& Args)
{
    auto* Runner=Cast<AFugaCharacter>(GetPawn());
    if (IsLocalController())
    {
        const FKey& Key=Args.Key;
        if (Args.Event==IE_Released && Key==EKeys::LeftMouseButton) SettingsRelease();
        if (Args.Event==IE_Released && MenuKeys.Remove(Key)) return true;
        if (const auto* GS=GetWorld()->GetGameState<AFugaGameState>(); GS && GS->Block && GS->Block->Shop.Open())
        {
            if (Args.Event==IE_Pressed || (Args.Event==IE_Repeat && (Key==EKeys::Down || Key==EKeys::Up)))
            {
                MenuKeys.Add(Key);
                GS->Block->Shop.Input(*this,Key);
            }
            return true;
        }
        if (Admin && Admin->bOpen)
        {
            if (Args.Event==IE_Pressed || (Args.Event==IE_Repeat && (Key==EKeys::Down || Key==EKeys::Up)))
            {
                MenuKeys.Add(Key);
                Admin->Input(*this,Key);
            }
            return true;
        }
        if (bAdminMode && Admin && Runner && !Trading() && !bSettingsOpen && !bMapOpen &&
            FugaKeys::Is(EFugaAction::Admin,Key) && Args.Event==IE_Pressed)
        {
            MenuKeys.Add(Key);
            Admin->SetOpen(*this,true);
            return true;
        }
        if (Runner && !Trading() && !bSettingsOpen && !bMapOpen && !FieldOpen() && Args.Event==IE_Pressed)
        {
            const auto* State=GetWorld()->GetGameState<AFugaGameState>();
            if (bAdminMode && State && !State->Block && FugaKeys::Is(EFugaAction::Flight,Key))
            {
                MenuKeys.Add(Key);
                if (!Runner->Ride && !Runner->Out())
                {
                    auto* Move=Runner->GetCharacterMovement();
                    Move->StopMovementImmediately();
                    Move->MaxFlySpeed=1800.f;
                    Move->BrakingDecelerationFlying=5000.f;
                    Move->SetMovementMode(Move->IsFlying() ? MOVE_Falling : MOVE_Flying);
                    UE_LOG(LogTemp,Display,TEXT("FUGA_ADMIN flight=%d"),int32(Move->IsFlying()));
                }
                return true;
            }
            if (GetWorld()->GetAuthGameMode<AFugaHomeMode>() && (FugaKeys::Is(EFugaAction::Menu,Key) || FugaKeys::Is(EFugaAction::Map,Key)))
            {
                UGameplayStatics::OpenLevel(this,TEXT("/Game/Fuga/Maps/Menu"),true,TEXT("WorldMap"));
                return true;
            }
        }
        if (Runner && FieldInput(Args,*Runner)) return true;
        if (bMapOpen || (Runner && !FieldOpen() && !Trading() && !bSettingsOpen && FugaKeys::Is(EFugaAction::Map,Key) && Args.Event==IE_Pressed))
        {
            if (Args.Event==IE_Pressed || Args.Event==IE_DoubleClick)
            {
                MenuKeys.Add(Key);
                if (FugaKeys::Is(EFugaAction::Map,Key) || Key==EKeys::Escape) SetMapOpen(!bMapOpen);
                else if (Runner && (IsPing(Key) || Key==EKeys::LeftMouseButton))
                {
                    int32 W=0,H=0;
                    float MX=0,MY=0;
                    GetViewportSize(W,H);
                    const auto* State=GetWorld()->GetGameState<AFugaGameState>();
                    if (State && W>0 && H>0 && GetMousePosition(MX,MY))
                    {
                        const FFugaChart Map(W,H,State->Block.IsValid(),State->bCity,State->Block && State->Block->Shop.bLab);
                        FVector Point;
                        if (Map.Unproject(MX,MY,Point)) FugaPings::Mark(*Runner,Point);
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
            if (Args.Event==IE_Pressed || (Args.Event==IE_Repeat && (Key==EKeys::Down || Key==EKeys::Up)))
            {
                MenuKeys.Add(Key);
                TradeInput(Key);
            }
            return true;
        }
        if (bSettingsOpen || (Runner && FugaKeys::Is(EFugaAction::Menu,Key) && Args.Event==IE_Pressed))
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
            if (Args.Event==IE_Pressed) FugaPings::Aim(*Runner,*this);
            return true;
        }
        if (const auto* GS=GetWorld()->GetGameState<AFugaGameState>(); GS && GS->bCity && Args.Event==IE_Pressed)
        {
            if (GS->Block && GS->Block->Input(*this,Key)) return true;
            if (FugaKeys::Is(EFugaAction::Leave,Key))
            {
                if (GetNetMode()==NM_ListenServer)
                    CityNotice(TEXT("O anfitrião mantém a cidade aberta"));
                else UGameplayStatics::OpenLevel(this,TEXT("/Game/Fuga/Maps/Menu"),true,TEXT("Base"));
                return true;
            }
            const int32 Choice=FugaKeys::Is(EFugaAction::CipherLeft,Key) ? 1 : FugaKeys::Is(EFugaAction::CipherUp,Key) ? 2 :
                FugaKeys::Is(EFugaAction::CipherRight,Key) ? 3 : FugaKeys::Is(EFugaAction::Report,Key) ? 4 : 0;
            if (Choice) { ServerCityAction(Choice); return true; }
        }
        // A held key that was consumed by the menu only resumes on a fresh press.
        if (Args.Event==IE_Pressed) MenuKeys.Remove(Key);
        else if (MenuKeys.Contains(Key)) return true;
    }
    return Super::InputKey(Args);
}

void AFugaPlayerController::SetSettingsOpen(bool bOpen)
{
    bSettingsOpen=bOpen;
    SettingsPanel.Open(FugaSettingsPanel::EContext::Match);
    if (bOpen && IsLocalController() && FApp::CanEverRender())
    {
        if (!SettingsView) SettingsView=CreateWidget<UFugaSettingsWidget>(this,UFugaSettingsWidget::StaticClass());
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
        if (auto* Runner=Cast<AFugaCharacter>(GetPawn())) Runner->SuspendMatchInput();
    }
    FlushPressedKeys();
    bShowMouseCursor=bOpen;
    if (bOpen)
        SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    else SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
}

FugaSettings::FValues AFugaPlayerController::MatchPrefs() const
{
    FugaSettings::FValues Prefs;
    if (const auto* Runner=Cast<AFugaCharacter>(GetPawn()))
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

void AFugaPlayerController::SettingsResult(FugaSettingsPanel::EResult Result)
{
    using FugaSettingsPanel::EResult;
    switch (Result)
    {
    case EResult::Moved: FugaSfx::MenuCue(this,false); break;
    case EResult::Changed: FugaSfx::MenuCue(this,true); break;
    case EResult::Back: SetSettingsOpen(false); break;
    case EResult::ExitToMenu:
    {
        SetSettingsOpen(false);
        const auto* GS=GetWorld() ? GetWorld()->GetGameState<AFugaGameState>() : nullptr;
        if (GS && GS->bCity && !GS->Block)
        {
            if (GetNetMode()==NM_ListenServer)
                CityNotice(TEXT("O anfitrião mantém a cidade aberta"));
            else UGameplayStatics::OpenLevel(this,TEXT("/Game/Fuga/Maps/Menu"),true,TEXT("Base"));
        }
        else UGameplayStatics::OpenLevel(this,TEXT("/Game/Fuga/Maps/Menu"));
        break;
    }
    default: break;
    }
}

bool AFugaPlayerController::SettingsStep(int32 Row,int32 Direction)
{
    auto* Runner=Cast<AFugaCharacter>(GetPawn());
    return Runner && Row>=0 && Row<FugaSettingsPanel::SettingCount &&
        Runner->AdjustMatchSetting(FugaSettingsPanel::General[Row],Direction);
}

bool AFugaPlayerController::SettingsSlide(int32 Row,float Fraction)
{
    auto* Runner=Cast<AFugaCharacter>(GetPawn());
    auto Prefs=MatchPrefs();
    if (!Runner || !Prefs.Slide(FugaSettingsPanel::General[Row],Fraction,GetWorld())) return false;
    Runner->BaseFov=Prefs.Fov;
    Runner->Sensitivity=Prefs.Sensitivity;
    Runner->MasterVolume=Prefs.Volume;
    return true;
}

void AFugaPlayerController::SettingsRelease() { SettingsResult(SettingsPanel.Release()); }

void AFugaPlayerController::SettingsPoint(FVector2D MenuPosition,bool bClick)
{
    if (!bSettingsOpen) return;
    const auto Prefs=MatchPrefs();
    SettingsResult(SettingsPanel.Point(MenuPosition,bClick,Prefs,[this](int32 Row,int32 Direction){ return SettingsStep(Row,Direction); },
        [this](int32 Row,float Fraction){ return SettingsSlide(Row,Fraction); }));
}

bool AFugaPlayerController::SettingsMouse(FVector2D& MenuPosition) const
{
    int32 W=0,H=0;
    float MouseX=0,MouseY=0;
    GetViewportSize(W,H);
    if (W<=0 || H<=0 || !GetMousePosition(MouseX,MouseY)) return false;
    MenuPosition=FugaSettingsPanel::ToMenu(FVector2D(MouseX,MouseY),FVector2D(W,H));
    return true;
}

void AFugaPlayerController::SettingsInput(AFugaCharacter& Runner,const FKey& Key,bool bRepeat)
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

void AFugaPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Admin && Admin->bOpen) Admin->SetOpen(*this,false);
    if (bMapOpen) SetMapOpen(false);
    if (bSettingsOpen) SetSettingsOpen(false);
    Super::EndPlay(Reason);
}
