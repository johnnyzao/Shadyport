#include "ShadyportPoliceFile.h"
#include "ShadyportCar.h"
#include "ShadyportDrumMenu.h"
#include "ShadyportFonts.h"
#include "ShadyportMenu.h"
#include "ShadyportRecord.h"
#include "ShadyportStreet.h"
#include "ShadyportText.h"
#include "ShadyportTrust.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "ImageUtils.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Slate/WidgetRenderer.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SLeafWidget.h"

namespace ShadyportPoliceFile
{
namespace
{
    using ShadyportDrumMenu::Part;
    using ShadyportHaze::RGB;
    using ShadyportRecord::ChargeCount;
    using ShadyportRecord::PerSheet;
    using ShadyportRecord::Sheets;
    using ShadyportText::Show;
    using ShadyportType::EFace;

    // In the order of ShadyportRecord::ECharge. Words in [brackets] stay blacked out until the charge is proven.
    const TCHAR* const Charges[]={
        TEXT("[Emptied] the Bay Bank"),TEXT("[Opened four] cash machines in one night"),
        TEXT("Walked into the police station with [a real pass]"),TEXT("Got away from [ten] alarms"),
        TEXT("[Drilled] the captain\u2019s safe [unnoticed]"),TEXT("[Emptied a vault] without a single shot"),
        TEXT("[Cleared out all] [four] jewelry [displays]"),TEXT("Sold [gold bars] at the dock"),
        TEXT("Burgled [ten] houses"),TEXT("Took the [medicine] from the hospital"),
        TEXT("Lost the police [on a motorcycle]"),TEXT("Filled [a whole trunk] with loot"),
        TEXT("[Carried] three gold bars [over the bridge]"),TEXT("Broke into the [pawn shop] gun cabinet"),
        TEXT("Opened a wall safe with [one lockpick]"),TEXT("[Opened twelve] safe deposit boxes in one night"),
        TEXT("Switched off the [cameras] before going in"),TEXT("Finished [ten] jobs"),
        TEXT("Got away with [no armour] left"),TEXT("Robbed [the bank] and [the jewelry store] in one night"),
        TEXT("Cleaned out the [corner store]"),TEXT("Opened the [dock] container"),
        TEXT("[Emptied the bank] alone"),TEXT("Crossed the bridge [with the siren on]")};
    static_assert(UE_ARRAY_COUNT(Charges)==ChargeCount);
    const TCHAR* const Months[]={TEXT("Jan##month"),TEXT("Feb##month"),TEXT("Mar##month"),TEXT("Apr##month"),TEXT("May##month"),TEXT("Jun##month"),
        TEXT("Jul##month"),TEXT("Aug##month"),TEXT("Sep##month"),TEXT("Oct##month"),TEXT("Nov##month"),TEXT("Dec##month")};

    // Seconds of the cover, of a sheet and of a charge that is being proven.
    constexpr float OpenLength=.95f, ShutLength=.75f, TurnLength=.62f, ProveLength=1, ProveStep=.62f;
    // The sheet has 1400 by 1880 units. The words outside the cover and the photograph have their own.
    constexpr float SheetWide=1400, StampWide=905;
    const FIntPoint Sizes[PictureCount]={{1024,1376},{1024,1376},{1024,1376},{512,344},{704,400}};
    constexpr float EscMid=676;
    const FLinearColor Ink=RGB(0x15161A), Bar=RGB(0x101114), Soft=RGB(0x3B3D44), Line=RGB(0x888888);
    constexpr const TCHAR* Section=TEXT("PoliceFile");

    uint32 SheetMask(int32 Sheet) { return ((1u<<PerSheet)-1)<<(Sheet*PerSheet); }
    uint32 ProvenMask(const ShadyportRecord::FFile& File)
    {
        uint32 Mask=0;
        for (int32 I=0;I<ChargeCount;++I) if (File.Day[I]) Mask|=1u<<I;
        return Mask;
    }
    FString Number(int32 Value)
    {
        FString Out=FString::FromInt(Value);
        for (int32 At=Out.Len()-3;At>0;At-=3) Out.InsertAt(At,TEXT(' '));
        return Out;
    }
    // A translated text with one number, or two.
    FString Count(const TCHAR* Text,int32 First,int32 Second=0)
    {
        FString Out=Show(Text);
        for (const int32 Value : {First,Second})
            if (const int32 At=Out.Find(TEXT("%d"));At!=INDEX_NONE) Out=Out.Left(At)+FString::FromInt(Value)+Out.Mid(At+2);
        return Out;
    }
    FString DayOf(int32 Day) { return FString::Printf(TEXT("%02d %s"),Day%100,*Show(Months[FMath::Clamp(Day/100,1,12)-1])); }

    // The typewriter of the police. Without its file the page is written in the text face.
    FSlateFontInfo Typed(float Points)
    {
        static const TSharedRef<FCompositeFont> Face=[]
        {
            const TCHAR* File=TEXT("CourierPrime-Bold.ttf");
            return ShadyportFace(FPaths::FileExists(FPaths::ProjectContentDir()/TEXT("Slate/Fonts")/File) ? File : TEXT("Barlow-Medium.ttf"));
        }();
        return FSlateFontInfo(Face,Points);
    }

    // Draws in units of the paper. The height of a word is that of its letters, as in the preview, and Y is its base line.
    struct FPress
    {
        const FGeometry& G;
        FSlateWindowElementList& Out;
        int32 Layer;
        float K;

        void Box(float X,float Y,float W,float H,FLinearColor C,int32 Over=0,const FSlateBrush* Brush=nullptr) const
        {
            if (W<=0) return;
            FSlateDrawElement::MakeBox(Out,Layer+Over,G.ToPaintGeometry(FVector2f(W,H)*K,FSlateLayoutTransform(FVector2f(X,Y)*K)),
                Brush ? Brush : FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,C);
        }
        void Frame(float X,float Y,float W,float H,float Wide,FLinearColor C) const
        {
            const float A=Wide*.5f;
            Box(X-A,Y-A,W+Wide,Wide,C,1);
            Box(X-A,Y+H-A,W+Wide,Wide,C,1);
            Box(X-A,Y-A,Wide,H+Wide,C,1);
            Box(X+W-A,Y-A,Wide,H+Wide,C,1);
        }
        FSlateFontInfo Type(float Px,float Spacing=0) const { return Spaced(Typed(Px*K*.75f),Px,Spacing); }
        FSlateFontInfo Face(EFace Which,float Px,float Spacing=0) const
        {
            FSlateFontInfo Font=ShadyportType::Font(Which,Px*K*.75f);
            Font.Size/=ShadyportType::Fit(Which);
            return Spaced(Font,Px,Spacing);
        }
        float Wide(const FString& Words,const FSlateFontInfo& Font) const { return Measure().Measure(Words,Font).X/K; }
        // Align: 0 from X to the right, .5 around it and 1 ending there.
        void Words(const FString& Text,float X,float Y,const FSlateFontInfo& Font,FLinearColor C=Ink,float Align=0,int32 Over=2) const
        {
            if (Text.IsEmpty()) return;
            const FVector2f Size(Measure().Measure(Text,Font));
            const float Base=Measure().GetMaxCharacterHeight(Font)+Measure().GetBaseline(Font);
            FSlateDrawElement::MakeText(Out,Layer+Over,G.ToPaintGeometry(Size,FSlateLayoutTransform(FVector2f(X*K-Size.X*Align,Y*K-Base))),
                Text,Font,ESlateDrawEffect::None,C);
        }
    private:
        static FSlateFontInfo Spaced(FSlateFontInfo Font,float Px,float Spacing)
        {
            Font.LetterSpacing=FMath::RoundToInt32(1000*Spacing/Px);
            return Font;
        }
        static FSlateFontMeasure& Measure() { return *FSlateApplication::Get().GetRenderer()->GetFontMeasureService(); }
    };

    // One charge in lines. A hidden word is one that waits for the proof.
    struct FWordAt { FString Word; float X=0,Wide=0; int32 Line=0; bool bHidden=false; };
    TArray<FWordAt> Lay(const FString& Charge,const FPress& P,const FSlateFontInfo& Font,int32& Lines)
    {
        constexpr float Column=996;
        TArray<FString> Words;
        Charge.ParseIntoArray(Words,TEXT(" "));
        const float Space=P.Wide(TEXT("n n"),Font)-2*P.Wide(TEXT("n"),Font);
        TArray<FWordAt> Out;
        bool bHidden=false;
        float X=0;
        Lines=1;
        for (FString& Word : Words)
        {
            if (Word.RemoveFromStart(TEXT("["))) bHidden=true;
            const bool bLast=Word.RemoveFromEnd(TEXT("]"));
            const float Wide=P.Wide(Word,Font);
            if (X>0 && X+Wide>Column) { X=0; ++Lines; }
            Out.Add({Word,X,Wide,Lines-1,bHidden});
            X+=Wide+Space;
            if (bLast) bHidden=false;
        }
        return Out;
    }

    class SPrint : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SPrint) {}
            SLATE_ARGUMENT(const FDossier*,Page)
            SLATE_ARGUMENT(EPicture,Which)
            SLATE_ARGUMENT(int32,Sheet)
            SLATE_ARGUMENT(UTexture2D*,Portrait)
        SLATE_END_ARGS()
        void Construct(const FArguments& Args) { Page=Args._Page; Which=Args._Which; Sheet=Args._Sheet; Portrait=Args._Portrait; }
        virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Sizes[Which]); }
        // The widget is drawn once, inside Print, while the page is there.
        virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
        {
            const FVector2f Size(G.GetLocalSize());
            const FPress P{G,Out,Layer+1,Size.X/(Which==Stamp ? StampWide : Which==Photo ? float(Sizes[Photo].X) : SheetWide)};
            P.Box(0,0,Size.X/P.K,Size.Y/P.K,FLinearColor::White);
            switch (Which)
            {
            case Left: Totals(P); break;
            case Stamp: Outside(P); break;
            case Photo: Portraits(P); break;
            default: List(P); break;
            }
            return Layer+6;
        }
    private:
        void Head(const FPress& P,const FString& Corner) const
        {
            P.Words(Show(TEXT("Shadyport Police")),90,122,P.Face(EFace::Title,46));
            P.Words(ShadyportType::Upper(Corner),1310,120,P.Face(EFace::Label,36),Ink,1);
            P.Box(90,140,1220,8,Ink,1);
        }
        FString FileNumber() const { return Show(TEXT("File no."))+TEXT(" ")+FString::FromInt(Page->File.Number); }
        void Totals(const FPress& P) const
        {
            const auto& File=Page->File;
            Head(P,FileNumber());
            P.Words(Page->Name,90,1100,P.Type(150,-6));
            FString Heists=Show(TEXT("None yet"));
            if (File.Heists || File.CaughtTimes)
                Heists=Number(File.Heists)+TEXT(", ")+(!File.CaughtTimes ? Show(TEXT("never caught")) : File.CaughtTimes==1 ? Show(TEXT("caught once")) :
                    Count(TEXT("caught %d times"),File.CaughtTimes));
            const int32 Earlier=File.Number-1;
            const FString Rows[][2]={
                {TEXT("Fame"),Number(File.Fame)},
                {TEXT("Stolen so far"),TEXT("$ ")+Number(File.Stolen)},
                {TEXT("Heists##file"),Heists},
                {TEXT("Known contact"),Page->Contact.IsEmpty() ? Show(TEXT("None##contact")) : Page->Contact},
                {TEXT("Last seen in"),Page->Car.IsEmpty() ? Show(TEXT("On foot")) : Page->Car},
                {TEXT("Earlier files"),Earlier ? Count(TEXT("%d, burned"),Earlier) : Show(TEXT("None##files"))}};
            constexpr float Top=1152,Step=92;
            for (int32 I=0;I<int32(UE_ARRAY_COUNT(Rows));++I)
            {
                const float Y=Top+I*Step;
                P.Box(90,Y,1220,3,Line,1);
                P.Words(ShadyportType::Upper(Show(Rows[I][0])),90,Y+60,P.Face(EFace::Label,37),Soft);
                P.Words(Rows[I][1],520,Y+61,P.Type(45));
            }
            P.Box(90,Top+UE_ARRAY_COUNT(Rows)*Step,1220,3,Line,1);
        }
        void List(const FPress& P) const
        {
            const auto& File=Page->File;
            Head(P,Page->Name);
            P.Words(Show(TEXT("CHARGES")),86,292,P.Face(EFace::Title,112,-4));
            P.Words(ShadyportType::Upper(Count(TEXT("%d of %d proven"),File.ProvenCount(),ChargeCount)),90,356,P.Face(EFace::Label,42));
            P.Words(FString::Printf(TEXT("%d / %d"),Sheet+1,int32(Sheets)),1310,356,P.Face(EFace::Label,42),Ink,1);
            constexpr float Top=392,Step=160;
            const FSlateFontInfo Font=P.Type(45);
            for (int32 I=0,Turn=0;I<PerSheet;++I)
            {
                const int32 Charge=Sheet*PerSheet+I;
                const float Y=Top+I*Step;
                // 0 blacked out, 1 proven. The new ones of this sheet go one after the other.
                float Done=File.Day[Charge] ? 1 : 0;
                if (Page->Fresh>>Charge&1) Done=Page->Proving>=0 && Sheet==Page->Sheet ? Part(Page->Proving-ProveStep*Turn++,0,ProveLength) : 0;
                int32 Lines=1;
                const TArray<FWordAt> Words=Lay(Show(Charges[Charge]),P,Font,Lines);
                const float Base=Y+80-(Lines-1)*28;
                P.Box(90,Y,1220,3,Line,1);
                P.Frame(92,Y+59,42,42,5,Ink);
                for (const FWordAt& Word : Words) P.Words(Word.Word,164+Word.X,Base+Word.Line*56+14,Font,Done>0 ? Ink : RGB(0x33353B));
                // Hidden words side by side share one bar, which goes away to the right.
                const float Hidden=1-Part(Done,0,.45f);
                for (int32 W=0;W<Words.Num() && Hidden>0;++W)
                {
                    if (!Words[W].bHidden) continue;
                    const FWordAt& First=Words[W];
                    while (Words.IsValidIndex(W+1) && Words[W+1].bHidden && Words[W+1].Line==First.Line) ++W;
                    const float End=Words[W].X+Words[W].Wide+6,Wide=(End-First.X+6)*Hidden;
                    P.Box(164+End-Wide,Base+First.Line*56-22,Wide,46,Bar,3);
                }
                if (const float Cross=Part(Done,.6f,.72f);Cross>0)
                    P.Words(TEXT("X"),113,Y+81+22*(1.5f-.5f*Cross),P.Type(66*(1.5f-.5f*Cross)),Ink.CopyWithNewOpacity(Cross),.5f,4);
                if (Done>=.75f)
                {
                    const FString Day=DayOf(File.Day[Charge]);
                    P.Words(Day.Left(FMath::FloorToInt32(Part(Done,.75f,1)*Day.Len()+.001f)),1310,Y+94,P.Face(EFace::Label,38),Ink,1);
                }
            }
            P.Box(90,Top+PerSheet*Step,1220,3,Line,1);
        }
        void Outside(const FPress& P) const
        {
            P.Frame(82,68,740,470,9,Ink);
            P.Words(ShadyportType::Upper(Show(TEXT("Shadyport Police"))),452,158,P.Face(EFace::Title,46),Ink,.5f);
            P.Box(82,198,740,7,Ink,1);
            P.Words(Page->Name,452,348,P.Type(128),Ink,.5f);
            P.Words(ShadyportType::Upper(FileNumber()),452,468,P.Face(EFace::Label,74),Ink,.5f);
        }
        // Two prints side by side with a white edge: one side and the other.
        void Portraits(const FPress& P) const
        {
            if (!Portrait) return;
            constexpr float Edge=18,Gap=10,Wide=(704-2*Edge-Gap)*.5f,High=400-2*Edge;
            for (int32 I=0;I<2;++I)
            {
                FSlateBrush Brush;
                Brush.SetResourceObject(Portrait);
                Brush.ImageSize=FVector2f(Wide,High);
                // The frame is a little wider than the picture, which loses its lower edge.
                Brush.SetUVRegion(FBox2f(FVector2f(0,0),FVector2f(1,FMath::Min(1.f,High/Wide*Portrait->GetSizeX()/FMath::Max(1,Portrait->GetSizeY())))));
                if (I) Brush.Mirroring=ESlateBrushMirrorType::Horizontal;
                P.Box(Edge+I*(Wide+Gap),Edge,Wide,High,FLinearColor::White,1+I,&Brush);
            }
        }
        const FDossier* Page=nullptr;
        EPicture Which=Left;
        int32 Sheet=0;
        UTexture2D* Portrait=nullptr;
    };
}

class FPad
{
public:
    FPad() :Renderer(false,true) {}
    void Print(const FDossier& Page,EPicture Which,int32 Sheet=0)
    {
        auto& Into=Target[Which];
        if (!Into.IsValid())
        {
            Into.Reset(NewObject<UTextureRenderTarget2D>());
            Into->ClearColor=FLinearColor::White;
            Into->InitCustomFormat(Sizes[Which].X,Sizes[Which].Y,PF_B8G8R8A8,true);
            Into->UpdateResourceImmediate(true);
        }
        if (Which==Photo && Known!=Page.Portrait)
        {
            Known=Page.Portrait;
            Portrait.Reset(FPaths::FileExists(Known) ? FImageUtils::ImportFileAsTexture2D(Known) : nullptr);
        }
        Renderer.DrawWidget(Into.Get(),SNew(SPrint).Page(&Page).Which(Which).Sheet(Sheet).Portrait(Portrait.Get()),FVector2D(Sizes[Which]),0.f);
    }
    // The sheet below is now the one on top.
    void Swap() { ::Swap(Target[Right],Target[Under]); }
    UTexture* Picture(EPicture Which) const { return Target[Which].Get(); }
private:
    FWidgetRenderer Renderer;
    TStrongObjectPtr<UTextureRenderTarget2D> Target[PictureCount];
    TStrongObjectPtr<UTexture2D> Portrait;
    FString Known;
};

UTexture* FDossier::Paper(EPicture Which) const { return Pad ? Pad->Picture(Which) : nullptr; }

namespace
{
    // The photograph of the wardrobe with the hair the character has now, already in front of the lines of the police.
    void Identify(FDossier& Page)
    {
        using namespace ShadyportStreet;
        const FLook Look=Read();
        const bool bRaven=Look[Sex]==1 && RavenAvailable();
        const int32 Hair=bRaven ? (Look[HideHair] ? 0 : Look[Cut]+1) : Look[HideHair] ? 0 : Look[Cut];
        Page.Name=ShadyportType::Upper(bRaven ? RavenName : HushName);
        Page.Portrait=FPaths::ProjectContentDir()/FString::Printf(TEXT("Shadyport/People/Street/Photos/%sHair%d.jpg"),bRaven ? TEXT("Raven") : TEXT("Hush"),Hair);
        const auto& Ksum=ShadyportTrust::Ksum();
        Page.Contact=Ksum.Trust>0 ? TEXT("Ksum Nole") : TEXT("");
        Page.Car.Reset();
        if (!Page.File.Car) return;
        const FString Model=AShadyportCar::FleetName(Page.File.Model());
        const auto Coats=AShadyportCar::Coats();
        if (Model.IsEmpty()) return;
        const FString Colour=Coats.IsValidIndex(Page.File.Coat()) ? Show(Coats[Page.File.Coat()].Name) : FString();
        // The colour goes before the car in English and after it in Portuguese.
        Page.Car=Colour.IsEmpty() ? Model : ShadyportText::Portuguese() ? Model+TEXT(" ")+Colour.ToLower() : Colour+TEXT(" ")+Model;
    }
    void Seen(FDossier& Page)
    {
        const uint32 Mask=SheetMask(Page.Sheet);
        if (!(Page.Fresh&Mask)) return;
        Page.Fresh&=~Mask;
        // Automatic runs never write what the player has read.
        if (FApp::IsUnattended() || FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))) return;
        GConfig->SetInt(Section,TEXT("Seen"),int32(ProvenMask(Page.File)&~Page.Fresh),GGameUserSettingsIni);
    }
    // Stops the typewriter with everything of this sheet proven.
    void Rest(FDossier& Page)
    {
        if (Page.Proving<0) return;
        Seen(Page);
        Page.Proving=-1;
        Page.Pad->Print(Page,Right,Page.Sheet);
    }
    void Turn(FDossier& Page,int32 By)
    {
        const int32 To=Page.Sheet+By;
        if (!Page.bOpen || Page.View.Open<1 || Page.To!=INDEX_NONE || To<0 || To>=Sheets) return;
        Rest(Page);
        Page.To=To;
        // Forward the top sheet is pulled away. Back it comes in over the one that is there.
        if (By<0)
        {
            Page.Pad->Print(Page,Under,To);
            Page.Pad->Swap();
            Page.View.Turn=1;
        }
        else Page.Pad->Print(Page,Under,To);
        Page.Cues.Add({TEXT("Cave_FilePage"),.2f});
    }
    void Leave(FDossier& Page)
    {
        if (Page.To!=INDEX_NONE) { Page.bLeave=true; return; }
        if (Page.View.Open>=1) Rest(Page);
        Page.bLeave=false;
        Page.bOpen=false;
        if (Page.View.Open<=0) Page.Cues.Add({TEXT("Drum_Lap"),.13f});
    }

    struct FWord { const TCHAR* Key; const TCHAR* Action; };
    constexpr FWord Turns[]={{TEXT("Q"),TEXT("Previous sheet")},{TEXT("E"),TEXT("Next sheet")}};
    constexpr FWord CloseWord={TEXT("Esc"),TEXT("Close")},BurnWord={TEXT("F"),TEXT("Burn the file")};
    constexpr float KeyPx=14.4f, ActionPx=16, KeyGap=8, WordGap=26;
    float WordWide(const FWord& Word)
    {
        using ShadyportDrumMenu::FPen;
        return FPen::Width(Word.Key,KeyPx)+KeyGap+FPen::Width(Word.Action,ActionPx,EFace::Text);
    }
    // With the 24 charges proven and something on the shelf to keep.
    bool CanBurn(const FDossier& Page) { return Page.bOpen && Page.View.Open>=1 && Page.To==INDEX_NONE && Page.File.CanBurn(); }
    float BurnX() { return ShadyportMenu::Edge+WordWide(CloseWord)+WordGap; }
    void Burn(FDossier& Page)
    {
        if (!CanBurn(Page)) return;
        Page.bBurn=true;
        Leave(Page);
    }
    bool CanTurn(const FDossier& Page,int32 Way) { return Way ? Page.Sheet<Sheets-1 : Page.Sheet>0; }
    // Under the right side of the folder, and never out of the picture.
    FVector2D TurnPlace(const FDossier& Page,int32 Way)
    {
        const float Both=CanTurn(Page,0) && CanTurn(Page,1) ? WordWide(Turns[0])+WordGap+WordWide(Turns[1]) : WordWide(Turns[CanTurn(Page,1) ? 1 : 0]);
        return {Page.Spot.X-Both*.5+(Way && CanTurn(Page,0) ? WordWide(Turns[0])+WordGap : 0),FMath::Min(Page.Spot.Y+18,694.)};
    }
}

void Open(FDossier& Page)
{
    ShadyportRecord::Reload();
    ShadyportTrust::Reload();
    Page.File=ShadyportRecord::Current();
    int32 Known=0;
    GConfig->GetInt(Section,TEXT("Seen"),Known,GGameUserSettingsIni);
    const uint32 Proven=ProvenMask(Page.File);
    Page.Fresh=Proven&~uint32(Known);
    // It opens on the sheet with something new.
    Page.Sheet=Page.Fresh ? FMath::CountTrailingZeros(Page.Fresh)/PerSheet : 0;
    Page.To=INDEX_NONE;
    Page.View.Turn=0;
    Page.Proving=-1;
    Page.bLeave=false;
    Page.bOpen=true;
    Identify(Page);
    if (!Page.Pad) Page.Pad=MakeShared<FPad>();
    Page.Pad->Print(Page,Left);
    Page.Pad->Print(Page,Right,Page.Sheet);
    Page.Pad->Print(Page,Stamp);
    Page.Pad->Print(Page,Photo);
}

void Tick(FDossier& Page,float Dt)
{
    using namespace ShadyportWorldMap;
    // A long frame must not swallow the shot.
    const float Step=FMath::Min(Dt,.05f),Before=Page.View.Fly,Cover=Page.View.Open;
    // On the way back the cover is already falling when the camera leaves.
    if (Page.bOpen) Page.View.Fly=FMath::Min(Length,Before+Step);
    else if (Cover<=.3f) Page.View.Fly=FMath::Max(0.f,Before-1.2f*Step);
    if (Page.bOpen && Before<LampAt && Page.View.Fly>=LampAt) Page.Cues.Add({TEXT("Cave_Lamp"),.225f});

    if (Page.bOpen && Page.View.There())
    {
        if (Cover<=0) Page.Cues.Add({TEXT("Cave_FileOpen"),.24f});
        Page.View.Open=FMath::Min(1.f,Cover+Step/OpenLength);
    }
    else if (!Page.bOpen)
    {
        Page.View.Open=FMath::Max(0.f,Cover-Step/ShutLength);
        if (Cover>.36f && Page.View.Open<=.36f) Page.Cues.Add({TEXT("Cave_FileShut"),.18f});
    }
    if (!Page.bOpen && Page.View.Fly<=0) Page.Pad.Reset();

    const auto Ease=[Dt](float& Value,bool bIn,float In,float Out) { Value=FMath::Clamp(Value+(bIn ? Dt/In : -Dt/Out),0.f,1.f); };
    Ease(Page.Rows,!Page.bOpen && Page.View.Fly<NearMenu,.42f,.31f);
    Ease(Page.Back,Page.bOpen && Page.View.Fly>=LampAt,.3f,.14f);

    if (Page.To!=INDEX_NONE)
    {
        const bool bForward=Page.To>Page.Sheet;
        Page.View.Turn=FMath::Clamp(Page.View.Turn+(bForward ? Step : -Step)/TurnLength,0.f,1.f);
        if (Page.View.Turn==(bForward ? 1.f : 0.f))
        {
            if (bForward) Page.Pad->Swap();
            Page.View.Turn=0;
            Page.Sheet=Page.To;
            Page.To=INDEX_NONE;
            if (Page.bLeave) Leave(Page);
        }
    }
    if (!Page.bOpen || !Page.Pad || Page.View.Open<1 || Page.To!=INDEX_NONE) return;
    // The new charges of the sheet on top are typed, with one pencil stroke each. Nothing else prints the page again.
    const uint32 New=Page.Fresh&SheetMask(Page.Sheet);
    if (!New) return;
    const int32 Count=FMath::CountBits(New);
    const float Was=Page.Proving;
    Page.Proving=Was<0 ? 0 : Was+Step;
    for (int32 I=0;I<Count;++I)
        if (const float At=I*ProveStep;Was<At && Page.Proving>=At) Page.Cues.Add({TEXT("Cave_Pencil"),.2f});
    if (Page.Proving>=(Count-1)*ProveStep+ProveLength) Rest(Page);
    else Page.Pad->Print(Page,Right,Page.Sheet);
}

int32 Paint(const FDossier& Page,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer)
{
    using namespace ShadyportHaze;
    const FVector2f View(G.GetLocalSize());
    const float S=FMath::Max(.01f,FMath::Min(View.X/1280.f,View.Y/720.f));
    const ShadyportDrumMenu::FPen Pen(G,Out,Layer,S,nullptr);
    const auto Hint=[&Pen](float X,float Mid,const FWord& Word,float A,bool bMain)
    {
        Pen.Label(X,Mid,KeyPx,Word.Key,(bMain ? ShadyportDrumMenu::Gold : Ivory).CopyWithNewOpacity(A),0,false,true);
        Pen.Note(X+ShadyportDrumMenu::FPen::Width(Word.Key,KeyPx)+KeyGap,Mid,ActionPx,Word.Action,Ivory.CopyWithNewOpacity(A),0,false,true);
    };
    if (Page.Back>.005f) Hint(ShadyportMenu::Edge,EscMid,CloseWord,Page.Back,false);
    if (CanBurn(Page)) Hint(BurnX(),EscMid,BurnWord,Page.Back,false);
    if (!Page.bOpen || Page.View.Open<1 || Page.To!=INDEX_NONE || !Page.bSpot) return Layer;
    for (int32 Way=0;Way<2;++Way)
        if (CanTurn(Page,Way))
        {
            const FVector2D At=TurnPlace(Page,Way);
            Hint(At.X,At.Y,Turns[Way],1,Way==1);
        }
    return Layer;
}

void Key(FDossier& Page,const FKey& K)
{
    if (K==EKeys::Escape) Leave(Page);
    // A second press skips the shot.
    else if (!Page.View.There()) { if (K==EKeys::Enter || K==EKeys::SpaceBar) Page.View.Fly=ShadyportWorldMap::Length; }
    else if (K==EKeys::F) Burn(Page);
    else if (K==EKeys::Q || K==EKeys::Left || K==EKeys::MouseScrollUp) Turn(Page,-1);
    else if (K==EKeys::E || K==EKeys::Right || K==EKeys::MouseScrollDown) Turn(Page,1);
}

void MouseDown(FDossier& Page,FVector2D At)
{
    using ShadyportHaze::In;
    if (In(At,ShadyportMenu::Edge-12,EscMid-16,WordWide(CloseWord)+24,32)) { Leave(Page); return; }
    if (CanBurn(Page) && In(At,BurnX()-12,EscMid-16,WordWide(BurnWord)+24,32)) { Burn(Page); return; }
    if (Page.View.Open<1 || !Page.bSpot) return;
    for (int32 Way=0;Way<2;++Way)
        if (const FVector2D Place=TurnPlace(Page,Way);CanTurn(Page,Way) && In(At,Place.X-10,Place.Y-16,WordWide(Turns[Way])+20,32))
        {
            Turn(Page,Way ? 1 : -1);
            return;
        }
}
}
