#include "ShadyportIntro.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/GameInstance.h"
#include "Engine/SkinnedAsset.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture.h"
#include "EngineUtils.h"
#include "Kismet/KismetMathLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ShadyportConnection.h"
#include "ShadyportMenu.h"
#include "ShadyportMenuScene.h"
#include "ShadyportSfx.h"
#include "ShadyportShipyard.h"

// Stage, in centimetres: X away from the camera, Y to the right, Z up. The letters stand on the bench at X = 0.
// The study with the same numbers in metres is .runtime/previews/shadyport-entrada-03 (percurso.js, cena.js).
namespace
{
    constexpr double StepTime = 1. / 240.;
    // Capital height of the letters, height of the bench and radius of the coin, in metres.
    constexpr double CapHeight = .115, Bench0 = .78, CoinRadius = .55 * CapHeight;
    // Outlines of Assets/Interface/Menu/Entry/letters.json: left edge and width of each letter, in capital heights.
    constexpr double NameUnits = 9.3285;
    constexpr double LetterX[AShadyportIntro::Letters] = {0, .9846, 2.0302, 3.1684, 4.1388, 5.2653, 6.1961, 7.3461, 8.3518};
    constexpr double LetterW[AShadyportIntro::Letters] = {.9346, .9956, 1.1032, .9578, 1.109, .8808, 1.1, .9782, .9767};
    constexpr int32 GlyphP = 5, GlyphO = 6, GlyphR = 7;
    constexpr double NameEdge = -NameUnits * CapHeight / 2;
    constexpr double CoinSeat = NameEdge + (LetterX[GlyphO] + LetterW[GlyphO] / 2) * CapHeight;
    constexpr double RollEnter = -.74, RollStart = NameEdge - .02, RollFinish = -NameEdge + .045;

    const FVector EyeAt(-158, -10, 134), EyeAim(0, 0, 83.5);
    // Half of the 1280-wide layout seen at one unit from the lens: here and in the basement (36 degrees).
    constexpr double LensWide = .37388, LensMenu = .32492;
    constexpr double LampAt = .12;
    // The project shows the menu at a fixed exposure of -4.8. These give the approved picture there.
    constexpr float LampPower = 750, WarmPower = 1.35f, ColdPower = 27;
    constexpr float NameSize = .25f;    // smaller and as much closer: clear of the furniture of the basement
    constexpr float RollGainFull = .214f, KnockGain = .485f, LampGain = .23f;

    double Smooth(double U) { U = FMath::Clamp(U, 0., 1.); return U * U * (3 - 2 * U); }
    double Swing(double U) { U = FMath::Clamp(U, 0., 1.); return U < .5 ? 4 * U * U * U : 1 - FMath::Cube(2 - 2 * U) / 2; }
    FQuat Turn(double Angle) { return FQuat(FVector::ForwardVector, Angle); }
}

AShadyportIntro::AShadyportIntro()
{
    PrimaryActorTick.bCanEverTick = false;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Stage"));
    RootComponent->SetMobility(EComponentMobility::Movable);
    Name = CreateDefaultSubobject<USceneComponent>(TEXT("Name"));
    Name->SetMobility(EComponentMobility::Movable);
    Name->SetupAttachment(RootComponent);
    Name->SetRelativeLocation(FVector(0, 0, Bench0 * 100));
}

UStaticMeshComponent* AShadyportIntro::Part(const TCHAR* Path, USceneComponent* Parent, bool bName)
{
    auto* Item = NewObject<UStaticMeshComponent>(this);
    Item->SetMobility(EComponentMobility::Movable);
    Item->SetupAttachment(Parent);
    Item->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Path));
    Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Item->SetLightingChannels(false, !bName, bName);
    Item->bForceMipStreaming = true;
    Item->RegisterComponent();
    return Item;
}

// Furniture of the basement, with the middle of its base at this point.
UStaticMeshComponent* AShadyportIntro::Seat(const TCHAR* Path, FVector Centre, float Yaw)
{
    auto* Item = Part(Path, RootComponent, false);
    if (const UStaticMesh* Mesh = Item->GetStaticMesh())
    {
        const FBox Box = Mesh->GetBoundingBox();
        const FQuat Way = FRotator(0, Yaw, 0).Quaternion();
        const FVector Middle = Box.GetCenter();
        Item->SetRelativeLocationAndRotation(Centre - Way.RotateVector(FVector(Middle.X, Middle.Y, Box.Min.Z)), Way);
    }
    Room.Add(Item);
    return Item;
}

template<class T> T* AShadyportIntro::Light(USceneComponent* Parent, FColor Color, float Reach, bool bBench)
{
    auto* Item = NewObject<T>(this);
    Item->SetMobility(EComponentMobility::Movable);
    Item->SetupAttachment(Parent);
    Item->SetIntensityUnits(ELightUnits::Candelas);
    Item->SetIntensity(0);
    Item->SetLightFColor(Color);
    Item->SetAttenuationRadius(Reach);
    Item->SetSourceRadius(.5f);
    Item->SetCastShadows(false);
    Item->SetLightingChannels(false, bBench, true);
    Item->SetVisibility(false);
    Item->RegisterComponent();
    Lights.Add(Item);
    return Item;
}

void AShadyportIntro::BeginPlay()
{
    Super::BeginPlay();
    // The sky and the fog of the studio reach this far, and the lamp has to be alone.
    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
        if (*It != this) It->ForEachComponent<USceneComponent>(false, [this](USceneComponent* Item)
        {
            if (!Item->IsVisible() || !(Item->IsA<ULightComponentBase>() || Item->IsA<UExponentialHeightFogComponent>() ||
                Item->IsA<USkyAtmosphereComponent>() || Item->IsA<UVolumetricCloudComponent>())) return;
            Item->SetVisibility(false);
            Outside.Add(Item);
        });
    for (int32 I = 0; I < Letters; ++I)
    {
        const FString File = I == GlyphO ? FString(TEXT("Coin")) : FString::Printf(TEXT("Letter%d"), I);
        auto* Item = Part(*FString::Printf(TEXT("/Game/Shadyport/Art/Menu/Entry/SM_Entry%s"), *File), Name, true);
        Glyphs.Add(Item);
        for (int32 Slot = 0; Slot < Item->GetNumMaterials(); ++Slot)
        {
            // The letters share one steel.
            if (I != GlyphO && Metals.Num() > 0) Item->SetMaterial(Slot, Metals[0]);
            else if (auto* Metal = Item->CreateDynamicMaterialInstance(Slot)) Metals.Add(Metal);
        }
    }
    Coin = Glyphs[GlyphO];

    static const TCHAR* const Table = TEXT("/Game/Shadyport/Equipment/Cash/SM_CashTable");
    static const TCHAR* const Brick = TEXT("/Game/Shadyport/Equipment/Cash/SM_CashBrick");
    for (int32 I = -1; I <= 1; ++I) Seat(Table, FVector(5, I * 160, 0), 90);
    struct FPile { double X, Y; int32 Count, Yaw; };
    for (const FPile& Pile : {FPile{26, -80, 4, 8}, FPile{30, -67, 2, -14}, FPile{30, 86, 3, 16}})
        for (int32 K = 0; K < Pile.Count; ++K)
            Seat(Brick, FVector(Pile.X, Pile.Y, Bench0 * 100 + K * 8.95), 90 - (Pile.Yaw + K * 37 % 13 - 6));
    auto* Concrete = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Shadyport/Art/Menu/Entry/M_EntryWall"));
    for (int32 I = -2; I <= 2; ++I)
        for (int32 K = 0; K < 2; ++K)
        {
            auto* Slab = Part(TEXT("/Engine/BasicShapes/Cube"), RootComponent, false);
            Slab->SetRelativeTransform(FTransform(Turn(UE_HALF_PI * ((I + 2) * 3 + K)), FVector(60, I * 120, K * 120 + 60), FVector(.2, 1.188, 1.188)));
            Slab->SetMaterial(0, Concrete);
            Room.Add(Slab);
        }

    Black = Part(TEXT("/Engine/BasicShapes/Plane"), RootComponent, true);
    Black->SetRelativeScale3D(FVector(12));
    Black->SetCastShadow(false);
    Black->SetVisibility(false);
    if (auto* Dark = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Shadyport/Art/Menu/Entry/M_EntryBlack")))
        Veil = Black->CreateDynamicMaterialInstance(0, Dark);

    // The shader has the same rectangle: 21 x 120 cm, just over the wood in front of the letters.
    if (auto* Stencil = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Shadyport/Art/Menu/Entry/M_EntryPaint")))
    {
        Paint = Part(TEXT("/Engine/BasicShapes/Plane"), RootComponent, false);
        Paint->SetRelativeLocation(FVector(-18, 0, Bench0 * 100 + .12));
        Paint->SetRelativeScale3D(FVector(.21, 1.2, 1));
        Paint->SetCastShadow(false);
        Paint->SetVisibility(false);
        Ink = Paint->CreateDynamicMaterialInstance(0, Stencil);
    }

    const auto Lamps = [this](USceneComponent* Parent, float Size, bool bBench)
    {
        FLamps Set;
        Set.Lamp = Light<USpotLightComponent>(Parent, FColor(255, 220, 174), 800 * Size, bBench);
        Set.Warm = Light<UPointLightComponent>(Parent, FColor(255, 214, 160), 200 * Size, bBench);
        Set.Cold = Light<UPointLightComponent>(Parent, FColor(126, 162, 255), 1200 * Size, bBench);
        return Set;
    };
    Bench = Lamps(RootComponent, 1, true);
    Bench.Lamp->SetCastShadows(true);
    Bench.Lamp->SetShadowBias(.3f);
    Bench.Lamp->SetShadowSlopeBias(.4f);
    Own = Lamps(Name, NameSize, false);

    Place = RollEnter;
    Now = Last = {RollEnter, RollEnter + .06, .17, 0};

    // The session keeps these, so the wardrobe and the first match find them ready.
    auto* Link = GetGameInstance()->GetSubsystem<UShadyportConnection>();
    if (Link->Arsenal.IsEmpty())
    {
        auto& Loader = UAssetManager::GetStreamableManager();
        for (const auto& Design : Shipyard::Designs) Link->Arsenal.Add(Loader.RequestAsyncLoad(FSoftObjectPath(Design.MeshPath())));
        Link->Arsenal.Add(Loader.RequestAsyncLoad(TArray<FSoftObjectPath>{
            FSoftObjectPath(TEXT("/Game/Shadyport/Shipyard/SM_TagLighthouse")), FSoftObjectPath(TEXT("/Game/Shadyport/Shipyard/SM_TagTide"))}));
    }
    // Loaded ahead, so the first sound does not wait for the disk.
    if (ShadyportSfx::CanPlay(GetWorld()))
        for (const TCHAR* Sound : {TEXT("Cave_Lamp"), TEXT("Cave_Roll"), TEXT("Cave_Coin")}) Sounds.Add(Sound, ShadyportSfx::Load(Sound));
    if (USoundWave* Roll = Sounds.FindRef(TEXT("Cave_Roll")))
    {
        Rolling = UGameplayStatics::CreateSound2D(this, Roll);
        if (Rolling) Rolling->bAutoDestroy = false;
    }
    Pose();
}

void AShadyportIntro::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Rolling) Rolling->Stop();
    Restore();
    if (Lens.IsValid()) Lens->PostProcessSettings = Kept;
    if (Scene.IsValid()) Scene->Sharpen(false);
    Super::EndPlay(Reason);
}

void AShadyportIntro::Restore()
{
    for (const auto& Item : Outside) if (Item.IsValid()) Item->SetVisibility(true);
    Outside.Reset();
}

void AShadyportIntro::Await(AShadyportMenuScene* Set, bool bAlready)
{
    Scene = Set;
    bEntered = bAlready;
    if (bEntered) return;
    Wants = AShadyportMenuScene::Needs();
    // The hair is the last of the list, after the body and its pose. The light cuts are plain meshes and do not need it.
    if (Wants.Num() > 2 && !Wants.Last().GetAssetName().StartsWith(TEXT("SM_")))
        Springs = UAssetManager::GetStreamableManager().RequestAsyncLoad(FSoftObjectPath(TEXT("/HairStrands/Emitters/StableSpringsSystem.StableSpringsSystem")));
    Fetch();
}

void AShadyportIntro::Fetch()
{
    if (Wants.IsEmpty() || !Settled(Springs)) return;
    Character = UAssetManager::GetStreamableManager().RequestAsyncLoad(MoveTemp(Wants));
    Wants.Reset();
}

// Loaded and, in the editor, finished building. Using a mesh before that waits for it with the picture stopped.
bool AShadyportIntro::Settled(const TSharedPtr<FStreamableHandle>& Item)
{
    if (!Item.IsValid()) return true;
    if (Item->IsLoadingInProgress()) return false;
#if WITH_EDITOR
    TArray<UObject*> Assets;
    Item->GetLoadedAssets(Assets);
    for (const UObject* Asset : Assets)
    {
        if (const auto* Skin = Cast<USkinnedAsset>(Asset); Skin && Skin->IsCompiling()) return false;
        if (const auto* Mesh = Cast<UStaticMesh>(Asset); Mesh && Mesh->IsCompiling()) return false;
    }
#endif
    return true;
}

// What the first picture of the menu and the first match need: the weapons, the character and the basement.
float AShadyportIntro::Measure()
{
    const auto& Arsenal = GetGameInstance()->GetSubsystem<UShadyportConnection>()->Arsenal;
    int32 Ready = 0;
    for (const auto& Item : Arsenal) Ready += Settled(Item);
    // Dressing waits two frames, so the bench is on screen before it.
    if (!bEntered) Fetch();
    if (!bEntered && Scene.IsValid() && Time > .05 && Wants.IsEmpty() && Settled(Character))
    {
        bEntered = true;
        Scene->Enter();
    }
    const bool bSet = !Scene.IsValid() || Scene->Ready() || Scene->Missing(), bDressed = !Scene.IsValid() || bEntered;
    if (Ready == Arsenal.Num() && bSet && bDressed) return 1;
    const float Dressing = bDressed ? 1.f : Character.IsValid() ? .8f * Character->GetProgress() : 0.f;
    return FMath::Min(.98f, .45f * Ready / FMath::Max(1, Arsenal.Num()) + .30f * Dressing + .25f * bSet);
}

// The coin seats on the nearest sixteenth of the guitar, at most a tenth of a second away. The hold after it takes up the difference,
// so the opening never gets longer.
double AShadyportIntro::ToBeat() const
{
    constexpr double Sixteenth = 12.632 / 64;
    const double Next = Beat ? Beat() : -1;
    if (Next < 0) return Return0;
    // The steps still to do in this frame bring the picture up to the music.
    return Next + FMath::RoundToDouble((Return0 - Next) / Sixteenth) * Sixteenth + Left - StepTime;
}

void AShadyportIntro::Step(double Dt)
{
    Last = Now;
    double Shown = Place;
    if (Stage == EStage::Roll)
    {
        const bool bFull = Done >= 1;
        const double Goal = Clock < .2 ? RollEnter : RollStart + (RollFinish - RollStart) * Done, Pull = bFull ? 9 : 5.2, Most = bFull ? 2.1 : 1.05;
        Speed = FMath::Clamp(Speed + FMath::Clamp(Pull * Pull * (Goal - Place) - 2 * Pull * Speed, -9., bFull ? 9. : 5.) * Dt, -Most, Most);
        Place += Speed * Dt;
        // While it waits for the disk it rocks on its edge.
        const bool bStill = FMath::Abs(Speed) < .012 && Clock > .6;
        Idle += ((bStill ? 1 : 0) - Idle) * Dt * (bStill ? 2.2 : 9);
        Shown = Place + .0062 * FMath::Sin(Clock * 3.5) * Idle * (.45 + .55 * FMath::Exp(-FMath::Frac(Clock * .13) * 3));
        if (bFull && RollFinish - Place < .012) { Stage = EStage::Return; ReturnAt = Clock; From = Place; Back = ToBeat(); }
    }
    if (Stage == EStage::Return)
    {
        const double U = FMath::Clamp((Clock - ReturnAt) / Back, 0., 1.), Next = From + (CoinSeat - From) * Swing(U);
        Speed = (Next - Place) / Dt;
        Place = Shown = Next;
        Now.Seat = FMath::Square(FMath::Clamp((U - .80) / .20, 0., 1.));
        if (U >= 1) { Stage = EStage::Name; SeatAt = Clock; }
    }
    else if (Stage == EStage::Name) { Speed = 0; Shown = CoinSeat; Now.Seat = 1; }
    Now.X = Shown;
    // Never more than what has loaded, never ahead of the coin and never back. 100 is for when the coin reaches the end with everything ready.
    const double Way = (Place - RollStart) / (RollFinish - RollStart) + .006;
    Count = Stage != EStage::Roll ? 100 : FMath::Max(Count, FMath::Min(99, FMath::FloorToInt32(100 * FMath::Min<double>(Done, Way) + 1e-3)));
    // The lamp trails the coin, then opens on the whole name.
    const bool bOpen = Stage == EStage::Name;
    const double Goal = bOpen ? 0 : FMath::Max(NameEdge * .5 + Place * .5 - .05, Place - .42);
    const double Spread = bOpen ? .68 : FMath::Max(.19, (Place - NameEdge) / 2 + .09), Rate = bOpen ? 13 : 6.5;
    Now.LampX += (Goal - Now.LampX) * Rate * Dt;
    Now.LampW += (Spread - Now.LampW) * Rate * Dt;
    Clock += Dt;
}

void AShadyportIntro::Advance(float Dt)
{
    // A slow frame holds the action instead of jumping over it.
    const double Slice = FMath::Min(Dt, .05f);
    Time += Slice;
    const float Before = Done;
    Done = FMath::Max(Done, Measure());
    Quiet = Done > Before ? 0 : Quiet + Slice;
    if (LeaveAt < 0)
    {
        for (Left += Slice; Left >= StepTime; Left -= StepTime) Step(StepTime);
        if (bSkip && Done >= 1 && Time > .05) { bCut = true; Count = 100; Leave(); }
        else if (SeatAt >= 0 && Clock >= SeatAt + .72 + Return0 - Back) Leave();
    }
    // The basement counts what it turns off, so it finds the studio as it was.
    if (Reveal() >= SceneAt()) Restore();
    Hear(Slice);
    Pose();
}

void AShadyportIntro::Leave()
{
    LeaveAt = Time;
    UE_LOG(LogTemp, Display, TEXT("SHADYPORT_INTRO loaded=%.2f time=%.2f cut=%d"), Done, Time, bCut);
    if (bCut || !Lens.IsValid()) return;
    Away = Name->GetComponentTransform().GetRelativeTransform(Lens->GetComponentTransform());
    // From here the bench goes dark by itself and the name keeps its light.
    for (auto* Item : {(ULocalLightComponent*)Bench.Lamp, (ULocalLightComponent*)Bench.Warm, (ULocalLightComponent*)Bench.Cold})
        Item->SetLightingChannels(false, true, false);
}

void AShadyportIntro::Behind(UCameraComponent* Camera)
{
    if (!Camera || Eye == Camera) return;
    Eye = Camera;
    Black->AttachToComponent(Camera, FAttachmentTransformRules::KeepRelativeTransform);
    Black->SetRelativeLocationAndRotation(FVector(262, 0, 0), FRotator(90, 0, 0));
    if (Scene.IsValid()) Scene->Sharpen(!bCut);
    Pose();
}

void AShadyportIntro::Cue(FName Sound, float Gain, float Pitch)
{
    if (USoundWave* Wave = Sounds.FindRef(Sound)) UGameplayStatics::PlaySound2D(this, Wave, Gain, Pitch);
}

// The lamp, the coin on the wood and the knock when it seats. Every sound follows the movement, so a slow load never separates them.
void AShadyportIntro::Hear(float Dt)
{
    if (!bLit && Time >= LampAt) { bLit = true; Cue(TEXT("Cave_Lamp"), LampGain); }
    if (!bKnocked && SeatAt >= 0 && !bCut) { bKnocked = true; Cue(TEXT("Cave_Coin"), KnockGain); }
    if (!bClicked && Reveal() >= (bCut ? .14f : .32f)) { bClicked = true; Cue(TEXT("Cave_Lamp"), LampGain, .9f); }
    if (!Rolling) return;
    const float Fast = LeaveAt < 0 ? FMath::Min(1., FMath::Abs(Speed) / 1.1) : 0.f;
    RollGain += ((Fast < .015f ? 0.f : RollGainFull * FMath::Pow(Fast, .7f)) - RollGain) * (1 - FMath::Exp(-Dt / .03f));
    RollPitch += (.86f + .24f * Fast - RollPitch) * (1 - FMath::Exp(-Dt / .05f));
    if (RollGain < .0008f)
    {
        if (Rolling->IsPlaying()) Rolling->Stop();
        return;
    }
    Rolling->SetVolumeMultiplier(RollGain);
    Rolling->SetPitchMultiplier(RollPitch);
    if (!Rolling->IsPlaying()) Rolling->Play();
}

void AShadyportIntro::Frame(UCameraComponent* Camera, FVector2D View)
{
    auto& Look = Camera->PostProcessSettings;
    if (Lens != Camera)
    {
        Lens = Camera;
        if (!Eye.IsValid()) Eye = Camera;
        Kept = Look;
        // Exposure and film of the basement, so the name does not change when the picture passes to it.
#define SHADYPORT_LOOK(Field, Value) Look.bOverride_##Field = true; Look.Field = Value
        SHADYPORT_LOOK(AutoExposureMethod, AEM_Manual);
        SHADYPORT_LOOK(AutoExposureBias, -4.8f);
        SHADYPORT_LOOK(AutoExposureApplyPhysicalCameraExposure, false);
        SHADYPORT_LOOK(FilmSlope, .80f);
        SHADYPORT_LOOK(FilmToe, .45f);
        SHADYPORT_LOOK(FilmShoulder, .30f);
        SHADYPORT_LOOK(ColorSaturation, FVector4(.86, .86, .86, 1));
        SHADYPORT_LOOK(BloomIntensity, .35f);
        SHADYPORT_LOOK(MotionBlurAmount, 0);
        SHADYPORT_LOOK(DepthOfFieldFocalDistance, 0);
        SHADYPORT_LOOK(AmbientOcclusionIntensity, .8f);
        SHADYPORT_LOOK(AmbientOcclusionRadius, 80);
        SHADYPORT_LOOK(ColorGradingLUT, LoadObject<UTexture>(nullptr, TEXT("/Game/Shadyport/Art/Menu/Basement/T_MenuGrade")));
        SHADYPORT_LOOK(ColorGradingIntensity, 0);
        SHADYPORT_LOOK(VignetteIntensity, 0);
        SHADYPORT_LOOK(FilmGrainIntensity, 0);
#undef SHADYPORT_LOOK
        Camera->GetOwner()->SetActorLocationAndRotation(GetActorLocation() + EyeAt, UKismetMathLibrary::FindLookAtRotation(EyeAt, EyeAim));
    }
    // The strong contrast of the basement would swallow the unlit letters: it only comes in as the name leaves.
    const float Grade = bCut ? 0.f : Smooth(Reveal() / SceneAt());
    Look.ColorGradingIntensity = Grade;
    Look.VignetteIntensity = .40f * Grade;
    Look.FilmGrainIntensity = .22f * Grade;
    // The panel fits its 1280 x 720 layout inside the window. Match that scale at any shape.
    const double Scale = FMath::Max(.01, FMath::Min(View.X / 1280., View.Y / 720.));
    const double Width = View.X > 0 ? View.X / Scale / 1280. : 1.;
    Camera->bOverrideAspectRatioAxisConstraint = true;
    Camera->SetAspectRatioAxisConstraint(EAspectRatioAxisConstraint::AspectRatio_MaintainXFOV);
    Camera->SetFieldOfView(FMath::RadiansToDegrees(2 * FMath::Atan(LensWide * Width)));
}

// The paint takes the light of the same three lamps, worked out in M_EntryPaint, and keeps a little of its own for the dark.
void AShadyportIntro::Brush(double X, double LampX, double LampW, float On, bool bShow)
{
    if (!Paint || !Ink) return;
    // In with the lamp, out while the coin goes back to its place.
    float Here = bShow ? Smooth((Time - LampAt) / .25) : 0.f;
    if (Stage == EStage::Return) Here *= Smooth((ReturnAt + Back - Clock) / .16);
    else if (Stage == EStage::Name) Here = 0;
    Paint->SetVisibility(Here > .002f);
    if (Here <= .002f) return;
    // After three seconds without news it breathes slowly, next to the coin that rocks.
    const float Breath = Done < 1 && Quiet > 3 ? .5f - .5f * FMath::Cos((Quiet - 3) * 2.2) : 0.f;
    const FVector Hook(-75, (LampX - .75) * 100, 200), Beam = FVector(0, LampX * 100, 83) - Hook, Aim = Beam.GetSafeNormal();
    const double Cone = FMath::Atan(LampW * 100 / Beam.Size());
    Ink->SetScalarParameterValue(TEXT("Count"), Count);
    Ink->SetScalarParameterValue(TEXT("Here"), Here);
    Ink->SetScalarParameterValue(TEXT("Bright"), 1 - .35f * Breath);
    Ink->SetVectorParameterValue(TEXT("Hook"), FLinearColor(Hook.X, Hook.Y, Hook.Z, LampPower * On));
    Ink->SetVectorParameterValue(TEXT("Aim"), FLinearColor(Aim.X, Aim.Y, Aim.Z, FMath::Cos(Cone)));
    Ink->SetVectorParameterValue(TEXT("Warm"), FLinearColor(-55, (X - .25) * 100, 120, WarmPower * On));
    Ink->SetScalarParameterValue(TEXT("Core"), FMath::Cos(Cone * .84));
}

void AShadyportIntro::Pose()
{
    const double U = LeaveAt < 0 ? Left / StepTime : 1, D = Reveal();
    const double X = FMath::Lerp(Last.X, Now.X, U), Seated = FMath::Lerp(Last.Seat, Now.Seat, U);
    const double LampX = FMath::Lerp(Last.LampX, Now.LampX, U), LampW = FMath::Lerp(Last.LampW, Now.LampW, U);
    const bool bLeaves = D >= 0 && !bCut;
    // P and R take the knock when the coin goes in.
    const double Since = Clock - SeatAt, Knock = SeatAt >= 0 ? FMath::Exp(-Since * 16) * FMath::Cos(Since * 48) : 0;
    const bool bShow = bCut ? D < .14 : D < .86;
    for (int32 I = 0; I < Glyphs.Num(); ++I)
    {
        const double Side = I == GlyphP ? -1 : I == GlyphR ? 1 : 0;
        if (I == GlyphO) Coin->SetRelativeLocationAndRotation(FVector(-6.2 + 5.8 * Seated, X * 100, CoinRadius * 100), Turn(-(X - CoinSeat) / CoinRadius));
        else Glyphs[I]->SetRelativeLocationAndRotation(FVector(0, (NameEdge + (LetterX[I] + LetterW[I] / 2) * CapHeight + Side * .0016 * Knock) * 100, 0),
            Turn(-Side * .012 * Knock));
        Glyphs[I]->SetVisibility(bShow);
    }

    // The same three lamps, seen from the stage and from the name.
    const float On = Smooth((Time - LampAt) / .05);
    const auto Set = [&](const FLamps& Lamps, double Floor, float Power)
    {
        const FVector Hook(-75, (LampX - .75) * 100, 200 - Floor), Spot(0, LampX * 100, 83 - Floor);
        Lamps.Lamp->SetRelativeLocationAndRotation(Hook, UKismetMathLibrary::FindLookAtRotation(Hook, Spot));
        const float Cone = FMath::RadiansToDegrees(FMath::Atan(LampW * 100 / FVector::Dist(Hook, Spot)));
        Lamps.Lamp->SetOuterConeAngle(Cone);
        Lamps.Lamp->SetInnerConeAngle(Cone * .84f);
        Lamps.Warm->SetRelativeLocation(FVector(-55, (X - .25) * 100, 120 - Floor));
        Lamps.Cold->SetRelativeLocation(FVector(-165, 189, 243 - Floor));
        const auto Shine = [Power](ULocalLightComponent* Item, float Candela)
        {
            Item->SetIntensity(Candela * Power);
            Item->SetVisibility(Candela * Power > 0);
        };
        Shine(Lamps.Lamp, LampPower * On);
        Shine(Lamps.Warm, WarmPower * On);
        Shine(Lamps.Cold, ColdPower);
    };
    // The wall stays, unlit, until the basement has the view.
    const bool bBench = Eye == Lens;
    for (auto& Item : Room) Item->SetVisibility(bBench);
    Set(Bench, 0, !bBench ? 0.f : bLeaves ? 1 - Smooth(D / .26) : 1.f);
    Brush(X, LampX, LampW, On, bBench && !bLeaves && bShow);
    // Light falls with the square of the distance, and the name is smaller. The contrast of the basement asks for more of it.
    const float Grade = bLeaves ? Smooth(D / SceneAt()) : 0.f;
    Set(Own, Bench0 * 100, bLeaves && bShow ? NameSize * NameSize * FMath::Lerp(1.f, 2.4f, Grade) : 0.f);

    const double Way = bLeaves ? Swing(D / .80) : 0;
    const double Pitch = FMath::Atan2(EyeAt.Z - EyeAim.Z, FVector::Dist2D(EyeAt, EyeAim));
    for (auto& Metal : Metals) if (Metal) Metal->SetScalarParameterValue(TEXT("Tilt"), Pitch * (1 - Way));

    // In front of the basement a black sheet opens behind the name.
    const bool bMenu = Eye.IsValid() && Eye != Lens;
    const float Dark = bMenu && bLeaves ? 1 - Smooth((D - .32) / .40) : 0.f;
    Black->SetVisibility(Dark > .002f);
    if (Veil) Veil->SetScalarParameterValue(TEXT("Black"), Dark);
    if (!bLeaves || !Eye.IsValid() || !bShow) return;

    // To the corner: place and size on screen go in a straight line, and the name turns to face the lens.
    if (Name->GetAttachParent() != Eye.Get()) Name->AttachToComponent(Eye.Get(), FAttachmentTransformRules::KeepRelativeTransform);
    constexpr double Length = NameUnits * CapHeight * 100, Pixel = ShadyportMenu::NameWide / ArtWidth;
    const FVector Was = Away.GetLocation();
    const FVector Here(Was.Y / Was.X / LensWide, Was.Z / Was.X / LensWide, Length / Was.X / LensWide);
    const FVector There((ShadyportMenu::NameLeft + ArtWidth * .5 * Pixel - 640) / 640,
        -(ShadyportMenu::NameMiddle + (ArtBase - ArtHeight * .5) * Pixel - 360) / 640, (ArtWidth - 2 * ArtMargin) * Pixel / 640);
    const FVector At = FMath::Lerp(Here, There, Way);
    const double Lensed = bMenu ? LensMenu : LensWide, Far = Length / At.Z / Lensed;
    Name->SetRelativeTransform(FTransform(FQuat::Slerp(Away.GetRotation(), FQuat::Identity, Way),
        FVector(1, At.X * Lensed, At.Y * Lensed) * Far * NameSize, FVector(NameSize)));
}
