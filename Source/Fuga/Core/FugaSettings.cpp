#include "FugaSettings.h"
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
        if (auto Device=World.GetAudioDevice(); Device.IsValid())
            Device->SetTransientPrimaryVolume(Percent*.01f);
    }
}

void AFugaCharacter::LoadMatchSettings()
{
    using namespace FugaSettings;
    if (UseMatchSettingsConfig())
    {
        GConfig->GetBool(Section,Motion,bComfort,GGameUserSettingsIni);
        GConfig->GetFloat(Section,Fov,BaseFov,GGameUserSettingsIni);
        GConfig->GetFloat(Section,FugaSettings::Sensitivity,Sensitivity,GGameUserSettingsIni);
        GConfig->GetBool(Section,Confirmation,bConfirmSound,GGameUserSettingsIni);
        GConfig->GetInt(Section,Volume,MasterVolume,GGameUserSettingsIni);
    }
    if (GetWorld()->URL.HasOption(TEXT("Comfort"))) bComfort=true;
    BaseFov=FMath::IsFinite(BaseFov) ? FMath::Clamp(BaseFov,82.f,110.f) : 94.f;
    Sensitivity=FMath::IsFinite(Sensitivity) ? FMath::Clamp(Sensitivity,.03f,.32f) : .12f;
    MasterVolume=FMath::Clamp(MasterVolume,0,100);
    ApplyMasterVolume(*GetWorld(),MasterVolume);
}

bool AFugaCharacter::AdjustMatchSetting(EFugaSetting Setting,int32 Direction)
{
    using namespace FugaSettings;
    if (!IsLocallyControlled() || IsBot()) return false;
    const TCHAR* Name=nullptr;
    FString Value;
    switch (Setting)
    {
    case EFugaSetting::Motion:
        bComfort=!bComfort;
        Name=Motion;
        Value=bComfort ? TEXT("True") : TEXT("False");
        break;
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
    default:
        return false;
    }
    if (UseMatchSettingsConfig())
    {
        GConfig->SetString(Section,Name,*Value,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
    return true;
}

FKey AFugaPlayerController::PingButton() const
{
    return PingChoice==1 ? EKeys::ThumbMouseButton : PingChoice==2 ? EKeys::ThumbMouseButton2 : EKeys::MiddleMouseButton;
}

const TCHAR* AFugaPlayerController::PingButtonName() const
{
    return PingChoice==1 ? TEXT("Lateral 1") : PingChoice==2 ? TEXT("Lateral 2") : TEXT("Clique da roda");
}

void AFugaPlayerController::SelectPingButton(int32 Step)
{
    PingChoice=(PingChoice+Step+3)%3;
    if (UseMatchSettingsConfig())
    {
        GConfig->SetInt(FugaSettings::Section,TEXT("PingMouseButton"),PingChoice,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
    FugaSfx::MenuCue(this,true);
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
            Key==EKeys::K && Args.Event==IE_Pressed)
        {
            MenuKeys.Add(Key);
            Admin->SetOpen(*this,true);
            return true;
        }
        if (bMapOpen || (Runner && !Trading() && !bSettingsOpen && Key==EKeys::M && Args.Event==IE_Pressed))
        {
            if (Args.Event==IE_Pressed || Args.Event==IE_DoubleClick)
            {
                MenuKeys.Add(Key);
                if (Key==EKeys::M || Key==EKeys::Escape) SetMapOpen(!bMapOpen);
                else if (Runner && (Key==PingButton() || Key==EKeys::Y || Key==EKeys::LeftMouseButton))
                {
                    int32 W=0,H=0;
                    float MX=0,MY=0;
                    GetViewportSize(W,H);
                    const auto* State=GetWorld()->GetGameState<AFugaGameState>();
                    if (State && W>0 && H>0 && GetMousePosition(MX,MY))
                    {
                        const FFugaChart Map(W,H,State->Block.IsValid());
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
        if (bSettingsOpen || (Runner && Key==EKeys::Escape && Args.Event==IE_Pressed))
        {
            if (Args.Event==IE_Pressed || Args.Event==IE_DoubleClick) MenuKeys.Add(Key);
            if (Key==EKeys::Escape && Args.Event==IE_Pressed)
            {
                if (bSettingsControls) bSettingsControls=false;
                else SetSettingsOpen(!bSettingsOpen);
            }
            else if (Runner && (Args.Event==IE_Pressed || Args.Event==IE_Repeat))
                SettingsInput(*Runner,Key,Args.Event==IE_Repeat);
            return true;
        }
        if (Runner && (Key==PingButton() || Key==EKeys::Y))
        {
            if (Args.Event==IE_Pressed) FugaPings::Aim(*Runner,*this);
            return true;
        }
        if (const auto* GS=GetWorld()->GetGameState<AFugaGameState>(); GS && GS->bCity && Args.Event==IE_Pressed)
        {
            if (GS->Block && GS->Block->Input(*this,Key)) return true;
            if (!GS->Block && Key==EKeys::K && Runner && Runner->OnFootNow() && bHasBase)
            {
                TradeMenu(false,true);
                return true;
            }
            if (Key==EKeys::Home)
            {
                if (GetNetMode()==NM_ListenServer)
                    CityNotice(TEXT("O anfitrião mantém a cidade aberta"));
                else UGameplayStatics::OpenLevel(this,TEXT("/Game/Fuga/Maps/Mostruario"),true,TEXT("Base"));
                return true;
            }
            const int32 Choice=Key==EKeys::Left ? 1 : Key==EKeys::Up ? 2 : Key==EKeys::Right ? 3 : Key==EKeys::C ? 4 : 0;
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
    bSettingsControls=false;
    if (bOpen)
    {
        SettingsRow=0;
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

void AFugaPlayerController::SettingsInput(AFugaCharacter& Runner,const FKey& Key,bool bRepeat)
{
    using namespace FugaSettings;
    const auto LeaveToMenu=[&]()
    {
        SetSettingsOpen(false);
        const auto* GS=GetWorld() ? GetWorld()->GetGameState<AFugaGameState>() : nullptr;
        if (GS && GS->bCity && !GS->Block)
        {
            if (GetNetMode()==NM_ListenServer)
                CityNotice(TEXT("O anfitrião mantém a cidade aberta"));
            else UGameplayStatics::OpenLevel(this,TEXT("/Game/Fuga/Maps/Mostruario"),true,TEXT("Base"));
        }
        else UGameplayStatics::OpenLevel(this,TEXT("/Game/Fuga/Maps/Mostruario"));
    };
    if (bSettingsControls)
    {
        if (Key==EKeys::Enter && !bRepeat) bSettingsControls=false;
        else if (!bRepeat && (Key==EKeys::Right || Key==EKeys::Left)) SelectPingButton(Key==EKeys::Right ? 1 : -1);
        else if (!bRepeat && (Key==EKeys::ThumbMouseButton || Key==EKeys::ThumbMouseButton2 || Key==EKeys::MiddleMouseButton))
            SelectPingButton((Key==EKeys::MiddleMouseButton ? 0 : Key==EKeys::ThumbMouseButton ? 1 : 2)-PingChoice);
        else if (Key==EKeys::LeftMouseButton && !bRepeat)
        {
            int32 W=0,H=0;
            float MouseX=0,MouseY=0;
            GetViewportSize(W,H);
            if (W>0 && H>0 && GetMousePosition(MouseX,MouseY))
            {
                const FLayout Layout(W,H);
                const float LX=MouseX/Layout.Scale-Layout.X;
                const float LY=MouseY/Layout.Scale-Layout.Y;
                if (LY>=FLayout::ActionsTop && LY<FLayout::ActionsTop+FLayout::ActionHeight)
                {
                    if (LX>=28.f && LX<340.f) bSettingsControls=false;
                    else if (LX>=356.f && LX<668.f) SelectPingButton(1);
                }
            }
        }
        return;
    }
    if (Key==EKeys::Up || Key==EKeys::Down)
    {
        SettingsRow=(SettingsRow+Count+(Key==EKeys::Up ? -1 : 1))%Count;
        FugaSfx::MenuCue(this,false);
        return;
    }
    int32 Direction=0;
    if (Key==EKeys::LeftMouseButton && !bRepeat)
    {
        int32 W=0,H=0;
        float MouseX=0,MouseY=0;
        GetViewportSize(W,H);
        if (W<=0 || H<=0 || !GetMousePosition(MouseX,MouseY)) return;
        const FLayout Layout(W,H);
        const float X=MouseX/Layout.Scale-Layout.X;
        const int32 Row=Layout.HitRow(X,MouseY/Layout.Scale-Layout.Y);
        if (Row==INDEX_NONE) return;
        SettingsRow=Row;
        if (Row==int32(EFugaSetting::Return)) { SetSettingsOpen(false); return; }
        if (Row==int32(EFugaSetting::Controls)) { bSettingsControls=true; return; }
        if (Row==int32(EFugaSetting::ExitMenu)) { LeaveToMenu(); return; }
        if (FLayout::IsToggle(EFugaSetting(Row)) || (X>=FLayout::Plus && X<FLayout::Plus+FLayout::ButtonWidth))
            Direction=1;
        else if (X>=FLayout::Minus && X<FLayout::Minus+FLayout::ButtonWidth) Direction=-1;
    }
    else if (Key==EKeys::Enter && !bRepeat)
    {
        if (SettingsRow==int32(EFugaSetting::Return)) { SetSettingsOpen(false); return; }
        if (SettingsRow==int32(EFugaSetting::Controls)) { bSettingsControls=true; return; }
        if (SettingsRow==int32(EFugaSetting::ExitMenu)) { LeaveToMenu(); return; }
        if (FLayout::IsToggle(EFugaSetting(SettingsRow))) Direction=1;
    }
    else if (Key==EKeys::Left || Key==EKeys::Right)
    {
        if (SettingsRow>=int32(EFugaSetting::Controls))
        {
            const int32 FirstAction=int32(EFugaSetting::Controls);
            const int32 ActionCount=Count-FirstAction;
            SettingsRow=FirstAction+(SettingsRow-FirstAction+ActionCount+(Key==EKeys::Right ? 1 : -1))%ActionCount;
            FugaSfx::MenuCue(this,false);
            return;
        }
        Direction=Key==EKeys::Left ? -1 : 1;
    }

    const auto Setting=EFugaSetting(SettingsRow);
    if (Direction && !(bRepeat && FLayout::IsToggle(Setting)) && Runner.AdjustMatchSetting(Setting,Direction))
        FugaSfx::MenuCue(this,true);
}

void AFugaPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Admin && Admin->bOpen) Admin->SetOpen(*this,false);
    if (bMapOpen) SetMapOpen(false);
    if (bSettingsOpen) SetSettingsOpen(false);
    Super::EndPlay(Reason);
}
