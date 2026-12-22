#include "ShadyportWorldMap.h"
#include "ShadyportPixels.h"
#include "ShadyportHaze.h"
#include "ShadyportDrumMenu.h"
#include "Async/ParallelFor.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Texture2D.h"
#include "Layout/Clipping.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

namespace ShadyportWorldMap
{
namespace
{
    constexpr int32 TW = Width, TH = Height;
    constexpr double Tau = UE_DOUBLE_TWO_PI;

    struct FPlace { double U, V; const TCHAR* Name; const TCHAR* Sub; const TCHAR* Line1; const TCHAR* Line2; const TCHAR* Cta; };
    const FPlace Places[PlaceCount] = {
        {.585, .405, TEXT("Marina"), TEXT("COMBAT CITY"),
            TEXT("A yacht basin, a hillside and a fishing peninsula."), TEXT("Sell your loot at the marina dock."), TEXT("Enter the Marina")},
        {.255, .33, TEXT("My Base"), TEXT("EMPTY LOT"),
            TEXT("Private base, off the servers."), TEXT("Location still to be chosen."), TEXT("Enter base")},
        {.545, .52, TEXT("Porto/Gaia"), TEXT("COMBAT CITY"),
            TEXT("Two riverbanks, three bridges and narrow streets."), TEXT("Sell your loot at either dock."), TEXT("Enter Porto/Gaia")},
        {.40, .70, TEXT("TestZone"), TEXT("FREE PRACTICE"),
            TEXT("Try weapons and vehicles."), TEXT("The equipment is free."), TEXT("Enter TestZone")},
    };

    // Same noise as the preview (mapa.js): integer hash, 3D value noise and fbm.
    double Hash(int32 X, int32 Y, int32 Z)
    {
        uint32 H = (uint32(X) * 374761393u) ^ (uint32(Y) * 668265263u) ^ (uint32(Z) * 1274126177u);
        H = (H ^ (H >> 13)) * 1274126177u;
        return double(H ^ (H >> 16)) / 4294967296.0;
    }
    double Sm(double T) { return T * T * (3 - 2 * T); }
    double Lerp(double A, double B, double T) { return A + (B - A) * T; }
    double Value(double X, double Y, double Z)
    {
        const int32 XI = FMath::FloorToInt32(X), YI = FMath::FloorToInt32(Y), ZI = FMath::FloorToInt32(Z);
        const double U = Sm(X - XI), V = Sm(Y - YI), W = Sm(Z - ZI);
        const double A = Lerp(Lerp(Hash(XI, YI, ZI), Hash(XI + 1, YI, ZI), U), Lerp(Hash(XI, YI + 1, ZI), Hash(XI + 1, YI + 1, ZI), U), V);
        const double B = Lerp(Lerp(Hash(XI, YI, ZI + 1), Hash(XI + 1, YI, ZI + 1), U), Lerp(Hash(XI, YI + 1, ZI + 1), Hash(XI + 1, YI + 1, ZI + 1), U), V);
        return Lerp(A, B, W);
    }
    double Fbm(double X, double Y, double Z, int32 Octaves = 6)
    {
        double A = .5, F = 1, S = 0;
        for (int32 I = 0; I < Octaves; ++I) { S += A * Value(X * F + I * 31.7, Y * F + I * 11.3, Z * F); F *= 2.07; A *= .5; }
        return S;
    }
    FVector Sphere(double U, double V)
    {
        const double Lon = U * Tau, Lat = (.5 - V) * UE_DOUBLE_PI;
        return FVector(FMath::Cos(Lat) * FMath::Cos(Lon), FMath::Cos(Lat) * FMath::Sin(Lon), FMath::Sin(Lat));
    }
    struct FAnchor { FVector P; double R2, S; };

    struct FRGB { double R, G, B; };
    FRGB Hex(uint32 C) { return {double(C >> 16), double((C >> 8) & 255), double(C & 255)}; }
    FRGB Mix(FRGB A, FRGB B, double T) { return {Lerp(A.R, B.R, T), Lerp(A.G, B.G, T), Lerp(A.B, B.B, T)}; }
    FRGB Ramp(double T)
    {
        static const TPair<double, uint32> Stops[] = {{0, 0x8ca05a}, {.3, 0x6c8445}, {.55, 0x8d826a}, {.8, 0xa49c8c}, {1, 0xf0efe9}};
        T = FMath::Clamp(T, 0., 1.);
        for (int32 K = 1; K < UE_ARRAY_COUNT(Stops); ++K)
            if (T <= Stops[K].Key)
                return Mix(Hex(Stops[K - 1].Value), Hex(Stops[K].Value), (T - Stops[K - 1].Key) / (Stops[K].Key - Stops[K - 1].Key));
        return Hex(Stops[UE_ARRAY_COUNT(Stops) - 1].Value);
    }
    uint8 Byte(double V) { return uint8(FMath::Clamp(FMath::RoundToInt(V), 0, 255)); }

    // Distance (in texture pixels) to the edge of the nearest hexagonal cell, as in the preview grid.
    double HexEdge(double X, double Y)
    {
        constexpr double R = 18, Apothem = R * 0.8660254037844386, Step = 1.7320508075688772 * R;
        const int32 Row0 = FMath::FloorToInt32(Y / (1.5 * R));
        double Best = 1e9, BX = 0, BY = 0;
        for (int32 Row = Row0 - 1; Row <= Row0 + 1; ++Row)
        {
            const double Shift = (Row & 1) ? Step * .5 : 0, CY = Row * 1.5 * R;
            const int32 Col0 = FMath::FloorToInt32((X - Shift) / Step);
            for (int32 Col = Col0 - 1; Col <= Col0 + 1; ++Col)
            {
                const double CX = Col * Step + Shift, D = FMath::Square(X - CX) + FMath::Square(Y - CY);
                if (D < Best) { Best = D; BX = X - CX; BY = Y - CY; }
            }
        }
        const double P = FMath::Max3(FMath::Abs(BX), FMath::Abs(BX * .5 + BY * 0.8660254037844386), FMath::Abs(-BX * .5 + BY * 0.8660254037844386));
        return Apothem - P;
    }

    UTexture2D* Upload(int32 W, int32 H, TArray<uint8>&& Bytes)
    {
        UTexture2D* Tex = ShadyportPixels::CreateDynamicRGBA(W, H);
        if (!Tex) return nullptr;
        Tex->Filter = TF_Trilinear;
        ShadyportPixels::UploadTexture(Tex, W, H, MoveTemp(Bytes));
        return Tex;
    }

    // View: covers the screen and never shows past the texture.
    double Cover(const FVector2D& View) { return FMath::Max(View.X / TW, View.Y / TH); }
    void Clamp(FMap& M)
    {
        M.Zoom = FMath::Clamp(M.Zoom, 1., 5.);
        const double S = Cover(M.View) * M.Zoom, HW = M.View.X * .5 / S, HH = M.View.Y * .5 / S;
        M.CX = FMath::Clamp(M.CX, HW, TW - HW);
        M.CY = FMath::Clamp(M.CY, HH, TH - HH);
    }
    FVector2D Project(const FMap& M, double U, double V)
    {
        const double S = Cover(M.View) * M.Zoom;
        return FVector2D((U * TW - M.CX) * S + M.View.X * .5, (V * TH - M.CY) * S + M.View.Y * .5);
    }
    float UiScale(const FVector2D& View) { return FMath::Max(.01f, float(FMath::Min(View.X / 1280., View.Y / 720.))); }
    FVector2D Design(const FVector2D& View, FVector2D Local)
    {
        const float S = UiScale(View);
        return (Local - View * .5) / S + FVector2D(640, 360);
    }
    void Go(FMap& M, double Zoom, double X, double Y, double Length = .7)
    {
        M.FromZoom = M.Zoom; M.FromX = M.CX; M.FromY = M.CY;
        M.ToZoom = Zoom; M.ToX = X; M.ToY = Y;
        M.TweenT = 0; M.TweenLength = Length;
    }
    void FocusOn(FMap& M, int32 Place)
    {
        const int32 Before = M.Focus;
        M.Focus = Place >= 0 && Place < PlaceCount ? Place : INDEX_NONE;
        if (M.Focus != Before) M.Cue = M.Focus == INDEX_NONE ? ShadyportSfx::EMenu::Back : ShadyportSfx::EMenu::Place;
        if (M.Focus == INDEX_NONE) Go(M, 1, TW * .5, TH * .46);
        else Go(M, 2.6, Places[M.Focus].U * TW, Places[M.Focus].V * TH);
    }
    int32 PinAt(const FMap& M, FVector2D Local)
    {
        const float S = UiScale(M.View);
        for (int32 I = 0; I < PlaceCount; ++I)
            if (FVector2D::Distance(Project(M, Places[I].U, Places[I].V), Local) < 28 * S) return I;
        return INDEX_NONE;
    }

    // Controls in 1280×720 coordinates
    struct FButton { float X, Y, W, H; };
    const FButton ViewButtons[PlaceCount + 1] = {{412, 652, 78, 36}, {494, 652, 70, 36}, {568, 652, 142, 36}, {714, 652, 120, 36}, {838, 652, 100, 36}};
    const FButton ZoomOut = {1090, 652, 36, 36}, ZoomIn = {1166, 652, 36, 36};
    const FButton CardButton = {912, 404, 270, 44}, CardClose = {1170, 262, 26, 26};
    bool Inside(const FButton& B, FVector2D D) { return D.X >= B.X && D.X < B.X + B.W && D.Y >= B.Y && D.Y < B.Y + B.H; }

    EResult Enter(FMap& M)
    {
        if (M.Focus == INDEX_NONE || M.Entering != INDEX_NONE) return EResult::None;
        M.Entering = M.Focus;
        M.Cue = ShadyportSfx::EMenu::Fire;
        Go(M, 5, Places[M.Focus].U * TW, Places[M.Focus].V * TH, .9);
        return EResult::None;
    }
}

const TCHAR* Name(int32 Place) { return Place >= 0 && Place < PlaceCount ? Places[Place].Name : TEXT(""); }

void Build(UTexture2D*& Terrain, UTexture2D*& Fog)
{
    static const FAnchor Anchors[] = {
        {Sphere(.535, .44), .30 * .30, .5}, {Sphere(.585, .405), .05 * .05, .16}, {Sphere(.603, .402), .05 * .05, -1.1}, {Sphere(.612, .43), .05 * .05, -.6},
        {Sphere(.22, .36), .24 * .24, .48}, {Sphere(.255, .33), .05 * .05, .14},
        {Sphere(.42, .38), .20 * .20, -.55}, {Sphere(.80, .64), .26 * .26, .3}, {Sphere(.40, .72), .22 * .22, .2},
        {Sphere(.90, .24), .2 * .2, .2}, {Sphere(.08, .62), .22 * .22, .22},
    };
    TArray<float> H;
    H.SetNumUninitialized(TW * TH);
    ParallelFor(TH, [&](int32 J)
    {
        for (int32 I = 0; I < TW; ++I)
        {
            const FVector P = Sphere(double(I) / TW, double(J) / TH);
            double V = (Fbm(P.X * 1.8 + 5, P.Y * 1.8, P.Z * 1.8) - .56) * 2.3;
            V += .22 * (1 - FMath::Abs(2 * Fbm(P.X * 5, P.Y * 5 + 9, P.Z * 5, 4) - 1)) - .11;
            for (const FAnchor& A : Anchors) V += A.S * FMath::Exp(-FVector::DistSquared(P, A.P) / A.R2);
            V -= .45 * FMath::Pow(FMath::Abs(P.Z), 6.);
            H[J * TW + I] = float(V);
        }
    });
    const auto At = [&](int32 I, int32 J) { return H[FMath::Clamp(J, 0, TH - 1) * TW + ((I % TW) + TW) % TW]; };

    TArray<uint8> Bytes;
    Bytes.SetNumUninitialized(TW * TH * 4);
    ParallelFor(TH, [&](int32 J)
    {
        for (int32 I = 0; I < TW; ++I)
        {
            const double V = At(I, J), S = FMath::Clamp(.55 + (-(At(I + 1, J) - At(I - 1, J)) - (At(I, J + 1) - At(I, J - 1))) * 9, 0., 1.);
            const double Grain = (Hash(I, J, 7) - .5) * 10;
            FRGB C;
            if (V > 0)
            {
                const bool Forest = Value(I * .05, J * .05, 3) > .62 && V > .06 && V < .35;
                const FRGB B = V < .025 ? Hex(0xd9c99b) : Forest ? Hex(0x3f5a34) : Ramp(V * 1.4);
                const double K = .62 + .55 * S;
                C = {B.R * K + Grain, B.G * K + Grain, B.B * K + Grain};
            }
            else
            {
                const double T = FMath::Pow(FMath::Min(1., -V * 3), .6);
                const FRGB B = Mix(Hex(0x3fa3a0), Hex(0x16485a), T);
                C = {B.R + Grain * .5, B.G + Grain * .5, B.B + Grain * .5};
            }
            const double Line = .16 * FMath::Clamp(1 - HexEdge(I + .5, J + .5) / .9, 0., 1.);
            C = Mix(C, {12, 23, 38}, Line);
            uint8* O = &Bytes[(J * TW + I) * 4];
            O[0] = Byte(C.B); O[1] = Byte(C.G); O[2] = Byte(C.R); O[3] = 255;
        }
    });
    Terrain = Upload(TW, TH, MoveTemp(Bytes));

    constexpr int32 FW = TW / 4, FH = TH / 4;
    TArray<uint8> Mist;
    Mist.SetNumUninitialized(FW * FH * 4);
    ParallelFor(FH, [&](int32 J)
    {
        for (int32 I = 0; I < FW; ++I)
        {
            double A = 1;
            for (int32 K = 0; K < PlaceCount; ++K)
            {
                const double R = FMath::Sqrt(FMath::Square(I - Places[K].U * FW) + FMath::Square(J - Places[K].V * FH)) / (K == Home ? 16 : 26);
                A = FMath::Min(A, Sm(FMath::Clamp((R - .55) / .6 + (Fbm(I * .12, J * .12, 5, 3) - .5), 0., 1.)));
            }
            const double N = Fbm(I * .06, J * .06, 1, 4);
            uint8* O = &Mist[(J * FW + I) * 4];
            O[0] = Byte(38 + N * 50); O[1] = Byte(23 + N * 44); O[2] = Byte(12 + N * 40); O[3] = Byte(A * 235);
        }
    });
    Fog = Upload(FW, FH, MoveTemp(Mist));
    UE_LOG(LogTemp, Display, TEXT("SHADYPORT_MAP build marina=%.3f home=%.3f twin=%.3f testzone=%.3f"), At(Places[Marina].U * TW, Places[Marina].V * TH),
        At(Places[Home].U * TW, Places[Home].V * TH), At(Places[Twin].U * TW, Places[Twin].V * TH),
        At(Places[TestZone].U * TW, Places[TestZone].V * TH));
}

void Open(FMap& Map)
{
    const FVector2D View = Map.View;
    Map = FMap();
    Map.View = View;
    Map.FromX = Map.ToX = Map.CX;
    Map.FromY = Map.ToY = Map.CY;
}

EResult Tick(FMap& M, float Dt)
{
    M.Time += Dt;
    if (M.TweenT < 1)
    {
        M.TweenT = FMath::Min(1., M.TweenT + Dt / M.TweenLength);
        const double E = 1 - FMath::Pow(1 - M.TweenT, 3.);
        M.Zoom = Lerp(M.FromZoom, M.ToZoom, E);
        M.CX = Lerp(M.FromX, M.ToX, E);
        M.CY = Lerp(M.FromY, M.ToY, E);
    }
    Clamp(M);
    if (M.Entering != INDEX_NONE && M.TweenT >= 1)
    {
        const int32 Place = M.Entering;
        M.Entering = INDEX_NONE;
        return Place == Marina ? EResult::EnterMarina : Place == Twin ? EResult::EnterTwin :
            Place == TestZone ? EResult::EnterTestZone : EResult::EnterHome;
    }
    return EResult::None;
}

int32 Paint(const FMap& M, UTexture2D* Terrain, UTexture2D* Mist, const FGeometry& G, FSlateWindowElementList& Out, int32 Layer)
{
    using namespace ShadyportHaze;
    const FLinearColor Brass = ShadyportDrumMenu::Gold;
    const FVector2D View = G.GetLocalSize();
    M.View = View;
    const float S = UiScale(View);
    const double Scale = Cover(View) * M.Zoom;
    const auto Px = [&](double X, double Y, double W, double H)
    {
        return G.ToPaintGeometry(FVector2f(W, H), FSlateLayoutTransform(FVector2f(X, Y)));
    };
    const auto Disc = [&](FVector2D C, double R, FLinearColor Fill, FLinearColor Ring = FLinearColor::Transparent, float Border = 0)
    {
        const FSlateRoundedBoxBrush Brush(FLinearColor::White, float(R), Ring, Border);
        FSlateDrawElement::MakeBox(Out, ++Layer, Px(C.X - R, C.Y - R, R * 2, R * 2), &Brush, ESlateDrawEffect::None, Fill);
    };
    const auto Lines = [&](TArray<FVector2f> Points, FLinearColor Tint, float LineWidth)
    {
        FSlateDrawElement::MakeLines(Out, ++Layer, Px(0, 0, 1, 1), MoveTemp(Points), ESlateDrawEffect::None, Tint, true, LineWidth);
    };
    const auto Fill = [&](double X, double Y, double W, double H, FLinearColor C)
    {
        FSlateDrawElement::MakeBox(Out, ++Layer, Px(X, Y, W, H), FCoreStyle::Get().GetBrush("WhiteBrush"), ESlateDrawEffect::None, C);
    };

    Out.PushClip(FSlateClippingZone(G));
    Fill(0, 0, View.X, View.Y, RGB(0x16485a));
    const FVector2D Corner(View.X * .5 - M.CX * Scale, View.Y * .5 - M.CY * Scale);
    if (Terrain)
    {
        FSlateBrush Brush;
        Brush.SetResourceObject(Terrain);
        FSlateDrawElement::MakeBox(Out, ++Layer, Px(Corner.X, Corner.Y, TW * Scale, TH * Scale), &Brush, ESlateDrawEffect::None, FLinearColor::White);
    }
    if (Mist)
    {
        FSlateBrush Brush;
        Brush.SetResourceObject(Mist);
        const double Drift = (FMath::Fmod(M.Time * 4, 8.) - 4) * Scale;
        FSlateDrawElement::MakeBox(Out, ++Layer, Px(Corner.X + Drift, Corner.Y, TW * Scale, TH * Scale), &Brush, ESlateDrawEffect::None, FLinearColor::White);
    }

    // Dashed route from the base to the Bay
    const FVector2D A = Project(M, Places[Home].U, Places[Home].V), B = Project(M, Places[Marina].U, Places[Marina].V);
    const FVector2D Mid((A.X + B.X) * .5, FMath::Min(A.Y, B.Y) - FMath::Abs(B.X - A.X) * .18);
    for (int32 K = 0; K < 40; K += 2)
    {
        TArray<FVector2f> Dash;
        for (int32 Q = K; Q <= K + 1; ++Q)
        {
            const double T = Q / 40.;
            Dash.Add(FVector2f(FMath::Square(1 - T) * A + 2 * (1 - T) * T * Mid + T * T * B));
        }
        Lines(MoveTemp(Dash), Brass.CopyWithNewOpacity(.75f), 2.f * S);
    }

    // Pinos
    for (int32 I = 0; I < PlaceCount; ++I)
    {
        const FVector2D C = Project(M, Places[I].U, Places[I].V);
        const FLinearColor Tint = ShadyportDrumMenu::Ink;
        const bool Sel = M.Focus == I, Hov = M.Hover == I;
        const double R = (Sel ? 24 : Hov ? 21 : 18) * S;
        const double Pulse = FMath::Fmod(M.Time * .8 + I * .5, 1.);
        Disc(C, R * (1 + Pulse * 1.5), FLinearColor::Transparent, Brass.CopyWithNewOpacity(float((1 - Pulse) * .7)), 2 * S);
        if (Sel)
        {
            // The chosen destination sits at the centre of the drum.
            const ShadyportDrumMenu::FPen Pen(G, Out, Layer, S, nullptr);
            const FVector2D At = (C - View * .5) / S + FVector2D(640, 360);
            Pen.Wheel(FVector2f(At), 62, float(M.Time * .35 + 2.6 * (1 - FMath::Pow(1 - M.TweenT, 3.))), 255, 1, 0, false);
        }
        Disc(C + FVector2D(0, 2 * S), R * 1.04, RGB(0x060D18, .7f));
        Disc(C, R, Brass, RGB(0xB97A0A), 2 * S);
        Disc(C, R * .84, RGB(0xFFD04A));
        if (I == Marina)
        {
            // Lighthouse: tower, lantern and roof
            const double F = R * .8;
            Fill(C.X - F * .24, C.Y - F * .20, F * .48, F * .85, Tint);
            Fill(C.X - F * .34, C.Y - F * .48, F * .68, F * .2, Tint);
            Lines({FVector2f(C.X - F * .32, C.Y - F * .5), FVector2f(C.X, C.Y - F * .78), FVector2f(C.X + F * .32, C.Y - F * .5)}, Tint, 2 * S);
            Fill(C.X - F * .24, C.Y + F * .12, F * .48, F * .12, RGB(0xFFD04A));
        }
        else if (I == Twin)
        {
            // Ponte: tabuleiro, arco e pilares
            const double F = R * .8;
            Fill(C.X - F * .7, C.Y - F * .3, F * 1.4, F * .16, Tint);
            TArray<FVector2f> Arch;
            for (int32 Q = 0; Q <= 10; ++Q)
            {
                const double T = Q / 5. - 1;
                Arch.Add(FVector2f(C.X + F * .58 * T, C.Y + F * (.62 * T * T - .14)));
            }
            Lines(MoveTemp(Arch), Tint, 3 * S);
            for (int32 Side : {-1, 1}) Fill(C.X + Side * F * .58 - F * .06, C.Y - F * .2, F * .12, F * .72, Tint);
        }
        else if (I == TestZone)
        {
            // Target: ring, centre and four marks
            const double F = R * .8;
            Disc(C, F * .56, FLinearColor::Transparent, Tint, 3 * S);
            Disc(C, F * .17, Tint);
            for (int32 Side : {-1, 1})
            {
                Fill(C.X + Side * F * .62 - F * .16, C.Y - F * .07, F * .32, F * .14, Tint);
                Fill(C.X - F * .07, C.Y + Side * F * .62 - F * .16, F * .14, F * .32, Tint);
            }
        }
        else
        {
            // Casa
            const double F = R * .8;
            Lines({FVector2f(C.X - F * .58, C.Y), FVector2f(C.X, C.Y - F * .56), FVector2f(C.X + F * .58, C.Y)}, Tint, 3 * S);
            Fill(C.X - F * .4, C.Y + F * .02, F * .28, F * .5, Tint);
            Fill(C.X + F * .12, C.Y + F * .02, F * .28, F * .5, Tint);
            Fill(C.X - F * .4, C.Y - F * .12, F * .8, F * .24, Tint);
        }
        FVector2D L = (C - View * .5) / S + FVector2D(640, 360);
        const double Gap = Sel ? 74 : R / S + 12;
        const double Limit = M.Focus != INDEX_NONE && L.Y > 225 && L.Y < 490 ? 880 : 1270;
        const double LabelWidth = I == Marina || I == TestZone ? 125 : I == Twin ? 150 : 180;
        L.X += L.X + Gap + LabelWidth > Limit ? -Gap - LabelWidth : Gap;
        const FPaper Paper(G, Out, Layer, S, nullptr);
        Paper.Label(L.X, L.Y - 8, Sel ? 24 : 21, ShadyportType::Upper(ShadyportText::Show(Places[I].Name)), Ivory, 0, false, true);
        Paper.Label(L.X, L.Y + 14, 13, Places[I].Sub, Brass, 0, false, true);
    }

    const ShadyportDrumMenu::FPen P(G, Out, Layer, S, nullptr);
    // Title and instructions
    const FVector2D Extent = View * .5 / S - FVector2D(640, 360);
    P.Shade(-Extent.X, -Extent.Y, 1280 + Extent.X * 2, 190 + Extent.Y, RGB(0x060D18, .7f), RGB(0x060D18, 0));
    P.Shade(-Extent.X, 600, 1280 + Extent.X * 2, 120 + Extent.Y, RGB(0x060D18, 0), RGB(0x060D18, .7f));
    P.Heading(TEXT("Map"), float(M.Time * .12), 1);
    constexpr ShadyportDrumMenu::FHint Hints[] = {{TEXT("Drag"), TEXT("Pan")}, {TEXT("Wheel"), TEXT("Zoom")}, {TEXT("Esc"), TEXT("Back")}};
    P.Hints(76, 670, Hints);

    // Views: the world, then every place in order
    P.Box(406, 646, 538, 48, RGB(0x0C1726, .88f), 6);
    const TCHAR* Views[] = {TEXT("World"), TEXT("Marina"), TEXT("My Base"), TEXT("Porto/Gaia"), TEXT("TestZone")};
    for (int32 K = 0; K < UE_ARRAY_COUNT(ViewButtons); ++K)
    {
        const FButton& Btn = ViewButtons[K];
        const bool On = (K == 0 && M.Focus == INDEX_NONE) || M.Focus == K - 1;
        if (On) P.Box(Btn.X, Btn.Y, Btn.W, Btn.H, Brass, 3);
        P.Label(Btn.X + Btn.W * .5f, Btn.Y + Btn.H * .5f, 15, Views[K], On ? Night : Ivory, 0, true);
    }
    P.Box(1084, 646, 124, 48, RGB(0x0C1726, .88f), 6);
    P.Label(ZoomOut.X + 18, ZoomOut.Y + 18, 20, TEXT("−"), Ivory, 0, true);
    P.Label(1146, ZoomIn.Y + 18, 13, FString::Printf(TEXT("%d%%"), FMath::RoundToInt32(M.Zoom * 100)), Fog, 0, true);
    P.Label(ZoomIn.X + 18, ZoomIn.Y + 18, 20, TEXT("+"), Ivory, 0, true);

    // Card of the chosen destination
    if (M.Focus != INDEX_NONE && M.Entering == INDEX_NONE)
    {
        const FPlace& Place = Places[M.Focus];
        const FSlateRoundedBoxBrush Card(FLinearColor::White, 5, Brass.CopyWithNewOpacity(.55f), 1.5f);
        FSlateDrawElement::MakeBox(Out, ++Layer, P.At(890, 250, 314, 220), &Card, ESlateDrawEffect::None, RGB(0x0C1726, .93f));
        P.Label(912, 276, 12, Place.Sub, Brass);
        P.Label(1182, 275, 18, TEXT("×"), Fog, 0, true);
        P.Title(912, 316, 34, Place.Name, Ivory, 270);
        P.Note(912, 356, 14, Place.Line1, Fog, 270);
        P.Note(912, 378, 14, Place.Line2, Fog, 270);
        P.Round(CardButton.X, CardButton.Y, CardButton.W, CardButton.H);
        P.Label(CardButton.X + 24, CardButton.Y + 22, 20, ShadyportType::Upper(ShadyportText::Show(Place.Cta)), ShadyportDrumMenu::Ink, CardButton.W - 80);
    }

    // Entry veil
    if (M.Entering != INDEX_NONE)
    {
        // The barrel closes over the destination.
        const float Close = float(FMath::Clamp(M.TweenT / .82, 0., 1.)), Veil = ShadyportDrumMenu::Part(float(M.TweenT), .8f, .95f);
        const FVector2D At = (Project(M, Places[M.Entering].U, Places[M.Entering].V) - View * .5) / S + FVector2D(640, 360);
        if (Close < 1) P.Barrel(FVector2f(At), 1300 * FMath::Square(1 - Close));
        else Fill(0, 0, View.X, View.Y, ShadyportDrumMenu::Deep);
        if (M.TweenT < .16) P.Flash(FVector2f(At), float(150 + 900 * M.TweenT), 1 - ShadyportDrumMenu::Part(float(M.TweenT), .06f, .16f));
        P.Title(640, 350, 40, M.Entering == Marina ? TEXT("Entering the Marina") : M.Entering == Twin ? TEXT("Entering Porto/Gaia") :
            M.Entering == TestZone ? TEXT("Entering TestZone") : TEXT("Entering base"), Ivory.CopyWithNewOpacity(Veil), 0, true);
    }
    Out.PopClip();
    return Layer;
}

EResult Key(FMap& M, const FKey& K)
{
    if (M.Entering != INDEX_NONE) return EResult::None;
    if (K == EKeys::Escape || K == EKeys::RightMouseButton)
    {
        if (M.Focus != INDEX_NONE) { FocusOn(M, INDEX_NONE); return EResult::None; }
        M.Cue = ShadyportSfx::EMenu::Back;
        return EResult::Close;
    }
    if (K == EKeys::One || K == EKeys::NumPadOne) FocusOn(M, Marina);
    else if (K == EKeys::Two || K == EKeys::NumPadTwo) FocusOn(M, Home);
    else if (K == EKeys::Three || K == EKeys::NumPadThree) FocusOn(M, Twin);
    else if (K == EKeys::Four || K == EKeys::NumPadFour) FocusOn(M, TestZone);
    else if (K == EKeys::Zero || K == EKeys::NumPadZero || K == EKeys::Home) FocusOn(M, INDEX_NONE);
    else if (K == EKeys::Right || K == EKeys::Down || K == EKeys::Tab)
        FocusOn(M, (M.Focus + 1) % PlaceCount);
    else if (K == EKeys::Left || K == EKeys::Up)
        FocusOn(M, M.Focus <= 0 ? PlaceCount - 1 : M.Focus - 1);
    else if (K == EKeys::Enter || K == EKeys::SpaceBar)
    {
        if (M.Focus == INDEX_NONE) FocusOn(M, Marina);
        else return Enter(M);
    }
    else if (K == EKeys::Add || K == EKeys::Equals || K == EKeys::MouseScrollUp) Wheel(M, 1);
    else if (K == EKeys::Subtract || K == EKeys::Hyphen || K == EKeys::MouseScrollDown) Wheel(M, -1);
    return EResult::None;
}

void MouseMove(FMap& M, FVector2D Local)
{
    if (!M.bDrag)
    {
        const int32 Pin = PinAt(M, Local);
        if (Pin != M.Hover && Pin != INDEX_NONE) M.Cue = ShadyportSfx::EMenu::Move;
        M.Hover = Pin;
        return;
    }
    const FVector2D Delta = Local - M.DragFrom;
    if (Delta.Size() > 4) M.bMoved = true;
    if (!M.bMoved) return;
    const double S = Cover(M.View) * M.Zoom;
    M.TweenT = 1;
    M.CX = M.DragX - Delta.X / S;
    M.CY = M.DragY - Delta.Y / S;
    Clamp(M);
}

EResult MouseDown(FMap& M, FVector2D Local)
{
    if (M.Entering != INDEX_NONE) return EResult::None;
    const FVector2D D = Design(M.View, Local);
    for (int32 K = 0; K < UE_ARRAY_COUNT(ViewButtons); ++K)
        if (Inside(ViewButtons[K], D)) { FocusOn(M, K - 1); return EResult::None; }
    if (Inside(ZoomOut, D)) { Wheel(M, -1); return EResult::None; }
    if (Inside(ZoomIn, D)) { Wheel(M, 1); return EResult::None; }
    if (M.Focus != INDEX_NONE)
    {
        if (Inside(CardClose, D)) { FocusOn(M, INDEX_NONE); return EResult::None; }
        if (Inside(CardButton, D)) return Enter(M);
        if (D.X >= 890 && D.X < 1204 && D.Y >= 250 && D.Y < 470) return EResult::None;
    }
    M.bDrag = true; M.bMoved = false;
    M.DragFrom = Local; M.DragX = M.CX; M.DragY = M.CY;
    return EResult::None;
}

EResult MouseUp(FMap& M, FVector2D Local)
{
    if (!M.bDrag) return EResult::None;
    M.bDrag = false;
    if (!M.bMoved)
    {
        const int32 Pin = PinAt(M, Local);
        if (Pin != INDEX_NONE) FocusOn(M, Pin);
    }
    return EResult::None;
}

void Wheel(FMap& M, float Delta)
{
    const double Zoom = FMath::Clamp(M.Zoom * (Delta > 0 ? 1.25 : .8), 1., 5.);
    if (!FMath::IsNearlyEqual(Zoom, M.Zoom)) M.Cue = ShadyportSfx::EMenu::Value;
    Go(M, Zoom, M.CX, M.CY, .22);
}
}
