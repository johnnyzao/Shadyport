#include "FugaKeys.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"

namespace
{
    constexpr TCHAR Section[]=TEXT("Fuga.Keys");
    constexpr TCHAR LegacySection[]=TEXT("Fuga.MatchSettings");
    constexpr TCHAR LegacyPerspective[]=TEXT("PerspectiveKey");
    constexpr TCHAR LegacyPing[]=TEXT("PingMouseButton");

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
            {TEXT("Crouch"),TEXT("Agachar"),EKeys::LeftControl},
            {TEXT("Slide"),TEXT("Deslizar"),EKeys::LeftControl},
            {TEXT("Slow"),TEXT("Andar devagar"),EKeys::LeftAlt},
            {TEXT("Fire"),TEXT("Disparar"),EKeys::LeftMouseButton},
            {TEXT("Aim"),TEXT("Mirar"),EKeys::RightMouseButton},
            {TEXT("Reload"),TEXT("Recarregar"),EKeys::R},
            {TEXT("Swap"),TEXT("Alternar com Brasa"),EKeys::Q},
            {TEXT("Perspective"),TEXT("Alternar perspetiva"),EKeys::Z},
            {TEXT("Shoulder"),TEXT("Trocar de ombro"),EKeys::N},

            {TEXT("Use"),TEXT("Interagir"),EKeys::E},
            {TEXT("Inventory"),TEXT("Inventário pessoal"),EKeys::B},
            {TEXT("Car"),TEXT("Entrar ou sair do carro"),EKeys::F},
            {TEXT("Hatch"),TEXT("Mover tampa do carro"),EKeys::X},
            {TEXT("Drop"),TEXT("Largar a mala"),EKeys::G},
            {TEXT("Pass"),TEXT("Lançar a mala"),EKeys::V},
            {TEXT("Caldeira"),TEXT("Caldeira"),EKeys::U},
            {TEXT("Pendant"),TEXT("Pendente da arma"),EKeys::J},
            {TEXT("Ping"),TEXT("Ping"),EKeys::MiddleMouseButton},
            {TEXT("PingSecond"),TEXT("Ping · 2.ª tecla"),EKeys::Y},
            {TEXT("Map"),TEXT("Mapa"),EKeys::M},
            {TEXT("Scores"),TEXT("Classificações"),EKeys::Tab},
            {TEXT("Report"),TEXT("Denunciar"),EKeys::C},
            {TEXT("Guide"),TEXT("Guia"),EKeys::H},
            {TEXT("Menu"),TEXT("Abrir definições"),EKeys::Escape},

            {TEXT("Slot1"),TEXT("Hotbar 1"),EKeys::One},
            {TEXT("Slot2"),TEXT("Hotbar 2"),EKeys::Two},
            {TEXT("Slot3"),TEXT("Hotbar 3"),EKeys::Three},
            {TEXT("Slot4"),TEXT("Hotbar 4"),EKeys::Four},
            {TEXT("Slot5"),TEXT("Hotbar 5"),EKeys::Five},
            {TEXT("Slot6"),TEXT("Hotbar 6"),EKeys::Six},
            {TEXT("Slot7"),TEXT("Hotbar 7"),EKeys::Seven},
            {TEXT("Slot8"),TEXT("Hotbar 8"),EKeys::Eight},
            {TEXT("Slot9"),TEXT("Hotbar 9"),EKeys::Nine},
            {TEXT("Slot10"),TEXT("Hotbar 10"),EKeys::Zero},
            {TEXT("NextItem"),TEXT("Objeto seguinte"),EKeys::MouseScrollDown},
            {TEXT("PreviousItem"),TEXT("Objeto anterior"),EKeys::MouseScrollUp},
            {TEXT("CipherLeft"),TEXT("Cifra · esquerda"),EKeys::Left},
            {TEXT("CipherUp"),TEXT("Cifra · cima"),EKeys::Up},
            {TEXT("CipherRight"),TEXT("Cifra · direita"),EKeys::Right},

            {TEXT("Sound"),TEXT("Som de confirmação"),EKeys::Equals},
            {TEXT("SensitivityDown"),TEXT("Menos sensibilidade"),EKeys::F2},
            {TEXT("SensitivityUp"),TEXT("Mais sensibilidade"),EKeys::F3},
            {TEXT("FieldOfView"),TEXT("Campo de visão"),EKeys::F4},
            {TEXT("Practice"),TEXT("Treino · pausar bots"),EKeys::P},
            {TEXT("Garage"),TEXT("Voltar à garagem"),EKeys::T},
            {TEXT("Flight"),TEXT("Voo de administrador"),EKeys::L},
            {TEXT("Admin"),TEXT("Menu de administrador"),EKeys::K},
            {TEXT("YardCars"),TEXT("Pátio · carros"),EKeys::F2},
            {TEXT("YardShop"),TEXT("Pátio · equipamento"),EKeys::F3},
            {TEXT("Trial1"),TEXT("Treino · reiniciar"),EKeys::F5},
            {TEXT("Trial2"),TEXT("Treino · limpar"),EKeys::F6},
            {TEXT("Trial3"),TEXT("Treino · alvos e carros"),EKeys::F7},
            {TEXT("Trial4"),TEXT("Treino · eliminar bot"),EKeys::F8},
            {TEXT("Leave"),TEXT("Sair para a base"),EKeys::Home},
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

    bool MayShare(int32 A,int32 B)
    {
        static constexpr EFugaAction Pairs[][2]={
            {EFugaAction::Crouch,EFugaAction::Slide},
            {EFugaAction::SensitivityDown,EFugaAction::YardCars},
            {EFugaAction::SensitivityUp,EFugaAction::YardShop}
        };
        for (const auto& Pair : Pairs)
            if ((A==int32(Pair[0]) && B==int32(Pair[1])) || (A==int32(Pair[1]) && B==int32(Pair[0]))) return true;
        return false;
    }

    bool Clash(const FState& S,int32 A,int32 B)
    {
        return A!=B && S.Keys[A].IsValid() && S.Keys[A]==S.Keys[B] && !MayShare(A,B);
    }

    FString Displaced(EFugaAction Action)
    {
        return FugaKeys::Get(Action).IsValid() ?
            FString::Printf(TEXT("%s passou para %s."),FugaKeys::Label(Action),*FugaKeys::Name(Action)) :
            FString::Printf(TEXT("%s ficou sem tecla."),FugaKeys::Label(Action));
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
        // The ping button used to be a separate choice between the wheel and the side buttons.
        int32 PingChoice=0;
        if (GConfig->GetInt(LegacySection,LegacyPing,PingChoice,GGameUserSettingsIni) && (PingChoice==1 || PingChoice==2))
            S.Keys[int32(EFugaAction::Ping)]=PingChoice==1 ? EKeys::ThumbMouseButton : EKeys::ThumbMouseButton2;
        const int32 Inventory=int32(EFugaAction::Inventory);
        bool bSavedInventory=false,bSavedSlide=false;
        for (int32 I=0;I<Count;++I)
            if (GConfig->GetString(Section,Entry(EFugaAction(I)).Id,Stored,GGameUserSettingsIni))
            {
                const FKey Key{FName(*Stored)};
                const bool bUnbound=Stored==TEXT("None");
                if (bUnbound || Bindable(Key))
                {
                    S.Keys[I]=bUnbound ? FKey() : Key;
                    if (I==Inventory) bSavedInventory=true;
                    if (I==int32(EFugaAction::Slide)) bSavedSlide=true;
                }
            }
        // Profiles saved before the inventory action could use its new default for another action.
        if (!bSavedInventory)
            for (int32 I=0;I<Count;++I)
                if (I!=Inventory && S.Keys[I]==S.Keys[Inventory]) S.Keys[I]=Entry(EFugaAction(I)).Default;
        // Profiles saved before the split used the crouch key for both.
        if (!bSavedSlide) S.Keys[int32(EFugaAction::Slide)]=S.Keys[int32(EFugaAction::Crouch)];
        // A hand-edited file may repeat a key. The first action keeps it.
        for (int32 I=0;I<Count;++I)
            for (int32 J=0;J<I;++J)
                if (Clash(S,I,J))
                {
                    S.Keys[I]=Entry(EFugaAction(I)).Default;
                    for (int32 K=0;K<Count;++K)
                        if (Clash(S,I,K)) { S.Keys[I]=FKey(); break; }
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
    FKey Old=S.Keys[Index];
    for (int32 I=0;I<Count;++I)
        if (MayShare(I,Index) && S.Keys[I]==Old) Old=FKey();
    for (int32 I=0;I<Count;++I)
        if (I!=Index && S.Keys[I]==Key && !MayShare(I,Index))
        {
            S.Keys[I]=Old;
            if (Swapped && Result==EResult::Bound) *Swapped=EFugaAction(I);
            Result=EResult::Swapped;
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
    return !Key.IsValid() || Key==EKeys::AnyKey || Key.IsAnalog() || Key.IsGamepadKey() || Key.IsTouch() || Key.IsAxis1D() ||
        Key.IsAxis2D() || Key.IsAxis3D();
}

bool FugaKeys::Is(EFugaAction Action,const FKey& Key)
{
    const FKey Bound=Get(Action);
    if (!Bound.IsValid()) return Action==EFugaAction::Menu && Key==EKeys::Escape;
    return Bound==Key;
}

int32 FugaKeys::SlotOf(const FKey& Key)
{
    if (Key.IsValid())
        for (int32 I=0;I<SlotCount;++I)
            if (Get(Slot(I))==Key) return I;
    return INDEX_NONE;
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
        {EKeys::Escape,TEXT("Esc")},{EKeys::Enter,TEXT("Enter")},{EKeys::Tab,TEXT("Tab")},{EKeys::BackSpace,TEXT("Backspace")},
        {EKeys::Home,TEXT("Home")},
        {EKeys::Left,TEXT("Seta esq.")},{EKeys::Right,TEXT("Seta dir.")},{EKeys::Up,TEXT("Seta cima")},{EKeys::Down,TEXT("Seta baixo")},
        {EKeys::Zero,TEXT("0")},{EKeys::One,TEXT("1")},{EKeys::Two,TEXT("2")},{EKeys::Three,TEXT("3")},{EKeys::Four,TEXT("4")},
        {EKeys::Five,TEXT("5")},{EKeys::Six,TEXT("6")},{EKeys::Seven,TEXT("7")},{EKeys::Eight,TEXT("8")},{EKeys::Nine,TEXT("9")},
        {EKeys::MiddleMouseButton,TEXT("Roda")},{EKeys::MouseScrollUp,TEXT("Roda cima")},{EKeys::MouseScrollDown,TEXT("Roda baixo")},
        {EKeys::ThumbMouseButton,TEXT("Lateral 1")},{EKeys::ThumbMouseButton2,TEXT("Lateral 2")},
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
    const int32 Side=Key==EKeys::Right ? 1 : Key==EKeys::Left ? -1 : 0;
    const int32 Step=Key==EKeys::Down ? 1 : Key==EKeys::Up ? -1 : 0;
    // Each button below the list spans an equal share of the columns.
    const int32 Span=Extras>0 ? Columns/Extras : Columns;
    if (Row>=Count && Extras>0)
    {
        const int32 Extra=Row-Count;
        if (Side) Row=Count+(Extra+Extras+Side)%Extras;
        else if (Step) Row=Extra*Span*Rows+(Step>0 ? 0 : Rows-1);
        return;
    }
    const int32 Column=Row/Rows,Line=Row%Rows;
    if (Side) Row=(Column+Columns+Side)%Columns*Rows+Line;
    else if (Step && Line+Step>=0 && Line+Step<Rows) Row+=Step;
    else if (Step) Row=Extras>0 ? Count+FMath::Min(Column/Span,Extras-1) : Column*Rows+(Step>0 ? 0 : Rows-1);
}

void FugaKeys::FEditor::Begin()
{
    if (!IsAction()) return;
    bCapture=true;
    bWarning=false;
    Notice=FString(Label(Action()))+(Action()==EFugaAction::Menu ? TEXT("  ·  prime a nova tecla.") :
        TEXT("  ·  prime a nova tecla ou Esc para cancelar."));
}

bool FugaKeys::FEditor::Capture(const FKey& Key)
{
    if (!bCapture) return false;
    if (Key==EKeys::Escape && Action()!=EFugaAction::Menu)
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
        Notice=FString::Printf(TEXT("%s não é uma tecla nem um botão do rato. Escolhe outra ou prime Esc."),*Name(Key));
        return true;
    }
    bCapture=false;
    bWarning=false;
    Notice=Result==EResult::Swapped ?
        FString::Printf(TEXT("%s  ·  %s.   %s"),Label(Current),*Name(Key),*Displaced(Other)) :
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
        FString::Printf(TEXT("%s voltou a %s.   %s"),Label(Current),*Name(Current),*Displaced(Other)) :
        FString::Printf(TEXT("%s voltou a %s."),Label(Current),*Name(Current));
}

void FugaKeys::FEditor::ResetAll()
{
    bCapture=false;
    bWarning=false;
    Reset();
    Notice=TEXT("Todas as teclas voltaram às predefinições.");
}
