#include "ShadyportShelf.h"
#include "ShadyportCity.h"
#include "ShadyportDrumMenu.h"
#include "ShadyportMenu.h"
#include "ShadyportRecord.h"
#include "ShadyportText.h"
#include "ShadyportTrust.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Slate/WidgetRenderer.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SLeafWidget.h"

namespace ShadyportShelf
{
namespace
{
    using ShadyportDrumMenu::FPen;
    using ShadyportDrumMenu::Smooth;
    using ShadyportHaze::RGB;
    using ShadyportRecord::FFile;
    using ShadyportText::Show;
    using ShadyportType::EFace;

    struct FPart { float X0,Y0,X1,Y1; };
    // Row 0 is the upper board. The caption and the parts under the mouse are in the 1920 by 1080 of the approved picture.
    struct FPiece
    {
        const TCHAR* Name;
        const TCHAR* Place;
        const TCHAR* Sound;
        const TCHAR* Hint;
        const TCHAR* Tale;
        int32 Row;
        float X,Y;
        FPart Parts[3];
    };
    // In the order of ShadyportRecord::ETrophy. Without a name the object has no model yet and only its shape is there.
    const FPiece Pieces[]={
        {TEXT("Blue Lighthouse"),TEXT("Small House"),TEXT("Cave_ShelfWood"),TEXT("Something wide leaned here.|It hangs in a small house."),
            TEXT("It hung over the fireplace for thirty years. The owner reported everything stolen except the painting. That one was already stolen when he bought it."),
            0,380,622,{{90,120,676,618}}},
        {TEXT("Old Camera"),TEXT("Electronics Store"),TEXT("Cave_ShelfMetal"),TEXT("It is in a shop window,|with no price on it."),
            TEXT("It was in the display case with no price on it. The film inside still has one photo left to take."),
            0,781,622,{{676,395,984,618}}},
        {TEXT("Red Sails"),TEXT("The Wrong Painting"),TEXT("Cave_ShelfWood"),TEXT("A clean patch and a nail.|Someone ordered the wrong painting."),
            TEXT("The client wanted the lighthouse. By the time anyone noticed, you were already on the bridge. You kept the ship."),
            0,1440,110,{{880,0,1262,345},{700,205,900,300},{1262,0,1330,278}}},
        {TEXT("Bahia Crown"),TEXT("Pawn Shop"),TEXT("Cave_ShelfMetal"),TEXT("A ring in the dust.|It only shows up on auction night."),
            TEXT("Sold that night to a gentleman in the third row. He is still waiting for the delivery."),
            0,1080,622,{{985,380,1222,618}}},
        {TEXT("Emerald Necklace"),TEXT("Jewelry Store"),TEXT("Cave_ShelfGlass"),TEXT("The jewelry store|still has this one."),
            TEXT("One crowbar, four display cases, one second each. The siren was already screaming when you went back for this one."),
            0,1365,622,{{1256,278,1512,618}}},
        {TEXT("Bronze Horse"),TEXT("Dock Warehouse"),TEXT("Cave_ShelfMetal"),TEXT("Something heavy stood here.|It came in with a shipment."),
            TEXT("The crate said machine parts, fragile. Half of that was true."),
            0,1640,622,{{1516,480,1860,618}}},
        {TEXT("Captain's Reserve"),TEXT("Marina Yacht"),TEXT("Cave_ShelfGlass"),TEXT("The captain|has not opened it yet."),
            TEXT("The safe took sixty seconds of drilling. The bottle took none. It was open on the bar and the captain was asleep."),
            1,265,676,{{70,660,384,1064},{384,660,448,880}}},
        {TEXT("Gold Bar"),TEXT("Bay Bank"),TEXT("Cave_ShelfMetal"),TEXT("The bank|counts them every night."),
            TEXT("There were more in the vault. This is the one that came up the stairs with you. The others are why you ran."),
            1,506,876,{{378,880,646,1064}}},
        {TEXT("Antique Coins"),TEXT("Pawn Shop"),TEXT("Cave_ShelfMetal"),TEXT("Round marks in the dust.|The pawnbroker knows."),
            TEXT("The pawnbroker swore they were fake. He also slept with them under the pillow."),
            1,732,866,{{646,870,852,1064}}},
        {TEXT("Gold Watch"),TEXT("Small House"),TEXT("Cave_ShelfMetal"),TEXT("A small safe|in a small house."),
            TEXT("Your first small safe. Twenty seconds felt like an hour, and now you know exactly how long an hour is."),
            1,937,846,{{852,845,1052,1064}}},
        {TEXT("Antique Violin"),TEXT("Marina Yacht"),TEXT("Cave_ShelfWood"),TEXT("Whoever had it|never learned to play."),
            TEXT("Four strings and one owner who never played a note. You have played it once. The neighbours asked you to steal something else."),
            1,1300,858,{{1046,840,1566,1000},{1566,858,1582,902},{1200,998,1420,1064}}},
        {TEXT("Evidence Bag"),TEXT("Police Station"),TEXT("Cave_ShelfWood"),TEXT("The police|are still keeping it for you."),
            TEXT("The fingerprint on the label is yours. So was the case. There is no case any more."),
            1,1655,660,{{1578,655,1845,893},{1564,655,1578,858},{1614,893,1860,1064}}}};
    static_assert(UE_ARRAY_COUNT(Pieces)==TrophyCount);
    constexpr float Px=1/1.5f;

    const TCHAR* const Months[]={TEXT("Jan##month"),TEXT("Feb##month"),TEXT("Mar##month"),TEXT("Apr##month"),TEXT("May##month"),TEXT("Jun##month"),
        TEXT("Jul##month"),TEXT("Aug##month"),TEXT("Sep##month"),TEXT("Oct##month"),TEXT("Nov##month"),TEXT("Dec##month")};
    FString DayOf(int32 Day) { return FString::Printf(TEXT("%d %s"),Day%100,*Show(Months[FMath::Clamp(Day/100,1,12)-1])); }

    // Seconds: the hand, the key that burns and the fire. Between Gone and Again the lamp is out and the shelf changes.
    constexpr float TakeLength=.65f, PutLength=.62f, PressLength=1.1f, Gone=.4f, Again=1.15f, Over=1.9f;
    // Degrees a second with a key held.
    constexpr float TurnSpeed=130;
    constexpr const TCHAR* Section=TEXT("Shelf");
    const FLinearColor Ivory=ShadyportHaze::Ivory, Dim=RGB(0xC3C7CC), Scorched=RGB(0xFF8A4A);

    // Labels: two in each row, in the cells of SM_ShelfLabels.
    const FIntPoint Sheet(1024,768);
    constexpr float CellWide=512,CellHigh=128;

    class SLabels : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SLabels) {}
            SLATE_ARGUMENT(const FShelf*,Page)
            SLATE_ARGUMENT(uint32,On)
        SLATE_END_ARGS()
        void Construct(const FArguments& Args) { Page=Args._Page; On=Args._On; }
        virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Sheet); }
        // The widget is drawn once, inside Print. Black is not printed: there is no tape there.
        virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
        {
            FPen Pen(G,Out,Layer,1,nullptr);
            Pen.Origin=FVector2f::ZeroVector;
            for (int32 I=0;I<TrophyCount;++I) if (On>>I&1) Tape(Pen,I,(I%2)*CellWide,(I/2)*CellHigh);
            return Layer;
        }
    private:
        void Tape(const FPen& Pen,int32 I,float X,float Y) const
        {
            const auto& Kept=Page->File.Shelf[I];
            Pen.Box(X+3,Y+3,CellWide-6,CellHigh-6,RGB(0xD9CDB2));
            const float Middle=X+(Kept.File ? 222 : 256),Wide=Kept.File ? 380 : 460;
            Pen.Title(Middle,Y+47,52,ShadyportType::Upper(Show(Pieces[I].Place)),RGB(0x17161A),Wide,true);
            Pen.Label(Middle,Y+95,34,ShadyportType::Upper(Kept.File ? Show(TEXT("File no."))+TEXT(" ")+FString::FromInt(Kept.File) : DayOf(Kept.Day)),
                Kept.File ? RGB(0x7A2418) : RGB(0x17161A),Wide,true);
            if (!Kept.File) return;
            // The lower right corner went with the file: brown, then coal, then nothing.
            const FLinearColor Burn[]={RGB(0x8A5B33),RGB(0x2A170D),FLinearColor::Black};
            for (int32 Ring=0;Ring<3;++Ring)
            {
                const float R=1-.2f*Ring;
                TArray<FVector2f> Edge;
                Edge.Add({X+CellWide,Y+CellHigh});
                for (int32 K=0;K<=14;++K)
                {
                    const float A=HALF_PI*K/14,Rough=R*(1+.10f*FMath::Sin(A*9+I*2.1f)+.06f*FMath::Sin(A*23+I));
                    Edge.Add({X+CellWide-FMath::Cos(A)*126*Rough,Y+CellHigh-FMath::Sin(A)*98*Rough});
                }
                Pen.Shape(Edge,Burn[Ring],Burn[Ring]);
            }
        }
        const FShelf* Page=nullptr;
        uint32 On=0;
    };
}

class FPad
{
public:
    FPad() :Renderer(false,true) {}
    // New objects get their label when they reach the shelf.
    void Print(const FShelf& Page)
    {
        if (!Target.IsValid())
        {
            Target.Reset(NewObject<UTextureRenderTarget2D>());
            Target->ClearColor=FLinearColor::Black;
            Target->InitCustomFormat(Sheet.X,Sheet.Y,PF_B8G8R8A8,true);
            Target->UpdateResourceImmediate(true);
        }
        Renderer.DrawWidget(Target.Get(),SNew(SLabels).Page(&Page).On(Page.View.On&~Page.Fresh),FVector2D(Sheet),0.f);
    }
    UTexture* Picture() const { return Target.Get(); }
private:
    FWidgetRenderer Renderer;
    TStrongObjectPtr<UTextureRenderTarget2D> Target;
};

UTexture* FShelf::Paper() const { return Pad ? Pad->Picture() : nullptr; }

namespace
{
    bool Has(const FShelf& Page,int32 I) { return Page.View.On>>I&1; }
    bool Automatic() { return FApp::IsUnattended() || FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")); }

    void Read(FShelf& Page)
    {
        Page.File=ShadyportRecord::Current();
        Page.View.On=0;
        for (int32 I=0;I<TrophyCount;++I) if (Page.File.Shelf[I].Day && Pieces[I].Name) Page.View.On|=1u<<I;
    }
    void Seen(const FShelf& Page)
    {
        // Automatic runs never write what the player has seen.
        if (!Automatic()) GConfig->SetInt(Section,TEXT("Seen"),int32(Page.View.On&~Page.Fresh),GGameUserSettingsIni);
    }

    // All the file takes with it, or nothing. The vault is written like any other purchase, with its own checks.
    bool Burn(int32 Keep)
    {
        ShadyportRecord::Reload();
        const FFile Before=ShadyportRecord::Current();
        ShadyportCity::FBase Vault;
        const bool bVault=!Automatic();
        if (bVault && !Vault.Load()) return false;
        if (!ShadyportRecord::Change([Keep](FFile& File) { return File.Burn(Keep); })) return false;
        Vault.Credits=Vault.Owned=Vault.Pack=Vault.Vest=Vault.TableCash=Vault.MissionPicks=0;
        Vault.Carry=Vault.Reserve=0;
        if (bVault && !Vault.Save())
        {
            ShadyportRecord::Change([&Before](FFile& File) { File=Before; return true; });
            return false;
        }
        // The next file has read nothing yet.
        if (bVault) GConfig->SetInt(TEXT("PoliceFile"),TEXT("Seen"),0,GGameUserSettingsIni);
        ShadyportTrust::Change([](ShadyportTrust::FContact& Contact) { Contact={}; return true; });
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_SHELF burned file=%d kept=%d"),Before.Number,Keep);
        return true;
    }

    void Take(FShelf& Page,int32 I,bool bGift)
    {
        Page.Mode=EMode::Hand;
        Page.View.Held=Page.View.Focus=I;
        Page.View.Hold=0;
        Page.View.bGift=bGift;
        Page.bPut=false;
        Page.From=Page.Spin=Page.Turn=0;
        Page.Drag=-1;
        Page.Cues.Add({TEXT("Cave_ShelfTake"),.13f});
    }
    void Put(FShelf& Page)
    {
        if (Page.bPut || Page.View.Hold<1) return;
        Page.bPut=true;
        Page.View.bGift=false;
        Page.From=FMath::UnwindDegrees(Page.View.Yaw);
        Page.Spin=Page.Turn=0;
        Page.Drag=-1;
    }
    void Focus(FShelf& Page,int32 I)
    {
        if (I==INDEX_NONE || I==Page.View.Focus) return;
        Page.View.Focus=I;
        Page.Pressed=-1;
        Page.bFailed=false;
        Page.bMoved=true;
    }
    // The nearest one on that side, or the nearest on the other board.
    void Step(FShelf& Page,int32 Across,int32 Down)
    {
        const FPiece& Now=Pieces[Page.View.Focus];
        if (Down && Now.Row==(Down>0 ? 1 : 0)) return;
        int32 Best=INDEX_NONE;
        float Least=TNumericLimits<float>::Max();
        for (int32 I=0;I<TrophyCount;++I)
        {
            const FPiece& One=Pieces[I];
            const float Way=Down ? FMath::Abs(One.X-Now.X) : (One.X-Now.X)*Across;
            if (One.Row!=(Down ? 1-Now.Row : Now.Row) || (!Down && Way<=0) || Way>=Least) continue;
            Best=I;
            Least=Way;
        }
        Focus(Page,Best);
    }
    void Leave(FShelf& Page)
    {
        Page.bOpen=false;
        Page.Cues.Add({TEXT("Drum_Lap"),.13f});
    }
    int32 Under(FVector2D At)
    {
        for (int32 I=0;I<TrophyCount;++I)
            for (const FPart& Part : Pieces[I].Parts)
                if (At.X>Part.X0*Px && At.X<Part.X1*Px && At.Y>Part.Y0*Px && At.Y<Part.Y1*Px) return I;
        return INDEX_NONE;
    }
    bool Ready(const FShelf& Page) { return Page.bOpen && Page.View.There() && Page.View.Held==INDEX_NONE; }

    struct FWord { const TCHAR* Key; const TCHAR* Action; };
    constexpr float KeyPx=14.4f, ActionPx=16, KeyGap=8, WordGap=26, HandX=384, HandMid=676, EscMid=676;
    float Wide(const FWord& Word) { return FPen::Width(Word.Key,KeyPx)+KeyGap+FPen::Width(Word.Action,ActionPx,EFace::Text); }
    const FWord TurnWord{TEXT("A D"),TEXT("Turn")}, PickWord{TEXT("E"),TEXT("Pick up##shelf")}, KeepWord{TEXT("F"),TEXT("Hold to keep this one")};
    FWord PutWord(const FShelf& Page) { return {TEXT("E"),Page.Fresh>>Page.View.Held&1 ? TEXT("Put on the shelf") : TEXT("Put back")}; }
    FWord EscWord(const FShelf& Page) { return {TEXT("Esc"),Page.Mode==EMode::Keep ? TEXT("Keep the file") : TEXT("Back")}; }
    // Middle of the line with the key of the chosen object.
    float KeyMid(const FPiece& Piece) { return Piece.Row ? Piece.Y*Px-12 : Piece.Y*Px+38; }

    TArray<FString> Wrap(const FString& Text,float Size,float Limit)
    {
        TArray<FString> Words,Lines;
        Text.ParseIntoArray(Words,TEXT(" "));
        for (const FString& Word : Words)
        {
            const FString Longer=Lines.IsEmpty() ? Word : Lines.Last()+TEXT(" ")+Word;
            if (Lines.IsEmpty() || FPen::Width(Longer,Size,EFace::Text)>Limit) Lines.Add(Word);
            else Lines.Last()=Longer;
        }
        return Lines;
    }
}

void Open(FShelf& Page,bool bKeep)
{
    ShadyportRecord::Reload();
    Read(Page);
    int32 Known=0;
    GConfig->GetInt(Section,TEXT("Seen"),Known,GGameUserSettingsIni);
    // Burning does not stop for new objects: they are already on the shelf.
    Page.Fresh=bKeep ? 0 : Page.View.On&~uint32(Known);
    Page.Mode=bKeep ? EMode::Keep : EMode::Look;
    if (bKeep && !Page.File.CanKeep(Page.View.Focus))
        for (int32 I=TrophyCount-1;I>=0;--I) if (Page.File.CanKeep(I)) Page.View.Focus=I;
    Page.View.Held=INDEX_NONE;
    Page.View.Hold=0;
    Page.View.Lit=1;
    Page.bPut=Page.bFailed=false;
    Page.Pressed=-1;
    Page.bOpen=true;
    if (!Page.Pad) Page.Pad=MakeShared<FPad>();
    Page.Pad->Print(Page);
}

void Tick(FShelf& Page,float Dt)
{
    using namespace ShadyportWorldMap;
    // A long frame must not swallow the shot.
    const float Step=FMath::Min(Dt,.05f),Before=Page.View.Fly;
    Page.View.Fly=Page.bOpen ? FMath::Min(Length,Before+Step) : FMath::Max(0.f,Before-1.2f*Step);
    if (Page.bOpen && Before<LampAt && Page.View.Fly>=LampAt) Page.Cues.Add({TEXT("Cave_Lamp"),.225f});
    if (!Page.bOpen && Page.View.Fly<=0) Page.Pad.Reset();
    const auto Ease=[Dt](float& Value,bool bIn,float In,float Out) { Value=FMath::Clamp(Value+(bIn ? Dt/In : -Dt/Out),0.f,1.f); };
    Ease(Page.Rows,!Page.bOpen && Page.View.Fly<NearMenu,.42f,.31f);
    Ease(Page.Back,Page.bOpen && Page.View.There(),.3f,.14f);
    if (!Page.bOpen || !Page.View.There()) return;

    // What was won since the last visit is already in the hand, one after the other.
    if (Page.Mode==EMode::Look && Page.View.Held==INDEX_NONE && Page.Fresh) Take(Page,FMath::CountTrailingZeros(Page.Fresh),true);
    if (Page.Mode==EMode::Hand)
    {
        auto& Hold=Page.View.Hold;
        const float Was=Hold;
        Hold=FMath::Clamp(Hold+(Page.bPut ? -Step/PutLength : Step/TakeLength),0.f,1.f);
        if (Page.bPut)
        {
            Page.View.Yaw=Page.From*Smooth(Hold,0,1);
            if (Was>.24f && Hold<=.24f) Page.Cues.Add({Pieces[Page.View.Held].Sound,.16f});
            if (Hold<=0)
            {
                if (const uint32 New=Page.Fresh&1u<<Page.View.Held)
                {
                    Page.Fresh&=~New;
                    Seen(Page);
                    Page.Pad->Print(Page);
                }
                Page.View.Held=INDEX_NONE;
                Page.View.Yaw=0;
                Page.bPut=false;
                Page.Mode=EMode::Look;
            }
        }
        else if (Was<1) Page.View.Yaw=-180*(1-ShadyportDrumMenu::Out(Hold,0,1));
        else if (Page.Drag<0)
        {
            Page.Spin=FMath::FInterpTo(Page.Spin,Page.Turn*TurnSpeed,Step,Page.Turn ? 9.f : 4.f);
            Page.View.Yaw=FMath::UnwindDegrees(Page.View.Yaw+Page.Spin*Step);
        }
    }
    else if (Page.Mode==EMode::Keep && Page.Pressed>=0)
    {
        Page.Pressed+=Step;
        if (Page.Pressed<PressLength) return;
        Page.Pressed=-1;
        Page.Mode=EMode::Burn;
        Page.Clock=0;
        Page.Cues.Add({TEXT("Cave_ShelfLighter"),.26f});
    }
    else if (Page.Mode==EMode::Burn)
    {
        const float Was=Page.Clock;
        Page.Clock+=Step;
        if (Was<Gone && Page.Clock>=Gone)
        {
            // Nobody sees the shelf now.
            Page.bFailed=!Burn(Page.View.Focus);
            Read(Page);
            if (!Page.bFailed) Seen(Page);
            Page.Pad->Print(Page);
        }
        if (Was<Again && Page.Clock>=Again) Page.Cues.Add({TEXT("Cave_Lamp"),.225f});
        Page.View.Lit=Page.Clock<Again ? 1-Smooth(Page.Clock,.05f,Gone) : Strike(Page.Clock-Again);
        if (Page.Clock>=Over)
        {
            Page.View.Lit=1;
            Page.Mode=Page.bFailed ? EMode::Keep : EMode::Look;
        }
    }
}

int32 Paint(const FShelf& Page,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer)
{
    const FVector2f View(G.GetLocalSize());
    const float S=FMath::Max(.01f,FMath::Min(View.X/1280.f,View.Y/720.f));
    const FPen Pen(G,Out,Layer,S,nullptr);
    if (Page.Back<=.005f || Page.Mode==EMode::Burn) return Layer;
    const auto Hint=[&Pen](float X,float Mid,const FWord& Word,float A,bool bMain)
    {
        Pen.Label(X,Mid,KeyPx,Word.Key,(bMain ? ShadyportDrumMenu::Gold : Ivory).CopyWithNewOpacity(A),0,false,true);
        Pen.Note(X+FPen::Width(Word.Key,KeyPx)+KeyGap,Mid,ActionPx,Word.Action,Ivory.CopyWithNewOpacity(A),0,false,true);
    };
    if (Page.View.Held!=INDEX_NONE)
    {
        const float A=Page.Back*Smooth(Page.View.Hold,.55f,1);
        const FPiece& Piece=Pieces[Page.View.Held];
        const auto& Kept=Page.File.Shelf[Page.View.Held];
        constexpr float Left=717;
        Pen.Title(Left,214,46,Piece.Name,Ivory.CopyWithNewOpacity(A),ShadyportMenu::Right-Left,false,true);
        Pen.Label(Left,260,24,Show(Piece.Place)+TEXT(", ")+DayOf(Kept.Day),ShadyportDrumMenu::Gold.CopyWithNewOpacity(A),ShadyportMenu::Right-Left,false,true);
        float Mid=308;
        for (const FString& Line : Wrap(Show(Piece.Tale),20,ShadyportMenu::Right-Left)) { Pen.Note(Left,Mid,20,Line,Dim.CopyWithNewOpacity(A),0,false,true); Mid+=29; }
        if (Kept.File) Pen.Note(Left,Mid+16,20,Show(TEXT("Survived file no."))+TEXT(" ")+FString::FromInt(Kept.File),Scorched.CopyWithNewOpacity(A),0,false,true);
        const FWord Down=PutWord(Page);
        const float From=HandX-.5f*(Wide(TurnWord)+WordGap+Wide(Down));
        Hint(From,HandMid,TurnWord,A,false);
        Hint(From+Wide(TurnWord)+WordGap,HandMid,Down,A,true);
        return Layer;
    }
    const bool bKeep=Page.Mode==EMode::Keep;
    Hint(ShadyportMenu::Edge,EscMid,EscWord(Page),Page.Back,false);
    if (bKeep)
    {
        Pen.Title(ShadyportMenu::Edge,38,26,TEXT("The file burns. One trophy stays."),Ivory.CopyWithNewOpacity(Page.Back),0,false,true);
        Pen.Note(ShadyportMenu::Edge,68,18,Page.bFailed ? TEXT("The vault is busy. Nothing burned.") : TEXT("You lose your money, trust and weapons. You keep your fame."),
            Scorched.CopyWithNewOpacity(Page.Back),0,false,true);
    }
    const FPiece& Piece=Pieces[Page.View.Focus];
    const float X=Piece.X*Px,Low=KeyMid(Piece),High=Low-24,A=Page.Back;
    if (Has(Page,Page.View.Focus))
    {
        Pen.Label(X,High,19,Piece.Name,Ivory.CopyWithNewOpacity(A),0,true,true);
        if (bKeep && !Page.File.CanKeep(Page.View.Focus)) Pen.Note(X,Low,17,TEXT("This one already stays"),Dim.CopyWithNewOpacity(A),0,true,true);
        else
        {
            const FWord& Word=bKeep ? KeepWord : PickWord;
            const float All=Wide(Word);
            Hint(X-All*.5f,Low,Word,A,true);
            if (bKeep && Page.Pressed>=0) Pen.Box(X-All*.5f,Low+12,All*FMath::Min(1.f,Page.Pressed/PressLength),3,ShadyportDrumMenu::Gold.CopyWithNewOpacity(A));
        }
    }
    else if (bKeep) Pen.Note(X,Low,17,TEXT("Nothing here to keep"),Dim.CopyWithNewOpacity(A),0,true,true);
    else
    {
        FString First,Second;
        Show(Piece.Hint).Split(TEXT("|"),&First,&Second);
        Pen.Note(X,High,17,First,Dim.CopyWithNewOpacity(A),0,true,true);
        Pen.Note(X,Low,17,Second,Dim.CopyWithNewOpacity(A),0,true,true);
    }
    return Layer;
}

void Key(FShelf& Page,const FKey& K)
{
    const int32 Across=K==EKeys::Left || K==EKeys::A ? -1 : K==EKeys::Right || K==EKeys::D ? 1 : 0;
    const int32 Down=K==EKeys::Up || K==EKeys::W ? -1 : K==EKeys::Down || K==EKeys::S ? 1 : 0;
    const bool bUse=K==EKeys::Enter || K==EKeys::E;
    if (Page.Mode==EMode::Burn) return;
    if (!Page.View.There())
    {
        if (K==EKeys::Escape) Leave(Page);
        // A second press skips the shot.
        else if (K==EKeys::Enter || K==EKeys::SpaceBar) Page.View.Fly=ShadyportWorldMap::Length;
    }
    else if (Page.Mode==EMode::Hand)
    {
        if (bUse || K==EKeys::Escape) Put(Page);
        else if (Across) Page.Turn=Across;
    }
    else if (Across || Down) Step(Page,Across,Down);
    else if (K==EKeys::Escape)
    {
        if (Page.Mode!=EMode::Keep) { Leave(Page); return; }
        Page.Mode=EMode::Look;
        Page.Pressed=-1;
        Page.bFailed=false;
    }
    else if (Page.Mode==EMode::Keep) { if (K==EKeys::F && Page.Pressed<0 && Page.File.CanKeep(Page.View.Focus)) { Page.bFailed=false; Page.Pressed=0; } }
    else if (bUse && Has(Page,Page.View.Focus)) Take(Page,Page.View.Focus,false);
}

void KeyUp(FShelf& Page,const FKey& K)
{
    if (K==EKeys::F) Page.Pressed=-1;
    else if ((K==EKeys::Left || K==EKeys::A) && Page.Turn<0) Page.Turn=0;
    else if ((K==EKeys::Right || K==EKeys::D) && Page.Turn>0) Page.Turn=0;
}

void MouseMove(FShelf& Page,FVector2D At)
{
    if (Page.Drag>=0)
    {
        // Half a turn for a third of the picture.
        const float By=(At.X-Page.Drag)*.42f;
        Page.View.Yaw=FMath::UnwindDegrees(Page.View.Yaw+By);
        Page.Spin=FMath::Clamp(By*30,-540.f,540.f);
        Page.Drag=FMath::Max(0.f,float(At.X));
    }
    else if (Ready(Page) && Page.Mode!=EMode::Burn && Page.Pressed<0) Focus(Page,Under(At));
}

void MouseDown(FShelf& Page,FVector2D At)
{
    using ShadyportHaze::In;
    if (Page.Mode==EMode::Burn || !Page.View.There()) return;
    if (Page.Mode==EMode::Hand)
    {
        const FWord Down=PutWord(Page);
        const float Both=Wide(TurnWord)+WordGap+Wide(Down),From=HandX-.5f*Both;
        if (In(At,From+Wide(TurnWord)+WordGap-10,HandMid-16,Wide(Down)+20,32)) Put(Page);
        else if (!Page.bPut && Page.View.Hold>=1) { Page.Drag=FMath::Max(0.f,float(At.X)); Page.Spin=0; }
        return;
    }
    if (In(At,ShadyportMenu::Edge-12,EscMid-16,Wide(EscWord(Page))+24,32)) { Key(Page,EKeys::Escape); return; }
    const FPiece& Piece=Pieces[Page.View.Focus];
    const float All=Wide(Page.Mode==EMode::Keep ? KeepWord : PickWord);
    if (!In(At,Piece.X*Px-All*.5f-10,KeyMid(Piece)-16,All+20,32))
    {
        const int32 I=Under(At);
        if (I==INDEX_NONE) return;
        Focus(Page,I);
    }
    Key(Page,Page.Mode==EMode::Keep ? EKeys::F : EKeys::E);
}

void MouseUp(FShelf& Page)
{
    Page.Drag=-1;
    Page.Pressed=-1;
}

void Release(FShelf& Page)
{
    MouseUp(Page);
    Page.Turn=0;
}
}
