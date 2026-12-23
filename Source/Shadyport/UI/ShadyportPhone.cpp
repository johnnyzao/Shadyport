#include "ShadyportPhone.h"
#include "ShadyportDrumMenu.h"
#include "ShadyportMenu.h"
#include "ShadyportText.h"
#include "ShadyportTrust.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Slate/WidgetRenderer.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SLeafWidget.h"

namespace ShadyportPhone
{
namespace
{
    using ShadyportDrumMenu::Part;
    using ShadyportHaze::RGB;
    using ShadyportTrust::FContact;

    // Seconds the pencil takes at most, and the page: 340 by 470 units.
    constexpr float WriteLength=2.4f, PageWide=340, PageHigh=470;
    static_assert(ShadyportTrust::Limit<=40);   // two rows of marks fit above the jobs
    constexpr int32 PixelsWide=512, PixelsHigh=708;
    constexpr float EscMid=676;

    const TCHAR* const Night[]={TEXT("It's Ksum. You want to work, you start small."),TEXT("Pick a little house, nobody home."),
        TEXT("Take what shines, sell it at the dock."),TEXT("Do it clean, and we'll talk again.")};
    const TCHAR* const Quiet[]={TEXT("Next one is quiet."),TEXT("One house. Every drawer, empty."),TEXT("If the alarm goes off, you never knew me.")};
    const TCHAR* const List[]={TEXT("I need three things, from three different places."),TEXT("Cash. A lockpick. Silk."),TEXT("Don't bring me two from the same door.")};
    const TCHAR* const Done[]={TEXT("I heard. Quick hands."),TEXT("Good. That's a mark next to your name.")};
    const TCHAR* const Fail[]={TEXT("The whole street heard about it."),TEXT("I don't work with noise. That costs you.")};
    const TCHAR* const No[]={TEXT("Suit yourself. Somebody else will pick up.")};
    // In the order of ShadyportTrust::KsumJobs, like the rows of T_PhoneInk.
    const TConstArrayView<const TCHAR*> Offers[]={Night,Quiet,List};
    static_assert(UE_ARRAY_COUNT(Offers)==ShadyportTrust::JobCount);

    int32 RowOf(int32 Job)
    {
        for (int32 I=0;I<ShadyportTrust::JobCount;++I) if (ShadyportTrust::KsumJobs[I]==Job) return I;
        return 0;
    }

    struct FSheet
    {
        FContact Contact;
        int32 Marks=0,Fresh=0;
        float Time=0;
        bool bPortuguese=false;
        UTexture2D* Ink=nullptr;
    };

    // Ksum's page in pencil. White here is the paper of the notepad.
    class SPage : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SPage) {}
            SLATE_ARGUMENT(FSheet,Sheet)
        SLATE_END_ARGS()
        void Construct(const FArguments& Args) { Sheet=Args._Sheet; }
        virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(PixelsWide,PixelsHigh); }
        virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
        {
            const float K=G.GetLocalSize().X/PageWide,T=Sheet.Time;
            const FLinearColor Pencil=RGB(0x26231F),Soft=RGB(0x47423A),Faint=RGB(0x6D665B),Red=RGB(0xA3281C);
            const auto Box=[&](float X,float Y,float W,float H,const FSlateBrush* Brush,FLinearColor C)
            {
                FSlateDrawElement::MakeBox(Out,++Layer,G.ToPaintGeometry(FVector2f(W,H)*K,FSlateLayoutTransform(FVector2f(X,Y)*K)),Brush,ESlateDrawEffect::None,C);
            };
            // Part of the picture of written words, uncovered from the left. Its 512 pixels are 302 units.
            const auto Words=[&](float X,float Y,float U,float V,float W,float H,float Shown,FLinearColor C)
            {
                if (!Sheet.Ink || Shown<=0) return;
                constexpr float Unit=302.f/512;
                FSlateBrush Brush;
                Brush.SetResourceObject(Sheet.Ink);
                Brush.SetUVRegion(FBox2f(FVector2f(U/1024,V/512),FVector2f((U+W*Shown)/1024,(V+H)/512)));
                Box(X,Y,W*Shown*Unit,H*Unit,&Brush,C);
            };
            const auto Stroke=[&](TConstArrayView<FVector2f> Points,float Shown,float Wide,FLinearColor C)
            {
                if (Shown<=0) return;
                const float End=FMath::Min(Shown,1.f)*(Points.Num()-1);
                TArray<FVector2f> Way;
                for (int32 I=0;I<Points.Num() && I<=End;++I) Way.Add(Points[I]*K);
                if (const int32 At=FMath::FloorToInt32(End);At<Points.Num()-1) Way.Add(FMath::Lerp(Points[At],Points[At+1],End-At)*K);
                if (Way.Num()>1) FSlateDrawElement::MakeLines(Out,++Layer,G.ToPaintGeometry(),MoveTemp(Way),ESlateDrawEffect::None,C,true,Wide*K);
            };

            Box(0,0,PageWide,PageHigh,FCoreStyle::Get().GetBrush("WhiteBrush"),FLinearColor::White);
            Words(26,32,0,384,512,96,1,Pencil);

            // Marks in groups of five, four groups in a row; the fifth mark crosses the others. Lost ones are struck out in red until he hangs up.
            const int32 Now=Sheet.Contact.Heard,Before=Sheet.Marks;
            for (int32 I=0;I<FMath::Max(Now,Before);++I)
            {
                const int32 In=I%5;
                const float X=32+I/5%4*78,Y=98+I/20*38,W=FMath::Sin(I*7.3f)*2,Begun=.3f+(I-Before)*.38f;
                const float Shown=I<Before ? 1 : Part(T,Begun,Begun+.16f);
                if (In<4) Stroke({FVector2f(X+In*13+W,Y+W),FVector2f(X+In*13-W,Y+30-W*.6f)},Shown,3.4f,Pencil);
                else Stroke({FVector2f(X-6,Y+25+W),FVector2f(X+47,Y+4-W)},Shown,3.4f,Pencil);
                if (I<Now) continue;
                const float Left=X+In*13-7,Struck=.3f+(I-Now)*.4f;
                Stroke({FVector2f(Left,Y+8),FVector2f(Left+14,Y+13),FVector2f(Left+1,Y+18),FVector2f(Left+15,Y+23)},Part(T,Struck,Struck+.3f),3,Red);
            }

            for (int32 I=0;I<Sheet.Contact.Notes;++I)
            {
                const auto& Note=Sheet.Contact.Page[I];
                const bool bFresh=Note.Job==Sheet.Fresh,bOffer=Note.Mark==ShadyportTrust::Offered,bNew=bFresh && bOffer;
                const float Y=184+I*93,U=Sheet.bPortuguese ? 512 : 0,V=RowOf(Note.Job)*128;
                Words(37.6f,Y,U,V,512,52,bNew ? Part(T,0,.55f) : 1,bOffer ? Faint : Pencil);
                Words(37.6f,Y+30.7f,U,V+52,512,39,bNew ? Part(T,.45f,1) : 1,bOffer ? Faint : Soft);
                Words(37.6f,Y+53.7f,U,V+91,512,37,bNew ? Part(T,.95f,1.5f) : 1,bOffer ? Faint : Soft);
                const float Shown=bFresh ? Part(T,0,.22f) : 1;
                if (Note.Mark==ShadyportTrust::Taken) Stroke({FVector2f(18,Y+18),FVector2f(23,Y+25),FVector2f(32,Y+8)},Shown,3.4f,Pencil);
                else if (!bOffer)
                {
                    TArray<FVector2f,TInlineAllocator<9>> Line;
                    for (int32 P=0;P<9;++P)
                    {
                        const float Q=P/8.f;
                        Line.Emplace(38+190*Q,Y+21-18*Q*(1-Q)-2*Q*Q);
                    }
                    Stroke(Line,Shown,Note.Mark==ShadyportTrust::Done ? 3.4f : 3,Note.Mark==ShadyportTrust::Done ? Pencil : Red);
                }
            }
            return Layer;
        }
    private:
        FSheet Sheet;
    };
}

class FPad
{
public:
    FPad()
        :Renderer(false,true)
        ,Ink(LoadObject<UTexture2D>(nullptr,TEXT("/Game/Shadyport/Art/Menu/Basement/T_PhoneInk.T_PhoneInk"),nullptr,LOAD_NoWarn))
        ,Target(NewObject<UTextureRenderTarget2D>())
    {
        if (Ink.IsValid()) { Ink->SetForceMipLevelsToBeResident(60.f); Ink->WaitForStreaming(); }
        Target->ClearColor=FLinearColor::White;
        Target->InitCustomFormat(PixelsWide,PixelsHigh,PF_B8G8R8A8,true);
        Target->UpdateResourceImmediate(true);
    }
    void Write(const FPhone& P)
    {
        Renderer.DrawWidget(Target.Get(),SNew(SPage).Sheet(FSheet{P.Page,P.Marks,P.Fresh,P.Writing,P.bPortuguese,Ink.Get()}),FVector2D(PixelsWide,PixelsHigh),0.f);
    }
    UTexture* Picture() const { return Target.Get(); }
private:
    FWidgetRenderer Renderer;
    TStrongObjectPtr<UTexture2D> Ink;
    TStrongObjectPtr<UTextureRenderTarget2D> Target;
};

bool FPhone::Ringing() const { return Quiet<=0 && ShadyportTrust::Ksum().Calling(); }
UTexture* FPhone::Paper() const { return Pad ? Pad->Picture() : nullptr; }

namespace
{
    // Shows the contact as it is now. Job = the line the pencil writes; Marks = how many there were before.
    void Show(FPhone& P,const FContact& Contact,int32 Job=0,int32 Marks=INDEX_NONE)
    {
        P.Page=Contact;
        P.Fresh=Job;
        P.Marks=Marks==INDEX_NONE ? Contact.Heard : Marks;
        P.bPortuguese=ShadyportText::Portuguese();
        P.Writing=Job ? 0 : WriteLength;
        if (P.Pad) P.Pad->Write(P);
        if (Job) P.Cues.Add({TEXT("Cave_Pencil"),.315f});
    }
    void Say(FPhone& P,TConstArrayView<const TCHAR*> Speech,FPhone::EThen Then)
    {
        P.Step=EStep::Talk;
        P.Speech=Speech;
        P.Line=0;
        P.LineTime=0;
        P.Then=Then;
    }
    // First what happened in the city, then the next job.
    void Next(FPhone& P)
    {
        const FContact Before=ShadyportTrust::Ksum();
        P.Step=EStep::End;
        if (Before.Fresh)
        {
            ShadyportTrust::FNews Told;
            if (!ShadyportTrust::Change([&Told](FContact& C) { Told=C.Hear(); return Told.Job!=0; })) return;
            Show(P,ShadyportTrust::Ksum(),Told.Job,Before.Heard);
            Say(P,Told.bDone ? MakeArrayView(Done) : MakeArrayView(Fail),FPhone::EThen::Next);
        }
        else if (const int32 Job=Before.Offer())
        {
            // Only on the page: without an answer nothing is saved.
            FContact Offered=Before;
            Offered.Note();
            Show(P,Offered,Job);
            Say(P,Offers[RowOf(Job)],FPhone::EThen::Offer);
        }
        else if (P.Marks!=Before.Heard) Show(P,Before);
    }
    void Said(FPhone& P)
    {
        P.Speech={};
        if (P.Then==FPhone::EThen::Next) Next(P);
        else P.Step=P.Then==FPhone::EThen::Offer ? EStep::Offer : EStep::End;
    }
    void Answer(FPhone& P,bool bTake)
    {
        const int32 Job=P.Page.Offer();
        const bool bSaved=ShadyportTrust::Change([Job,bTake](FContact& C)
        {
            if (C.Offer()!=Job) return false;
            C.Note();
            return C.Answer(bTake);
        });
        Show(P,ShadyportTrust::Ksum(),bSaved ? Job : 0);
        P.Step=EStep::End;
        if (bSaved && !bTake) Say(P,No,FPhone::EThen::End);
    }
    void HangUp(FPhone& P)
    {
        // An offer without an answer leaves the page and waits for the next call.
        if (P.Step==EStep::Offer) Show(P,ShadyportTrust::Ksum());
        P.Step=EStep::Hanging;
    }
    void PickUp(FPhone& P)
    {
        if (P.Focus) return;
        P.Step=EStep::Lifting;
        P.Quiet=0;
        P.Cues.Add({TEXT("Cave_Key"),.36f});
    }
    void Leave(FPhone& P)
    {
        P.bOpen=false;
        P.Cues.Add({TEXT("Drum_Lap"),.13f});
    }
    void Choose(FPhone& P,int32 Line)
    {
        if (Line==P.Focus) return;
        P.Focus=Line;
        P.Cues.Add({TEXT("Drum_Turn1"),.12f});
    }
    FVector2D LineAt(const FPhone& P,int32 Line) { return FMath::Lerp(P.Spot[FirstLine],P.Spot[LastLine],double(Line)/(Lines-1)); }
    int32 LineUnder(const FPhone& P,FVector2D At)
    {
        for (int32 I=0;I<Lines && P.bSpots;++I)
            if (const FVector2D To=At-LineAt(P,I);To.X>-130 && To.X<150 && FMath::Abs(To.Y)<17) return I;
        return INDEX_NONE;
    }

    // Keys and what they do, on one line. The first is the main one.
    struct FWord { const TCHAR* Key; const TCHAR* Action; };
    constexpr float KeyPx=14.4f, ActionPx=16, KeyGap=8, WordGap=26;
    float WordWide(const FWord& Word)
    {
        using ShadyportDrumMenu::FPen;
        return FPen::Width(Word.Key,KeyPx)+KeyGap+FPen::Width(Word.Action,ActionPx,ShadyportType::EFace::Text);
    }
    float WordsWide(TConstArrayView<FWord> Words)
    {
        float All=WordGap*(Words.Num()-1);
        for (const FWord& Word : Words) All+=WordWide(Word);
        return All;
    }
    constexpr FWord OfferWords[]={{TEXT("Enter"),TEXT("Take it")},{TEXT("X"),TEXT("Refuse")}};
    constexpr FWord SkipWord[]={{TEXT("Space"),TEXT("Skip")}};
    // Below the notepad, and never out of the picture.
    FVector2D OfferPlace(const FPhone& P) { return {P.Spot[Caption].X-WordsWide(OfferWords)*.5,FMath::Min(P.Spot[Caption].Y+27,694.)}; }
}

void Open(FPhone& P)
{
    ShadyportTrust::Reload();
    P.bOpen=true;
    P.Step=EStep::Idle;
    P.Focus=0;
    P.RingIn=ShadyportWorldMap::Length+.9f;
    if (!P.Pad) P.Pad=MakeShared<FPad>();
    Show(P,ShadyportTrust::Ksum());
}

void Tick(FPhone& P,bool bNear,float Dt)
{
    using namespace ShadyportWorldMap;
    // A long frame must not swallow the shot.
    const float Step=FMath::Min(Dt,.05f),Before=P.View.Fly,Call=P.View.Call;
    P.View.Fly=FMath::Clamp(P.View.Fly+(P.bOpen ? Step : -1.2f*Step),0.f,Length);
    if (P.bOpen && Before<LampAt && P.View.Fly>=LampAt) P.Cues.Add({TEXT("Cave_Lamp"),.225f});
    if (!P.bOpen && P.View.Fly<=0) P.Pad.Reset();

    const auto Ease=[Dt](float& Value,bool bIn,float In,float Out) { Value=FMath::Clamp(Value+(bIn ? Dt/In : -Dt/Out),0.f,1.f); };
    Ease(P.Rows,!P.bOpen && P.View.Fly<NearMenu,.42f,.31f);
    Ease(P.Back,P.bOpen && P.View.Fly>=LampAt,.3f,.14f);

    if (P.Step==EStep::Lifting)
    {
        P.View.Call=FMath::Min(Call+Step,CallLength);
        if (Call<.19f && P.View.Call>=.19f) P.Cues.Add({TEXT("Cave_Lift"),.072f});
        if (P.View.Call>=CallLength) Next(P);
    }
    else if (P.Step==EStep::Hanging)
    {
        P.View.Call=FMath::Max(0.f,Call-1.35f*Step);
        if (Call>=.38f && P.View.Call<.38f) P.Cues.Add({TEXT("Cave_Down"),.081f});
        if (P.View.Call<=0)
        {
            P.Step=EStep::Idle;
            P.Quiet=3.5f;
            P.RingIn=0;
        }
    }
    else if (P.Step==EStep::Talk)
    {
        // Reading time of the shown line.
        P.LineTime+=Dt;
        if (P.LineTime>(ShadyportText::Show(P.Speech[P.Line]).Len()+8)*.062f)
        {
            P.LineTime=0;
            if (++P.Line>=P.Speech.Num()) Said(P);
        }
    }

    // The page is written again only while the pencil moves.
    if (P.Pad && P.Writing<WriteLength)
    {
        P.Writing=FMath::Min(P.Writing+Dt,WriteLength);
        P.Pad->Write(P);
    }

    if (P.Step==EStep::Idle) P.Quiet=FMath::Max(0.f,P.Quiet-Dt);
    const bool bRinging=P.Ringing(),bIdle=P.Step==EStep::Idle;
    P.Blink=FMath::Fmod(P.Blink+Dt,1.4f);
    const float Lit=!bRinging && bIdle ? 0 : bIdle && P.Blink<.7f ? .25f : 1;
    P.View.Glow=FMath::FInterpConstantTo(P.View.Glow,Lit,Dt,10.f);
    const bool bHere=P.bOpen && P.View.There();
    if (!bRinging || !bIdle || !(bHere || bNear) || (P.RingIn-=Dt)>0) return;
    // With music it rings on the bar line.
    if (P.ToBar>=0 && !P.bOnBar)
    {
        P.bOnBar=true;
        P.RingIn=P.ToBar;
        return;
    }
    P.bOnBar=false;
    P.Cues.Add({TEXT("Cave_Ring"),bHere ? .153f : .025f});
    P.RingIn=bHere ? 3.f : 15.6f;
}

int32 Paint(const FPhone& P,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer)
{
    using namespace ShadyportHaze;
    const FVector2f View(G.GetLocalSize());
    const float S=FMath::Max(.01f,FMath::Min(View.X/1280.f,View.Y/720.f));
    const ShadyportDrumMenu::FPen Pen(G,Out,Layer,S,nullptr);
    const auto Row=[&Pen](float X,float Mid,TConstArrayView<FWord> Words,float A,bool bMain=true)
    {
        for (int32 I=0;I<Words.Num();++I)
        {
            Pen.Label(X,Mid,KeyPx,Words[I].Key,(I==0 && bMain ? ShadyportDrumMenu::Gold : Ivory).CopyWithNewOpacity(A),0,false,true);
            Pen.Note(X+ShadyportDrumMenu::FPen::Width(Words[I].Key,KeyPx)+KeyGap,Mid,ActionPx,Words[I].Action,Ivory.CopyWithNewOpacity(A),0,false,true);
            X+=WordWide(Words[I])+WordGap;
        }
    };
    if (const float A=P.Back;A>.005f && (P.Step==EStep::Idle || P.Step==EStep::Offer || P.Step==EStep::End))
    {
        const FWord Esc[]={{TEXT("Esc"),P.Step==EStep::Idle ? TEXT("Back") : TEXT("Hang up")}};
        Row(ShadyportMenu::Edge,EscMid,Esc,A,false);
    }
    if (!P.bOpen || !P.View.There()) return Layer;
    if (P.Step==EStep::Idle && P.bSpots)
    {
        const float X=P.Spot[FirstLine].X+43,Mid=LineAt(P,P.Focus).Y;
        const FWord Main[]={{TEXT("Enter"),P.Ringing() ? TEXT("Pick up") : TEXT("Ksum's page")}};
        if (P.Focus) Pen.Note(X,Mid,ActionPx,TEXT("No number yet"),RGB(0xAEB3B9),0,false,true);
        else Row(X,Mid,Main,1);
    }
    else if (P.Step==EStep::Talk)
    {
        Row(640-WordsWide(SkipWord)*.5f,36,SkipWord,1);
        if (P.Speech.IsValidIndex(P.Line)) Pen.Note(640,688,21.4f,P.Speech[P.Line],Ivory,0,true,true);
    }
    else if (P.Step==EStep::Offer && P.bSpots)
    {
        const FVector2D At=OfferPlace(P);
        Row(At.X,At.Y,OfferWords,1);
    }
    return Layer;
}

void Key(FPhone& P,const FKey& K)
{
    const bool bYes=K==EKeys::Enter,bSkip=bYes || K==EKeys::SpaceBar;
    if (!P.View.There())
    {
        if (K==EKeys::Escape) Leave(P);
        else if (bSkip) P.View.Fly=ShadyportWorldMap::Length;   // a second press skips the shot
        return;
    }
    switch (P.Step)
    {
    case EStep::Idle:
        if (K==EKeys::Escape) Leave(P);
        else if (K==EKeys::Down || K==EKeys::Up) Choose(P,(P.Focus+(K==EKeys::Down ? 1 : Lines-1))%Lines);
        else if (bYes) PickUp(P);
        break;
    case EStep::Talk: if (bSkip) Said(P); break;
    case EStep::Offer:
        if (bYes) Answer(P,true);
        else if (K==EKeys::X) Answer(P,false);
        else if (K==EKeys::Escape) HangUp(P);
        break;
    case EStep::End: if (K==EKeys::Escape) HangUp(P); break;
    default: break;
    }
}

void MouseMove(FPhone& P,FVector2D At)
{
    if (P.Step!=EStep::Idle || !P.View.There()) return;
    if (const int32 Line=LineUnder(P,At);Line!=INDEX_NONE) Choose(P,Line);
}

void MouseDown(FPhone& P,FVector2D At)
{
    using ShadyportHaze::In;
    if (!P.View.There()) return;
    if (In(At,ShadyportMenu::Edge-12,EscMid-16,140,32)) { Key(P,EKeys::Escape); return; }
    if (P.Step==EStep::Talk)
    {
        const float Wide=WordsWide(SkipWord);
        if (In(At,640-Wide*.5f-12,20,Wide+24,32)) Key(P,EKeys::SpaceBar);
    }
    else if (P.Step==EStep::Idle)
    {
        const int32 Line=LineUnder(P,At);
        if (Line==INDEX_NONE) return;
        Choose(P,Line);
        PickUp(P);
    }
    else if (P.Step==EStep::Offer && P.bSpots)
    {
        const FVector2D Place=OfferPlace(P);
        const float Take=WordWide(OfferWords[0]),Refuse=WordWide(OfferWords[1]);
        if (In(At,Place.X-10,Place.Y-16,Take+20,32)) Answer(P,true);
        else if (In(At,Place.X+Take+WordGap-10,Place.Y-16,Refuse+20,32)) Answer(P,false);
    }
}
}
