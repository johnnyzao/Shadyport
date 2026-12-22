#include "ShadyportWorldMap.h"
#include "ShadyportDrumMenu.h"
#include "ShadyportMenu.h"

namespace ShadyportWorldMap
{
namespace
{
    using ShadyportDrumMenu::Part;
    using ShadyportDrumMenu::Smooth;
    using ESound = ShadyportSfx::EMenu;

    struct FPlace { const TCHAR* Name; const TCHAR* Line1; const TCHAR* Line2; const TCHAR* Cta; const TCHAR* Going; EResult Result; };
    const FPlace Places[PlaceCount] = {
        {TEXT("Porto/Gaia"), TEXT("Two riverbanks, three bridges and narrow streets."), TEXT("Sell your loot at either dock."),
            TEXT("Enter Porto/Gaia"), TEXT("Entering Porto/Gaia"), EResult::EnterTwin},
        {TEXT("Marina"), TEXT("A yacht basin, a hillside and a fishing peninsula."), TEXT("Sell your loot at the marina dock."),
            TEXT("Enter the Marina"), TEXT("Entering the Marina"), EResult::EnterMarina},
        {TEXT("My Base"), TEXT("Private base, off the servers."), TEXT("Location still to be chosen."),
            TEXT("Enter base"), TEXT("Entering base"), EResult::EnterHome},
        {TEXT("TestZone"), TEXT("Try weapons and vehicles."), TEXT("The equipment is free."),
            TEXT("Enter TestZone"), TEXT("Entering TestZone"), EResult::EnterTestZone},
    };

    // The list stands on the same line as the menu rows. The chosen destination opens downwards.
    constexpr float Edge = ShadyportMenu::Edge, Bottom = 623.5f, RowStep = 38, OpenHeight = 160, ListWidth = 400;
    constexpr float EscMid = 676, NameDrop = 31, NamePx = 14.6f;
    constexpr float Confirm = 1.25f;    // seconds from the choice to the travel
    float RowTop(const FMap& M, int32 Row)
    {
        return Bottom - RowStep * (PlaceCount - 1) - OpenHeight + RowStep * Row + (Row > M.Focus ? OpenHeight - RowStep : 0);
    }

    FString Capitals(const TCHAR* Source) { return ShadyportType::Upper(ShadyportText::Show(Source)); }

    void Choose(FMap& M, int32 Place)
    {
        if (Place == M.Focus) return;
        M.Focus = Place;
        M.Since = 0;
        M.Cue = ESound::Move;
    }
    EResult Confirmed(FMap& M)
    {
        if (!M.There()) { M.Fly = Length; return EResult::None; }   // a second press skips the shot
        M.Entering = M.Focus;
        M.Enter = 0;
        M.bSent = false;
        M.Cue = ESound::Fire;
        return EResult::None;
    }
    EResult Leave(FMap& M)
    {
        M.Cue = ESound::Back;
        return EResult::Close;
    }
    // Destination under the pointer, in the list or on the chart.
    int32 PlaceAt(const FMap& M, FVector2D At)
    {
        for (int32 I = 0; I < PlaceCount; ++I)
        {
            if (ShadyportHaze::In(At, Edge - 12, RowTop(M, I), ListWidth, I == M.Focus ? OpenHeight : RowStep)) return I;
            if (!M.bSpots) continue;
            const float W = ShadyportDrumMenu::FPen::Width(Capitals(Places[I].Name), NamePx) + 16;
            if (ShadyportHaze::In(At, M.Spot[I].X - W * .5f, M.Spot[I].Y - 14, W, NameDrop + 26)) return I;
        }
        return INDEX_NONE;
    }
}

float Strike(float T) { return T < 0 ? 0 : T < .035f ? .7f : T < .085f ? .08f : T < .12f ? 1.15f : 1; }

void Open(FMap& M, bool bAtOnce)
{
    // Turning back to the map before the camera reached the menu goes on from where it is.
    if (M.Fly <= 0 || bAtOnce) M = FMap();
    M.Entering = INDEX_NONE;
    M.Enter = 0;
    if (bAtOnce) { M.Fly = Length; M.Rows = 0; M.List = M.Names = 1; }
}

EResult Tick(FMap& M, bool bOpen, float Dt)
{
    const float Before = M.Fly;
    // A long frame must not swallow the shot.
    const float Step = FMath::Min(Dt, .05f);
    M.Fly = FMath::Clamp(M.Fly + (bOpen ? Step : -1.2f * Step), 0.f, Length);
    M.Since += Dt;
    if (bOpen && Before < SpotAt && M.Fly >= SpotAt) M.Cue = ESound::Place;
    else if (bOpen && Before < LampAt && M.Fly >= LampAt) M.Cue = ESound::Value;

    const auto Ease = [Dt](float& Value, bool bIn, float In, float Out) { Value = FMath::Clamp(Value + (bIn ? Dt / In : -Dt / Out), 0.f, 1.f); };
    Ease(M.Rows, !bOpen && M.Fly < NearMenu, .42f, .31f);
    Ease(M.List, bOpen && M.Fly >= LampAt, .64f, .14f);
    Ease(M.Names, bOpen && M.There(), .25f, .14f);
    if (M.Entering == INDEX_NONE) return EResult::None;
    M.Enter += Dt;
    // The picture stays black until the level changes. If it does not change, the map comes back.
    if (M.bSent && M.Enter > Confirm + 4) { M.Entering = INDEX_NONE; M.Enter = 0; }
    if (M.bSent || M.Enter < Confirm) return EResult::None;
    M.bSent = true;
    return Places[M.Entering].Result;
}

int32 Paint(const FMap& M, const FGeometry& G, FSlateWindowElementList& Out, int32 Layer)
{
    using namespace ShadyportHaze;
    const FVector2f View(G.GetLocalSize());
    const float S = FMath::Max(.01f, FMath::Min(View.X / 1280.f, View.Y / 720.f));
    const ShadyportDrumMenu::FPen P(G, Out, Layer, S, nullptr);
    const auto Chosen = ShadyportDrumMenu::Gold;
    const float Stay = M.Entering == INDEX_NONE ? 1 : 1 - Part(M.Enter, 0, .3f);
    const auto Tint = [](FLinearColor C, float A) { return C.CopyWithNewOpacity(C.A * A); };

    // The rows come in from the edge, one after the other.
    const auto In = [&](int32 I, float& Slide)
    {
        const float T = M.List * .64f, From = I * .045f;
        Slide = -34 * (1 - ShadyportDrumMenu::Out(T, From, From + .5f));
        return Part(T, From, From + .3f) * Stay;
    };
    float Slide = 0;
    const float Head = In(0, Slide);
    if (Head > .005f)
    {
        P.Title(Edge, 70, 31.1f, Capitals(TEXT("Map")), Tint(Ivory, Head), 0, false, true);
        P.Label(Edge, EscMid, 12.8f, TEXT("Esc"), Tint(Ivory, Head), 0, false, true);
        P.Note(Edge + ShadyportDrumMenu::FPen::Width(TEXT("Esc"), 12.8f) + 7, EscMid, 14.25f, TEXT("Back"), Tint(RGB(0xC6CFD9), Head), 0, false, true);
    }
    for (int32 I = 0; I < PlaceCount; ++I)
    {
        const float A = In(I, Slide), X = Edge + Slide, Top = RowTop(M, I);
        if (A <= .005f) continue;
        if (I != M.Focus)
        {
            P.Label(X, Top + RowStep * .5f, 29.1f, Capitals(Places[I].Name), Tint(RGB(0xC3C6CA), A), 0, false, true);
            continue;
        }
        P.Title(X, Top + 30, 51.9f, Capitals(Places[I].Name), Tint(Chosen, A), 0, false, true);
        P.Note(X, Top + 76, 15.2f, Places[I].Line1, Tint(RGB(0xE3E8EE), A), 0, false, true);
        P.Note(X, Top + 98.4f, 15.2f, Places[I].Line2, Tint(RGB(0xE3E8EE), A), 0, false, true);
        const float Mid = Top + 132, W = ShadyportDrumMenu::FPen::Width(TEXT("Enter"), 12) + 13;
        const FSlateRoundedBoxBrush Key(FLinearColor::White, 3.f, FLinearColor(1, 1, 1, .55f * A), 1.f);
        FSlateDrawElement::MakeBox(Out, ++Layer, P.At(X, Mid - 9.5f, W, 19), &Key, ESlateDrawEffect::None, FLinearColor::Transparent);
        P.Label(X + W * .5f, Mid, 12, TEXT("Enter"), Tint(Ivory, A), 0, true);
        P.Label(X + W + 9, Mid, 14.6f, Capitals(Places[I].Cta), Tint(Ivory, A), 0, false, true);
    }

    // The chosen name lies on lit paper: dark ink.
    if (const float A = M.Names * Stay; M.bSpots && A > .005f)
        for (int32 I = 0; I < PlaceCount; ++I)
            P.Label(M.Spot[I].X, M.Spot[I].Y + NameDrop, NamePx, Capitals(Places[I].Name), I == M.Focus ? RGB(0x160F06, A) : Tint(Ivory, .88f * A), 0, true, I != M.Focus);

    if (M.Entering != INDEX_NONE)
    {
        if (const float Veil = Smooth(M.Enter, .45f, .95f); Veil > .005f)
            FSlateDrawElement::MakeBox(Out, ++Layer, G.ToPaintGeometry(View, FSlateLayoutTransform()), FCoreStyle::Get().GetBrush("WhiteBrush"),
                ESlateDrawEffect::None, FLinearColor(0, 0, 0, Veil));
        P.Label(640, 360, 34.2f, Capitals(Places[M.Entering].Going), Tint(Ivory, Part(M.Enter, .8f, 1.1f)), 0, true);
    }
    return Layer;
}

EResult Key(FMap& M, const FKey& K)
{
    if (M.Entering != INDEX_NONE) return EResult::None;
    if (K == EKeys::Escape) return Leave(M);
    if (K == EKeys::Enter || K == EKeys::SpaceBar) return Confirmed(M);
    if (K == EKeys::One || K == EKeys::NumPadOne) Choose(M, 0);
    else if (K == EKeys::Two || K == EKeys::NumPadTwo) Choose(M, 1);
    else if (K == EKeys::Three || K == EKeys::NumPadThree) Choose(M, 2);
    else if (K == EKeys::Four || K == EKeys::NumPadFour) Choose(M, 3);
    else if (!M.There()) return EResult::None;
    else if (K == EKeys::Right || K == EKeys::Down || K == EKeys::Tab || K == EKeys::MouseScrollDown) Choose(M, (M.Focus + 1) % PlaceCount);
    else if (K == EKeys::Left || K == EKeys::Up || K == EKeys::MouseScrollUp) Choose(M, (M.Focus + PlaceCount - 1) % PlaceCount);
    return EResult::None;
}

void MouseMove(FMap& M, FVector2D At)
{
    if (!M.There() || M.Entering != INDEX_NONE) return;
    if (const int32 Place = PlaceAt(M, At); Place != INDEX_NONE) Choose(M, Place);
}

EResult MouseDown(FMap& M, FVector2D At)
{
    if (!M.There() || M.Entering != INDEX_NONE) return EResult::None;
    if (ShadyportHaze::In(At, Edge - 12, EscMid - 16, 110, 32)) return Leave(M);
    const int32 Place = PlaceAt(M, At);
    if (Place == INDEX_NONE) return EResult::None;
    if (Place == M.Focus) return Confirmed(M);
    Choose(M, Place);
    return EResult::None;
}
}
