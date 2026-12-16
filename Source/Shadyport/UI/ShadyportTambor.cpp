#include "ShadyportTambor.h"
#include "ShadyportText.h"
#include "Misc/App.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtr.h"

namespace ShadyportTambor
{
    namespace
    {
        enum ESheet : int32 { Cylinder, Coin, Brass, Bill, Sheets };

        UTexture2D* Sheet(ESheet Id)
        {
            static TStrongObjectPtr<UTexture2D> Loaded[Sheets];
            constexpr const TCHAR* Names[Sheets]={TEXT("T_UiTambor"),TEXT("T_UiMoeda"),TEXT("T_UiBala"),TEXT("T_Nota")};
            if (!Loaded[Id].IsValid())
                Loaded[Id].Reset(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Shadyport/Art/Menu/Tambor/%s.%s"),Names[Id],Names[Id]),nullptr,LOAD_NoWarn));
            return Loaded[Id].Get();
        }

        // Geometry of Tools/export_tambor.py and Tools/render_tambor_ui.py, in cylinder units.
        constexpr float Rim=1.9f,Ring=1.28f,Cell=4.f,CoinCell=2.2f,CoinRim=1.06f,Hub=.8f,BrassCell=.6f,BrassRim=.22f;
        constexpr int32 Frames=8;
    }

    UTexture2D* Art(EArt Id) { return Sheet(ESheet(Id)); }

    void Warm() { for (int32 I=0;I<Sheets;++I) Sheet(ESheet(I)); }

    void FSpring::To(float Goal,float Dt,float Stiffness,float Damping)
    {
        // Small steps keep the spring stable on a slow frame.
        for (float Left=FMath::Min(Dt,.1f);Left>0;Left-=.004f)
        {
            const float H=FMath::Min(Left,.004f);
            V+=((Goal-X)*Stiffness-V*Damping)*H;
            X+=V*H;
        }
    }

    float FClock::Tick()
    {
        if (Frame==GFrameCounter) { bFresh=false; return 0; }
        bFresh=Frame==0 || GFrameCounter-Frame>8;
        Frame=GFrameCounter;
        const float Dt=bFresh ? 0.f : FMath::Min(float(FApp::GetDeltaTime()),.1f);
        Time+=Dt;
        return Dt;
    }

    float RowLeft(float Middle)
    {
        return HubX+FMath::Sqrt(FMath::Max(0.f,FMath::Square(HubR+24)-FMath::Square(Middle-HubY)));
    }

    float RowSpin(int32 Row,float Middle)
    {
        return FMath::Atan2(RowLeft(Middle)-HubX,HubY-Middle)-Row*Notch;
    }

    float FPen::Width(const FString& Source,float Px,ShadyportType::EFace Face)
    {
        return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(ShadyportText::Show(Source),ShadyportType::Font(Face,Px*.75f)).X;
    }

    void FPen::Mesh(const TArray<FVector2f>& Points,const TArray<FLinearColor>& Colors,const TArray<uint32>& Order,
        const FSlateBrush* Brush,const TArray<FVector2f>* UV) const
    {
        TArray<FSlateVertex> Vertices;
        TArray<SlateIndex> Indices;
        Vertices.Reserve(Points.Num());
        Indices.Reserve(Order.Num());
        for (int32 I=0;I<Points.Num();++I)
            Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(G.GetAccumulatedRenderTransform(),Origin+Points[I]*S,
                UV ? (*UV)[I] : FVector2f::ZeroVector,Colors[I].ToFColor(true)));
        for (const uint32 I : Order) Indices.Add(SlateIndex(I));
        const auto Handle=FSlateApplication::Get().GetRenderer()->GetResourceHandle(Brush ? *Brush : *FCoreStyle::Get().GetBrush("WhiteBrush"));
        if (!Brush || Handle.IsValid()) FSlateDrawElement::MakeCustomVerts(Out,++L,Handle,Vertices,Indices,nullptr,0,0);
    }

    void FPen::Shape(const TArray<FVector2f>& Outline,FLinearColor Top,FLinearColor Bottom) const
    {
        const int32 N=Outline.Num();
        if (N<3) return;
        FVector2f Middle=FVector2f::ZeroVector;
        float Low=MAX_flt,High=-MAX_flt;
        for (const FVector2f& P : Outline) { Middle+=P/N; Low=FMath::Min(Low,P.Y); High=FMath::Max(High,P.Y); }
        const auto Tint=[&](float Y) { return FMath::Lerp(Top,Bottom,(Y-Low)/FMath::Max(.01f,High-Low)); };
        const float Screen=FMath::Max(.01f,S*float(G.GetAccumulatedLayoutTransform().GetScale()));
        const float Soft=.5f/Screen;
        TArray<FVector2f> Points={Middle};
        TArray<FLinearColor> Colors={Tint(Middle.Y)};
        TArray<uint32> Order;
        for (int32 I=0;I<N;++I)
        {
            const FVector2f A=(Outline[I]-Outline[(I+N-1)%N]).GetSafeNormal(),B=(Outline[(I+1)%N]-Outline[I]).GetSafeNormal();
            FVector2f Away(A.Y+B.Y,-A.X-B.X);
            Away=Away.GetSafeNormal();
            if ((Outline[I]-Middle).Dot(Away)<0) Away*=-1;
            Points.Add(Outline[I]-Away*Soft);
            Points.Add(Outline[I]+Away*Soft);
            Colors.Add(Tint(Outline[I].Y));
            Colors.Add(Tint(Outline[I].Y).CopyWithNewOpacity(0));
            const uint32 In=1+2*I,Next=1+2*((I+1)%N);
            Order.Append({0,In,Next,In,In+1,Next+1,In,Next+1,Next});
        }
        Mesh(Points,Colors,Order);
    }

    void FPen::Round(float X,float Y,float W,float H,float Alpha) const
    {
        if (Alpha<=.005f || W<=8) return;
        using ShadyportBruma::RGB;
        const float Tip=FMath::Min(H*1.05f,W*.45f),Neck=X+W-Tip,Middle=Y+H*.5f;
        const auto Fade=[Alpha](FLinearColor C) { C.A*=Alpha; return C; };
        TArray<FVector2f> Nose={{Neck-.5f,Y}};
        for (int32 I=0;I<=14;++I)
        {
            const float U=I/14.f;
            Nose.Add({Neck+Tip*U,Middle-H*.5f*(1-FMath::Pow(U,2.2f))});
        }
        for (int32 I=13;I>=0;--I)
        {
            const float U=I/14.f;
            Nose.Add({Neck+Tip*U,Middle+H*.5f*(1-FMath::Pow(U,2.2f))});
        }
        Nose.Add({Neck-.5f,Y+H});
        Shape(Nose,Fade(RGB(0xE98A4C)),Fade(RGB(0xB4532A)));
        Shape({{X,Y},{Neck,Y},{Neck,Y+H},{X,Y+H}},Fade(RGB(0xFFD24A)),Fade(RGB(0xF2A60C)));
        Box(X,Y+H*.09f,Neck-X,FMath::Max(1.f,H*.05f),Fade(FLinearColor(1,1,1,.45f)));
        Box(Neck-2,Y,2,H,Fade(Ink.CopyWithNewOpacity(.35f)));
        // Extractor groove.
        Box(X+H*.13f,Y,FMath::Max(1.5f,H*.06f),H,Fade(Ink.CopyWithNewOpacity(.42f)));
    }

    void FPen::Brass(FVector2f C,float R,float Alpha) const
    {
        UTexture2D* Tex=Sheet(ESheet::Brass);
        if (!Tex || Alpha<=.005f) return;
        FSlateBrush Brush;
        Brush.SetResourceObject(Tex);
        const float Side=R*BrassCell/BrassRim;
        FSlateDrawElement::MakeBox(Out,++L,At(C.X-Side*.5f,C.Y-Side*.5f,Side,Side),&Brush,ESlateDrawEffect::None,FLinearColor(1,1,1,Alpha));
    }

    void FPen::Wheel(FVector2f C,float R,float Spin,uint32 Loaded,float Alpha,float Flip,bool bCoin) const
    {
        UTexture2D* Tex=Sheet(Cylinder);
        if (!Tex || Alpha<=.005f) return;
        // Soft contact shadow on the wall.
        if (R>80)
            for (int32 I=0;I<9;++I)
            {
                const float Grow=R*(.99f+I*.022f);
                Box(C.X-Grow+R*.06f,C.Y-Grow+R*.09f,Grow*2,Grow*2,FLinearColor(0,0,0,.075f*Alpha),Grow);
            }
        const float Phase=FMath::Fmod(FMath::Fmod(Spin,Notch)+Notch,Notch),One=Notch/Frames;
        const int32 Near=FMath::RoundToInt(Phase/One);
        const float Rest=Phase-Near*One;
        const int32 Id=Near%Frames;
        FSlateBrush Brush;
        Brush.SetResourceObject(Tex);
        const FVector2f Start(float(Id%4)/4,float(Id/4)/2);
        Brush.SetUVRegion(FBox2f(Start,Start+FVector2f(.25f,.5f)));
        const float Side=R*Cell/Rim;
        FSlateDrawElement::MakeRotatedBox(Out,++L,At(C.X-Side*.5f,C.Y-Side*.5f,Side,Side),&Brush,ESlateDrawEffect::None,
            Rest,TOptional<FVector2f>(),FSlateDrawElement::RelativeToElement,FLinearColor(1,1,1,Alpha));
        for (int32 I=0;I<Chambers;++I)
            if (Loaded & (1u<<I))
            {
                const float Angle=Spin+I*Notch;
                Brass(C+FVector2f(FMath::Sin(Angle),-FMath::Cos(Angle))*(R*Ring/Rim),R*BrassRim*1.2f/Rim,Alpha);
            }
        if (UTexture2D* Face=Sheet(ESheet::Coin); Face && bCoin)
        {
            FSlateBrush Disc;
            Disc.SetResourceObject(Face);
            const float Turn=FMath::Cos(Flip),H=R*Hub/Rim*CoinCell/CoinRim,W=H*FMath::Max(.04f,FMath::Abs(Turn));
            const float Light=.55f+.45f*FMath::Abs(Turn);
            FSlateDrawElement::MakeBox(Out,++L,At(C.X-W*.5f,C.Y-H*.5f,W,H),&Disc,ESlateDrawEffect::None,FLinearColor(Light,Light,Light,Alpha));
        }
    }

    void FPen::Flash(FVector2f C,float R,float Alpha) const
    {
        if (R<=1 || Alpha<=.005f) return;
        // Soft glow, thin rays and a hot core.
        constexpr int32 N=28;
        const auto Glow=[&](float Size,FLinearColor Middle,FLinearColor Edge)
        {
            TArray<FVector2f> Points={C};
            TArray<FLinearColor> Colors={Middle};
            TArray<uint32> Order;
            for (int32 I=0;I<N;++I)
            {
                const float A=UE_TWO_PI*I/N;
                Points.Add(C+FVector2f(FMath::Cos(A),FMath::Sin(A))*Size);
                Colors.Add(Edge);
                Order.Append({0u,uint32(1+I),uint32(1+(I+1)%N)});
            }
            Mesh(Points,Colors,Order);
        };
        const FLinearColor Hot(1,.95f,.8f,Alpha),Warm=ShadyportBruma::RGB(0xFFB52E,Alpha);
        Glow(R*1.5f,Warm.CopyWithNewOpacity(.7f*Alpha),Warm.CopyWithNewOpacity(0));
        FRandomStream Random(4);
        TArray<FVector2f> Points;
        TArray<FLinearColor> Colors;
        TArray<uint32> Order;
        for (int32 I=0;I<13;++I)
        {
            const float A=UE_TWO_PI*(I+.6f*Random.FRand())/13,Size=R*Random.FRandRange(.7f,1.7f);
            const FVector2f Way(FMath::Cos(A),FMath::Sin(A)),Side(-Way.Y,Way.X);
            const uint32 Base=Points.Num();
            Points.Append({C+Side*R*.1f,C+Way*Size,C-Side*R*.1f});
            Colors.Append({Hot,Warm.CopyWithNewOpacity(0),Hot});
            Order.Append({Base,Base+1,Base+2});
        }
        Mesh(Points,Colors,Order);
        Glow(R*.55f,Hot,Hot.CopyWithNewOpacity(0));
        Glow(R*.3f,Hot,Hot.CopyWithNewOpacity(0));
    }

    void FPen::Bills(FVector2f From,float T,int32 Count,int32 Seed) const
    {
        constexpr float Life=1.5f;
        UTexture2D* Tex=Sheet(Bill);
        if (!Tex || T<=0 || T>=Life) return;
        static FSlateBrush Brush;
        Brush.SetResourceObject(Tex);
        FRandomStream Random(Seed);
        TArray<FVector2f> Points,UV;
        TArray<FLinearColor> Colors;
        TArray<uint32> Order;
        const float Drag=(1-FMath::Exp(-2.1f*T))/2.1f;
        for (int32 I=0;I<Count;++I)
        {
            const float Angle=Random.FRandRange(-1.25f,.75f),Speed=Random.FRandRange(260.f,760.f);
            const FVector2f Centre=From+FVector2f(FMath::Cos(Angle),FMath::Sin(Angle))*Speed*Drag+FVector2f(0,190*T*T);
            const FVector3f Spin(Random.FRandRange(-7.f,7.f),Random.FRandRange(-7.f,7.f),Random.FRandRange(-4.f,4.f));
            const FVector3f Turn(Random.FRandRange(0.f,6.f),Random.FRandRange(0.f,6.f),Random.FRandRange(0.f,6.f));
            const FVector3f A=Turn+Spin*Drag*1.4f;
            const float Size=Random.FRandRange(34.f,52.f),Alpha=FMath::Min(1.f,T*14)*(1-Smooth(T,Life*.6f,Life));
            const FQuat4f Q=FQuat4f(FVector3f::ZAxisVector,A.Z)*FQuat4f(FVector3f::YAxisVector,A.Y)*FQuat4f(FVector3f::XAxisVector,A.X);
            const float Light=.62f+.38f*FMath::Abs(Q.RotateVector(FVector3f::ZAxisVector).Z);
            const uint32 Base=Points.Num();
            for (int32 K=0;K<4;++K)
            {
                const FVector2f Corner(K==0 || K==3 ? 0.f : 1.f,K<2 ? 0.f : 1.f);
                const FVector3f P=Q.RotateVector(FVector3f((Corner.X-.5f)*Size,(Corner.Y-.5f)*Size*.449f,0));
                Points.Add(Centre+FVector2f(P.X,P.Y)*(1+P.Z/300));
                UV.Add(Corner);
                Colors.Add(FLinearColor(Light,Light,Light,Alpha));
            }
            Order.Append({Base,Base+1,Base+2,Base,Base+2,Base+3});
        }
        Mesh(Points,Colors,Order,&Brush,&UV);
    }

    void FPen::Barrel(FVector2f C,float R) const
    {
        constexpr int32 N=72;
        const float Far=3200;
        if (R>=Far) return;
        const auto Band=[&](float A,float B,FLinearColor Inner,FLinearColor Outer)
        {
            TArray<FVector2f> Points;
            TArray<FLinearColor> Colors;
            TArray<uint32> Order;
            for (int32 I=0;I<N;++I)
            {
                const float Angle=UE_TWO_PI*I/N;
                const FVector2f Way(FMath::Cos(Angle),FMath::Sin(Angle));
                Points.Append({C+Way*A,C+Way*B});
                Colors.Append({Inner,Outer});
                const uint32 P=2*I,Q=2*((I+1)%N);
                Order.Append({P,P+1,Q+1,P,Q+1,Q});
            }
            Mesh(Points,Colors,Order);
        };
        R=FMath::Max(1.f,R);
        const float Wall=R*1.16f;
        Band(R-1,R,Deep.CopyWithNewOpacity(0),Deep);
        Band(R,Far,Deep,Deep);
        // Lit lip and rifling.
        Band(R,Wall,ShadyportBruma::RGB(0x4A5E76),ShadyportBruma::RGB(0x0E1826));
        for (int32 I=0;I<6;++I)
        {
            const float A=UE_TWO_PI*I/6+R*.004f;
            const auto On=[&](float Q,float Turn) { return C+FVector2f(FMath::Cos(A+Turn),FMath::Sin(A+Turn))*Q; };
            Shape({On(R,0),On(R,.2f),On(Wall,.32f),On(Wall,.12f)},Deep.CopyWithNewOpacity(.6f),Deep.CopyWithNewOpacity(.6f));
        }
    }

    void FPen::Heading(const TCHAR* Name,float Spin,float Alpha,float Mid) const
    {
        Wheel({118,Mid},40,Spin,255,Alpha);
        Title(176,Mid,46,ShadyportType::Upper(ShadyportText::Show(Name)),ShadyportBruma::Ivory.CopyWithNewOpacity(Alpha),0,false,true);
    }

    void FPen::Hints(float X,float Mid,TConstArrayView<FHint> List,bool bRight,float Alpha) const
    {
        constexpr float KeyPx=13,ActionPx=14,Pad=8,Inner=7,Next=20;
        const auto Cap=[&](const FHint& H) { return FMath::Max(24.f,Width(H.Key,KeyPx)+Pad*2); };
        float Total=-Next;
        for (const FHint& H : List) Total+=Cap(H)+Inner+Width(H.Action,ActionPx)+Next;
        if (bRight) X-=Total;
        for (const FHint& H : List)
        {
            const float W=Cap(H);
            const FSlateRoundedBoxBrush Brush(FLinearColor::White,4.f,FLinearColor(1,1,1,.34f*Alpha),1.f);
            FSlateDrawElement::MakeBox(Out,++L,At(X,Mid-12,W,24),&Brush,ESlateDrawEffect::None,Deep.CopyWithNewOpacity(.6f*Alpha));
            Label(X+W*.5f,Mid,KeyPx,H.Key,ShadyportBruma::Ivory.CopyWithNewOpacity(Alpha),0,true);
            X+=W+Inner;
            Label(X,Mid,ActionPx,H.Action,ShadyportBruma::Ivory.CopyWithNewOpacity(.82f*Alpha),0,false,true);
            X+=Width(H.Action,ActionPx)+Next;
        }
    }

    void FShot::Paint(const FPen& Pen) const
    {
        if (T>=1.5f) return;
        const float Middle=Y+H*.5f;
        Pen.Bills({X+12,Middle},T,9,7+int32(Y));
        if (T<.34f)
        {
            const float Run=1900*FMath::Square(T/.34f)+260*T,Fade=1-Smooth(T,.1f,.34f);
            Pen.Shape({{X,Middle-H*.1f},{X+Run+W*.5f,Middle-H*.36f},{X+Run+W*.5f,Middle+H*.36f},{X,Middle+H*.1f}},
                Gold.CopyWithNewOpacity(.5f*Fade),Copper.CopyWithNewOpacity(.4f*Fade));
            Pen.Round(X+Run,Y,W,H);
        }
        if (T<.13f) Pen.Flash({X-4,Middle},90+900*T,1-Part(T,.05f,.13f));
    }
}
