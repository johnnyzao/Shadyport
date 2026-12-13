#include "FugaKeys.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"

namespace
{
    constexpr TCHAR Section[]=TEXT("Fuga.Keys");
    constexpr TCHAR LegacySection[]=TEXT("Fuga.MatchSettings");
    constexpr TCHAR LegacyPerspective[]=TEXT("PerspectiveKey");

    struct FAction
    {
        const TCHAR* Id;
        const TCHAR* Label;
        FKey Default;
    };

    const FAction& Entry(EFugaAction Action)
    {
        static const FAction Actions[FugaKeys::Count]={
            {TEXT("Forward"),TEXT("Avançar"),EKeys::W},
            {TEXT("Backward"),TEXT("Recuar"),EKeys::S},
            {TEXT("Left"),TEXT("Esquerda"),EKeys::A},
            {TEXT("Right"),TEXT("Direita"),EKeys::D},
            {TEXT("Jump"),TEXT("Saltar · travão"),EKeys::SpaceBar},
            {TEXT("Run"),TEXT("Correr"),EKeys::LeftShift},
            {TEXT("Crouch"),TEXT("Agachar / deslizar"),EKeys::LeftControl},
            {TEXT("Dive"),TEXT("Mergulhar / deitar"),EKeys::N},
            {TEXT("Slow"),TEXT("Andar devagar"),EKeys::LeftAlt},
            {TEXT("Fire"),TEXT("Disparar"),EKeys::LeftMouseButton},
            {TEXT("Aim"),TEXT("Mirar"),EKeys::RightMouseButton},
            {TEXT("Reload"),TEXT("Recarregar"),EKeys::R},
            {TEXT("Swap"),TEXT("Alternar com Brasa"),EKeys::Q},
            {TEXT("Perspective"),TEXT("Alternar perspetiva"),EKeys::Z},
            {TEXT("Use"),TEXT("Interagir"),EKeys::E},
            {TEXT("Inventory"),TEXT("Inventário pessoal"),EKeys::B},
            {TEXT("Car"),TEXT("Entrar ou sair do carro"),EKeys::F},
            {TEXT("Hatch"),TEXT("Mover tampa do carro"),EKeys::X},
            {TEXT("Drop"),TEXT("Largar a mala"),EKeys::G},
            {TEXT("Pass"),TEXT("Lançar a mala"),EKeys::V},
            {TEXT("Caldeira"),TEXT("Caldeira"),EKeys::U},
            {TEXT("Practice"),TEXT("Treino · pausar bots"),EKeys::P},
            {TEXT("Garage"),TEXT("Voltar à garagem"),EKeys::T},
            {TEXT("Guide"),TEXT("Guia"),EKeys::H},
            {TEXT("Sound"),TEXT("Som de confirmação"),EKeys::Equals},
        };
        return Actions[FMath::Clamp(int32(Action),0,FugaKeys::Count-1)];
    }

    struct FState
    {
        FKey Keys[FugaKeys::Count];
        uint32 Revision=1;
        bool bLoaded=false;
    };

    FState& State()
    {
        static FState Value;
        return Value;
    }

    // Automated runs always use the default map so the scripted key presses stay valid.
    bool UseConfig()
    {
        if (!GConfig || GGameUserSettingsIni.IsEmpty()) return false;
#if !UE_BUILD_SHIPPING
        const TCHAR* CommandLine=FCommandLine::Get();
        if (FParse::Param(CommandLine,TEXT("FugaKeys")) || FParse::Param(CommandLine,TEXT("FugaSettings"))) return true;
        TArray<FString> Tokens,Switches;
        FCommandLine::Parse(CommandLine,Tokens,Switches);
        for (const FString& Switch : Switches)
        {
            if (!Switch.StartsWith(TEXT("Fuga"))) continue;
            for (const TCHAR* Marker : {TEXT("Test"),TEXT("Probe"),TEXT("Walkthrough"),TEXT("Capture"),TEXT("Reel")})
                if (Switch.Contains(Marker)) return false;
        }
#endif
        return true;
    }

    void Save()
    {
        if (!UseConfig()) return;
        for (int32 I=0;I<FugaKeys::Count;++I)
            GConfig->SetString(Section,Entry(EFugaAction(I)).Id,*State().Keys[I].GetFName().ToString(),GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }

    bool Bindable(const FKey& Key)
    {
        return Key.IsValid() && !FugaKeys::Reserved(Key);
    }

    FState& Ready()
    {
        FState& S=State();
        if (!S.bLoaded) FugaKeys::Load();
        return S;
    }
}

const TCHAR* FugaKeys::Label(EFugaAction Action) { return Entry(Action).Label; }
FKey FugaKeys::Default(EFugaAction Action) { return Entry(Action).Default; }
FKey FugaKeys::Get(EFugaAction Action) { return Ready().Keys[FMath::Clamp(int32(Action),0,Count-1)]; }
uint32 FugaKeys::Revision() { return Ready().Revision; }

void FugaKeys::Load()
{
    FState& S=State();
    S.bLoaded=true;
    for (int32 I=0;I<Count;++I) S.Keys[I]=Entry(EFugaAction(I)).Default;
    if (UseConfig())
    {
        // Keep the perspective key chosen before the full key map existed.
        FString Stored;
        if (GConfig->GetString(LegacySection,LegacyPerspective,Stored,GGameUserSettingsIni))
        {
            const FKey Key{FName(*Stored)};
            if (Bindable(Key)) S.Keys[int32(EFugaAction::Perspective)]=Key;
        }
        const int32 Inventory=int32(EFugaAction::Inventory);
        const int32 Dive=int32(EFugaAction::Dive);
        bool bSavedInventory=false, bSavedDive=false;
        for (int32 I=0;I<Count;++I)
            if (GConfig->GetString(Section,Entry(EFugaAction(I)).Id,Stored,GGameUserSettingsIni))
            {
                const FKey Key{FName(*Stored)};
                if (Bindable(Key))
                {
                    S.Keys[I]=Key;
                    if (I==Inventory) bSavedInventory=true;
                    if (I==Dive) bSavedDive=true;
                }
            }
        // Profiles saved before the inventory action could use its new default for another action.
        if (!bSavedInventory)
            for (int32 I=0;I<Count;++I)
                if (I!=Inventory && S.Keys[I]==S.Keys[Inventory]) S.Keys[I]=Entry(EFugaAction(I)).Default;
        // A pre-existing custom binding to N keeps its action. The new action is reassignable.
        if (!bSavedDive)
            for (int32 I=0;I<Count;++I)
                if (I!=Dive && S.Keys[I]==S.Keys[Dive]) { S.Keys[Dive]=FKey(); break; }
        // A hand-edited file may repeat a key. The first action keeps it.
        for (int32 I=0;I<Count;++I)
            for (int32 J=0;J<I;++J)
                if (S.Keys[I]==S.Keys[J])
                {
                    S.Keys[I]=Entry(EFugaAction(I)).Default;
                    for (int32 K=0;K<Count;++K)
                        if (K!=I && S.Keys[K]==S.Keys[I]) { S.Keys[I]=FKey(); break; }
                    break;
                }
    }
    ++S.Revision;
}

FugaKeys::EResult FugaKeys::Set(EFugaAction Action,const FKey& Key,EFugaAction* Swapped)
{
    FState& S=Ready();
    const int32 Index=FMath::Clamp(int32(Action),0,Count-1);
    if (!Bindable(Key)) return EResult::Reserved;
    if (S.Keys[Index]==Key) return EResult::Same;
    EResult Result=EResult::Bound;
    for (int32 I=0;I<Count;++I)
        if (I!=Index && S.Keys[I]==Key)
        {
            S.Keys[I]=S.Keys[Index];
            if (Swapped) *Swapped=EFugaAction(I);
            Result=EResult::Swapped;
            break;
        }
    S.Keys[Index]=Key;
    ++S.Revision;
    Save();
    return Result;
}

void FugaKeys::Reset()
{
    FState& S=Ready();
    for (int32 I=0;I<Count;++I) S.Keys[I]=Entry(EFugaAction(I)).Default;
    ++S.Revision;
    Save();
}

bool FugaKeys::IsDefault()
{
    const FState& S=Ready();
    for (int32 I=0;I<Count;++I)
        if (S.Keys[I]!=Entry(EFugaAction(I)).Default) return false;
    return true;
}

bool FugaKeys::Reserved(const FKey& Key)
{
    if (!Key.IsValid() || Key.IsAnalog() || Key.IsGamepadKey() || Key.IsTouch() || Key.IsAxis1D() ||
        Key.IsAxis2D() || Key.IsAxis3D()) return true;
    // Fixed shortcuts: menus, map, ping, scoreboard, admin, city cipher,
    // models and knives, inspection, pendant and the F1–F12 settings/trial keys.
    static const FKey Fixed[]={
        EKeys::Escape,EKeys::Enter,EKeys::Tab,EKeys::BackSpace,EKeys::Tilde,EKeys::Home,
        EKeys::M,EKeys::Y,EKeys::K,EKeys::C,EKeys::I,EKeys::J,
        EKeys::Up,EKeys::Down,EKeys::Left,EKeys::Right,
        EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,
        EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,
        EKeys::F1,EKeys::F2,EKeys::F3,EKeys::F4,EKeys::F5,EKeys::F6,
        EKeys::F7,EKeys::F8,EKeys::F9,EKeys::F10,EKeys::F11,EKeys::F12,
        EKeys::MiddleMouseButton,EKeys::ThumbMouseButton,EKeys::ThumbMouseButton2,
        EKeys::MouseScrollUp,EKeys::MouseScrollDown,EKeys::MouseWheelAxis
    };
    for (const FKey& Each : Fixed)
        if (Each==Key) return true;
    return false;
}

FString FugaKeys::Name(const FKey& Key)
{
    if (!Key.IsValid()) return TEXT("—");
    struct FName2 { FKey Key; const TCHAR* Name; };
    static const FName2 Names[]={
        {EKeys::SpaceBar,TEXT("Espaço")},
        {EKeys::LeftShift,TEXT("Shift")},{EKeys::RightShift,TEXT("Shift dir.")},
        {EKeys::LeftControl,TEXT("Ctrl")},{EKeys::RightControl,TEXT("Ctrl dir.")},
        {EKeys::LeftAlt,TEXT("Alt")},{EKeys::RightAlt,TEXT("Alt Gr")},
        {EKeys::LeftMouseButton,TEXT("Botão esq.")},{EKeys::RightMouseButton,TEXT("Botão dir.")},
        {EKeys::CapsLock,TEXT("Caps Lock")},{EKeys::Delete,TEXT("Delete")},{EKeys::Insert,TEXT("Insert")},
        {EKeys::End,TEXT("End")},{EKeys::PageUp,TEXT("Pág. acima")},{EKeys::PageDown,TEXT("Pág. abaixo")},
        {EKeys::Comma,TEXT(",")},{EKeys::Period,TEXT(".")},{EKeys::Slash,TEXT("/")},
        {EKeys::Semicolon,TEXT(";")},{EKeys::Apostrophe,TEXT("'")},{EKeys::LeftBracket,TEXT("[")},
        {EKeys::RightBracket,TEXT("]")},{EKeys::Backslash,TEXT("\\")},{EKeys::Hyphen,TEXT("-")},
        {EKeys::Equals,TEXT("=")}
    };
    for (const auto& Each : Names)
        if (Each.Key==Key) return Each.Name;
    return Key.GetDisplayName(false).ToString();
}

void FugaKeys::FEditor::Move(const FKey& Key,int32 Extras)
{
    const int32 A=SecondGroup,B=Count-SecondGroup;
    const bool bSecond=Row>=A && Row<Count;
    if (Row>=Count && Extras>0)
    {
        const int32 Extra=Row-Count;
        if (Key==EKeys::Left || Key==EKeys::Right)
            Row=Count+(Extra+Extras+(Key==EKeys::Right ? 1 : -1))%Extras;
        else if (Key==EKeys::Down) Row=Extra==0 ? 0 : A;
        else if (Key==EKeys::Up) Row=Extra==0 ? A-1 : Count-1;
        return;
    }
    if (Key==EKeys::Left || Key==EKeys::Right)
    {
        Row=bSecond ? FMath::Min(Row-A,A-1) : A+FMath::Min(Row,B-1);
        return;
    }
    const int32 Step=Key==EKeys::Down ? 1 : Key==EKeys::Up ? -1 : 0;
    if (!Step) return;
    const int32 First=bSecond ? A : 0,Last=bSecond ? Count-1 : A-1;
    if (Row+Step>=First && Row+Step<=Last) Row+=Step;
    else if (Extras>0) Row=Count+(bSecond ? FMath::Min(1,Extras-1) : 0);
    else Row=Step>0 ? First : Last;
}

void FugaKeys::FEditor::Begin()
{
    if (!IsAction()) return;
    bCapture=true;
    bWarning=false;
    Notice=FString::Printf(TEXT("%s  ·  prime a nova tecla ou Esc para cancelar."),Label(Action()));
}

bool FugaKeys::FEditor::Capture(const FKey& Key)
{
    if (!bCapture) return false;
    if (Key==EKeys::Escape)
    {
        bCapture=false;
        bWarning=false;
        Notice=TEXT("Alteração cancelada.");
        return true;
    }
    const EFugaAction Current=Action();
    EFugaAction Other=Current;
    const EResult Result=Set(Current,Key,&Other);
    if (Result==EResult::Reserved)
    {
        bWarning=true;
        Notice=FString::Printf(TEXT("%s é um atalho fixo do FUGA. Escolhe outra tecla ou Esc."),*Name(Key));
        return true;
    }
    bCapture=false;
    bWarning=false;
    Notice=Result==EResult::Swapped ?
        FString::Printf(TEXT("%s  ·  %s.   %s passou para %s."),Label(Current),*Name(Key),Label(Other),*Name(Other)) :
        FString::Printf(TEXT("%s  ·  %s"),Label(Current),*Name(Key));
    return true;
}

void FugaKeys::FEditor::ResetRow()
{
    if (!IsAction()) return;
    bCapture=false;
    bWarning=false;
    const EFugaAction Current=Action();
    EFugaAction Other=Current;
    const EResult Result=Set(Current,Default(Current),&Other);
    Notice=Result==EResult::Swapped ?
        FString::Printf(TEXT("%s voltou a %s.   %s passou para %s."),Label(Current),*Name(Current),Label(Other),*Name(Other)) :
        FString::Printf(TEXT("%s voltou a %s."),Label(Current),*Name(Current));
}

void FugaKeys::FEditor::ResetAll()
{
    bCapture=false;
    bWarning=false;
    Reset();
    Notice=TEXT("Todas as teclas voltaram às predefinições.");
}
