#include "ShadyportSettingsWall.h"
#include "ShadyportMenu.h"
#include "ShadyportSettingsPanel.h"
#include "ShadyportText.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Slate/WidgetRenderer.h"
#include "Widgets/SLeafWidget.h"

namespace ShadyportSettingsWall
{
    using namespace ShadyportSettingsBoard;
    using namespace ShadyportSettingsPlane;
    using ShadyportType::EFace;

    namespace
    {
        // The picture covers only the plate: 1580 by 916 units, from 170 and 92.
        constexpr int32 SheetWide=2048,SheetHigh=1188;
        constexpr float SheetScale=SheetWide/1580.f;
        // The measured level of the approved preview against the room of the game, the same as in ShadyportSettingsPanel.
        constexpr float Gain=.55f;
        constexpr float EscX=ShadyportMenu::Edge*1.5f,EscY=1014,MatchEscX=868,MatchEscY=978;

        class SFace : public SLeafWidget
        {
        public:
            SLATE_BEGIN_ARGS(SFace) {}
                SLATE_ARGUMENT(const ShadyportSettingsBoard::FView*,View)
            SLATE_END_ARGS()
            void Construct(const FArguments& Args) { View=Args._View; }
            virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(SheetWide,SheetHigh); }
            virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
            {
                return ShadyportSettingsBoard::Paint(*View,G,SheetScale,FVector2f(-170,-92)*SheetScale,Out,Layer);
            }
        private:
            const ShadyportSettingsBoard::FView* View=nullptr;
        };

        void Hint(FPen& Pen,float X,float Y,const FString& Text,float A)
        {
            Pen.Z(0);
            Pen.Fill(Box(X,Y-16,46,32),Gold.CopyWithNewOpacity(A),5);
            Pen.Word(EFace::Label,X+61,Y+2,27,Text,FLinearColor(0,0,0,.7f*A));
            Pen.Z(1);
            Pen.Word(EFace::Label,X+23,Y,24,ShadyportText::Show(TEXT("Esc")),RGB(0x0F0F0F).CopyWithNewOpacity(A),.5f);
            Pen.Word(EFace::Label,X+61,Y,27,Text,FLinearColor::White.CopyWithNewOpacity(A));
        }

        // Size of a unit of 1920 by 1080 on screen, and where the picture starts.
        TPair<float,FVector2f> Fit(const FGeometry& G)
        {
            const FVector2f View(G.GetLocalSize());
            const float S=FMath::Max(.01f,FMath::Min(View.X/1920.f,View.Y/1080.f));
            return {S,(View-FVector2f(1920,1080)*S)*.5f};
        }

        // The lid turning on its hinge, as the eye in front of the panel sees it.
        void Lid(const FScreen& Screen,const FGeometry& G,float Scale,FVector2f Origin,FSlateWindowElementList& Out,int32 Layer)
        {
            constexpr int32 Across=16,Down=4;
            constexpr double HingeX=1336,HingeOut=62,Wide=1186,Top=77,High=946,Eye=3250,EyeX=746,EyeY=550;
            const double Angle=FMath::DegreesToRadians(DoorAngle(Screen.Door));
            const bool bInside=FMath::Cos(Angle)<0;
            const EPart Side=bInside ? LidIn : LidOut;
            const FBox2D& Pixels=PartOf(Side).Pixels;
            const FVector2D Picture(PartOf(LidIn).Pixels.Max.X,PartOf(LidIn).Pixels.Max.Y);
            // It loses the light while it stands on edge.
            const float Light=FMath::Lerp(.42f,1.f,float(FMath::Abs(FMath::Cos(Angle))));
            FColor Tint=FLinearColor(Light,Light,Light,Screen.Fade).ToFColor(false);
            TArray<FSlateVertex> Points;
            TArray<SlateIndex> Order;
            for (int32 J=0;J<=Down;++J) for (int32 I=0;I<=Across;++I)
            {
                const double U=double(I)/Across,V=double(J)/Down;
                const double K=Eye/(Eye-HingeOut-Wide*U*FMath::Sin(Angle));
                const FVector2D At(EyeX+(HingeX-Wide*U*FMath::Cos(Angle)-EyeX)*K,EyeY+(Top+High*V-EyeY)*K);
                const FVector2D On(FMath::Lerp(Pixels.Min.X,Pixels.Max.X,bInside ? U : 1-U),FMath::Lerp(Pixels.Min.Y,Pixels.Max.Y,V));
                Points.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(G.GetAccumulatedRenderTransform(),Origin+FVector2f(At)*Scale,
                    FVector2f(On/Picture),Tint));
            }
            for (int32 J=0;J<Down;++J) for (int32 I=0;I<Across;++I)
            {
                const int32 A=J*(Across+1)+I,B=A+Across+1;
                for (const int32 One : {A,A+1,B,A+1,B+1,B}) Order.Add(SlateIndex(One));
            }
            const auto Handle=FSlateApplication::Get().GetRenderer()->GetResourceHandle(*Screen.Pictures->Brush(Side));
            FSlateDrawElement::MakeCustomVerts(Out,Layer,Handle,Points,Order,nullptr,0,0);
        }
    }

    double Bell(double A,double B,double T)
    {
        constexpr int32 Steps=96;
        const auto Rate=[A,B](double X) { return X<=0 || X>=1 ? 0. : FMath::Pow(X,A)*FMath::Pow(1-X,B); };
        T=FMath::Clamp(T,0.,1.);
        double Part=0,Whole=0;
        for (int32 I=0;I<Steps;++I)
        {
            Part+=Rate((I+.5)/Steps*T)*T;
            Whole+=Rate((I+.5)/Steps);
        }
        return Part/Whole;
    }

    double DoorAngle(double S)
    {
        S=FMath::Clamp(S,0.,1.);
        return DoorOpen*(Bell(.9,1.7,S)+(S>.76 ? .02*FMath::Sin(UE_DOUBLE_PI*(S-.76)/.24) : 0));
    }

    class FPad
    {
    public:
        FPad() :Pictures(false),Renderer(true,true),Target(NewObject<UTextureRenderTarget2D>())
        {
            Target->ClearColor=FLinearColor::Black;
            Target->InitCustomFormat(SheetWide,SheetHigh,PF_B8G8R8A8,true);
            Target->UpdateResourceImmediate(true);
        }
        void Write(const FPanel& Panel,const FValues& Prefs,const FMotion& Motion)
        {
            const ShadyportSettingsBoard::FView View{Panel,Prefs,Motion,Pictures};
            const uint32 Now=Stamp(View);
            if (bWritten && Now==Written) return;
            Written=Now;
            bWritten=true;
            Renderer.DrawWidget(Target.Get(),SNew(SFace).View(&View),FVector2D(SheetWide,SheetHigh),0.f);
        }
        UTexture* Picture() const { return Target.Get(); }
        const FPictures& Shown() const { return Pictures; }
    private:
        FPictures Pictures;
        FWidgetRenderer Renderer;
        TStrongObjectPtr<UTextureRenderTarget2D> Target;
        uint32 Written=0;
        bool bWritten=false;
    };

    UTexture* FWall::Paper() const { return Pad ? Pad->Picture() : nullptr; }

    void Open(FWall& Wall)
    {
        Wall.bOpen=true;
        if (!Wall.Pad) Wall.Pad=MakeShared<FPad>();
    }

    void Tick(FWall& Wall,const FPanel& Panel,const FValues& Prefs,float Dt)
    {
        FView& V=Wall.View;
        // A long frame must not swallow the shot.
        const float Step=FMath::Min(Dt,.05f),Before=V.At;
        if (Wall.bOpen)
        {
            Wall.Leaving=0;
            V.At=FMath::Min(1.f,V.At+Step/1.5f);
        }
        else if (V.At>0)
        {
            // It leaves the wall quickly and settles in the menu. Halfway there is less to undo.
            if (Wall.Leaving<=0) Wall.From=V.At;
            Wall.Leaving+=Step/(1.15f*FMath::Max(.35f,Wall.From));
            V.At=Wall.Leaving>=1 ? 0.f : Wall.From*(1-FMath::Pow(Wall.Leaving,.7f));
        }
        V.Fly=V.At*ShadyportWorldMap::Length;
        const auto Ease=[Dt](float& Value,bool bIn,float In,float Out) { Value=FMath::Clamp(Value+(bIn ? Dt/In : -Dt/Out),0.f,1.f); };
        Ease(Wall.Rows,!Wall.bOpen && V.Fly<ShadyportWorldMap::NearMenu,.42f,.31f);
        Ease(Wall.Back,Wall.bOpen && V.At>=HintAt,.3f,.14f);
        if (V.At<=0)
        {
            Wall.Pad.Reset();
            V=FView();
            return;
        }
        const auto Passed=[&](float Moment) { return Before<Moment && V.At>=Moment; };
        if (Passed(LatchAt)) Wall.Cues.Add({TEXT("Latch"),.6f*Gain});
        if (Passed(LampAt)) Wall.Cues.Add({TEXT("Lamp"),.42f*Gain});
        if (Passed(StopAt)) Wall.Cues.Add({TEXT("Stop"),.6f*Gain});
        if (Before>.5f && V.At<=.5f) Wall.Cues.Add({TEXT("Shut"),.6f*Gain});
        // The lamp goes out behind the shut door.
        if (V.At<DoorAt) V.Power=-1;
        else if (V.Power>=0) V.Power+=Dt;
        else if (V.At>=LampAt) V.Power=0;
        Wall.Motion.Tick(Panel,Prefs,Dt);
        Wall.Motion.Power=V.Power;
        if (Wall.Pad && V.At>=LatchAt) Wall.Pad->Write(Panel,Prefs,Wall.Motion);
    }

    int32 Draw(const FWall& Wall,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer)
    {
        if (Wall.Back<=.005f || !Wall.Pad) return Layer;
        const auto [S,Origin]=Fit(G);
        FPen Pen(G,S,Origin,Out,Layer+1,Wall.Pad->Shown());
        Hint(Pen,EscX,EscY,ShadyportText::Show(TEXT("Back")),Wall.Back);
        return Pen.Top;
    }

    bool OnBack(FVector2D At) { return Box(EscX-18,EscY-26,210,52).IsInside(At*1.5); }

    bool FScreen::Tick(bool bOpen,const FPanel& Panel,const FValues& Prefs,float Dt)
    {
        if (!Pictures) Pictures=MakeShared<FPictures>(true);
        const float Step=FMath::Min(Dt,.05f);
        const auto Move=[Step](float& Value,bool bIn,float In,float Out) { Value=FMath::Clamp(Value+(bIn ? Step/In : -Step/Out),0.f,1.f); };
        // The shut panel arrives, then the door opens. On the way out the door shuts first.
        if (bOpen && Fade<=0) Slide=1;
        if (bOpen) { Slide=FMath::Max(0.f,Slide-Step/.09f); Move(Fade,true,.09f,1); if (Fade>=1) Move(Door,true,.32f,1); }
        else if (Door>0) Move(Door,false,1,.17f);
        else Move(Fade,false,1,.09f);
        Move(Veil,bOpen,.22f,.22f);
        Motion.Tick(Panel,Prefs,Dt);
        return bOpen || Fade>0 || Veil>0;
    }

    int32 Draw(const FScreen& Screen,const FPanel& Panel,const FValues& Prefs,const FString& City,const TCHAR* Back,
        const FGeometry& G,FSlateWindowElementList& Out,int32 Layer)
    {
        if (!Screen.Pictures) return Layer;
        const FVector2f View(G.GetLocalSize());
        const auto [S,Origin]=Fit(G);
        const auto Dark=[&Screen](float A) { return RGB(0x06090C).CopyWithNewOpacity(A*Screen.Veil); };
        // The game stays readable on the left.
        FSlateDrawElement::MakeGradient(Out,++Layer,G.ToPaintGeometry(),{{FVector2f::ZeroVector,Dark(.3f)},{FVector2f(View.X*.29f,0),Dark(.3f)},
            {FVector2f(View.X*.76f,0),Dark(.64f)},{FVector2f(View.X,0),Dark(.64f)}},Orient_Vertical);
        if (Screen.Fade>0)
        {
            const float Scale=S*float(MatchUnit);
            const FVector2f Place=Origin+FVector2f(float(MatchLeft)+26*FMath::Square(Screen.Slide),float(MatchTop))*S;
            if (Screen.Door>0) Layer=Paint({Panel,Prefs,Screen.Motion,*Screen.Pictures},G,Scale,Place,Out,Layer+1);
            else
            {
                FPen Pen(G,Scale,Place,Out,Layer+1,*Screen.Pictures);
                Pen.Part(Body,1,Screen.Fade);
                Layer=Pen.Top;
            }
            Lid(Screen,G,Scale,Place,Out,++Layer);
        }
        if (Screen.Veil<=.005f) return Layer;
        FPen Pen(G,S,Origin,Out,Layer+1,*Screen.Pictures);
        Hint(Pen,MatchEscX,MatchEscY,ShadyportText::Show(Back),Screen.Veil);
        if (!City.IsEmpty())
        {
            Pen.Z(0);
            Pen.Word(EFace::Label,1862,64,27,City,FLinearColor(0,0,0,.7f*Screen.Veil),1);
            Pen.Z(1);
            Pen.Word(EFace::Label,1862,62,27,City,FLinearColor::White.CopyWithNewOpacity(Screen.Veil),1);
        }
        return Pen.Top;
    }

    bool OnMatchBack(FVector2D At) { return Box(MatchEscX-18,MatchEscY-26,280,52).IsInside(At*1.5); }
}
