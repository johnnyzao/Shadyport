#include "ShadyportSettingsPanel.h"
#include "ShadyportDisplay.h"
#include "ShadyportFonts.h"
#include "ShadyportSettingsBoard.h"
#include "ShadyportSfx.h"
#include "ShadyportText.h"
#include "Framework/Application/SlateApplication.h"
#include "Sound/SoundWave.h"

namespace ShadyportSettingsPanel
{
    using namespace ShadyportSettingsPlane;
    using ShadyportSettingsBoard::FPen;
    using ShadyportType::EFace;

    namespace
    {
        struct FSection
        {
            const TCHAR* Name;
            int32 Rows[9]={-1,-1,-1,-1,-1,-1,-1,-1,-1};
        };
        constexpr FSection Sections[]={
            {TEXT("General"),{3,4,34,35,46,-1,-1,-1,-1}},
            {TEXT("Graphics"),{12,13,14,15,16,-1,-1,-1,-1}},
            {TEXT("Controls"),{1,50,45,4,34,-1,-1,-1,-1}},
            {TEXT("Audio"),{0,48,5,6,7,8,9,10,3}},
            {TEXT("Keys"),{-1,-1,-1,-1,-1,-1,-1,-1,-1}},
            {TEXT("Crosshair"),{-1,-1,-1,-1,-1,-1,-1,-1,-1}}
        };
        constexpr FSection Video[]={
            Sections[int32(EPage::Graphics)],
            {TEXT("Quality"),{18,19,20,21,22,23,24,25,-1}},
            {TEXT("Image"),{28,27,33,29,26,30,31,32,-1}},
            {TEXT("HUD and camera"),{17,11,49,47,-1,-1,-1,-1,-1}}
        };
        // Settings → General also holds the nametags and the guild emblem.
        constexpr FSection Match[]={
            Sections[int32(EPage::General)],
            {TEXT("Nametags"),{36,37,38,39,-1,-1,-1,-1,-1}},
            {TEXT("Guild emblem"),{40,41,42,43,44,-1,-1,-1,-1}}
        };
        constexpr FSection AudioGroups[]={
            Sections[int32(EPage::Audio)],
            {TEXT("Accessibility"),{51,-1,-1,-1,-1,-1,-1,-1,-1}}
        };
        TConstArrayView<FSection> Groups(EPage Page)
        {
            if (Page==EPage::Audio) return AudioGroups;
            if (Page==EPage::Graphics) return Video;
            if (Page==EPage::General) return Match;
            return {};
        }
        // In the match the sheet of the crosshair does not fit beside its rows.
        constexpr const TCHAR* Sight[]={TEXT("Shape"),TEXT("Presets and code")};
        constexpr FKeyPart Parts[KeyParts]={{TEXT("ON FOOT AND WEAPONS"),0,15},{TEXT("BAG, CAR AND MATCH"),15,30},
            {TEXT("HOTBAR AND CIPHER"),30,45},{TEXT("TUNING AND PRACTICE"),45,ShadyportKeys::Count}};
        static_assert(Parts[KeyParts-1].Last==ShadyportKeys::Count);
        int32 PartOf(int32 Action) { for (int32 I=0;I<KeyParts;++I) if (Action<Parts[I].Last) return I; return KeyParts-1; }

        // The approved balance of the page, at the level of the other menu sounds.
        constexpr float Gain=.55f;
        EPage LastPage=EPage::General;
        uint8 LastGroup=0;

        const TCHAR* InfoText(EShadyportSetting Setting)
        {
            switch (Setting)
            {
            case EShadyportSetting::VisualSoundEffects:
                return TEXT("Show where nearby sounds come from: around the crosshair, under the compass or as loose icons.");
            case EShadyportSetting::Confirmation:
                return TEXT("Plays a short audio cue when a shot hits or confirms an elimination.");
            case EShadyportSetting::AimBehavior:
                return TEXT("Hold keeps aiming while the button is pressed. Toggle switches aim on and off with each press.");
            case EShadyportSetting::AutoReload:
                return TEXT("Starts reloading automatically when you try to fire with an empty magazine.");
            case EShadyportSetting::NametagNames:
                return TEXT("Shows the player's name and guild tag when you aim at them. Without aim, only a dot is shown.");
            case EShadyportSetting::ColorVision:
                return TEXT("Adjusts friend and enemy palettes for colour blindness, turns the enemy dot into a triangle and the friend dot into a ring.");
            case EShadyportSetting::Guild:
                return TEXT("Chooses the guild tag and emblem shown on your nametag. Press Enter here to paste a shared CLA1 code.");
            case EShadyportSetting::Borderless:
                return TEXT("Fills the screen in a borderless window, making Alt-Tab faster than exclusive fullscreen.");
            case EShadyportSetting::VSync:
                return TEXT("Syncs frames to your monitor refresh rate to prevent screen tearing, at the cost of slight input latency.");
            case EShadyportSetting::FrameCap:
                return TEXT("Caps frame rate to steady frame pacing and reduce GPU heat and noise. Unlimited runs freely.");
            case EShadyportSetting::RenderScale:
                return TEXT("Changes the internal 3D resolution without blurring menus or the HUD. Lower values improve FPS.");
            case EShadyportSetting::Texture:
                return TEXT("Detail of world and character surfaces. Higher levels use more video memory (VRAM) with little FPS cost.");
            case EShadyportSetting::Shadow:
                return TEXT("Controls shadow sharpness and draw distance. Lowering it is one of the best ways to gain FPS.");
            case EShadyportSetting::ViewDistance:
                return TEXT("Sets how far objects and world details remain visible before simplifying or disappearing.");
            case EShadyportSetting::Shading:
                return TEXT("Controls global illumination and surface shading detail. Has a major impact on GPU performance.");
            case EShadyportSetting::Method:
                return TEXT("Smooths jagged edges. FXAA is lightest, TAA is smoother, and TSR reconstructs more detail at a higher GPU cost.");
            case EShadyportSetting::AntiAliasing:
                return TEXT("Adjusts the precision and temporal stability of the chosen anti-aliasing method.");
            case EShadyportSetting::Anisotropy:
                return TEXT("Keeps textures sharp when viewed at shallow angles, like roads and walls, with minimal performance cost.");
            case EShadyportSetting::Sharpness:
                return TEXT("Enhances edges and fine detail after anti-aliasing. High values can create halos around outlines.");
            case EShadyportSetting::PostProcessing:
                return TEXT("Controls final image effects such as ambient occlusion, auto-exposure, and colour grading.");
            case EShadyportSetting::Blur:
                return TEXT("Blurs the image during fast camera turns. Turning it off improves clarity in combat.");
            case EShadyportSetting::Bloom:
                return TEXT("Adds a soft glow around bright lights and intense reflections.");
            case EShadyportSetting::Dof:
                return TEXT("Blurs areas outside the camera's focal plane for a cinematic look.");
            case EShadyportSetting::HudScale:
                return TEXT("Scales on-screen match elements such as health, ammo, and alerts without affecting menus.");
            case EShadyportSetting::Statistics:
                return TEXT("Shows FPS in the top right corner. Detailed adds the 1% low, CPU and GPU times and, online, ping and packet loss.");
            case EShadyportSetting::Shoulder:
                return TEXT("Sets your default over-the-shoulder camera side. You can still swap sides mid-match with the switch shoulder key.");
            case EShadyportSetting::DrivingCrosshair:
                return TEXT("Keeps your crosshair on screen while you drive a car or motorcycle.");
            case EShadyportSetting::AdsSensitivity:
                return TEXT("Mouse multiplier when aiming over the shoulder. Sniper scopes use Scope sensitivity instead.");
            case EShadyportSetting::ScopeSensitivity:
                return TEXT("Mouse multiplier when looking through a sniper scope. At 1.00, aim slows down in proportion to the zoom.");
            default:
                return nullptr;
            }
        }

        static_assert(UE_ARRAY_COUNT(Sections)==int32(EPage::Count));
        static_assert(General[11]==EShadyportSetting::Shoulder && General[12]==EShadyportSetting::Resolution && General[13]==EShadyportSetting::Borderless);
        static_assert(General[34]==EShadyportSetting::AutoReload && General[35]==EShadyportSetting::Language);
        static_assert(General[36]==EShadyportSetting::NametagNames && General[40]==EShadyportSetting::Guild && General[44]==EShadyportSetting::GuildColor);
        static_assert(General[45]==EShadyportSetting::ScopeSensitivity && General[47]==EShadyportSetting::Statistics && General[48]==EShadyportSetting::Music);
        static_assert(General[49]==EShadyportSetting::DrivingCrosshair && General[50]==EShadyportSetting::AdsSensitivity);
        static_assert(General[51]==EShadyportSetting::VisualSoundEffects);

        EResult Result(ShadyportCrosshairPage::EAnswer Answer)
        {
            using ShadyportCrosshairPage::EAnswer;
            switch (Answer)
            {
            case EAnswer::Moved: return EResult::Moved;
            case EAnswer::Changed: return EResult::Changed;
            case EAnswer::Slid: return EResult::Slid;
            default: return EResult::None;
            }
        }
        FString Say(const FString& Text) { return ShadyportText::Show(Text); }

        FControl Control(int32 Id,const ShadyportSettings::FValues& Prefs)
        {
            const EShadyportSetting S=General[Id];
            FControl C;
            C.Id=Id;
            C.Name=Say(ShadyportSettings::FValues::Label(S));
            C.Value=Say(Prefs.Text(S));
            int32 Last=0;
            if (ShadyportSettings::FValues::IsRange(S))
            {
                C.Kind=EControl::Fader;
                C.At=Prefs.Fraction(S);
                C.Marks=11;
                C.bFirst=Prefs.AtLimit(S,-1);
                C.bLast=Prefs.AtLimit(S,1);
            }
            else if (Prefs.Range(S,C.Index,Last))
            {
                // Short lists turn a knob. Longer ones and quantities slide.
                C.Kind=S==EShadyportSetting::Resolution || (Last<6 && S!=EShadyportSetting::Blur) ? EControl::Knob : EControl::Fader;
                C.At=FMath::Clamp(float(C.Index)/FMath::Max(1,Last),0.f,1.f);
                C.Marks=Last<13 ? Last+1 : 11;
                C.bFirst=C.Index==0;
                C.bLast=C.Index==Last;
            }
            else C.At=Prefs.Enabled(S) ? 1.f : 0.f;
            return C;
        }
    }

    const TCHAR* SectionName(EPage Page) { return Sections[int32(Page)].Name; }
    const FKeyPart& KeyPart(int32 Part) { return Parts[FMath::Clamp(Part,0,KeyParts-1)]; }

    int32 FPanel::GroupCount() const { return OnCrosshair() && InMatch() ? UE_ARRAY_COUNT(Sight) : Groups(Page).Num(); }

    FString FPanel::GroupName(int32 Group) const
    {
        return ShadyportType::Upper(Say(OnCrosshair() ? Sight[Group] : Group ? Groups(Page)[Group].Name :
            Page==EPage::Graphics ? TEXT("Display") : Page==EPage::Audio ? TEXT("Sound") : TEXT("General")));
    }

    FBox2D FPanel::GroupArea(int32 Group) const
    {
        const auto Wide=[this](int32 I) { return FMath::Max(70.f,30.f+13.f*GroupName(I).Len()); };
        float X=586;
        for (int32 I=0;I<Group;++I) X+=Wide(I)+12;
        return Box(X,129,Wide(Group),42);
    }

    int32 FPanel::Setting(int32 Index) const
    {
        const auto List=Groups(Page);
        const FSection& Section=VideoGroup<List.Num() ? List[VideoGroup] : Sections[int32(Page)];
        return Index>=0 && Index<UE_ARRAY_COUNT(Section.Rows) ? Section.Rows[Index] : INDEX_NONE;
    }

    int32 FPanel::Count() const
    {
        int32 N=0;
        while (Setting(N)!=INDEX_NONE) ++N;
        return N;
    }

    TArray<FControl> FPanel::Controls(const ShadyportSettings::FValues& Prefs) const
    {
        if (OnCrosshair()) return Crosshair.Controls();
        TArray<FControl> List;
        for (int32 I=0;I<Count();++I) List.Add(Control(Setting(I),Prefs));
        return List;
    }

    bool FPanel::Selected(int32 Index,const FControl& C) const
    {
        return !bQuit && (OnCrosshair() ? Crosshair.Focus==C.Id : Row==Index);
    }

    float FPanel::RowStep() const { return OnCrosshair() ? Crosshair.RowStep() : Page==EPage::Audio ? 75.f : 78.f; }
    float FPanel::RowY(int32 Index) const { return (OnCrosshair() ? Crosshair.RowTop() : GroupCount()>1 ? 226.f : 172.f)+RowStep()*Index; }

    const TCHAR* FPanel::Note() const
    {
        const int32 Id=OnKeys() || OnCrosshair() ? INDEX_NONE : Setting(Row);
        return Id!=INDEX_NONE ? InfoText(General[Id]) : nullptr;
    }

    // ---- The sheet of the keys

    FBox2D FPanel::KeySheet() const { return InMatch() ? Box(496,131,806,850) : Box(503,131,1218,850); }
    float FPanel::KeyColumnWide() const { return (float(KeySheet().GetSize().X)-70-35*(KeyColumns()-1))/KeyColumns(); }

    FVector2D FPanel::KeyAt(int32 Action) const
    {
        const int32 Part=PartOf(Action);
        const FBox2D Sheet=KeySheet();
        return Sheet.Min+FVector2D(35+(Part%KeyColumns())*(KeyColumnWide()+35),52+35+45.5*(Action-Parts[Part].First)+22);
    }

    FBox2D FPanel::KeyArea(int32 Action,bool bAlt) const
    {
        const FVector2D At=KeyAt(Action);
        return Box(At.X+KeyColumnWide()-(bAlt ? 123 : 253),At.Y-17,123,34);
    }

    FBox2D FPanel::RestoreArea() const
    {
        const FBox2D Sheet=KeySheet();
        const float W=FPen::Width(EFace::Label,20,Say(TEXT("Restore defaults")))+29;
        return Box(Sheet.Max.X-42-W,Sheet.Max.Y-56,W,37);
    }

    FBox2D FPanel::FlipArea() const { return Box(KeySheet().Min.X+(InMatch() ? 250 : 290),140,InMatch() ? 330 : 600,28); }

    FFooter FPanel::Footer() const
    {
        FFooter F;
        const auto Add=[&F](const TCHAR* Name,const TCHAR* Text,FKey Does) { F.Prompts.Add({Name,Say(Text),Does}); };
        const bool bAsks=Keys.bConfirm || bResetPrompt;
        if (bResetPrompt) F.Line=Say(TEXT("Reset all keys and remove the secondary bindings?"));
        else if (!Keys.Notice.IsEmpty()) F.Line=Say(Keys.Notice);
        else if (Keys.IsAction()) F.Line=ShadyportType::Upper(Say(ShadyportKeys::Label(Keys.Action())));
        if (bAsks) { Add(TEXT("Enter"),TEXT("Confirm"),EKeys::Enter); Add(TEXT("Esc"),TEXT("Cancel"),EKeys::Escape); }
        else if (Keys.bCapture) { if (Keys.Action()!=EShadyportAction::Menu) Add(TEXT("Esc"),TEXT("Cancel"),EKeys::Escape); }
        else if (!Keys.IsAction()) Add(TEXT("Enter"),TEXT("Restore defaults"),EKeys::Enter);
        else if (Keys.Notice.IsEmpty())
        {
            Add(TEXT("Enter"),TEXT("Edit"),EKeys::Enter);
            Add(TEXT("Delete"),TEXT("Remove"),EKeys::Delete);
            Add(TEXT("Backspace"),TEXT("Reset"),EKeys::BackSpace);
        }
        // The question stays above its keys where the sheet is narrow.
        const bool bTwo=bAsks && InMatch();
        const auto Wide=[](const FString& Text) { return Text.IsEmpty() ? 0.f : FPen::Width(EFace::Label,19.5f,Text); };
        float Line=Wide(F.Line),All=0;
        for (const FPrompt& P : F.Prompts) All+=13+14+Wide(P.Key)+6+Wide(P.Text);
        const float Total=bTwo ? FMath::Max(Line,All) : Line+All,Room=float(RestoreArea().Min.X-KeySheet().Min.X)-42-24;
        const float K=FMath::Min(1.f,Room/FMath::Max(1.f,Total));
        F.Px*=K;
        F.At=KeySheet().Min+FVector2D(42,850-37-(bTwo ? 28 : 0));
        float X=float(F.At.X)+(bTwo ? -13*K : Line*K);
        for (FPrompt& P : F.Prompts)
        {
            const float W=(14+Wide(P.Key)+6+Wide(P.Text))*K;
            P.Area=Box(X+13*K,KeySheet().Min.Y+850-37-14,W,28);
            X+=W+13*K;
        }
        return F;
    }

    EResult FPanel::MoveKey(int32 Across,int32 Along)
    {
        Keys.Notice.Reset();
        Keys.bWarning=false;
        const int32 Columns=KeyColumns();
        int32& At=Keys.Row;
        if (!Keys.IsAction())
        {
            if (!Along) return EResult::None;
            At=Along>0 ? 0 : ShadyportKeys::Count-1;
        }
        else
        {
            const int32 Part=PartOf(At),Line=At-Parts[Part].First;
            if (Across)
            {
                if (Keys.bAlt==(Across>0))
                {
                    const FKeyPart& Beside=Parts[Columns==1 ? Part : Part%2 ? Part-1 : Part+1];
                    At=FMath::Min(Beside.First+Line,Beside.Last-1);
                }
                Keys.bAlt=!Keys.bAlt;
            }
            else if (Along>0 && At==Parts[Part].Last-1) At=Part+Columns<KeyParts ? Parts[Part+Columns].First : ShadyportKeys::Count;
            else if (Along<0 && !Line) At=Part>=Columns ? Parts[Part-Columns].Last-1 : ShadyportKeys::Count;
            else At+=Along;
        }
        if (Keys.IsAction()) KeyPage=PartOf(At)/Columns;
        return EResult::Moved;
    }

    EResult FPanel::FlipKeys(int32 Direction)
    {
        KeyPage=(KeyPage+Direction+KeyPages())%KeyPages();
        if (Keys.IsAction()) { Keys.Row=Parts[KeyPage*KeyColumns()].First; Keys.bAlt=false; }
        Keys.Notice.Reset();
        Keys.bWarning=false;
        return EResult::Moved;
    }

    // ---- State

    EResult FPanel::Release()
    {
        if (Crosshair.Release()) return EResult::Changed;
        if (DragRow==INDEX_NONE) return EResult::None;
        DragRow=INDEX_NONE;
        ShadyportSettings::Save();
        return EResult::Changed;
    }

    void FPanel::SetGroup(int32 Group)
    {
        Release();
        Crosshair.Dismiss();
        VideoGroup=uint8(Group);
        Row=0;
        bQuit=false;
        LastGroup=VideoGroup;
        if (OnCrosshair()) Crosshair.SetGroup(Group);
    }

    void FPanel::Select(EPage InPage)
    {
        GroupOf[int32(Page)]=VideoGroup;
        RowOf[int32(Page)]=uint8(Row);
        Keys.bCapture=Keys.bConfirm=Keys.bWarning=bResetPrompt=false;
        Keys.Notice.Reset();
        Crosshair.Notice.Reset();
        Page=LastPage=InPage;
        SetGroup(GroupOf[int32(Page)]);
        Row=RowOf[int32(Page)];
    }

    void FPanel::Open(EContext InContext)
    {
        Release();
        *this=FPanel();
        Context=InContext;
        Page=LastPage;
        Keys.Open();
        Crosshair.Open(InMatch());
        SetGroup(LastGroup<GroupCount() ? LastGroup : 0);
        Heard={Page,VideoGroup,KeyPage,false};
    }

    bool FPanel::Jump(int32 Id,int32 Target,const ShadyportSettings::FValues& Prefs,FStep Step)
    {
        // The window changes once, straight to the chosen size.
        if (General[Id]==EShadyportSetting::Resolution) return ShadyportDisplay::SetResolution(Target);
        bool bChanged=false;
        for (int32 Guard=0;Guard<16;++Guard)
        {
            int32 Index=INDEX_NONE,Last=0;
            if (!Prefs.Range(General[Id],Index,Last) || Index==Target || !Step(Id,Target>Index ? 1 : -1)) break;
            bChanged=true;
            if (Last==1) break;
        }
        return bChanged;
    }

    EResult FPanel::Nudge(int32 Id,int32 Direction,const ShadyportSettings::FValues& Prefs,FStep Step)
    {
        const FControl C=Control(Id,Prefs);
        if (C.Kind!=EControl::Switch && (Direction<0 ? C.bFirst : C.bLast)) return EResult::None;
        return Step(Id,Direction) ? EResult::Changed : EResult::None;
    }

    EResult FPanel::Input(const FKey& Key,bool bRepeat,const ShadyportSettings::FValues& Prefs,FStep Step)
    {
        Release();
        if (bLeaving) return EResult::None;
        if (bResetPrompt)
        {
            if (bRepeat || (Key!=EKeys::Escape && Key!=EKeys::Enter)) return EResult::None;
            bResetPrompt=false;
            if (Key==EKeys::Escape) return EResult::Changed;
            Keys.ResetAll();
            return EResult::Changed;
        }
        if (Keys.bCapture)
        {
            if (bRepeat) return EResult::None;
            Keys.Capture(Key);
            return EResult::Changed;
        }
        const int32 Along=Key==EKeys::Down ? 1 : Key==EKeys::Up ? -1 : 0,Across=Key==EKeys::Right ? 1 : Key==EKeys::Left ? -1 : 0;
        const bool bConfirm=Key==EKeys::Enter || Key==EKeys::SpaceBar;
        if (bRepeat && !Along && !Across) return EResult::None;
        if (Key==EKeys::Escape) return OnCrosshair() && Crosshair.Dismiss() ? EResult::Moved : EResult::Back;
        const int32 Turn=Key==EKeys::PageDown ? 1 : Key==EKeys::PageUp ? -1 : 0;
        if (Turn && OnKeys()) return FlipKeys(Turn);
        if (Turn && GroupCount()>1)
        {
            SetGroup((VideoGroup+GroupCount()+Turn)%GroupCount());
            return EResult::Moved;
        }
        if (Key==EKeys::Tab)
        {
            const bool bBack=FSlateApplication::IsInitialized() && FSlateApplication::Get().GetModifierKeys().IsShiftDown();
            Select(EPage((int32(Page)+(bBack ? int32(EPage::Count)-1 : 1))%int32(EPage::Count)));
            return EResult::Moved;
        }
        const int32 Wheel=Key==EKeys::MouseScrollDown ? 1 : Key==EKeys::MouseScrollUp ? -1 : 0;
        if (Wheel)
        {
            // One turn of the wheel is one page, however many notches it sends.
            const double Now=FPlatformTime::Seconds();
            if (!OnKeys() || Now-Flipped<.18) return EResult::None;
            Flipped=Now;
            return FlipKeys(Wheel);
        }
        if (bQuit)
        {
            if (bConfirm) { bLeaving=true; return EResult::ExitToMenu; }
            if (!Along) return EResult::None;
            bQuit=false;
            if (OnKeys())
            {
                Keys.Row=Along>0 ? 0 : ShadyportKeys::Count;
                if (Along>0) KeyPage=0;
            }
            else if (OnCrosshair()) Crosshair.Enter(Along>0);
            else Row=Along>0 ? 0 : Count()-1;
            return EResult::Moved;
        }
        if (OnCrosshair())
        {
            if (InMatch() && Along && Crosshair.AtEdge(Along)) { bQuit=true; return EResult::Moved; }
            return Result(Crosshair.Input(Key,bRepeat));
        }
        if (OnKeys())
        {
            if (InMatch() && Along>0 && !Keys.IsAction()) { bQuit=true; return EResult::Moved; }
            if (Along || Across) return MoveKey(Across,Along);
            if (bConfirm)
            {
                if (Keys.IsAction()) Keys.Begin();
                else if (ShadyportKeys::IsDefault()) Keys.Notice=TEXT("All keys restored to defaults.");
                else bResetPrompt=true;
                return EResult::Changed;
            }
            if ((Key!=EKeys::BackSpace && Key!=EKeys::Delete) || !Keys.IsAction()) return EResult::None;
            if (Key==EKeys::Delete) Keys.Clear();
            else Keys.ResetRow();
            return EResult::Changed;
        }
        if (Along)
        {
            const int32 Next=Row+Along;
            if (InMatch() && (Next<0 || Next>=Count())) bQuit=true;
            else Row=(Next+Count())%Count();
            return EResult::Moved;
        }
        const int32 Id=Setting(Row);
        if (Id==INDEX_NONE) return EResult::None;
        const FControl C=Control(Id,Prefs);
        if (Across) return bRepeat && C.Kind==EControl::Switch ? EResult::None : Nudge(Id,Across,Prefs,Step);
        if (!bConfirm) return EResult::None;
        // Enter on Guild pastes a CLA1 code shared by another player.
        if (General[Id]==EShadyportSetting::Guild) return Step(Id,0) ? EResult::Changed : EResult::Moved;
        if (C.Kind==EControl::Switch || C.Marks==2) return Nudge(Id,C.bLast ? -1 : 1,Prefs,Step);
        return EResult::None;
    }

    EResult FPanel::Point(FVector2D P,bool bClick,const ShadyportSettings::FValues& Prefs,FStep Step,FSlide Slide)
    {
        const auto Follow=[&]
        {
            int32 Index=INDEX_NONE,Last=0;
            const bool bList=Prefs.Range(General[DragRow],Index,Last);
            return (bList ? Jump(DragRow,FMath::RoundToInt32(Along(P)*Last),Prefs,Step) : Slide(DragRow,Along(P))) ? EResult::Slid : EResult::None;
        };
        if (bLeaving) return EResult::None;
        if (DragRow!=INDEX_NONE)
        {
            if (!bClick) return Follow();
            Release();
        }
        if (OnCrosshair() && Crosshair.Drag!=INDEX_NONE) return Result(Crosshair.Point(P,bClick));
        const auto Press=[&](const FKey& Key) { return Input(Key,false,Prefs,Step); };
        if (OnKeys() && (Keys.bCapture || bResetPrompt))
        {
            if (bClick) for (const FPrompt& One : Footer().Prompts) if (One.Area.IsInside(P)) return Press(One.Does);
            return EResult::None;
        }
        if (bClick)
        {
            for (int32 I=0;I<int32(EPage::Count);++I)
                if (SectionArea(EPage(I)).IsInside(P))
                {
                    if (Page==EPage(I)) return EResult::None;
                    Select(EPage(I));
                    return EResult::Moved;
                }
            if (Middle(BreakerX,150,60,32).IsInside(P)) return Press(EKeys::Tab);
            if (const int32 N=GroupCount();N>1)
            {
                for (int32 I=0;I<N;++I)
                    if (GroupArea(I).IsInside(P))
                    {
                        if (VideoGroup==I) return EResult::None;
                        SetGroup(I);
                        return EResult::Moved;
                    }
                if (Middle(538,150,74,32).IsInside(P)) return Press(EKeys::PageUp);
                if (Middle(GroupArea(N-1).Max.X+44,150,74,32).IsInside(P)) return Press(EKeys::PageDown);
            }
        }
        if (InMatch() && QuitArea().IsInside(P))
        {
            const bool bMoved=!bQuit;
            bQuit=true;
            if (bClick) { bLeaving=true; return EResult::ExitToMenu; }
            return bMoved ? EResult::Moved : EResult::None;
        }
        if (OnCrosshair())
        {
            const EResult Answer=Result(Crosshair.Point(P,bClick));
            if (Answer!=EResult::None) bQuit=false;
            return Answer;
        }
        if (OnKeys())
        {
            if (bClick && FlipArea().IsInside(P)) return FlipKeys(1);
            if (bClick) for (const FPrompt& One : Footer().Prompts) if (One.Area.IsInside(P)) return Press(One.Does);
            int32 At=INDEX_NONE;
            bool bAlt=false;
            if (RestoreArea().IsInside(P)) At=ShadyportKeys::Count;
            for (int32 I=Parts[KeyPage*KeyColumns()].First;I<Parts[(KeyPage+1)*KeyColumns()-1].Last;++I)
                for (const bool bSecond : {false,true})
                    if (KeyArea(I,bSecond).ExpandBy(3).IsInside(P)) { At=I; bAlt=bSecond; }
            if (At==INDEX_NONE) return EResult::None;
            const bool bMoved=Keys.Row!=At || Keys.bAlt!=bAlt || bQuit;
            if (bMoved) { Keys.Notice.Reset(); Keys.bWarning=false; }
            Keys.Row=At;
            Keys.bAlt=bAlt;
            bQuit=false;
            return bClick ? Press(EKeys::Enter) : bMoved ? EResult::Moved : EResult::None;
        }
        for (int32 I=0;I<Count();++I)
        {
            if (!RowArea(RowY(I)).IsInside(P)) continue;
            const EResult Moved=Row!=I || bQuit ? EResult::Moved : EResult::None;
            Row=I;
            bQuit=false;
            if (!bClick) return Moved;
            const int32 Id=Setting(I);
            const FControl C=Control(Id,Prefs);
            switch (Touch(C,P,RowY(I)))
            {
            case ETouch::Toggle: return Step(Id,1) ? EResult::Changed : Moved;
            case ETouch::Less: return Nudge(Id,-1,Prefs,Step);
            case ETouch::More: return Nudge(Id,1,Prefs,Step);
            case ETouch::Turn: return Jump(Id,FMath::RoundToInt32(Turned(P,RowY(I))*(C.Marks-1)),Prefs,Step) ? EResult::Changed : Moved;
            case ETouch::Drag: DragRow=Id; Follow(); return EResult::Slid;
            default: return General[Id]==EShadyportSetting::Guild && Step(Id,0) ? EResult::Changed : Moved;
            }
        }
        return EResult::None;
    }

    // ---- Sounds

    void Play(const UObject* Owner,const TCHAR* Name,float Volume,int32 Takes)
    {
        // The takes follow each other, so the same one never repeats.
        static int32 Turn=0;
        const FString Wave=TEXT("Cave_Panel")+FString(Name)+(Takes>1 ? FString::FromInt(++Turn%Takes+1) : FString());
        ShadyportSfx::PlayMenu(Owner,*Wave,Volume);
    }

    void Sound(const UObject* Owner,FPanel& Panel,EResult Answer)
    {
        const FPanel::FHeard Before=Panel.Heard;
        const bool bPicking=Panel.Crosshair.Picking();
        Panel.Heard={Panel.Page,Panel.VideoGroup,Panel.KeyPage,bPicking};
        if (Answer==EResult::None || Answer==EResult::Back) return;
        // A drag or a fast pointer keeps a readable rhythm.
        static double Last=0;
        const double Now=FPlatformTime::Seconds();
        const auto Paced=[&](double Gap) { const bool bGo=Now-Last>=Gap; if (bGo) Last=Now; return bGo; };
        if (Answer==EResult::ExitToMenu || Before.Page!=Panel.Page) return Play(Owner,TEXT("Breaker"),.62f*Gain,3);
        if (Before.Group!=Panel.VideoGroup) return Play(Owner,TEXT("Button"),.75f*Gain,3);
        if (Before.KeyPage!=Panel.KeyPage || Before.bPicking!=bPicking) return Play(Owner,TEXT("Paper"),.18f*Gain);
        if (Answer==EResult::Moved)
        {
            if (Paced(.03)) ShadyportSfx::Menu(Owner,ShadyportSfx::EMenu::Move);
            return;
        }
        if (Answer==EResult::Slid) { if (Paced(.05)) Play(Owner,TEXT("Button"),.62f*Gain,3); return; }
        bool bTape=Panel.OnKeys(),bLever=false;
        if (Panel.OnCrosshair())
        {
            bTape=Panel.Crosshair.OnCode();
            for (const FControl& C : Panel.Crosshair.Controls()) bLever|=C.Id==Panel.Crosshair.Focus && C.Kind==EControl::Switch;
        }
        else if (const int32 Id=Panel.Setting(Panel.Row);!bTape && Id!=INDEX_NONE)
        {
            ShadyportSettings::FValues Any;
            int32 Index=0,Total=0;
            bLever=!ShadyportSettings::FValues::IsRange(General[Id]) && !Any.Range(General[Id],Index,Total);
        }
        if (bTape) Play(Owner,TEXT("Tape"),.9f*Gain);
        else if (bLever) Play(Owner,TEXT("Lever"),.7f*Gain,3);
        else Play(Owner,TEXT("Button"),.62f*Gain,3);
    }
}
