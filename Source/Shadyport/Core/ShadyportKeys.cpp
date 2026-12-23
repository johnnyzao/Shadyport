#include "ShadyportKeys.h"
#include "ShadyportSettings.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"

namespace
{
    constexpr TCHAR Section[]=TEXT("Shadyport.Keys");
    constexpr TCHAR LegacySection[]=TEXT("Shadyport.MatchSettings");
    constexpr TCHAR LegacyPing[]=TEXT("PingMouseButton");
    // Layout 2 moved the car from F to E. Saved maps without it still carry the old default.
    constexpr TCHAR LayoutName[]=TEXT("Layout");
    constexpr int32 Layout=2;

    struct FAction
    {
        const TCHAR* Id;
        const TCHAR* Label;
        FKey Default;
    };

    const FAction& Entry(EShadyportAction Action)
    {
        // Same order as EShadyportAction: the index is the action.
        static const FAction Actions[ShadyportKeys::Count]={
            {TEXT("Forward"),TEXT("Move forward"),EKeys::W},
            {TEXT("Backward"),TEXT("Move back"),EKeys::S},
            {TEXT("Left"),TEXT("Move left"),EKeys::A},
            {TEXT("Right"),TEXT("Move right"),EKeys::D},
            {TEXT("Jump"),TEXT("Jump · brake"),EKeys::SpaceBar},
            {TEXT("Run"),TEXT("Sprint"),EKeys::LeftShift},
            {TEXT("Crouch"),TEXT("Crouch"),EKeys::LeftControl},
            {TEXT("Slow"),TEXT("Walk"),EKeys::LeftAlt},
            {TEXT("Fire"),TEXT("Fire"),EKeys::LeftMouseButton},
            {TEXT("Aim"),TEXT("Aim"),EKeys::RightMouseButton},
            {TEXT("Reload"),TEXT("Reload"),EKeys::R},
            {TEXT("Swap"),TEXT("Swap pistol · change seat"),EKeys::Q},
            {TEXT("Shoulder"),TEXT("Switch shoulder"),EKeys::N},
            {TEXT("Pendant"),TEXT("Weapon charm"),EKeys::J},

            {TEXT("Use"),TEXT("Interact"),EKeys::E},
            {TEXT("Inventory"),TEXT("Personal inventory"),EKeys::B},
            {TEXT("Car"),TEXT("Enter or exit car"),EKeys::E},
            {TEXT("LookBack"),TEXT("Look back in vehicle"),EKeys::X},
            {TEXT("Drop"),TEXT("Drop the bag"),EKeys::G},
            {TEXT("Pass"),TEXT("Throw the bag"),EKeys::Z},
            {TEXT("Caldera"),TEXT("Caldera"),EKeys::U},
            {TEXT("Ping"),TEXT("Ping"),EKeys::MiddleMouseButton},
            {TEXT("PingSecond"),TEXT("Ping · 2nd key"),EKeys::Y},
            {TEXT("Map"),TEXT("Map"),EKeys::M},
            {TEXT("Scores"),TEXT("Scoreboard"),EKeys::Tab},
            {TEXT("Report"),TEXT("Report"),EKeys::C},
            {TEXT("Guide"),TEXT("Guide"),EKeys::H},
            {TEXT("Menu"),TEXT("Open settings"),EKeys::Escape},
            {TEXT("FastMove"),TEXT("Quick move"),EKeys::LeftControl},
            {TEXT("PushToTalk"),TEXT("Proximity voice (hold)"),EKeys::V},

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
            {TEXT("NextItem"),TEXT("Next item"),EKeys::MouseScrollDown},
            {TEXT("PreviousItem"),TEXT("Previous item"),EKeys::MouseScrollUp},
            {TEXT("CipherLeft"),TEXT("Cipher · left"),EKeys::Left},
            {TEXT("CipherUp"),TEXT("Cipher · up"),EKeys::Up},
            {TEXT("CipherRight"),TEXT("Cipher · right"),EKeys::Right},

            {TEXT("Sound"),TEXT("Confirmation sound"),EKeys::Equals},
            {TEXT("SensitivityDown"),TEXT("Lower sensitivity"),EKeys::F2},
            {TEXT("SensitivityUp"),TEXT("Raise sensitivity"),EKeys::F3},
            {TEXT("Practice"),TEXT("Practice · pause bots"),EKeys::P},
            {TEXT("Garage"),TEXT("Return to garage"),EKeys::T},
            {TEXT("Flight"),TEXT("Admin flight"),EKeys::L},
            {TEXT("Admin"),TEXT("Admin menu"),EKeys::K},
            {TEXT("TestZoneCars"),TEXT("TestZone · cars"),EKeys::F2},
            {TEXT("TestZoneShop"),TEXT("TestZone · equipment"),EKeys::F3},
            {TEXT("TestZoneRoom"),TEXT("TestZone · room"),EKeys::F4},
            {TEXT("Trial1"),TEXT("Practice · restart"),EKeys::F5},
            {TEXT("Trial2"),TEXT("Practice · clear"),EKeys::F6},
            {TEXT("Trial3"),TEXT("Practice · targets and cars"),EKeys::F7},
            {TEXT("Trial4"),TEXT("Practice · eliminate bot"),EKeys::F8},
            {TEXT("Leave"),TEXT("Leave to base"),EKeys::Home},
        };
        return Actions[FMath::Clamp(int32(Action),0,ShadyportKeys::Count-1)];
    }

    struct FState
    {
        FKey Keys[2*ShadyportKeys::Count];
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
        if (FParse::Param(CommandLine,TEXT("ShadyportKeys")) || FParse::Param(CommandLine,TEXT("ShadyportSettings"))) return true;
        TArray<FString> Tokens,Switches;
        FCommandLine::Parse(CommandLine,Tokens,Switches);
        for (const FString& Switch : Switches)
        {
            if (!Switch.StartsWith(TEXT("Shadyport"))) continue;
            for (const TCHAR* Marker : {TEXT("Test"),TEXT("Probe"),TEXT("Walkthrough"),TEXT("Capture"),TEXT("Reel")})
                if (Switch.Contains(Marker)) return false;
        }
#endif
        return true;
    }

    constexpr int32 KeyActionCount=ShadyportKeys::Count;
    constexpr int32 Fast=int32(EShadyportAction::FastMove);
    FString SlotId(int32 I)
    {
        return FString(Entry(EShadyportAction(I%KeyActionCount)).Id)+(I>=KeyActionCount ? TEXT("Alt") : TEXT(""));
    }

    // Bindings saved before this action had an English identifier still load.
    bool ReadSlot(int32 I,FString& Stored)
    {
        if (GConfig->GetString(Section,*SlotId(I),Stored,GGameUserSettingsIni)) return true;
        if (EShadyportAction(I%KeyActionCount)!=EShadyportAction::Caldera) return false;
        return GConfig->GetString(Section,I>=KeyActionCount ? TEXT("CaldeiraAlt") : TEXT("Caldeira"),Stored,GGameUserSettingsIni);
    }

    void Save()
    {
        if (!UseConfig()) return;
        for (int32 I=0;I<2*KeyActionCount;++I)
            GConfig->SetString(Section,*SlotId(I),*State().Keys[I].GetFName().ToString(),GGameUserSettingsIni);
        GConfig->SetInt(Section,LayoutName,Layout,GGameUserSettingsIni);
        ShadyportSettings::Commit();
    }

    bool Allowed(int32 I,const FKey& Key)
    {
        if (Key==FKey()) return true;
        if (I%KeyActionCount==int32(EShadyportAction::PushToTalk) && (Key==EKeys::Enter || Key==EKeys::Escape)) return false;
        if (I%KeyActionCount==Fast && (Key==EKeys::LeftMouseButton || Key==EKeys::RightMouseButton)) return false;
        return !ShadyportKeys::Reserved(Key);
    }

    bool Bindable(const FKey& Key)
    {
        return Key.IsValid() && !ShadyportKeys::Reserved(Key);
    }

    bool MayShare(int32 A,int32 B)
    {
        A%=ShadyportKeys::Count; B%=ShadyportKeys::Count;
        if ((A==Fast)!=(B==Fast)) return true;
        static constexpr EShadyportAction Pairs[][2]={
            {EShadyportAction::Use,EShadyportAction::Car},
            {EShadyportAction::SensitivityDown,EShadyportAction::TestZoneCars},
            {EShadyportAction::SensitivityUp,EShadyportAction::TestZoneShop}
        };
        for (const auto& Pair : Pairs)
            if ((A==int32(Pair[0]) && B==int32(Pair[1])) || (A==int32(Pair[1]) && B==int32(Pair[0]))) return true;
        return false;
    }

    bool Clash(const FState& S,int32 A,int32 B)
    {
        return A!=B && S.Keys[A].IsValid() && S.Keys[A]==S.Keys[B] && !MayShare(A,B);
    }

    FState& Ready()
    {
        FState& S=State();
        if (!S.bLoaded) ShadyportKeys::Load();
        return S;
    }
}

const TCHAR* ShadyportKeys::Label(EShadyportAction Action) { return Entry(Action).Label; }
FKey ShadyportKeys::Default(EShadyportAction Action) { return Entry(Action).Default; }
FKey ShadyportKeys::Get(EShadyportAction Action,bool Alt)
{
    return Ready().Keys[FMath::Clamp(int32(Action),0,Count-1)+(Alt ? Count : 0)];
}
bool ShadyportKeys::Down(const APlayerController* PC,EShadyportAction Action)
{
    for (bool Alt : {false,true})
        if (const FKey K=Get(Action,Alt); PC && K.IsValid() && PC->IsInputKeyDown(K)) return true;
    return false;
}
bool ShadyportKeys::Pressed(const APlayerController* PC,EShadyportAction Action)
{
    for (bool Alt : {false,true})
        if (const FKey K=Get(Action,Alt); PC && K.IsValid() && PC->WasInputKeyJustPressed(K)) return true;
    return false;
}
uint32 ShadyportKeys::Revision() { return Ready().Revision; }

void ShadyportKeys::Load()
{
    FState& S=State();
    S.bLoaded=true;
    for (int32 I=0;I<2*Count;++I) S.Keys[I]=I<Count ? Default(EShadyportAction(I)) : FKey();
    if (UseConfig())
    {
        FString Stored;
        // The ping button used to be a separate choice between the wheel and the side buttons.
        int32 PingChoice=0;
        if (GConfig->GetInt(LegacySection,LegacyPing,PingChoice,GGameUserSettingsIni) && (PingChoice==1 || PingChoice==2))
            S.Keys[int32(EShadyportAction::Ping)]=PingChoice==1 ? EKeys::ThumbMouseButton : EKeys::ThumbMouseButton2;
        const int32 Inventory=int32(EShadyportAction::Inventory);
        bool bSavedInventory=false,bSavedVoice=false,bSavedRoom=false;
        for (int32 I=0;I<2*Count;++I)
            if (ReadSlot(I,Stored))
            {
                const FKey Key{FName(*Stored)};
                const bool bUnbound=Stored==TEXT("None");
                if (bUnbound || (Bindable(Key) && Allowed(I,Key)))
                {
                    S.Keys[I]=bUnbound ? FKey() : Key;
                    if (I==Inventory) bSavedInventory=true;
                    if (I==int32(EShadyportAction::PushToTalk)) bSavedVoice=true;
                    if (I==int32(EShadyportAction::TestZoneRoom)) bSavedRoom=true;
                }
            }
        // Profiles saved before the inventory action could use its new default for another action.
        if (!bSavedInventory)
            for (int32 I=0;I<Count;++I)
                if (I!=Inventory && S.Keys[I]==S.Keys[Inventory]) S.Keys[I]=Entry(EShadyportAction(I)).Default;
        // Do not take a key already assigned in an older profile, including secondary bindings.
        const int32 Voice=int32(EShadyportAction::PushToTalk);
        const int32 Bag=int32(EShadyportAction::Pass);
        // Migrate the former defaults together without overwriting a custom Z binding.
        if (!bSavedVoice && S.Keys[Bag]==EKeys::V)
        {
            bool Free=true;
            for (int32 I=0;I<2*Count;++I)
                if (I!=Voice && S.Keys[I]==EKeys::Z) Free=false;
            if (Free) { S.Keys[Bag]=EKeys::Z; S.Keys[Voice]=EKeys::V; }
        }
        if (!bSavedVoice)
            for (int32 I=0;I<2*Count;++I)
                if (I!=Voice && S.Keys[I]==S.Keys[Voice]) { S.Keys[Voice]=FKey(); break; }
        const int32 Room=int32(EShadyportAction::TestZoneRoom);
        if (!bSavedRoom)
            for (int32 I=0;I<2*Count;++I)
                if (I!=Room && S.Keys[I]==S.Keys[Room]) { S.Keys[Room]=FKey(); break; }
        const int32 Car=int32(EShadyportAction::Car);
        int32 SavedLayout=0;
        GConfig->GetInt(Section,LayoutName,SavedLayout,GGameUserSettingsIni);
        if (SavedLayout<2 && S.Keys[Car]==EKeys::F)
        {
            // Keep F when the player gave E to an action that cannot share it.
            bool Free=true;
            for (int32 I=0;I<2*Count;++I)
                if (I!=Car && S.Keys[I]==EKeys::E && !MayShare(I,Car)) Free=false;
            if (Free) S.Keys[Car]=EKeys::E;
        }
        // A hand-edited file may repeat a key. The first action keeps it.
        for (int32 I=0;I<2*Count;++I)
            for (int32 J=0;J<I;++J)
                if (Clash(S,I,J))
                {
                    S.Keys[I]=I<Count ? Default(EShadyportAction(I)) : FKey();
                    for (int32 K=0;K<Count;++K)
                        if (Clash(S,I,K)) { S.Keys[I]=FKey(); break; }
                    break;
                }
    }
    ++S.Revision;
}

namespace
{
    ShadyportKeys::EResult AssignSlot(int32 Index,const FKey& Key,EShadyportAction* Swapped=nullptr)
    {
        using ShadyportKeys::EResult;
        FState& S=Ready();
        if (!Allowed(Index,Key)) return EResult::Reserved;
        if (S.Keys[Index]==Key) return EResult::Same;
        FKey Old=S.Keys[Index];
        S.Keys[Index]=Key;
        EResult Result=EResult::Bound;
        for (int32 I=0;I<2*ShadyportKeys::Count;++I)
        {
            if (!Clash(S,I,Index)) continue;
            S.Keys[I]=Old;
            for (int32 J=0;J<2*ShadyportKeys::Count;++J)
                if (Clash(S,I,J)) { S.Keys[I]=FKey(); break; }
            if (Swapped && Result==EResult::Bound) *Swapped=EShadyportAction(I%ShadyportKeys::Count);
            Result=EResult::Swapped;
        }
        ++S.Revision;
        Save();
        return Result;
    }
}

ShadyportKeys::EResult ShadyportKeys::Set(EShadyportAction Action,const FKey& Key,EShadyportAction* Swapped)
{
    if (!Bindable(Key)) return EResult::Reserved;
    return AssignSlot(int32(Action),Key,Swapped);
}

void ShadyportKeys::Reset()
{
    FState& S=Ready();
    for (int32 I=0;I<2*Count;++I) S.Keys[I]=I<Count ? Default(EShadyportAction(I)) : FKey();
    ++S.Revision;
    Save();
}

bool ShadyportKeys::IsDefault()
{
    const FState& S=Ready();
    for (int32 I=0;I<Count;++I)
        if (S.Keys[I+Count].IsValid() || S.Keys[I]!=Entry(EShadyportAction(I)).Default) return false;
    return true;
}

bool ShadyportKeys::Reserved(const FKey& Key)
{
    return !Key.IsValid() || Key==EKeys::AnyKey || Key.IsAnalog() || Key.IsGamepadKey() || Key.IsTouch() || Key.IsAxis1D() ||
        Key.IsAxis2D() || Key.IsAxis3D();
}

bool ShadyportKeys::Is(EShadyportAction Action,const FKey& Key)
{
    const FKey Bound=Get(Action);
    if (!Key.IsValid()) return false;
    if (Key==Get(Action,true)) return true;
    if (!Bound.IsValid()) return Action==EShadyportAction::Menu && Key==EKeys::Escape;
    return Bound==Key;
}

bool ShadyportKeys::CarSharesUse()
{
    return Is(EShadyportAction::Use,Get(EShadyportAction::Car)) || Is(EShadyportAction::Use,Get(EShadyportAction::Car,true));
}

int32 ShadyportKeys::SlotOf(const FKey& Key)
{
    if (Key.IsValid())
        for (int32 I=0;I<SlotCount;++I)
            if (Is(Slot(I),Key)) return I;
    return INDEX_NONE;
}

FString ShadyportKeys::Name(const FKey& Key)
{
    if (!Key.IsValid()) return TEXT("—");
    struct FName2 { FKey Key; const TCHAR* Name; };
    static const FName2 Names[]={
        {EKeys::SpaceBar,TEXT("Space")},
        {EKeys::LeftShift,TEXT("Shift")},{EKeys::RightShift,TEXT("Right Shift")},
        {EKeys::LeftControl,TEXT("Ctrl")},{EKeys::RightControl,TEXT("Right Ctrl")},
        {EKeys::LeftAlt,TEXT("Alt")},{EKeys::RightAlt,TEXT("Alt Gr")},
        {EKeys::Escape,TEXT("Esc")},{EKeys::Enter,TEXT("Enter")},{EKeys::Tab,TEXT("Tab")},{EKeys::BackSpace,TEXT("Backspace")},
        {EKeys::Home,TEXT("Home")},
        {EKeys::Left,TEXT("Left arrow")},{EKeys::Right,TEXT("Right arrow")},{EKeys::Up,TEXT("Up arrow")},{EKeys::Down,TEXT("Down arrow")},
        {EKeys::Zero,TEXT("0")},{EKeys::One,TEXT("1")},{EKeys::Two,TEXT("2")},{EKeys::Three,TEXT("3")},{EKeys::Four,TEXT("4")},
        {EKeys::Five,TEXT("5")},{EKeys::Six,TEXT("6")},{EKeys::Seven,TEXT("7")},{EKeys::Eight,TEXT("8")},{EKeys::Nine,TEXT("9")},
        {EKeys::MiddleMouseButton,TEXT("Wheel")},{EKeys::MouseScrollUp,TEXT("Wheel up")},{EKeys::MouseScrollDown,TEXT("Wheel down")},
        {EKeys::ThumbMouseButton,TEXT("Side 1")},{EKeys::ThumbMouseButton2,TEXT("Side 2")},
        {EKeys::LeftMouseButton,TEXT("Left button")},{EKeys::RightMouseButton,TEXT("Right button")},
        {EKeys::CapsLock,TEXT("Caps Lock")},{EKeys::Delete,TEXT("Delete")},{EKeys::Insert,TEXT("Insert")},
        {EKeys::End,TEXT("End")},{EKeys::PageUp,TEXT("Page Up")},{EKeys::PageDown,TEXT("Page Down")},
        {EKeys::Comma,TEXT(",")},{EKeys::Period,TEXT(".")},{EKeys::Slash,TEXT("/")},
        {EKeys::Semicolon,TEXT(";")},{EKeys::Apostrophe,TEXT("'")},{EKeys::LeftBracket,TEXT("[")},
        {EKeys::RightBracket,TEXT("]")},{EKeys::Backslash,TEXT("\\")},{EKeys::Hyphen,TEXT("-")},
        {EKeys::Equals,TEXT("=")}
    };
    for (const auto& Each : Names)
        if (Each.Key==Key) return Each.Name;
    return Key.GetDisplayName(false).ToString();
}

void ShadyportKeys::FEditor::Move(const FKey& Key,int32 Extras)
{
    const int32 Side=Key==EKeys::Right ? 1 : Key==EKeys::Left ? -1 : 0;
    const int32 Step=Key==EKeys::Down ? 1 : Key==EKeys::Up ? -1 : 0;
    if (Row>=Count)
    {
        if (Side && Extras) Row=Count+(Row-Count+Side+Extras)%Extras;
        else if (Step) Row=Step>0 ? (Row==Count ? 0 : Rows) : (Row==Count ? 3*Rows-1 : Count-1);
        return;
    }
    const int32 Last=Count-1;
    const bool Right=(Row/Rows)%2==1;
    if (Side)
    {
        if (bAlt==(Side>0)) Row=FMath::Min(Row+(Right ? -Rows : Rows),Last);
        bAlt=!bAlt;
    }
    else if (Step)
    {
        if (Step>0 && (Row%Rows==Rows-1 || Row==Last))
            Row=Row<Rows ? 2*Rows : Row<2*Rows ? 3*Rows : Extras ? Count+int32(Right) : Right ? Rows : 0;
        else if (Step<0 && Row%Rows==0)
            Row=Row==3*Rows ? 2*Rows-1 : Row==2*Rows ? Rows-1 : Extras ? Count+int32(Right) : Right ? Last : 3*Rows-1;
        else Row+=Step;
    }
}

void ShadyportKeys::FEditor::Begin()
{
    if (!IsAction()) return;
    bCapture=true;
    bConfirm=bWarning=false;
    Notice=FString::Printf(TEXT("%s · Press a key or use the mouse."),Label(Action()));
}

bool ShadyportKeys::FEditor::Capture(const FKey& Key)
{
    if (!bCapture) return false;
    if (Key==EKeys::Escape && (bConfirm || Action()!=EShadyportAction::Menu))
    {
        bCapture=bConfirm=bWarning=false;
        Notice=TEXT("Change canceled.");
        return true;
    }
    if (bConfirm && Key!=EKeys::Enter) return true;
    const FKey Value=bConfirm ? Pending : Key;
    const int32 Slot=Row+(bAlt ? Count : 0);
    const auto& S=Ready();
    int32 Other=INDEX_NONE;
    for (int32 I=0;I<2*Count;++I)
        if (I!=Slot && S.Keys[I]==Value && !MayShare(Slot,I)) { Other=I; break; }
    if (!bConfirm && Value.IsValid() && Allowed(Slot,Value) && Other!=INDEX_NONE)
    {
        Pending=Value;
        bConfirm=true;
        bWarning=false;
        Notice=FString::Printf(TEXT("%s is already bound to “%s”. %s"),*Name(Value),Label(EShadyportAction(Other%Count)),
            Get(Action(),bAlt).IsValid() ? TEXT("Swap the bindings?") : TEXT("Move the binding?"));
        return true;
    }
    bConfirm=false;
    if (AssignSlot(Slot,Value)==EResult::Reserved)
    {
        bWarning=true;
        Notice=TEXT("Reserved key. Choose another or press Esc.");
        return true;
    }
    bCapture=bWarning=false;
    Notice=FString::Printf(TEXT("%s · %s"),Label(Action()),*Name(Value));
    return true;
}

void ShadyportKeys::FEditor::Clear()
{
    if (!IsAction()) return;
    bConfirm=bCapture=bWarning=false;
    Notice=AssignSlot(Row+(bAlt ? Count : 0),FKey())==EResult::Reserved ?
        TEXT("The primary binding is fixed.") : TEXT("Binding removed.");
}

void ShadyportKeys::FEditor::ResetRow()
{
    if (bAlt) { Clear(); return; }
    Begin();
    if (bCapture) Capture(Default(Action()));
}

void ShadyportKeys::FEditor::ResetAll()
{
    bConfirm=bCapture=bWarning=false;
    Reset();
    Notice=TEXT("All keys restored to defaults.");
}
