#include "ShadyportIntro.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "ShadyportConnection.h"
#include "ShadyportEstaleiro.h"
#include "ShadyportSfx.h"

namespace
{
    constexpr int32 O = 6;
    constexpr int32 BillsPerShot = 4, BillsForCoin = 10;
    constexpr float Unit = 100.f;
    constexpr float EyeDistance = 10.f;
    // Half of the 1280-wide layout seen at one unit from the lens.
    constexpr float HalfWidth = .36f;
    constexpr float CoinRadius = 1.06f, GlyphO = .294f;
    constexpr float ChamberRadius = 1.28f;
    // Letter centres exported by Tools/export_tambor.py.
    constexpr float LetterAt[AShadyportIntro::Letters] = {-2.3746f, -1.79f, -1.1757f, -.5705f, .0182f, .6031f, 1.1749f, 1.7941f, 2.3626f};
    constexpr int32 ShotOrder[AShadyportIntro::Chambers] = {0, 1, 2, 3, 4, 5, 7, 8};

    // Seconds after the last round is seated.
    constexpr float FirstShot = .4f, ShotGap = .1f, Flight = .13f;
    constexpr float CoinLeaves = 1.22f, CoinTurns = 1.36f, CoinLands = 2.02f;
    constexpr float NameHolds = 2.35f;
    // A round touches the chamber this long after it enters.
    constexpr float Seat = .13f;
    constexpr float CueGain = .17f;
    constexpr int32 SeatTakes = 4;

    float Part01(float T, float A, float B) { return FMath::Clamp((T - A) / (B - A), 0.f, 1.f); }
    float Smooth(float T, float A, float B) { const float U = Part01(T, A, B); return U * U * (3 - 2 * U); }
    float EaseIn(float T, float A, float B) { const float U = Part01(T, A, B); return U * U; }
    float Spring(float T, float A, float B, float K)
    {
        const float U = Part01(T, A, B) - 1;
        return 1 + (K + 1) * U * U * U + K * U * U;
    }
    // Screen axes to Unreal: right is +Y, up is +Z and the depth away from the lens is +X.
    FVector Screen(float Right, float Depth, float Up) { return FVector(Depth, Right, Up) * Unit; }
    FQuat Roll(float Angle) { return FQuat(FVector::ForwardVector, Angle); }
    FQuat Yaw(float Angle) { return FQuat(FVector::UpVector, Angle); }
    float ShotAt(int32 Round) { return FirstShot + Round * ShotGap; }
    float HitAt(int32 Round) { return ShotAt(Round) + Flight; }
    void Place(UStaticMeshComponent* Item, const FVector& Where, const FQuat& Turn, float Size)
    {
        const bool bShow = Size > .004f;
        Item->SetVisibility(bShow);
        if (bShow) Item->SetRelativeTransform(FTransform(Turn, Where, FVector(Size)));
    }
}

AShadyportIntro::AShadyportIntro()
{
    PrimaryActorTick.bCanEverTick = false;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Stage"));
    RootComponent->SetMobility(EComponentMobility::Movable);
}

UStaticMeshComponent* AShadyportIntro::Part(const TCHAR* Asset)
{
    auto* Item = NewObject<UStaticMeshComponent>(this);
    Item->SetMobility(EComponentMobility::Movable);
    Item->SetupAttachment(RootComponent);
    Item->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *(FString(TEXT("/Game/Shadyport/Art/Menu/Tambor/SM_")) + Asset)));
    Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Item->SetLightingChannels(false, false, true);
    Item->SetVisibility(false);
    Item->RegisterComponent();
    return Item;
}

UPointLightComponent* AShadyportIntro::Light(FVector Location, FColor Color, float Candelas, bool bShadows)
{
    auto* Item = NewObject<UPointLightComponent>(this);
    Item->SetMobility(EComponentMobility::Movable);
    Item->SetupAttachment(RootComponent);
    Item->SetRelativeLocation(Location);
    Item->SetIntensityUnits(ELightUnits::Candelas);
    Item->SetIntensity(Candelas);
    Item->SetLightFColor(Color);
    Item->SetAttenuationRadius(4000);
    Item->SetSourceRadius(60);
    Item->SetCastShadows(bShadows);
    Item->SetLightingChannels(false, false, true);
    Item->RegisterComponent();
    return Item;
}

void AShadyportIntro::BeginPlay()
{
    Super::BeginPlay();
    Part(TEXT("Fundo"))->SetVisibility(true);
    Cylinder = Part(TEXT("Tambor"));
    Coin = Part(TEXT("Moeda"));
    Flash = Part(TEXT("Clarao"));
    Flash->SetCastShadow(false);
    for (int32 I = 0; I < Chambers; ++I) Bullets.Add(Part(TEXT("Bala")));
    for (int32 I = 0; I < Letters; ++I) Glyphs.Add(Part(*FString::Printf(TEXT("Letra%d"), I)));
    Light(Screen(-5, -8, 6), FColor(255, 243, 221), 190, true);
    Light(Screen(1, -9, 1), FColor::White, 46, false);
    Light(Screen(7, -5, -2), FColor(143, 221, 240), 60, false);
    Light(Screen(3, 3, 6), FColor(255, 201, 138), 45, false);
    FlashLight = Light(FVector::ZeroVector, FColor(255, 210, 122), 0, false);
    FlashLight->SetAttenuationRadius(900);

    FRandomStream Random(3);
    const auto Toss = [&](float Born, FVector From, float Force)
    {
        const float Angle = Random.FRandRange(0.f, UE_TWO_PI), Speed = Random.FRandRange(1.8f, 5.f) * Force;
        Flights.Add({Born, From,
            Screen(FMath::Cos(Angle) * Speed * 1.35f, Random.FRandRange(-4.f, -.5f), FMath::Sin(Angle) * Speed + 1.6f),
            FVector(Random.FRandRange(-7.f, 7.f), Random.FRandRange(-7.f, 7.f), Random.FRandRange(-7.f, 7.f)),
            FVector(Random.FRandRange(0.f, 6.f), Random.FRandRange(0.f, 6.f), Random.FRandRange(0.f, 6.f))});
        auto* Bill = Part(*FString::Printf(TEXT("Nota%d"), Flights.Num() % 3));
        Bill->SetCastShadow(false);
        Bills.Add(Bill);
    };
    for (int32 Shot = 0; Shot < Chambers; ++Shot)
        for (int32 I = 0; I < BillsPerShot; ++I) Toss(HitAt(Shot), Screen(LetterAt[ShotOrder[Shot]], -.3f, 0), .8f);
    for (int32 I = 0; I < BillsForCoin; ++I) Toss(CoinTurns, Screen(.5f, -.4f, 0), 1.f);

    // The session keeps these, so the wardrobe and the first match find them ready.
    auto* Link = GetGameInstance()->GetSubsystem<UShadyportConnection>();
    if (Link->Arsenal.IsEmpty())
    {
        auto& Loader = UAssetManager::GetStreamableManager();
        for (const auto& Design : Estaleiro::Designs) Link->Arsenal.Add(Loader.RequestAsyncLoad(FSoftObjectPath(Design.MeshPath())));
        Link->Arsenal.Add(Loader.RequestAsyncLoad(TArray<FSoftObjectPath>{
            FSoftObjectPath(TEXT("/Game/Shadyport/Estaleiro/SM_TagFarol")), FSoftObjectPath(TEXT("/Game/Shadyport/Estaleiro/SM_TagMare"))}));
    }
    // Loaded ahead, so the first shot does not wait for the disk.
    if (ShadyportSfx::CanPlay(GetWorld()))
    {
        TArray<FString> Names = {TEXT("Abre"), TEXT("Giro"), TEXT("Notas"), TEXT("Moeda"), TEXT("Remate")};
        for (int32 I = 1; I <= SeatTakes; ++I) Names.Add(FString::Printf(TEXT("Bala%d"), I));
        for (int32 I = 1; I <= Chambers; ++I) Names.Add(FString::Printf(TEXT("Tiro%d"), I));
        for (const FString& Name : Names) Sounds.Add(*Name, ShadyportSfx::Load(*(TEXT("Tambor_") + Name)));
    }
    Pose();
}

void AShadyportIntro::Cue(FName Name, float Pitch)
{
    const auto* Wave = Sounds.Find(Name);
    if (!Wave || !*Wave) return;
    Voices.Add(UGameplayStatics::SpawnSound2D(this, *Wave, CueGain, Pitch));
    UE_LOG(LogTemp, Verbose, TEXT("SHADYPORT_INTRO cue=%s time=%.3f fire=%.3f"), *Name.ToString(), Time, bFired ? Time - Fire : -1.f);
}

// Every cue follows the animation clock, so a slow load or frame never separates them.
void AShadyportIntro::Hear()
{
    const float Before = Heard;
    Heard = Time;
    if (bClosed) return;
    if (bSkip)
    {
        for (auto& Item : Voices) if (IsValid(Item)) Item->FadeOut(.12f, 0.f);
        Voices.Empty();
        if (bFired) { bClosed = true; Cue(TEXT("Remate")); }
        return;
    }
    const auto Now = [&](float At) { return Before < At && Time >= At; };
    if (Now(.12f)) Cue(TEXT("Abre"));
    for (int32 I = 0; I < Filled; ++I)
        if (Now(Entered[I] + Seat)) Cue(*FString::Printf(TEXT("Bala%d"), I % SeatTakes + 1), 1 + .035f * I);
    if (!bFired) return;
    if (Now(Fire)) Cue(TEXT("Giro"));
    for (int32 I = 0; I < Chambers; ++I)
        if (Now(Fire + ShotAt(I))) Cue(*FString::Printf(TEXT("Tiro%d"), I + 1));
    if (Now(Fire + HitAt(0))) Cue(TEXT("Notas"));
    if (Now(Fire + CoinLeaves)) Cue(TEXT("Moeda"));
    if (Now(Fire + CoinLands)) { bClosed = true; Cue(TEXT("Remate")); }
}

bool AShadyportIntro::Loaded(int32 Round) const
{
    const auto& Arsenal = GetGameInstance()->GetSubsystem<UShadyportConnection>()->Arsenal;
    return !Arsenal.IsValidIndex(Round) || !Arsenal[Round].IsValid() || !Arsenal[Round]->IsLoadingInProgress();
}

float AShadyportIntro::Reveal() const { return bFired ? Time - Fire - NameHolds : -1.f; }

void AShadyportIntro::Advance(float Dt)
{
    // A slow frame holds the action instead of jumping over it.
    Time += FMath::Min(Dt, .05f);
    while (Filled < Chambers && (bSkip || Time >= Next) && Loaded(Filled))
    {
        Entered[Filled++] = Time;
        Next = Time + .1f;
    }
    if (Filled == Chambers && !bFired)
    {
        bFired = true;
        Fire = Entered[Chambers - 1] + .16f;
        UE_LOG(LogTemp, Display, TEXT("SHADYPORT_INTRO rounds=%d time=%.2f"), Filled, Time);
    }
    if (bSkip && bFired && Reveal() < 0) Fire = Time - NameHolds;
    Hear();
    Pose();
}

void AShadyportIntro::Frame(UCameraComponent* Camera, FVector2D View)
{
    const float T = bFired ? Time - Fire : -1.f;
    FVector Shake = FVector::ZeroVector;
    const auto Kick = [&Shake](float Since, float Force)
    {
        if (Since < 0 || Since > .6f) return;
        const float Fade = FMath::Exp(-Since * 13) * Force;
        Shake += Screen(Fade * FMath::Sin(Since * 95), 0, Fade * FMath::Cos(Since * 80));
    };
    for (int32 I = 0; I < Filled; ++I) Kick(Time - Entered[I] - Seat, .012f);
    if (bFired) for (int32 I = 0; I < Chambers; ++I) Kick(T - HitAt(I), .045f);
    // The panel fits its 1280 x 720 layout inside the window. Match that scale at any shape.
    const double Scale = FMath::Max(.01, FMath::Min(View.X / 1280., View.Y / 720.));
    const double Width = View.X > 0 ? View.X / Scale / 1280. : 1.;
    Camera->bOverrideAspectRatioAxisConstraint = true;
    Camera->SetAspectRatioAxisConstraint(EAspectRatioAxisConstraint::AspectRatio_MaintainXFOV);
    Camera->SetFieldOfView(FMath::RadiansToDegrees(2 * FMath::Atan(HalfWidth * Width)));
    // Enough blur to carry the shots without smearing the rounds.
    Camera->PostProcessSettings.bOverride_MotionBlurAmount = true;
    Camera->PostProcessSettings.MotionBlurAmount = .12f;
    Camera->GetOwner()->SetActorLocationAndRotation(GetActorLocation() + Screen(0, -EyeDistance, 0) + Shake, FRotator::ZeroRotator);
}

void AShadyportIntro::Pose()
{
    const float T = bFired ? Time - Fire : -1.f;
    const float Step = UE_TWO_PI / Chambers;
    const float Arrive = Spring(Time, .12f, .47f, 1.1f);
    const float Leave = EaseIn(T, CoinTurns - .05f, CoinTurns + .4f);
    const float Back = Smooth(T, 0, FirstShot);

    // Each round turns the next chamber to the top.
    float Turns = 0;
    for (int32 I = 0; I < Filled; ++I) Turns += Spring(Time, Entered[I] + .06f, Entered[I] + .16f, 1.6f);
    const float Spin = Turns * Step + EaseIn(T, 0, FirstShot) * UE_TWO_PI + FMath::Max(0.f, T - FirstShot) * 7;
    const float CylinderSize = Arrive * (1 - Leave);
    const FVector Centre = FMath::Lerp(Screen(0, 1.2f * (1 - Arrive) + 2.2f * Back, 0), Screen(LetterAt[O], 2.4f, 0), Leave);
    const FQuat Turn = Roll(Spin);
    Place(Cylinder, Centre, Turn, CylinderSize);

    float LastHit = -1;
    FVector HitPlace = FVector::ZeroVector;
    for (int32 I = 0; I < Chambers; ++I)
    {
        const float Angle = UE_HALF_PI - Step * I;
        const FVector Chamber = Centre + Turn.RotateVector(Screen(ChamberRadius * FMath::Cos(Angle), 0, ChamberRadius * FMath::Sin(Angle))) * CylinderSize;
        const FVector Goal = Screen(LetterAt[ShotOrder[I]], -.4f, 0);
        if (I >= Filled || T > HitAt(I) + .02f) Place(Bullets[I], Chamber, FQuat::Identity, 0);
        else if (T < ShotAt(I))
        {
            const float In = Filled ? EaseIn(Time, Entered[I], Entered[I] + Seat) : 0.f;
            Place(Bullets[I], Chamber + Screen(0, FMath::Lerp(-4.5f, -.28f, In), 0), FQuat::Identity, 1.15f * CylinderSize);
        }
        else
        {
            const float U = Part01(T, ShotAt(I), HitAt(I) + .02f);
            const FVector Where = FMath::Lerp(Chamber, Goal, U) + Screen(0, -1.6f * FMath::Sin(U * UE_PI), 0);
            FVector Way = Goal - Chamber;
            Way.X = 0;
            Place(Bullets[I], Where, FRotationMatrix::MakeFromX(Way.GetSafeNormal(.01, FVector::RightVector)).ToQuat(), .8f);
        }
        const float Since = T - HitAt(I);
        if (Since >= 0)
        {
            const float Land = Spring(T, HitAt(I), HitAt(I) + .2f, 2.4f);
            Place(Glyphs[ShotOrder[I]], Screen(LetterAt[ShotOrder[I]], -.9f * (1 - Land), 0), FQuat::Identity, FMath::Lerp(1.5f, 1.f, Land));
            if (Since < .08f) { LastHit = Since; HitPlace = Screen(LetterAt[ShotOrder[I]], -.5f, 0); }
        }
        else Place(Glyphs[ShotOrder[I]], FVector::ZeroVector, FQuat::Identity, 0);
    }
    const float Burn = LastHit < 0 ? 0.f : LastHit / .08f;
    Place(Flash, HitPlace, Roll(HitPlace.Y * .09f), LastHit < 0 ? 0.f : 1.05f * (.6f + Burn * .7f) * (1 - Burn * .4f));
    FlashLight->SetRelativeLocation(HitPlace + Screen(0, -1, 0));
    FlashLight->SetIntensity(LastHit < 0 ? 0.f : 14 * (1 - Burn));

    // The coin leaves the hub and turns over into the O.
    const float Travel = Smooth(T, CoinLeaves, CoinLands - .25f);
    const float Flip = Smooth(T, CoinTurns, CoinLands) * UE_PI;
    const FVector Where = FMath::Lerp(Screen(0, -.35f + 2.2f * Back * (1 - Travel), 0), Screen(LetterAt[O], 0, 0), Travel);
    const float Radius = FMath::Lerp(.84f * Arrive, GlyphO, Travel);
    const bool bCoin = Flip < UE_HALF_PI;
    Place(Coin, Where, Yaw(-Flip), bCoin ? Radius / CoinRadius : 0.f);
    Place(Glyphs[O], Where, Yaw(UE_PI - Flip), bCoin ? 0.f : Radius / GlyphO);

    // The panel draws the name from here on.
    if (Reveal() > .16f) for (auto& Glyph : Glyphs) Glyph->SetVisibility(false);

    for (int32 I = 0; I < Bills.Num(); ++I)
    {
        const FBill& Bill = Flights[I];
        const float D = T - Bill.Born;
        if (D <= 0 || D > 3) { Place(Bills[I], Bill.From, FQuat::Identity, 0); continue; }
        const float Drag = (1 - FMath::Exp(-2.1f * D)) / 2.1f;
        const FVector Turned = Bill.Turn + Bill.Spin * Drag * 1.4f;
        Place(Bills[I], Bill.From + Bill.Speed * Drag + Screen(.12f * FMath::Sin(D * 5 + Bill.Turn.X), 0, -1.5f * D * D),
            Yaw(Turned.Z) * FQuat(FVector::RightVector, Turned.Y) * Roll(Turned.X), FMath::Min(1.f, D * 9));
    }
}
