#include "ShadyportAdminMenu.h"
#include "ShadyportBrumaCanvas.h"
#include "ShadyportCaldeira.h"
#include "ShadyportCar.h"
#include "ShadyportConnection.h"
#include "ShadyportEstaleiro.h"
#include "ShadyportGame.h"
#include "ShadyportSfx.h"
#include "ShadyportShapes.h"
#include "ShadyportTrade.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

namespace
{
    constexpr int32 AdminPageSize = 9;
    const TCHAR* const CategoryLabels[FShadyportAdminMenu::CategoryCount] = {
        TEXT("Weapons"),
        TEXT("Utilities"),
        TEXT("Equipment"),
        TEXT("Vehicles"),
        TEXT("Objects")
    };

    int32 PageStart(int32 Row, int32 Total)
    {
        return FMath::Clamp(Row - AdminPageSize / 2, 0, FMath::Max(0, Total - AdminPageSize));
    }

    FVector SpawnPointInFront(const AShadyportCharacter& Runner, float Distance, float Lift = 0.f)
    {
        FVector Forward = Runner.GetActorForwardVector();
        Forward.Z = 0.f;
        if (!Forward.Normalize()) Forward = FVector(1.f, 0.f, 0.f);
        FVector Origin = Runner.GetActorLocation() + Forward * Distance;
        if (UWorld* World = Runner.GetWorld())
        {
            FHitResult Hit;
            FCollisionQueryParams Params(SCENE_QUERY_STAT(ShadyportAdminSpawn), false, &Runner);
            if (World->LineTraceSingleByChannel(Hit, Origin + FVector(0, 0, 260), Origin - FVector(0, 0, 500), ECC_WorldStatic, Params))
                Origin.Z = Hit.ImpactPoint.Z + Lift;
            else
                Origin.Z = Runner.GetActorLocation().Z - 88.f + Lift;
        }
        return Origin;
    }

    AActor* MakeAnchor(UWorld* World, const FVector& At, const FRotator& Rot)
    {
        auto* Actor = World->SpawnActor<AActor>(At, Rot);
        auto* Root = NewObject<USceneComponent>(Actor);
        Actor->SetRootComponent(Root);
        Root->RegisterComponent();
        Actor->SetActorLocationAndRotation(At, Rot);
        return Actor;
    }
}

void FShadyportAdminMenu::RefreshCatalog()
{
    Items.Reset();

    // 1. Weapons (Estaleiro) — automatically reflects every registered design.
    for (int32 I = 0; I < Estaleiro::Count; ++I)
    {
        const auto& D = Estaleiro::Designs[I];
        Items.Add({D.Name, FString(TEXT("Weapon · ")) + D.Finish, D.MeshPath(), Weapons, WeaponDesign, I});
    }

    // 2. Utilities (Caldeira) — automatically reflects every registered utility.
    for (int32 I = 0; I < Caldeira::Count; ++I)
    {
        Items.Add({Caldeira::Label(I), TEXT("Caldera · Equip with no cooldown"), {}, Utilities, CaldeiraUtility, I});
    }

    // 3. Gear & Shop items (ShadyportTrade) — automatically reflects every registered pack, vest, utility and consumable.
    for (int32 Id = ShadyportTrade::Bica; Id < ShadyportTrade::Count; ++Id)
    {
        const TCHAR* KindLabel = Id <= ShadyportTrade::Calafate ? TEXT("Backpack") :
            Id <= ShadyportTrade::Ribeira ? TEXT("Vest") :
            Id <= ShadyportTrade::Norteiro ? TEXT("Utility") : TEXT("Consumable");
        Items.Add({ShadyportTrade::ItemName(Id), FString::Printf(TEXT("%s · %d cr"), KindLabel, ShadyportTrade::Price[Id]),
            Id == ShadyportTrade::Plate ? TEXT("/Game/Shadyport/Equipamento/Carvao/SM_Carvao.SM_Carvao") : TEXT(""),
            Gear, TradeItem, Id});
    }

    // 4. Vehicles. The playable catalogue also feeds the garage.
    Items.Add({TEXT("Tidal GT · West"), TEXT("Drivable · Green"), {}, Vehicles, DrivableCar, 0});
    Items.Add({TEXT("Tidal GT · East"), TEXT("Drivable · Orange"), {}, Vehicles, DrivableCar, 1});
    for (int32 Variant=AShadyportCar::FirstGarageCar; Variant<=AShadyportCar::LastGarageCar; ++Variant)
        Items.Add({AShadyportCar::FleetName(Variant), TEXT("Drivable · Garage"), {}, Vehicles, DrivableCar, Variant+1});

    // 5. Built-in props + auto-discovered /Game/Shadyport meshes from AssetRegistry.
    Items.Add({TEXT("Bag"), TEXT("Game object"), {}, Objects, BuiltInProp, 0});
    Items.Add({TEXT("Safe"), TEXT("Game object"), {}, Objects, BuiltInProp, 1});
    Items.Add({TEXT("Practice plate"), TEXT("Interactive target"), {}, Objects, BuiltInProp, 2});

    auto& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
    if (!FPlatformProperties::RequiresCookedData())
        Registry.ScanPathsSynchronous({TEXT("/Game/Shadyport")});
    Registry.WaitForCompletion();
    TArray<FAssetData> Assets;
    Registry.GetAssetsByPath(TEXT("/Game/Shadyport"), Assets, true, true);
    Assets.Sort([](const FAssetData& A, const FAssetData& B) { return A.AssetName.LexicalLess(B.AssetName); });
    for (const auto& Asset : Assets)
    {
        const FString Type = Asset.AssetClassPath.GetAssetName().ToString();
        if (Type != TEXT("StaticMesh") && Type != TEXT("SkeletalMesh")) continue;
        const FString Pkg = Asset.PackageName.ToString();
        if (Pkg == TEXT("/Game/Shadyport/Equipamento/Carvao/SM_Carvao")) continue;
        if (Pkg.StartsWith(TEXT("/Game/Shadyport/Estaleiro/"))) continue;
        FString Nice = Asset.AssetName.ToString();
        Nice.RemoveFromStart(TEXT("SM_"));
        Nice.RemoveFromStart(TEXT("SKM_"));
        Nice.ReplaceCharInline(TEXT('_'), TEXT(' '));
        Items.Add({Nice, Type == TEXT("SkeletalMesh") ? TEXT("Skeletal mesh") : TEXT("3D mesh"),
            Asset.GetSoftObjectPath().ToString(), Objects, AssetMesh, 0});
    }

    Filter();
}

void FShadyportAdminMenu::Filter()
{
    Visible.Reset();
    for (int32 I = 0; I < Items.Num(); ++I)
        if (Items[I].Category == Tab) Visible.Add(I);
    Row = Visible.IsEmpty() ? 0 : FMath::Clamp(Row, 0, Visible.Num() - 1);
}

void FShadyportAdminMenu::SetOpen(AShadyportPlayerController& PC, bool bEnable)
{
    bOpen = bEnable;
    if (bOpen)
    {
        if (Items.IsEmpty()) RefreshCatalog();
        if (auto* Runner = Cast<AShadyportCharacter>(PC.GetPawn())) Runner->SuspendMatchInput();
    }
    PC.FlushPressedKeys();
    PC.bShowMouseCursor = bOpen;
    if (bOpen)
        PC.SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)
            .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    else
        PC.SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
}

void FShadyportAdminMenu::ClearSpawned()
{
    int32 Removed = 0;
    for (auto& Ref : Spawned)
    {
        if (AActor* Actor = Ref.Get())
        {
            Actor->Destroy();
            ++Removed;
        }
    }
    Spawned.Reset();
    Status = Removed ? FString::Printf(TEXT("Removed %d spawned items."), Removed) : TEXT("No spawned items to clear.");
}

AActor* FShadyportAdminMenu::SpawnMeshInFront(AShadyportPlayerController& PC, AShadyportCharacter& Runner, const FString& Path, const FString& Label)
{
    UObject* Asset = LoadObject<UObject>(nullptr, *Path);
    if (!Asset)
    {
        Status = FString::Printf(TEXT("Mesh unavailable: %s"), *Label);
        return nullptr;
    }
    const FVector At = SpawnPointInFront(Runner, 220.f, 0.f);
    const FRotator Facing(0.f, Runner.GetActorRotation().Yaw + 180.f, 0.f);
    AActor* Actor = MakeAnchor(PC.GetWorld(), At, Facing);
    UMeshComponent* Mesh = nullptr;
    if (auto* Static = Cast<UStaticMesh>(Asset))
    {
        auto* Comp = NewObject<UStaticMeshComponent>(Actor);
        Comp->SetupAttachment(Actor->GetRootComponent());
        Comp->SetStaticMesh(Static);
        Comp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Comp->SetCollisionResponseToAllChannels(ECR_Block);
        Comp->RegisterComponent();
        Mesh = Comp;
    }
    else if (auto* Skel = Cast<USkeletalMesh>(Asset))
    {
        auto* Comp = NewObject<USkeletalMeshComponent>(Actor);
        Comp->SetupAttachment(Actor->GetRootComponent());
        Comp->SetSkeletalMesh(Skel);
        Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Comp->RegisterComponent();
        Mesh = Comp;
    }
    if (Mesh)
    {
        const FBox Box = Mesh->Bounds.GetBox();
        if (Box.IsValid)
            Mesh->AddWorldOffset(FVector(0.f, 0.f, At.Z - Box.Min.Z));
    }
    Spawned.Add(Actor);
    Status = FString::Printf(TEXT("Spawned: %s"), *Label);
    return Actor;
}

void FShadyportAdminMenu::Execute(AShadyportPlayerController& PC, AShadyportCharacter& Runner, const FEntry& Entry, bool bForceWorldSpawn)
{
    UWorld* World = PC.GetWorld();
    if (!World) return;

    switch (Entry.Kind)
    {
    case WeaponDesign:
        if (bForceWorldSpawn)
        {
            SpawnMeshInFront(PC, Runner, Entry.AssetPath, Entry.Name);
        }
        else
        {
            if (Runner.Utility) Runner.ServerUtility(0);
            Runner.bHolstered = false;
            Runner.bCompact = Entry.Index == 1;
            if (Entry.Index != 1) Runner.PrimaryDesign = uint8(Entry.Index);
            Runner.Charge = Runner.Capacity();
            Runner.SpareCharge = 10;
            Runner.ReloadUntil = 0;
            Runner.EquipUntil = 0;
            Status = FString::Printf(TEXT("Equipped: %s (Space spawns it on the ground)"), *Entry.Name);
        }
        break;

    case CaldeiraUtility:
        if (Runner.UtilityReady.IsValidIndex(Entry.Index)) Runner.UtilityReady[Entry.Index] = 0.0;
        Runner.ServerUtility(uint8(Entry.Index + 1));
        Status = FString::Printf(TEXT("Utility ready: %s"), *Entry.Name);
        break;

    case TradeItem:
    {
        if (bForceWorldSpawn && Entry.Index == ShadyportTrade::Plate)
        {
            SpawnMeshInFront(PC, Runner, Entry.AssetPath, Entry.Name);
            break;
        }
        auto& Kit = PC.Wallet;
        if (ShadyportTrade::Wear(Entry.Index))
        {
            Kit.Owned |= 1 << Entry.Index;
            if (Entry.Index <= ShadyportTrade::Calafate) Kit.Pack = Entry.Index;
            else
            {
                Kit.Vest = Entry.Index;
                PC.UpdateMarketVest(Runner,uint8(Kit.Vest),true);
            }
            if (auto* PS = Runner.GetPlayerState<AShadyportPlayerState>()) PS->MarketPack = uint8(Kit.Pack);
            Status = FString::Printf(TEXT("Equipped: %s"), *Entry.Name);
        }
        else
        {
            const int32 Have = ShadyportTrade::Amount(Kit.Carry, Entry.Index);
            const int32 MaxStack = Entry.Index <= ShadyportTrade::Norteiro ? 1 : ShadyportTrade::MaxLoad;
            const int32 Need = ShadyportTrade::Size[Entry.Index - ShadyportTrade::Escuta];
            if (Have >= MaxStack)
                Status = FString::Printf(TEXT("You already have the maximum of %s."), *Entry.Name);
            else if (Kit.Used() + Need > Kit.Capacity())
                Status = FString::Printf(TEXT("No space in backpack (%d/%d). Equip a larger backpack."), Kit.Used(), Kit.Capacity());
            else
            {
                Kit.Carry += ShadyportTrade::Unit(Entry.Index);
                Status = FString::Printf(TEXT("Added to cargo: %s"), *Entry.Name);
            }
        }
        break;
    }

    case DrivableCar:
    {
        const FVector At = SpawnPointInFront(Runner, 460.f, 65.f);
        const FRotator Facing(0.f, Runner.GetActorRotation().Yaw + 90.f, 0.f);
        if (auto* Car = World->SpawnActor<AShadyportCar>(At, Facing))
        {
            Car->bEast = Entry.Index == 1;
            if (Entry.Index>1 && !Car->SelectFleetCar(Entry.Index-1))
            {
                Car->Destroy();
                Status = TEXT("Could not load the car.");
                break;
            }
            Spawned.Add(Car);
            Status = FString::Printf(TEXT("Spawned: %s"), *Entry.Name);
        }
        break;
    }

    case BuiltInProp:
    {
        const FVector At = SpawnPointInFront(Runner, 240.f, 0.f);
        const FRotator Facing(0.f, Runner.GetActorRotation().Yaw + 180.f, 0.f);
        if (Entry.Index == 2)
        {
            if (auto* Plate = World->SpawnActor<AShadyportPlate>(At + FVector(0, 0, 77.f), Facing))
            {
                Spawned.Add(Plate);
                Status = TEXT("Spawned: Practice plate");
            }
        }
        else
        {
            AActor* Actor = MakeAnchor(World, At, Facing);
            auto* Shape = Entry.Index == 0 ? ShadyportShapes::BagModel(Actor, At + FVector(0, 0, 23.5f)) :
                ShadyportShapes::SafeModel(Actor, At + FVector(0, 0, 63.f));
            if (Shape) Shape->AttachToComponent(Actor->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
            Spawned.Add(Actor);
            Status = FString::Printf(TEXT("Spawned: %s"), *Entry.Name);
        }
        break;
    }

    case AssetMesh:
        SpawnMeshInFront(PC, Runner, Entry.AssetPath, Entry.Name);
        break;
    }

    ShadyportSfx::MenuCue(&PC, true);
}

bool FShadyportAdminMenu::Input(AShadyportPlayerController& PC, const FKey& Key)
{
    auto* Runner = Cast<AShadyportCharacter>(PC.GetPawn());
    if (!Runner) { SetOpen(PC, false); return true; }

    if (Key == EKeys::Escape || ShadyportKeys::Is(EShadyportAction::Admin, Key))
    {
        SetOpen(PC, false);
        return true;
    }
    if (Key == EKeys::Left || Key == EKeys::Right || Key == EKeys::Tab)
    {
        Tab = (Tab + CategoryCount + (Key == EKeys::Left ? -1 : 1)) % CategoryCount;
        Row = 0;
        Filter();
        ShadyportSfx::MenuCue(&PC, false);
        return true;
    }
    if (Key == EKeys::Up || Key == EKeys::MouseScrollUp)
    {
        if (!Visible.IsEmpty()) Row = (Row + Visible.Num() - 1) % Visible.Num();
        return true;
    }
    if (Key == EKeys::Down || Key == EKeys::MouseScrollDown)
    {
        if (!Visible.IsEmpty()) Row = (Row + 1) % Visible.Num();
        return true;
    }
    if (Key == EKeys::PageUp)
    {
        Row = FMath::Max(0, Row - AdminPageSize);
        return true;
    }
    if (Key == EKeys::PageDown)
    {
        if (!Visible.IsEmpty()) Row = FMath::Min(Visible.Num() - 1, Row + AdminPageSize);
        return true;
    }
    if (Key == EKeys::BackSpace)
    {
        ClearSpawned();
        ShadyportSfx::MenuCue(&PC, true);
        return true;
    }
    if (Key == EKeys::Enter || Key == EKeys::SpaceBar)
    {
        if (Visible.IsValidIndex(Row))
            Execute(PC, *Runner, Items[Visible[Row]], Key == EKeys::SpaceBar);
        return true;
    }
    if (Key == EKeys::LeftMouseButton)
    {
        float MX = 0.f, MY = 0.f;
        int32 W = 0, H = 0;
        if (!PC.GetMousePosition(MX, MY)) return true;
        PC.GetViewportSize(W, H);
        const float Scale = FMath::Min(W / 1152.f, H / 684.f);
        if (Scale <= 0.f) return true;
        const float X = (MX - W * .5f) / Scale + 470.f;
        const float Y = (MY - H * .5f) / Scale + 296.f;

        // Close button (top-right).
        if (X >= 888.f && X <= 936.f && Y >= 14.f && Y <= 62.f)
        {
            SetOpen(PC, false);
            return true;
        }
        // Category tabs.
        if (Y >= 86.f && Y <= 128.f && X >= 32.f && X < 908.f)
        {
            const int32 NextTab = FMath::Clamp(int32((X - 32.f) / 175.f), 0, CategoryCount - 1);
            if (NextTab != Tab)
            {
                Tab = NextTab;
                Row = 0;
                Filter();
                ShadyportSfx::MenuCue(&PC, false);
            }
            return true;
        }
        // Item rows.
        if (X >= 32.f && X < 908.f && Y >= 142.f && Y < 142.f + AdminPageSize * 40.f)
        {
            const int32 Start = PageStart(Row, Visible.Num());
            const int32 Pick = Start + int32((Y - 142.f) / 40.f);
            if (Visible.IsValidIndex(Pick))
            {
                Row = Pick;
                Execute(PC, *Runner, Items[Visible[Row]], false);
            }
            return true;
        }
        // Footer buttons.
        if (Y >= 522.f && Y <= 568.f)
        {
            if (X >= 32.f && X < 268.f) { ClearSpawned(); ShadyportSfx::MenuCue(&PC, true); }
            else if (X >= 668.f && X < 908.f && Visible.IsValidIndex(Row))
                Execute(PC, *Runner, Items[Visible[Row]], false);
        }
        return true;
    }
    return true;
}

void FShadyportAdminMenu::Draw(const ShadyportHUDCanvas::FClay& Board, const AShadyportPlayerController& PC, float Width, float Height) const
{
    using namespace ShadyportHUDCanvas;
    const FBruma B{Board};
    const float X = Width * .5f - 470.f;
    const float Y = Height * .5f - 296.f;

    float MX = -1.f, MY = -1.f;
    int32 VW = 0, VH = 0;
    PC.GetViewportSize(VW, VH);
    const float K = FMath::Min(VW / 1152.f, VH / 684.f);
    if (K > 0.f && PC.GetMousePosition(MX, MY))
    {
        MX = (MX - VW * .5f) / K + 470.f;
        MY = (MY - VH * .5f) / K + 296.f;
    }

    Board.Shade();
    Board.Panel(X, Y, 940.f, 592.f, Paint(0x0D202C, .97f), 16.f);
    Board.Panel(X, Y, 4.f, 592.f, Yellow, 0.f);
    B.Say(TEXT("MY BASE    /    ADMINISTRATOR"), X + 32.f, Y + 26.f, 13.f, Sand, 420.f);
    B.SayTitle(TEXT("Item inventory"), X + 32.f, Y + 54.f, 30.f, Paper, 420.f);
    B.Say(FString::Printf(TEXT("%d items   ·   %d spawned"), Items.Num(), Spawned.Num()), X + 868.f, Y + 46.f, 15.f, Haze, 280.f, 2);
    B.Say(TEXT("×"), X + 912.f, Y + 38.f, 28.f, Muted, 28.f, 1);

    for (int32 I = 0; I < CategoryCount; ++I)
    {
        const float L = X + 32.f + I * 175.f;
        const bool Active = I == Tab;
        const bool Hover = MX >= 32.f + I * 175.f && MX < 32.f + (I + 1) * 175.f && MY >= 86.f && MY <= 128.f;
        B.Say(CategoryLabels[I], L + 85.f, Y + 106.f, 16.f, Active ? Sand : Hover ? Paper : Haze, 164.f, 1);
        Board.Line(L, Y + 126.f, L + 168.f, Y + 126.f, Active ? Yellow : Slate, Active ? 3.f : 1.5f);
    }

    const int32 Start = PageStart(Row, Visible.Num());
    if (Visible.IsEmpty())
    {
        B.SayNote(TEXT("No items in this category."), X + 40.f, Y + 180.f, 17.f, Haze, 400.f);
    }
    for (int32 I = 0; I < AdminPageSize && Visible.IsValidIndex(Start + I); ++I)
    {
        const auto& Entry = Items[Visible[Start + I]];
        const float RY = Y + 142.f + I * 40.f;
        const bool Selected = Start + I == Row;
        const bool Hover = MX >= 32.f && MX < 908.f && MY >= 142.f + I * 40.f && MY < 142.f + (I + 1) * 40.f;
        if (Selected || Hover)
            Board.Panel(X + 32.f, RY, 876.f, 36.f, Selected ? Paint(0x284352, .95f) : Paint(0x18303E, .85f), 5.f);
        if (Selected) Board.Panel(X + 32.f, RY + 5.f, 3.f, 26.f, Yellow, 1.f);
        B.Say(FString::Printf(TEXT("%02d"), Start + I + 1), X + 48.f, RY + 18.f, 13.f, Selected ? Sand : Muted, 34.f);
        B.Say(Entry.Name, X + 88.f, RY + 18.f, 17.f, Selected ? Sand : Paper, 370.f);
        B.SayNote(Entry.Detail, X + 480.f, RY + 18.f, 14.f, Haze, 280.f);
        const TCHAR* Verb = (Entry.Kind == WeaponDesign || Entry.Kind == CaldeiraUtility || Entry.Kind == TradeItem)
            ? TEXT("Equip") : TEXT("Spawn");
        B.Say(Verb, X + 892.f, RY + 18.f, 14.f, Selected ? Sand : Mint, 110.f, 2);
    }

    const FString Foot = Status.IsEmpty()
        ? TEXT("Enter / Click: equip or spawn   ·   Space (weapons and plate): spawn 3D   ·   ") + ShadyportKeys::Name(EShadyportAction::Admin) + TEXT(" / Esc: close")
        : Status;
    B.SayNote(Foot, X + 32.f, Y + 506.f, 14.f, Status.IsEmpty() ? Haze : Mint, 876.f);

    Board.Panel(X + 32.f, Y + 526.f, 236.f, 42.f, Paint(0x1B313E, .95f), 5.f);
    B.Say(TEXT("Clear spawned  (Backspace)"), X + 150.f, Y + 547.f, 14.f, Paper, 224.f, 1);

    Board.Panel(X + 668.f, Y + 526.f, 240.f, 42.f, Yellow, 5.f);
    B.Say(TEXT("Spawn / Equip  (Enter)"), X + 788.f, Y + 547.f, 15.f, Night, 224.f, 1);
}
