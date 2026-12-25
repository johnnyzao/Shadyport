#include "ShadyportFieldProbe.h"
#include "ShadyportSettings.h"

#if !UE_BUILD_SHIPPING
#include "ShadyportBlock.h"
#include "ShadyportProfile.h"
#include "ShadyportShops.h"
#include "ShadyportFpsRules.h"
#include "ShadyportGameMode.h"
#include "ShadyportGameState.h"
#include "ShadyportAdminMenu.h"
#include "ShadyportStudio.h"
#include "Engine/StaticMesh.h"
#include "ShadyportAlpha.h"
#include "ShadyportMaps.h"
#include "ShadyportCasings.h"
#include "ShadyportCar.h"
#include "Engine/Texture2D.h"
#include "ShadyportCaldera.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ShadyportConnection.h"
#include "ShadyportShipyard.h"
#include "ShadyportFieldCache.h"
#include "ShadyportFieldInventoryUI.h"
#include "ShadyportGameMode.h"
#include "ShadyportCharacter.h"
#include "ShadyportTrade.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Slate/SceneViewport.h"

struct FShadyportFieldProbeAccess
{
    static bool Kit(AShadyportPlayerController& PC,AShadyportCharacter& Runner,int32 Choice)
    {
        return PC.ApplyCombatKit(Runner,Choice);
    }
    static TArray<int32>& Keys(AShadyportPlayerController& PC) { return PC.FieldShortcuts; }
    static int32 NextRequest(AShadyportPlayerController& PC) { return ++PC.FieldRequest; }
    static TArray<FShadyportFieldItem>& Pack(AShadyportPlayerController& PC) { return PC.FieldPack; }
    static TArray<FShadyportFieldItem>& Equipment(AShadyportPlayerController& PC) { return PC.FieldEquipment; }
    static TArray<FShadyportFieldItem>& Pouch(AShadyportPlayerController& PC) { return PC.FieldPouch; }
};

bool ShadyportFieldProbe::PrepareCombatKit(AShadyportPlayerController& PC,AShadyportCharacter& Runner,int32 Choice)
{
    return PC.HasAuthority() && FShadyportFieldProbeAccess::Kit(PC,Runner,Choice);
}

namespace
{
    using namespace ShadyportFieldInventoryUI;
    using ShadyportFieldGrid::Columns;
    using ShadyportFieldGrid::Rows;
    using ShadyportFieldGrid::Capacity;

    void SendKey(AShadyportPlayerController& PC,FViewport& Viewport,const FKey& Key,bool Down)
    {
        PC.InputKey(FInputKeyEventArgs(&Viewport,FInputDeviceId::CreateFromInternalId(0),Key,
            Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
    }

    FKey KeyByName(const FString& Name)
    {
        if (Name==TEXT("left")) return EKeys::LeftMouseButton;
        if (Name==TEXT("right")) return EKeys::RightMouseButton;
        if (Name==TEXT("shift")) return EKeys::LeftShift;
        return FKey(FName(*Name));
    }

    EZone ZoneByName(const FString& Name)
    {
        if (Name==TEXT("pack")) return EZone::Pack;
        if (Name==TEXT("external")) return EZone::External;
        if (Name==TEXT("equipment")) return EZone::Equipment;
        if (Name==TEXT("hotbar")) return EZone::Hotbar;
        if (Name==TEXT("pouch")) return EZone::Pouch;
        if (Name==TEXT("action")) return EZone::Action;
        if (Name==TEXT("ground")) return EZone::Ground;
        return EZone::None;
    }

    // Locate the target using the same hit-testing as the game, including cells covered by a large item.
    bool PointAt(AShadyportPlayerController& PC,EZone Zone,int32 Cell)
    {
        int32 Width=0,Height=0;
        PC.GetViewportSize(Width,Height);
        const float Scale=FMath::Min(Width/1152.f,Height/684.f);
        if (Scale<=0.f || Zone==EZone::None) return false;
        const FView View=PC.FieldView();
        const auto Match=[&](FVector2D Pt)
        {
            const FHit Result=Hit(View,Width/Scale,Height/Scale,Pt/Scale);
            if (Zone==EZone::Ground) return Result.Zone==Zone && Pt.X<24 && Pt.Y<24;
            return Result.Zone==Zone && Result.Cell==Cell;
        };
        FIntPoint First(-1,-1),Last(-1,-1);
        for (int32 Y=4;Y<Height;Y+=8)
            for (int32 X=4;X<Width;X+=8)
                if (Match({double(X),double(Y)}))
                {
                    if (First.X<0) First={X,Y};
                    Last={X,Y};
                }
        if (First.X<0) return false;
        const FIntPoint Centre=(First+Last)/2;
        auto* Client=PC.GetWorld()->GetGameViewport();
        auto* Viewport=Client ? Client->GetGameViewport() : nullptr;
        if (!Viewport) return false;
        const FGeometry Geometry=Viewport->GetCachedGeometry();
        const FVector2D Local=FVector2D(Centre)*Geometry.GetLocalSize()/FVector2D(Width,Height);
        const FVector2D Position=Geometry.LocalToAbsolute(Local);
        const TSet<FKey> Buttons;
        Viewport->OnMouseMove(Geometry,FPointerEvent(0,Position,Position,Buttons,EKeys::Invalid,0,FModifierKeysState()));
        FVector2D Actual;
        return PC.GetMousePosition(Actual.X,Actual.Y) && Match(Actual);
    }

    // A clear straight road with room to drive towards -X. Porto/Gaia: Rua das Traseiras, street level at 402.
    FVector ClearRoad(const UWorld* World)
    {
        return ShadyportMaps::IsTwin(World) ? FVector(6000,83100,402) : FVector(11000,21400,0);
    }

    bool PlaceAtHouse(AShadyportPlayerController& PC,AShadyportCharacter& Runner)
    {
        if (Runner.Ride || PC.FieldOpen()) return false;
        auto* World=Runner.GetWorld();
        for (TActorIterator<AShadyportFieldCache> It(World);It;++It)
        {
            if (It->Kind!=AShadyportFieldCache::House || !It->ActorHasTag(TEXT("FieldTestHouse"))) continue;
            const FVector House=It->GetActorLocation();
            for (const FVector Offset : {FVector(-130,0,0),FVector(0,130,0),FVector(0,-130,0),FVector(130,0,0)})
            {
                const FVector At=House+Offset;
                FCollisionQueryParams Query(SCENE_QUERY_STAT(FieldProbeFloor),false,&Runner);
                FHitResult Floor;
                if (!World->LineTraceSingleByChannel(Floor,At+FVector(0,0,90),At-FVector(0,0,200),
                    ECC_WorldStatic,Query) || Floor.ImpactNormal.Z<.8) continue;
                Runner.StartLife(Floor.ImpactPoint+FVector(0,0,98),(House-At).Rotation());
                if (It->CanReach(Runner)) return true;
            }
        }
        return false;
    }

    bool PlaceCar(AShadyportPlayerController& PC,AShadyportCharacter& Runner,bool bAtBoot)
    {
        if (Runner.Ride || PC.FieldOpen()) return false;
        for (TActorIterator<AShadyportCar> It(Runner.GetWorld());It;++It)
        {
            if (It->Driver || !It->Running()) continue;
            It->Park();
            const FVector Road=ClearRoad(Runner.GetWorld());
            It->SetActorLocationAndRotation(Road+FVector(0,0,73),FRotator(0,180,0));
            It->ResetMotion();
            Runner.StartLife(Road+FVector(bAtBoot ? 185 : -185,-170,100),FRotator(0,180,0));
            return AShadyportCar::Near(&Runner)==*It;
        }
        return false;
    }

    const FItem* Named(const TArray<FItem>& Items,const TCHAR* Name)
    {
        return Items.FindByPredicate([Name](const FItem& Item){return Item.Name==Name;});
    }

    // Every level of the bag has the same name. This is the legendary one.
    const FItem* Bag(const TArray<FItem>& Items)
    {
        return Items.FindByPredicate([](const FItem& Item){return Item.Name==TEXT("Duffel bag") && Item.Rarity==ShadyportFieldGrid::Legendary;});
    }

    int32 Id(const FItem* Item) { return Item ? Item->Id : 0; }
    int32 At(const FItem* Item) { return Item ? Item->Cell : INDEX_NONE; }

    int32 FreePair(const TArray<FItem>& Items)
    {
        bool Occupied[Capacity]={};
        for (const FItem& Item : Items)
            for (int32 Y=Item.Cell/Columns;Y<FMath::Min(Rows,Item.Cell/Columns+Item.Height);++Y)
                for (int32 X=Item.Cell%Columns;X<FMath::Min(Columns,Item.Cell%Columns+Item.Width);++X)
                    Occupied[Y*Columns+X]=true;
        for (int32 Cell=0;Cell<Capacity;++Cell)
            if (Cell%Columns<Columns-1 && !Occupied[Cell] && !Occupied[Cell+1]) return Cell;
        return INDEX_NONE;
    }

    int32 SupplyKind=0;
    TWeakObjectPtr<AShadyportCar> TestCar;

    void State(AShadyportPlayerController& PC,AShadyportCharacter& Runner,int32 Seq,bool bOk)
    {
        const FView View=PC.FieldView();
        const FItem* Candidate=Named(View.Pack,Shipyard::Designs[2].Name);
        const FItem* Primary=View.Equipment.FindByPredicate([](const FItem& Item){return Item.Cell==0;});
        const FItem* Grenade=View.Pack.FindByPredicate([](const FItem& Item){return Item.UtilityIndex==0;});
        const FItem* GrenadeOut=View.External.FindByPredicate([](const FItem& Item){return Item.UtilityIndex==0;});
        const FItem* Hot5=View.Hotbar.FindByPredicate([](const FItem& Item){return Item.Cell==4;});
        const FItem* Hot3=View.Hotbar.FindByPredicate([](const FItem& Item){return Item.Cell==2;});
        const FItem* PackWide=Bag(View.Pack);
        const FItem* ExternalWide=Bag(View.External);
        const FItem* Pills=Named(View.External,ShadyportTrade::ItemName(ShadyportTrade::Pills));
        const auto* Wide=PackWide ? PackWide : ExternalWide;
        const auto* Boot=PC.FieldNearbyBoot(Runner);
        const auto* Supply=SupplyKind ? Named(View.Pack,ShadyportTrade::ItemName(SupplyKind)) : nullptr;
        int32 Props=0;
        for (auto* Part:TInlineComponentArray<UStaticMeshComponent*>(&Runner))
            if ((Part->GetFName()==TEXT("SupplyView") || Part->GetFName()==TEXT("SupplyBody")) &&
                Part->GetStaticMesh()) ++Props;
        if (Runner.GetVelocity().Size2D()>0)
            UE_LOG(LogTemp,Display,TEXT("FIELD_POSITION %s yaw=%.1f"),*Runner.GetActorLocation().ToString(),PC.GetControlRotation().Yaw);
        int32 Accepted=0,Refused=0;
        for (const auto& Pulse : View.Pulses)
        {
            if (Pulse.Value>0) Accepted=Pulse.Key;
            else Refused=Pulse.Key;
        }
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_FIELD_PROBE seq=%d ok=%d ready=%d view=%d cursor=%d ")
            TEXT("w=%d shift=%d pawn_speed=%d crouched=%d vz=%d ride=%d car_speed=%d driver=%d boot_open=%d ammo=%d design=%d ")
            TEXT("pending=%d confirm_delete=%d pack=%d external=%d weapon=%d weapon_cell=%d primary=%d hot3=%d selected=%d dragged=%d can_drop=%d ")
            TEXT("pack_wide=%d pack_cell=%d source_wide=%d source_cell=%d wide_w=%d wide_h=%d ")
            TEXT("pack_fit=%d source_fit=%d pills=%d pills_cell=%d ")
            TEXT("hp=%d bonus=%d armor=%d applying=%d gesture=%d meshes=%d zoom=%d stock=%d supply=%d cell=%d ")
            TEXT("cocaine=%d integrity=%d grenade=%d grenade_cell=%d grenade_out=%d grenade_out_cell=%d hot5=%d reserve=%d capacity=%d reloading=%d cursor_x=%d cursor_y=%d accepted=%d refused=%d"),
            Seq,int32(bOk),int32(PC.FieldReady()),int32(View.Mode),int32(PC.bShowMouseCursor),
            int32(PC.IsInputKeyDown(EKeys::W)),int32(PC.IsInputKeyDown(EKeys::LeftShift)),
            FMath::RoundToInt32(Runner.GetVelocity().Size2D()),int32(Runner.bIsCrouched),
            FMath::RoundToInt32(Runner.GetVelocity().Z),int32(Runner.Ride!=nullptr),
            Runner.Ride ? FMath::RoundToInt(Runner.Ride->Speed) : 0,int32(Runner.Ride && Runner.Ride->Driver==&Runner),
            int32(Boot && Boot->bOpen),Runner.Ammo(),int32(Runner.DesignIndex()),
            View.PendingDelete,int32(Runner.bConfirmDelete),View.Pack.Num(),View.External.Num(),Id(Candidate),At(Candidate),Id(Primary),Id(Hot3),View.Selected,
            View.Dragged,int32(View.bCanDrop),Id(PackWide),At(PackWide),Id(ExternalWide),At(ExternalWide),
            Wide ? int32(Wide->Width) : 0,Wide ? int32(Wide->Height) : 0,
            FreePair(View.Pack),FreePair(View.External),Id(Pills),At(Pills),
            int32(Runner.HP),Runner.TemporaryHP,int32(Runner.Armor),PC.Applying,int32(Runner.Consuming),Props,
            FMath::RoundToInt(Runner.Aim*100.f),
            ShadyportTrade::Amount(PC.Wallet.Carry,SupplyKind),Id(Supply),At(Supply),
            int32(PC.CocaineUntil>Runner.Clock()),TestCar.IsValid() ? int32(TestCar->Integrity) : -1,
            Id(Grenade),At(Grenade),Id(GrenadeOut),At(GrenadeOut),Id(Hot5),
            Runner.Reserve(),Runner.Capacity(),int32(Runner.ReloadUntil>Runner.Clock()),
            FMath::RoundToInt32(View.Cursor.X),FMath::RoundToInt32(View.Cursor.Y),
            Accepted,Refused);
    }
}

void ShadyportFieldProbe::Run(AShadyportPlayerController& Controller,const FString& Command)
{
    auto* World=Controller.GetWorld();
    if (!World || !FParse::Param(FCommandLine::Get(),TEXT("ShadyportFieldTest"))) return;
    auto* Runner=Cast<AShadyportCharacter>(Controller.GetPawn());
    auto* Client=World->GetGameViewport();
    if (!Runner || !Client || !Client->Viewport) return;
    TArray<FString> Parts;
    Command.ParseIntoArrayWS(Parts);
    if (Parts.Num()<2) return;

    const FString& Verb=Parts[1];
    if (World->GetNetMode()!=NM_Standalone)
    {
        if (!Controller.IsLocalController() || !FParse::Param(FCommandLine::Get(),TEXT("CalderaTest")) ||
            !World->GetMapName().EndsWith(TEXT("TestZone"))) return;
        FString BindAddress;
        if (World->GetNetMode()==NM_ListenServer)
        {
            if (!FParse::Value(FCommandLine::Get(),TEXT("MULTIHOME="),BindAddress) ||
                BindAddress!=TEXT("127.0.0.1")) return;
        }
        else if (World->GetNetMode()!=NM_Client || World->URL.Host!=TEXT("127.0.0.1")) return;
        if (Verb==TEXT("strafeTest") && Parts.Num()==4 && World->GetNetMode()==NM_Client)
        {
            const FKey Direction=Parts[2]==TEXT("A") ? EKeys::A : Parts[2]==TEXT("D") ? EKeys::D : EKeys::S;
            if ((Parts[2]==TEXT("S") || Direction!=EKeys::S) && (Parts[3]==TEXT("on") || Parts[3]==TEXT("off")))
                SendKey(Controller,*Client->Viewport,Direction,Parts[3]==TEXT("on"));
            return;
        }
        if (Verb==TEXT("observe"))
        {
            for (TActorIterator<AShadyportCharacter> It(World);It;++It)
            {
                if (*It==Runner || It->IsBot() || !It->GetPlayerState()) continue;
                const auto* Mesh=It->GetMesh();
                const FVector Hand=Mesh->GetSocketTransform(TEXT("hand_r"),RTS_Component).GetLocation()-
                    Mesh->GetSocketTransform(TEXT("upperarm_r"),RTS_Component).GetLocation();
                UE_LOG(LogTemp,Display,TEXT("GRENADE_OBS seq=%s slot=%d aim=%d hold=%d winding=%d cast=%.3f speed=%.1f hand=%s"),
                    *Parts[0],int(It->Utility),int(It->PreparingThrow()),int(It->HoldingThrow()),int(It->WindingUp()),It->ThrowAt,
                    It->GetVelocity().Size2D(),*Hand.ToString());
            }
            return;
        }
        if (!Controller.HasAuthority() || (Verb!=TEXT("state") && Verb!=TEXT("supply") &&
            Verb!=TEXT("utilities") && Verb!=TEXT("key"))) return;
    }
    if (!Controller.HasAuthority()) return;
    bool bOk=false;
    if (Verb==TEXT("state") && Parts.Num()==2) bOk=true;
    else if (Verb==TEXT("toggledelete") && Parts.Num()==2)
        bOk=Runner->AdjustMatchSetting(EShadyportSetting::ConfirmDelete,1);
    else if (Verb==TEXT("unbound") && Parts.Num()==3)
    {
        const int32 Id=FCString::Atoi(*Parts[2]);
        const auto View=Controller.FieldView();
        const auto Same=[Id](const FItem& Entry){return Entry.Id==Id;};
        bOk=Id && !View.Hotbar.ContainsByPredicate(Same) && !View.Equipment.ContainsByPredicate(Same) &&
            !View.Pack.ContainsByPredicate(Same) && !View.Pouch.ContainsByPredicate(Same);
    }
    else if (Verb==TEXT("trialkit") && Parts.Num()==4 && Controller.FieldReady())
    {
        const int32 Kind=FCString::Atoi(*Parts[2]);
        if (!ShadyportTrade::TrialKit(Kind)) return;
        auto& Menu=Controller.AdminMenu();
        auto& Grid=FShadyportFieldProbeAccess::Pack(Controller);
        const int32 Before=ShadyportFieldGrid::Units(Grid,uint8(Kind));
        if (Parts[3]==TEXT("grant"))
        {
            Menu.RefreshCatalog();
            const auto* Entry=Menu.Items.FindByPredicate([Kind](const FShadyportAdminMenu::FEntry& Item)
                { return Item.Kind==FShadyportAdminMenu::TradeItem && Item.Index==Kind; });
            if (Entry) Menu.Apply(Controller,*Runner,FShadyportAdminMenu::FEntry(*Entry),false);
            bOk=ShadyportFieldGrid::Units(Grid,uint8(Kind))==Before+1;
        }
        else if (Parts[3]==TEXT("use"))
        {
            const auto* Found=Grid.FindByPredicate([Kind](const FShadyportFieldItem& Item){return Item.Kind==Kind;});
            if (Found) { Controller.ServerFieldUse(Found->Id); bOk=true; }
        }
        else if (Parts[3]==TEXT("hit")) { Menu.TakeHit(*Runner); bOk=true; }
        else bOk=Before==FCString::Atoi(*Parts[3]);
    }
    else if (Verb==TEXT("supply") && Parts.Num()==3 && !Controller.Applying && !Controller.FieldOpen())
    {
        using namespace ShadyportTrade;
        const int32 Kind=FCString::Atoi(*Parts[2]);
        if (Kind>=RepairKit && Valid(Kind) && Controller.FieldReady())
        {
            SupplyKind=Kind;
            Controller.Wallet.Owned|=(1<<Duffel5)|(1<<Harbor);
            Controller.Wallet.Pack=Duffel5;
            Controller.Wallet.Carry=Unit(Kind);
            Controller.UpdateMarketVest(*Runner,Harbor,true);
            Controller.FieldTick(*Runner);
            bOk=Controller.Wallet.Check();
        }
    }
    else if (Verb==TEXT("packlimits") && Parts.Num()==2 && Controller.FieldReady() && !Controller.FieldOpen())
    {
        using namespace ShadyportTrade;
        auto& Menu=Controller.AdminMenu();
        Menu.RefreshCatalog();
        auto& Grid=FShadyportFieldProbeAccess::Pack(Controller);
        bOk=true;
        for (int32 Kind=FirstStock;Kind<Count && bOk;++Kind)
        {
            if (!Valid(Kind)) continue;
            const auto* Entry=Menu.Items.FindByPredicate([Kind](const FShadyportAdminMenu::FEntry& Item)
                { return Item.Kind==FShadyportAdminMenu::TradeItem && Item.Index==Kind; });
            if (!Entry) { bOk=false; break; }
            Controller.Wallet.Carry=0;
            Grid.Reset();
            const int32 LimitInGrid=BackpackCells/Size[Kind-FirstStock]*Stack(Kind);
            for (int32 N=1;N<=LimitInGrid+1;++N)
            {
                Menu.Apply(Controller,*Runner,FShadyportAdminMenu::FEntry(*Entry),false);
                const int32 Wanted=FMath::Min(N,LimitInGrid);
                bOk=Controller.Wallet.Carry==Unit(Kind)*Wanted && ShadyportFieldGrid::Units(Grid,uint8(Kind))==Wanted &&
                    Grid.Num()==(Wanted+Stack(Kind)-1)/Stack(Kind) &&
                    !Grid.ContainsByPredicate([Kind](const FShadyportFieldItem& Item){return Item.Count>Stack(Kind);});
                if (!bOk) break;
            }
            ShadyportCity::FBase Restored;
            bOk&=Restored.Decode(Controller.Wallet.Encode()) && Restored.Carry==Controller.Wallet.Carry;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PACK_LIMIT kind=%d count=%d cells=%d ok=%d"),
                Kind,Amount(Controller.Wallet.Carry,Kind),ShadyportFieldGrid::Used(Grid),int32(bOk));
        }
    }
    else if (Verb==TEXT("grenadelimits") && Controller.FieldReady() && !Controller.FieldOpen())
    {
        using namespace ShadyportFieldGrid;
        auto& Menu=Controller.AdminMenu();
        Menu.RefreshCatalog();
        auto& Grid=FShadyportFieldProbeAccess::Pack(Controller);
        auto& Keys=FShadyportFieldProbeAccess::Keys(Controller);
        Controller.Wallet.Carry=0;
        bOk=true;
        for (const auto Type:Caldera::Active)
        {
            const uint8 Kind=UtilityBase+Type;
            const auto* Entry=Menu.Items.FindByPredicate([Type](const FShadyportAdminMenu::FEntry& Item)
                { return Item.Kind==FShadyportAdminMenu::CalderaUtility && Item.Index==Type; });
            if (!Entry || !Keys.IsValidIndex(2)) { bOk=false; break; }
            Grid.Reset();
            FShadyportFieldItem Starter{World->GetAuthGameMode<AShadyportGameMode>()->AllocateFieldItem(),Kind,0,true};
            Starter.Count=4;
            Grid.Add(Starter);
            for (int32 N=5;N<=Capacity*5+1 && bOk;++N)
            {
                Menu.Apply(Controller,*Runner,FShadyportAdminMenu::FEntry(*Entry),false);
                const int32 Wanted=FMath::Min(N,Capacity*5);
                bOk=Units(Grid,Kind)==Wanted && Grid.Num()==(Wanted+4)/5 &&
                    Grid.Last().Count==(Wanted-1)%5+1;
            }
            if (!bOk) break;
            const int32 Second=Grid[1].Id;
            Keys[2]=Grid[0].Id;
            Grid[0].Cell=HotbarCell;
            for (int32 N=0;N<5;++N) bOk&=Controller.ConsumeFieldSupply(Kind);
            bOk&=Keys[2]==Second && Grid.ContainsByPredicate([Second](const FShadyportFieldItem& Item)
                {return Item.Id==Second && Item.Cell==HotbarCell && Item.Count==5;});
            for (int32 N=5;N<Capacity*5;++N) bOk&=Controller.ConsumeFieldSupply(Kind);
            bOk&=Grid.IsEmpty() && !Keys[2] && !Controller.ConsumeFieldSupply(Kind);
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PACK_LIMIT grenade=%d units=%d refill=%d"),int32(Type),Capacity*5,int32(bOk));
        }
    }
    else if (Verb==TEXT("stacks") && Parts.Num()==2 && !Controller.Applying && !Controller.FieldOpen())
    {
        using namespace ShadyportTrade;
        auto* Box=AShadyportFieldCache::Nearby(*Runner);
        // Units per stack of one supply, largest first.
        const auto Counts=[](const TArray<FItem>& Items,int32 Kind)
        {
            TArray<int32> Result;
            for (const auto& Item : Items) if (Item.Name==ItemName(Kind)) Result.Add(Item.Count);
            Result.Sort(TGreater<>());
            return Result;
        };
        const auto Expect=[&](const TCHAR* Step,const TArray<int32>& Found,const TArray<int32>& Wanted)
        {
            if (Found==Wanted) return true;
            UE_LOG(LogTemp,Error,TEXT("SHADYPORT_STACKS %s found=%s"),Step,
                *FString::JoinBy(Found,TEXT(","),[](int32 N){return FString::FromInt(N);}));
            return false;
        };
        if (Box && Controller.FieldReady())
        {
            Controller.Wallet.Owned|=1<<Duffel5;
            Controller.Wallet.Pack=Duffel5;
            Controller.Wallet.Carry=Unit(Plate)*7+Unit(Syringe)*2+Unit(Cocaine)*10;
            Controller.FieldTick(*Runner);
            const int32 Ticket=FShadyportFieldProbeAccess::NextRequest(Controller);
            Controller.ServerFieldAccess(Ticket,uint8(EMode::Loot),Box);
            Box->RevealAll();
            const auto Stored=[Box](int32 Kind)
            {
                TArray<int32> Result;
                for (const auto& Item : Box->Stock) if (Item.Kind==Kind) Result.Add(Item.Count);
                Result.Sort(TGreater<>());
                return Result;
            };
            const auto Pack=[&](int32 Kind){ return Counts(Controller.FieldView().Pack,Kind); };
            bOk=Expect(TEXT("plates"),Pack(Plate),{5,2}) && Expect(TEXT("syringes"),Pack(Syringe),{1,1}) &&
                Expect(TEXT("cocaine"),Pack(Cocaine),{10});
            const auto Before=Controller.FieldView();
            const auto* Full=Before.Pack.FindByPredicate([](const FItem& Entry){return Entry.Name==ItemName(Plate) && Entry.Count==5;});
            if (!Full) bOk=false;
            else
            {
                Controller.ServerFieldMove(Ticket,Full->Id,uint8(EZone::Hotbar),2);
                const auto Bound=Controller.FieldView();
                bOk&=Expect(TEXT("plates in backpack"),Pack(Plate),{2}) &&
                    Expect(TEXT("plates on hotbar"),Counts(Bound.Hotbar,Plate),{5}) &&
                    Bound.UsedCells+Full->Width*Full->Height==Before.UsedCells && Amount(Controller.Wallet.Carry,Plate)==7;
                auto& Carried=FShadyportFieldProbeAccess::Pack(Controller);
                const auto Saved=Carried;
                for (int32 I=0;I<Capacity;++I)
                    if (!ShadyportFieldGrid::Insert(Carried,{900000+I,Plate,0,false})) break;
                bOk&=Controller.FieldView().UsedCells==Capacity;
                Controller.ServerFieldMove(Ticket,Full->Id,uint8(EZone::Hotbar),INDEX_NONE);
                bOk&=Expect(TEXT("full backpack keeps hotbar stack"),Counts(Controller.FieldView().Hotbar,Plate),{5});
                Carried=Saved;
                Controller.ServerFieldMove(Ticket,Full->Id,uint8(EZone::Pack),Full->Cell);
                bOk&=Expect(TEXT("plates returned"),Pack(Plate),{5,2}) && Counts(Controller.FieldView().Hotbar,Plate).IsEmpty();
            }
            const auto Move=[&](int32 Kind,int32 Units)
            {
                const auto View=Controller.FieldView();
                if (const auto* Item=View.Pack.FindByPredicate([&](const FItem& Entry){return Entry.Name==ItemName(Kind) && Entry.Count==Units;}))
                    Controller.ServerFieldMove(Ticket,Item->Id,uint8(EZone::External),INDEX_NONE);
            };
            Move(Plate,2);
            bOk&=Expect(TEXT("stored two"),Stored(Plate),{2}) && Amount(Controller.Wallet.Carry,Plate)==5;
            Move(Plate,5);
            bOk&=Expect(TEXT("stored seven"),Stored(Plate),{5,2}) && !Amount(Controller.Wallet.Carry,Plate) && Pack(Plate).IsEmpty();
            for (const auto Item : TArray<FShadyportFieldItem>(Box->Stock))
                if (Item.Kind==Plate) Controller.ServerFieldMove(Ticket,Item.Id,uint8(EZone::Pack),INDEX_NONE);
            bOk&=Expect(TEXT("taken back"),Pack(Plate),{5,2}) && Stored(Plate).IsEmpty();
            // Dropping one box of pills on another inside the box joins them.
            const auto Loose=Box->Stock.FilterByPredicate([](const FShadyportFieldItem& Item){return Item.Kind==Pills;});
            if (Loose.Num()==2) Controller.ServerFieldMove(Ticket,Loose[0].Id,uint8(EZone::External),Loose[1].Cell);
            bOk&=Expect(TEXT("joined"),Stored(Pills),{2});
            {
                // Stacking into the hotbar: manual merge from backpack (exact and overflow), no auto-stack on loot, and hotbar-to-hotbar merge.
                auto& Carried=FShadyportFieldProbeAccess::Pack(Controller);
                auto& Keys=FShadyportFieldProbeAccess::Keys(Controller);
                const auto SavedPack=Carried;
                const auto SavedKeys=Keys;
                const auto SavedStock=Box->Stock;
                Carried.RemoveAll([](const FShadyportFieldItem& Entry){ return Entry.Kind==Plate || Entry.Kind==Pills; });
                for (int32& Slot : Keys) if (!Carried.ContainsByPredicate([Slot](const FShadyportFieldItem& Entry){ return Entry.Id==Slot; })) Slot=0;
                FShadyportFieldItem HotOne{910001,Plate,ShadyportFieldGrid::HotbarCell,false};
                HotOne.Count=1;
                FShadyportFieldItem PackThree{910002,Plate,0,false};
                PackThree.Count=3;
                Carried.Add(HotOne);
                Keys[2]=HotOne.Id;
                ShadyportFieldGrid::Insert(Carried,PackThree);
                Controller.ServerFieldMove(Ticket,PackThree.Id,uint8(EZone::Hotbar),2);
                bOk&=Expect(TEXT("hotbar merge 1+3"),Counts(Controller.FieldView().Hotbar,Plate),{4}) &&
                    Expect(TEXT("pack empty after 1+3"),Pack(Plate),{});
                FShadyportFieldItem PackMore{910003,Plate,0,false};
                PackMore.Count=3;
                ShadyportFieldGrid::Insert(Carried,PackMore);
                Controller.ServerFieldMove(Ticket,PackMore.Id,uint8(EZone::Hotbar),2);
                bOk&=Expect(TEXT("hotbar merge overflow"),Counts(Controller.FieldView().Hotbar,Plate),{5}) &&
                    Expect(TEXT("pack remainder"),Pack(Plate),{2});
                FShadyportFieldItem HotPills{910004,Pills,ShadyportFieldGrid::HotbarCell,false};
                HotPills.Count=1;
                Carried.Add(HotPills);
                Keys[3]=HotPills.Id;
                // Taking into the backpack must NOT auto-stack into the hotbar.
                if (const auto* BoxPills=Box->Stock.FindByPredicate([](const FShadyportFieldItem& Entry){ return Entry.Kind==Pills; }))
                    Controller.ServerFieldMove(Ticket,BoxPills->Id,uint8(EZone::Pack),INDEX_NONE);
                bOk&=Expect(TEXT("no auto-stack to hotbar"),Counts(Controller.FieldView().Hotbar,Pills),{1}) &&
                    Expect(TEXT("loot stays in pack"),Pack(Pills),{2});
                // Manual move from pack onto hotbar merges them.
                if (const auto* PackPills=Carried.FindByPredicate([](const FShadyportFieldItem& Entry){ return Entry.Kind==Pills && Entry.Cell!=ShadyportFieldGrid::HotbarCell; }))
                    Controller.ServerFieldMove(Ticket,PackPills->Id,uint8(EZone::Hotbar),3);
                bOk&=Expect(TEXT("manual pack-to-hotbar pills"),Counts(Controller.FieldView().Hotbar,Pills),{3}) &&
                    Expect(TEXT("pack empty after manual merge"),Pack(Pills),{});
                FShadyportFieldItem HotPills2{910005,Pills,ShadyportFieldGrid::HotbarCell,false};
                HotPills2.Count=2;
                Carried.Add(HotPills2);
                Keys[5]=HotPills2.Id;
                Controller.ServerFieldMove(Ticket,HotPills2.Id,uint8(EZone::Hotbar),3);
                bOk&=Expect(TEXT("hotbar-to-hotbar merge"),Counts(Controller.FieldView().Hotbar,Pills),{5}) && Keys[5]==0;
                Carried=SavedPack;
                Keys=SavedKeys;
                Box->Stock=SavedStock;
            }
            Controller.ServerFieldAccess(Ticket,0,nullptr);
        }
    }
    else if (Verb==TEXT("cash") && Parts.Num()==2 && Controller.FieldReady() && !Controller.FieldOpen())
    {
        using namespace ShadyportFieldGrid;
        auto& FieldPack=FShadyportFieldProbeAccess::Pack(Controller);
        auto* Box=AShadyportFieldCache::Nearby(*Runner);
        const auto Values=[](const TArray<FShadyportFieldItem>& Items)
        {
            TArray<int32> Result;
            for (const auto& Item : Items) if (Item.Kind==Cash) Result.Add(Item.Count);
            Result.Sort(TGreater<>());
            return Result;
        };
        const auto Check=[](const TCHAR* Step,bool bPass)
        {
            if (!bPass) UE_LOG(LogTemp,Error,TEXT("SHADYPORT_CASH failed: %s"),Step);
            return bPass;
        };
        bOk=Check(TEXT("tiers"),!CashTier(1) && !CashTier(9999) && CashTier(10000)==1 && CashTier(24999)==1 &&
            CashTier(25000)==2 && CashTier(49999)==2 && CashTier(50000)==3);
        // The grid alone: limit, two stacks, and all or nothing when the backpack is full.
        TArray<FShadyportFieldItem> Grid;
        int32 Next=1;
        const auto NextId=[&Next]{ return Next++; };
        bOk&=Check(TEXT("split"),AddUnits(Grid,Cash,65000,false,NextId) && Values(Grid)==TArray<int32>{50000,15000});
        bOk&=Check(TEXT("full grid"),AddUnits(Grid,Cash,CashStack*Capacity-65000,false,NextId) && Grid.Num()==Capacity &&
            !AddUnits(Grid,Cash,1,false,NextId) && Grid.Num()==Capacity);
        if (Check(TEXT("box"),Box!=nullptr))
        {
            // The administrator menu hands it out, as the player would do.
            auto& Menu=Controller.AdminMenu();
            Menu.RefreshCatalog();
            const auto Give=[&](int32 Amount)
            {
                const auto* Entry=Menu.Items.FindByPredicate([&](const FShadyportAdminMenu::FEntry& Item)
                    { return Item.Kind==FShadyportAdminMenu::CashStack && Item.Index==Amount; });
                if (Entry) Menu.Apply(Controller,*Runner,FShadyportAdminMenu::FEntry(*Entry),false);
            };
            FieldPack.RemoveAll([](const FShadyportFieldItem& Item){return !IsWeapon(Item.Kind);});
            const int32 Loot=Controller.FieldLootValue();
            for (const int32 Amount : {50000,10000,5000}) Give(Amount);
            bOk&=Check(TEXT("menu"),Values(FieldPack)==TArray<int32>{50000,15000} &&
                Controller.FieldLootValue()-Loot==65000);
            const auto Shows=[](int32 Value,const TCHAR* Asset)
            {
                const UTexture2D* Picture=CashPicture(Value);
                return Picture && Picture->GetName()==Asset;
            };
            bOk&=Check(TEXT("pictures"),Shows(5000,TEXT("T_Cash_5k")) && Shows(15000,TEXT("T_Cash_10k")) &&
                Shows(25000,TEXT("T_Cash_25k")) && Shows(50000,TEXT("T_Cash_50k")));
            const auto Move=[&](TArray<FShadyportFieldItem>& From,int32 Value,EZone Zone,int32 Cell=INDEX_NONE)
            {
                if (const auto* Item=From.FindByPredicate([&](const FShadyportFieldItem& Entry){return Entry.Kind==Cash && Entry.Count==Value;}))
                    Controller.ServerFieldMove(0,Item->Id,uint8(Zone),Cell);
            };
            Controller.ServerFieldAccess(0,uint8(EMode::Loot),Box);
            Box->RevealAll();
            // The house box is full, so make room for the two stacks.
            Box->Stock.SetNum(2);
            Move(FieldPack,15000,EZone::External);
            Move(FieldPack,50000,EZone::External);
            bOk&=Check(TEXT("stored"),Values(Box->Stock)==TArray<int32>{50000,15000} && Values(FieldPack).IsEmpty());
            Give(45000+5000);
            FieldPack.FindByPredicate([](const FShadyportFieldItem& Item){return Item.Kind==Cash;})->Count=45000;
            // Taking 15,000 fills the open stack to the limit and keeps the rest apart.
            Move(Box->Stock,15000,EZone::Pack);
            bOk&=Check(TEXT("joined"),Values(FieldPack)==TArray<int32>{50000,10000} && Values(Box->Stock)==TArray<int32>{50000});
            // Cash takes no hotbar key.
            Move(FieldPack,10000,EZone::Hotbar,2);
            bOk&=Check(TEXT("hotbar"),!AcceptsShortcut(2,Cash) && !AcceptsShortcut(3,Cash) &&
                Values(FieldPack)==TArray<int32>{50000,10000});
            Controller.ServerFieldAccess(0,0,nullptr);
            // One stack per picture for the capture.
            FieldPack.RemoveAll([](const FShadyportFieldItem& Item){return Item.Kind==Cash;});
            for (const int32 Value : {5000,15000,25000,50000})
            {
                FShadyportFieldItem Item{900000+Value,Cash};
                Item.Count=Value;
                Insert(FieldPack,Item);
            }
        }
    }
    else if (Verb==TEXT("start") && Parts.Num()==2 && Controller.FieldReady())
    {
        // Every life: a legendary KA-47 and PX9-S, both full, with one stack each. Nothing else to shoot with.
        using namespace ShadyportFieldGrid;
        const auto& Worn=FShadyportFieldProbeAccess::Equipment(Controller);
        const auto& FieldPack=FShadyportFieldProbeAccess::Pack(Controller);
        bOk=Controller.FieldOwnsDesign(4) && Controller.FieldOwnsDesign(1) && Runner->DesignIndex()==4 &&
            Units(FieldPack,AmmoOf(4))==120 && Units(FieldPack,AmmoOf(1))==60 &&
            Runner->Charge==30 && Runner->SpareCharge==12 &&
            !FieldPack.ContainsByPredicate([](const FShadyportFieldItem& Item){return IsWeapon(Item.Kind);});
        for (const auto& Item : Worn) if (IsWeapon(Item.Kind)) bOk&=Item.Rarity==Legendary;
    }
    else if (Verb==TEXT("arm") && Parts.Num()==5 && Controller.FieldReady() && !Controller.FieldOpen())
    {
        // arm <design> <rounds inside> <rounds in the backpack>: moves the weapon to its mount as the player does.
        using namespace ShadyportFieldGrid;
        const int32 Design=FCString::Atoi(*Parts[2]);
        auto* Game=World->GetAuthGameMode<AShadyportGameMode>();
        auto& FieldPack=FShadyportFieldProbeAccess::Pack(Controller);
        const auto Next=[Game]{return Game->AllocateFieldItem();};
        if (Design>=0 && Design<Shipyard::Count)
        {
            FieldPack.RemoveAll([](const FShadyportFieldItem& Item){return IsAmmo(Item.Kind);});
            Runner->ReloadUntil=Runner->EquipUntil=0;
            const uint8 Kind=uint8(WeaponBase+Design);
            const auto Same=[Kind](const FShadyportFieldItem& Item){return Item.Kind==Kind;};
            if (!Controller.FieldOwnsDesign(uint8(Design)))
            {
                if (!FieldPack.ContainsByPredicate(Same)) Insert(FieldPack,{Next(),Kind,0,true});
                if (const auto* Item=FieldPack.FindByPredicate(Same))
                {
                    Controller.ServerFieldAccess(0,uint8(EMode::Player),nullptr);
                    Controller.ServerFieldMove(0,Item->Id,uint8(EZone::Equipment),INDEX_NONE);
                    Controller.ServerFieldAccess(0,0,nullptr);
                }
            }
            else if (Runner->DesignIndex()!=Design) Runner->SelectDesign(uint8(Design));
            if (const int32 Inside=FCString::Atoi(*Parts[3]); Inside>=0) (Runner->bCompact ? Runner->SpareCharge : Runner->Charge)=Inside;
            const int32 Spare=FCString::Atoi(*Parts[4]);
            bOk=Runner->DesignIndex()==Design && (!Spare || AddUnits(FieldPack,AmmoOf(Design),Spare,false,Next));
        }
    }
    else if (Verb==TEXT("casings") && Parts.Num()==3)
    {
        // Cases of this runner on screen: at least this many, or none for zero.
        const int32 Least=FCString::Atoi(*Parts[2]),Live=ShadyportCasings::Count(*Runner);
        bOk=Least ? Live>=Least : !Live;
    }
    else if (Verb==TEXT("shop") && Parts.Num()==2)
    {
        // The TestZone shop: the ammunition section, one purchase of each calibre and the page left open.
        using namespace ShadyportFieldGrid;
        auto* State=World->GetGameState<AShadyportGameState>();
        if (State && State->Block)
        {
            auto& Shop=State->Block->Shop;
            auto& FieldPack=FShadyportFieldProbeAccess::Pack(Controller);
            Shop.SetView(Controller,FShadyportBlockShop::EView::Shop);
            bOk=!Shop.SellsAmmo() && Shop.Input(Controller,EKeys::Tab) && Shop.SellsAmmo();
            for (int32 I=0;I<AmmoCount && bOk;++I)
            {
                const uint8 Kind=uint8(AmmoBase+I);
                const int32 Before=Units(FieldPack,Kind);
                Shop.Row=I;
                Shop.Input(Controller,EKeys::Enter);
                bOk&=Units(FieldPack,Kind)==Before+StackLimit(Kind);
            }
            Shop.Row=RifleAmmo;
        }
    }
    else if (Verb==TEXT("supplycards") && Parts.Num()==2 && !Controller.FieldOpen())
    {
        using namespace ShadyportTrade;
        const struct { int32 Id; const TCHAR* Asset; } Cards[]={
            {RepairKit,TEXT("T_Supply_RepairKit_Card")},{MedicKit,TEXT("T_Supply_MedicKit_Card")},
            {Cocaine,TEXT("T_Supply_Cocaine_Card")},{Plate,TEXT("T_Supply_ArmorPlate_Card")},
            {Syringe,TEXT("T_Supply_Syringe_Card")},{Pills,TEXT("T_Supply_Pills_Card")}};
        bOk=ShadyportFieldGrid::Describe(Syringe).Rarity==ShadyportFieldGrid::Legendary &&
            ShadyportFieldGrid::StackLimit(Pills)==6;
        for (const auto& Entry : Cards)
        {
            UTexture* Card=nullptr;
            bOk&=ShadyportStudio::Photo(ShadyportStudio::Gear(Entry.Id),Card)==ShadyportStudio::EState::Ready &&
                Card && Card->GetName()==Entry.Asset;
        }
    }
    else if (Verb==TEXT("fieldbox") && Parts.Num()==2 && Controller.FieldReady() && !Controller.FieldOpen())
    {
        // Keep the transfer test independent of the retired Bay balcony coordinates.
        for (TActorIterator<AShadyportFieldCache> It(Runner->GetWorld());It;++It)
        {
            if (!It->ActorHasTag(TEXT("FieldTestHouse"))) continue;
            It->SetActorLocation(Runner->GetActorLocation()+Runner->GetActorForwardVector()*130.-FVector(0,0,45));
            bOk=It->CanReach(*Runner) && AShadyportFieldCache::Nearby(*Runner)==*It;
            break;
        }
    }
    else if (Verb==TEXT("ammo") && Parts.Num()==2 && Controller.FieldReady() && !Controller.FieldOpen())
    {
        using namespace ShadyportFieldGrid;
        auto& FieldPack=FShadyportFieldProbeAccess::Pack(Controller);
        auto* Box=AShadyportFieldCache::Nearby(*Runner);
        const auto Check=[](const TCHAR* Step,bool bPass)
        {
            if (!bPass) UE_LOG(LogTemp,Error,TEXT("SHADYPORT_AMMO failed: %s"),Step);
            return bPass;
        };
        const auto Units=[](const TArray<FShadyportFieldItem>& Items,uint8 Kind)
        {
            TArray<int32> Result;
            for (const auto& Item : Items) if (Item.Kind==Kind) Result.Add(Item.Count);
            Result.Sort(TGreater<>());
            return Result;
        };
        static const TCHAR* const Pictures[]={TEXT("T_Ammo_Pistol"),TEXT("T_Ammo_SMG"),TEXT("T_Ammo_Rifle"),TEXT("T_Ammo_Sniper"),TEXT("T_Ammo_Shotgun")};
        static_assert(UE_ARRAY_COUNT(Pictures)==AmmoCount);
        bOk=Check(TEXT("box"),Box!=nullptr);
        if (bOk)
        {
            auto& Menu=Controller.AdminMenu();
            Menu.RefreshCatalog();
            const auto Give=[&](int32 Id)
            {
                const auto* Entry=Menu.Items.FindByPredicate([Id](const FShadyportAdminMenu::FEntry& Item)
                    { return Item.Kind==FShadyportAdminMenu::AmmoStack && Item.Index==Id; });
                if (Entry) Menu.Apply(Controller,*Runner,FShadyportAdminMenu::FEntry(*Entry),false);
                return Entry!=nullptr;
            };
            FieldPack.RemoveAll([](const FShadyportFieldItem& Item){return !IsWeapon(Item.Kind);});
            const int32 Loaded=Runner->Ammo();
            for (int32 Id=0;Id<AmmoCount;++Id)
            {
                const uint8 Kind=uint8(AmmoBase+Id);
                const int32 Limit=StackLimit(Kind);
                const UTexture2D* Cutout=AmmoPicture(Id);
                const UTexture2D* Plain=AmmoPicture(Id,true);
                bOk&=Check(TEXT("pictures"),Cutout && Cutout->GetName()==Pictures[Id] &&
                    Plain && Plain->GetName()==FString(Pictures[Id])+TEXT("_Card"));
                bOk&=Check(TEXT("menu"),Give(Id) && Units(FieldPack,Kind)==TArray<int32>{Limit});
                bOk&=Check(TEXT("hotbar"),!AcceptsShortcut(2,Kind) && !AcceptsShortcut(3,Kind));
            }
            // A full stack on top of an open one fills it and opens another.
            const uint8 Shells=AmmoBase+ShotgunShells;
            const auto Open=[&](const FShadyportFieldItem& Item){return Item.Kind==Shells;};
            FieldPack.FindByPredicate(Open)->Count=10;
            Give(ShotgunShells);
            bOk&=Check(TEXT("split"),Units(FieldPack,Shells)==TArray<int32>{24,10});
            // Into the box and back, with the number of units intact.
            Controller.ServerFieldAccess(0,uint8(EMode::Loot),Box);
            Box->RevealAll();
            Box->Stock.SetNum(2);
            for (int32 Pass=0;Pass<2;++Pass)
                if (const auto* Item=FieldPack.FindByPredicate(Open))
                    Controller.ServerFieldMove(0,Item->Id,uint8(EZone::External),INDEX_NONE);
            bOk&=Check(TEXT("stored"),Units(Box->Stock,Shells)==TArray<int32>{24,10} && Units(FieldPack,Shells).IsEmpty());
            if (const auto* Item=Box->Stock.FindByPredicate([&](const FShadyportFieldItem& Entry){return Entry.Kind==Shells && Entry.Count==10;}))
                Controller.ServerFieldMove(0,Item->Id,uint8(EZone::Pack),INDEX_NONE);
            bOk&=Check(TEXT("taken"),Units(FieldPack,Shells)==TArray<int32>{10} && Units(Box->Stock,Shells)==TArray<int32>{24});
            Controller.ServerFieldAccess(0,0,nullptr);
            bOk&=Check(TEXT("magazine untouched"),Runner->Ammo()==Loaded);
        }
    }
    else if (Verb==TEXT("ammomenu") && Parts.Num()==2 && !Controller.FieldOpen())
    {
        auto& Menu=Controller.AdminMenu();
        Menu.RefreshCatalog();
        Menu.Tab=FShadyportAdminMenu::Gear;
        Menu.Query.Reset();
        Menu.Filter();
        TArray<int32> Ammo;
        for (int32 I=0;I<Menu.Visible.Num();++I)
            if (Menu.Items[Menu.Visible[I]].Kind==FShadyportAdminMenu::AmmoStack) Ammo.Add(I);
        bOk=Ammo.Num()==ShadyportFieldGrid::AmmoCount;
        if (bOk) Menu.Row=Ammo[0];
        Menu.SetOpen(Controller,true);
    }
    else if (Verb==TEXT("pouch") && Parts.Num()==2 && Controller.FieldReady() && !Controller.FieldOpen())
    {
        using namespace ShadyportFieldGrid;
        auto& FieldPack=FShadyportFieldProbeAccess::Pack(Controller);
        // One pouch per rarity from the administrator menu, into a box and back.
        auto* Box=AShadyportFieldCache::Nearby(*Runner);
        const auto Check=[](const TCHAR* Step,bool bPass)
        {
            if (!bPass) UE_LOG(LogTemp,Error,TEXT("SHADYPORT_POUCH failed: %s"),Step);
            return bPass;
        };
        bOk=Check(TEXT("box"),Box!=nullptr);
        if (bOk)
        {
            auto& Menu=Controller.AdminMenu();
            Menu.RefreshCatalog();
            FieldPack.RemoveAll([](const FShadyportFieldItem& Item){return !IsWeapon(Item.Kind);});
            const auto* Tile=PouchPicture();
            bOk&=Check(TEXT("cutout"),Tile && Tile->GetName()==TEXT("T_Pouch"));
            Controller.ServerFieldAccess(0,0,nullptr);
            for (int32 Id=0;Id<PouchCount;++Id)
            {
                const uint8 Kind=uint8(PouchBase+Id);
                const uint8 Rarity=uint8(Epic+Id);
                const auto Same=[Kind](const FShadyportFieldItem& Item){return Item.Kind==Kind;};
                const auto* Card=PouchPicture(Rarity);
                bOk&=Check(TEXT("card"),Card && Card->GetName()==FString::Printf(TEXT("T_Pouch_%d"),int32(Rarity)));
                bOk&=Check(TEXT("rarity"),Describe(Kind).Rarity==Rarity && Describe(Kind).Name==TEXT("Pouch"));
                bOk&=Check(TEXT("hotbar"),!AcceptsShortcut(2,Kind) && !AcceptsShortcut(3,Kind));
                const auto* Entry=Menu.Items.FindByPredicate([Id](const FShadyportAdminMenu::FEntry& Item)
                    { return Item.Kind==FShadyportAdminMenu::PouchItem && Item.Index==Id; });
                // Twice: pouches never stack.
                for (int32 Copy=0;Entry && Copy<2;++Copy)
                    Menu.Apply(Controller,*Runner,FShadyportAdminMenu::FEntry(*Entry),false);
                bOk&=Check(TEXT("menu"),FieldPack.FilterByPredicate(Same).Num()==2);
                Controller.ServerFieldAccess(0,uint8(EMode::Loot),Box);
                Box->RevealAll();
                Box->Stock.SetNum(2);
                if (const auto* Item=FieldPack.FindByPredicate(Same))
                    Controller.ServerFieldMove(0,Item->Id,uint8(EZone::External),INDEX_NONE);
                bOk&=Check(TEXT("stored"),Box->Stock.ContainsByPredicate(Same) && FieldPack.FilterByPredicate(Same).Num()==1);
                if (const auto* Item=Box->Stock.FindByPredicate(Same))
                    Controller.ServerFieldMove(0,Item->Id,uint8(EZone::Pack),INDEX_NONE);
                bOk&=Check(TEXT("taken"),!Box->Stock.ContainsByPredicate(Same) && FieldPack.FilterByPredicate(Same).Num()==2);
                Controller.ServerFieldAccess(0,0,nullptr);
            }
        }
    }
    else if (Verb==TEXT("pouchkit") && Parts.Num()==3 && Controller.FieldReady() && !Controller.FieldOpen())
    {
        // A backpack for the pointer: the pouch asked for in cell 0, then a tin and a medkit of the player.
        using namespace ShadyportFieldGrid;
        auto& Pack=FShadyportFieldProbeAccess::Pack(Controller);
        Controller.AdminMenu().SetOpen(Controller,false);
        Controller.Wallet.Carry=0;
        Pack.Reset();
        FShadyportFieldProbeAccess::Pouch(Controller).Reset();
        FShadyportFieldProbeAccess::Equipment(Controller).RemoveAll([](const FShadyportFieldItem& Item){return IsPouch(Item.Kind);});
        bOk=Controller.GrantFieldPouch(FCString::Atoi(*Parts[2]));
        // The fixture grants two personal supplies. Use a valid posted capacity.
        Controller.Wallet.Pack=ShadyportTrade::Duffel5;
        Controller.Wallet.Owned|=1<<ShadyportTrade::Duffel5;
        // The next sync of the backpack places them in cells 1 and 2.
        Controller.Wallet.Carry=ShadyportTrade::Unit(ShadyportTrade::Pills)+ShadyportTrade::Unit(ShadyportTrade::MedicKit);
    }
    else if (Verb==TEXT("pouchcount") && Parts.Num()==4)
        bOk=Controller.FieldPouchSpaces()==FCString::Atoi(*Parts[2]) &&
            FShadyportFieldProbeAccess::Pouch(Controller).Num()==FCString::Atoi(*Parts[3]);
    else if (Verb==TEXT("pouchuse") && Parts.Num()==2 && Controller.FieldReady() && !Controller.FieldOpen())
    {
        using namespace ShadyportFieldGrid;
        auto& Pack=FShadyportFieldProbeAccess::Pack(Controller);
        auto& Worn=FShadyportFieldProbeAccess::Equipment(Controller);
        auto& Pouch=FShadyportFieldProbeAccess::Pouch(Controller);
        auto* Game=World->GetAuthGameMode<AShadyportGameMode>();
        auto* Box=AShadyportFieldCache::Nearby(*Runner);
        bOk=true;
        const auto Check=[&bOk](const TCHAR* Step,bool bPass)
        {
            if (!bPass) UE_LOG(LogTemp,Error,TEXT("SHADYPORT_POUCH failed: %s"),Step);
            bOk&=bPass;
        };
        Check(TEXT("box"),Box!=nullptr);
        const auto IdOf=[](const TArray<FShadyportFieldItem>& Items,int32 Kind)
        {
            const auto* Item=Items.FindByPredicate([Kind](const FShadyportFieldItem& Entry){return Entry.Kind==Kind;});
            return Item ? Item->Id : 0;
        };
        const auto Move=[&Controller](int32 Item,EZone To,int32 Cell=INDEX_NONE){ Controller.ServerFieldMove(0,Item,uint8(To),Cell); };
        int32 Next=910000;
        const auto Give=[&Next](TArray<FShadyportFieldItem>& Items,uint8 Kind,int32 Amount,bool bPersonal=false)
            { return AddUnits(Items,Kind,Amount,bPersonal,[&Next]{return ++Next;}); };
        using ShadyportTrade::Pills; using ShadyportTrade::MedicKit; using ShadyportTrade::Syringe; using ShadyportTrade::Plate;
        const auto Own=[&](uint64 Carry){ Controller.Wallet.Carry=Carry; Move(0,EZone::Pack); };
        const uint8 Rounds=AmmoOf(4);
        Controller.Wallet.Carry=0;
        Pack.Reset();
        Pouch.Reset();
        Worn.RemoveAll([](const FShadyportFieldItem& Item){return IsPouch(Item.Kind);});
        Controller.ServerFieldAccess(0,uint8(EMode::Player),nullptr);
        Give(Pack,Syringe,1);
        Move(IdOf(Pack,Syringe),EZone::Pouch);
        Check(TEXT("no pouch"),Pouch.IsEmpty() && Pack.Num()==1);
        for (int32 Grade=0;Grade<PouchCount;++Grade)
        {
            const uint8 Kind=uint8(PouchBase+Grade);
            const int32 Spaces=2*(Grade+1);
            Pack.Reset();
            Controller.GrantFieldPouch(Grade);
            Move(IdOf(Pack,Kind),EZone::Equipment);
            Check(TEXT("worn"),IdOf(Worn,Kind) && Controller.FieldPouchSpaces()==Spaces);
            Pouch.Reset();
            for (int32 I=0;I<=Spaces/2;++I)
            {
                Give(Pack,MedicKit,StackLimit(MedicKit));
                Move(IdOf(Pack,MedicKit),EZone::Pouch);
            }
            Check(TEXT("two slots per stack"),Pouch.Num()==Spaces/2 && Units(Pack,MedicKit)==StackLimit(MedicKit));
            Pouch.Reset();
            for (int32 I=0;I<Spaces;++I)
            {
                Give(Pack,Pills,StackLimit(Pills));
                Move(IdOf(Pack,Pills),EZone::Pouch);
            }
            Check(TEXT("spaces"),Pouch.Num()==Spaces && IdOf(Pack,MedicKit));
            Move(IdOf(Worn,Kind),EZone::Pack);
            Check(TEXT("full pouch stays on"),IdOf(Worn,Kind) && Pouch.Num()==Spaces);
        }
        // A smaller pouch is refused until its objects fit, and then closes up the gaps.
        Pack.Reset();
        Controller.GrantFieldPouch(0);
        Move(IdOf(Pack,PouchBase),EZone::Equipment);
        Check(TEXT("too small"),IdOf(Worn,PouchBase+2) && Pouch.Num()==6);
        for (int32 I=0;I<4 && Pouch.Num();++I) Move(Pouch[0].Id,EZone::Pack);
        Move(IdOf(Pack,PouchBase),EZone::Equipment);
        Check(TEXT("smaller"),IdOf(Worn,PouchBase) && IdOf(Pack,PouchBase+2) && Pouch.Num()==2 &&
            Pouch[0].Cell+Pouch[1].Cell==1);
        // Only consumables go in, whatever their footprint.
        Pouch.Reset();
        Pack.Reset();
        const int32 Refused[]={PouchBase+1,Watch,Silk,Cash,UtilityBase,WeaponBase+4,ShadyportTrade::Harbor};
        for (const int32 Kind : Refused)
        {
            Pack.Reset();
            Give(Pack,uint8(Kind),1);
            Move(IdOf(Pack,Kind),EZone::Pouch);
            if (!Pouch.IsEmpty() || Pack.Num()!=1) UE_LOG(LogTemp,Error,TEXT("SHADYPORT_POUCH kind %d"),Kind);
            Check(TEXT("refused"),Pouch.IsEmpty() && Pack.Num()==1);
        }
        Pack.Reset();
        Controller.GrantFieldPouch(2);
        Move(IdOf(Pack,PouchBase+2),EZone::Equipment);
        Check(TEXT("gold capacity"),Controller.FieldPouchSpaces()==6);
        const int32 Accepted[]={ShadyportTrade::RepairKit,MedicKit,ShadyportTrade::Cocaine,Plate,Syringe,Pills,
            AmmoBase,AmmoBase+1,AmmoBase+2,AmmoBase+3,AmmoBase+4};
        for (const int32 Kind : Accepted)
        {
            Pack.Reset();
            Pouch.Reset();
            Give(Pouch,Kind==ShadyportTrade::Pills ? ShadyportTrade::Cocaine : ShadyportTrade::Pills,1);
            Pouch[0].Cell=2;
            Give(Pack,uint8(Kind),1);
            Move(IdOf(Pack,Kind),EZone::Pouch,0);
            if (Pouch.Num()!=2) UE_LOG(LogTemp,Error,TEXT("SHADYPORT_POUCH kind %d"),Kind);
            Check(TEXT("accepted"),Pouch.Num()==2 && Pack.IsEmpty());
        }
        // Stacks join inside and two objects trade places.
        Pouch.Reset();
        Pack.Reset();
        const int32 Full=StackLimit(Rounds);
        Give(Pack,Rounds,Full+40);
        Move(IdOf(Pack,Rounds),EZone::Pouch,1);
        Check(TEXT("rounds in"),Pouch.Num()==1 && Pouch[0].Cell==1 && Pouch[0].Count==Full);
        if (Pouch.Num()) Pouch[0].Count=Full-30;
        Move(IdOf(Pack,Rounds),EZone::Pouch,1);
        Check(TEXT("rounds joined"),Pouch.Num()==1 && Pouch[0].Count==Full && Pack.Num()==1 && Pack[0].Count==10);
        // A reload takes the rounds at risk first and then the ones of the pouch.
        Check(TEXT("reserve"),Controller.FieldReserve(4)==Full+10);
        Check(TEXT("reload"),Controller.TakeFieldAmmo(4,30)==30 && Pack.IsEmpty() && Units(Pouch,Rounds)==Full-20);
        Give(Pack,Syringe,1);
        Move(IdOf(Pack,Syringe),EZone::Pouch);
        Check(TEXT("second object"),Pouch.Num()==2 && Pack.IsEmpty());
        if (Pouch.Num()==2)
        {
            const int32 Moved=Pouch[0].Id;
            Move(Moved,EZone::Pouch,0);
            Check(TEXT("traded places"),Pouch[0].Cell==0 && Pouch[1].Cell==2);
            Move(Moved,EZone::Pouch,Controller.FieldPouchSpaces());
            Check(TEXT("outside the spaces"),Pouch[0].Cell==0);
        }
        // Supplies of the player leave the wallet when they go in, and keep the key they had.
        Pouch.Reset();
        Pack.Reset();
        // Keys 3 to 6 need a backpack of the player: the wallet drops one that was not bought.
        const int32 WornPack=Controller.Wallet.Pack;
        const auto OwnedBefore=Controller.Wallet.Owned;
        Controller.Wallet.Owned|=1<<ShadyportTrade::Duffel5;
        Controller.Wallet.Pack=ShadyportTrade::Duffel5;
        Own(ShadyportTrade::Unit(Pills)*6);
        const int32 Boxed=IdOf(Pack,Pills);
        const auto Bound=[&]{ return Controller.FieldView().Hotbar.ContainsByPredicate([Boxed](const FItem& Item){return Item.Id==Boxed;}); };
        Move(Boxed,EZone::Hotbar,2);
        Move(Boxed,EZone::Pouch);
        Check(TEXT("own supplies"),!Controller.Wallet.Carry && Units(Pouch,Pills)==6 && !IdOf(Pack,Pills) && Bound());
        Move(Boxed,EZone::Hotbar,INDEX_NONE);
        Check(TEXT("key off"),!Bound());
        Move(Boxed,EZone::Hotbar,2);
        Check(TEXT("key from the pouch"),Bound());
        Controller.Wallet.Pack=WornPack;
        Controller.Wallet.Owned=OwnedBefore;
        Controller.ServerFieldAccess(0,0,nullptr);
        if (Box)
        {
            // Straight from a box, and back into it.
            Pouch.Reset();
            Controller.ServerFieldAccess(0,uint8(EMode::Loot),Box);
            Box->RevealAll();
            Box->Stock.Reset();
            Give(Box->Stock,MedicKit,1);
            Move(IdOf(Box->Stock,MedicKit),EZone::Pouch);
            Check(TEXT("from the box"),Pouch.Num()==1 && Box->Stock.IsEmpty());
            if (Pouch.Num()) Move(Pouch[0].Id,EZone::External);
            Check(TEXT("to the box"),Pouch.IsEmpty() && Box->Stock.Num()==1);
            Controller.ServerFieldAccess(0,0,nullptr);
        }
        // A knockout takes every supply of the backpack, bought or found. Only the pouch worn and its contents stay.
        Pouch.Reset();
        Pack.Reset();
        Controller.ServerFieldAccess(0,uint8(EMode::Player),nullptr);
        Own(ShadyportTrade::Unit(MedicKit)*2+ShadyportTrade::Unit(Syringe)+ShadyportTrade::Unit(Plate)*3);
        Give(Pack,Rounds,50);
        Give(Pack,Cash,9000);
        Controller.GrantFieldPouch(0);
        Move(IdOf(Pack,Plate),EZone::Pouch);
        Controller.ServerFieldAccess(0,0,nullptr);
        Check(TEXT("value"),Controller.FieldLootValue()==9000);
        const auto Boxes=[World]
        {
            int32 Found=0;
            for (TActorIterator<AShadyportFieldCache> It(World);It;++It)
                Found+=It->Kind==AShadyportFieldCache::Person && Units(It->Stock,MedicKit)==2 && Units(It->Stock,Syringe)==1 && !Units(It->Stock,Plate);
            return Found;
        };
        const int32 Before=Boxes();
        Game->Eliminate(Runner);
        Check(TEXT("death"),Runner->Out() && !Controller.Wallet.Carry && IdOf(Worn,PouchBase+2) && Units(Pouch,Plate)==3 && Pouch.Num()==1 &&
            !IdOf(Pack,MedicKit) && !IdOf(Pack,Syringe) && !IdOf(Pack,Rounds) && !IdOf(Pack,Cash) && !IdOf(Pack,PouchBase));
        Check(TEXT("dropped once"),Boxes()==Before+1);
        Game->ResetRunner(Runner,true);
        Check(TEXT("respawn"),!Runner->Out() && IdOf(Worn,PouchBase+2) && Units(Pouch,Plate)==3 && !Controller.Wallet.Carry &&
            !IdOf(Pack,MedicKit) && !IdOf(Pack,Syringe));
    }
    else if (Verb==TEXT("dosecheck") && Parts.Num()==3 && Controller.FieldReady())
    {
        using namespace ShadyportTrade;
        const int32 Step=FCString::Atoi(*Parts[2]);
        auto& Pack=FShadyportFieldProbeAccess::Pack(Controller);
        auto& Keys=FShadyportFieldProbeAccess::Keys(Controller);
        if (Step==0 && Keys.IsValidIndex(2))
        {
            Controller.Wallet.Carry=0;
            Pack.Reset();
            Pack.Add({940001,MedicKit,ShadyportFieldGrid::HotbarCell,false});
            Keys[2]=940001;
            Runner->HP=10;
            const double Now=Runner->Clock();
            Runner->TemporaryUntil=Now+AdrenalineDuration;
            Runner->AdrenalineReady=Now+AdrenalineCooldown;
            float Length=0;
            bOk=Runner->RecoveryWait(Adrenaline,Now,Length)>0 && Runner->RecoveryWait(Regenerator,Now,Length)==0;
            Runner->RegeneratorStart=Now;
            Runner->RegeneratorGranted=0;
            bOk&=Runner->RecoveryWait(Pills,Now,Length)==0 && Runner->RecoveryWait(Regenerator,Now,Length)>0;
            Runner->StartPainkillerRecovery(Now);
            bOk&=Runner->RecoveryWait(Pills,Now,Length)>0 && Runner->RecoveryWait(MedicKit,Now,Length)==0;
            Controller.CityMessage.Reset();
        }
        else if (Step==1)
        {
            const auto View=Controller.FieldView();
            bOk=!Controller.Applying && !Runner->Consuming && Controller.CityMessage.IsEmpty() &&
                View.ReturnProgress>=0 && View.ReturnedItem.Id==940001 &&
                View.Hotbar.ContainsByPredicate([](const FItem& Entry){return Entry.Id==940001 && Entry.Count==1 && Entry.Wait==0;});
        }
    }
    else if (Verb==TEXT("hands") && Parts.Num()==2 && Controller.FieldReady() && !Controller.FieldOpen())
    {
        // ADREX, a grenade, a weapon and a reload: one of them at a time, and nothing is spent by the change.
        using namespace ShadyportTrade;
        auto& Pack=FShadyportFieldProbeAccess::Pack(Controller);
        const uint8 Tool=ShadyportFieldGrid::UtilityBase+Caldera::Shock;
        Controller.InterruptUse(*Runner);
        if (Runner->Utility) Runner->ServerUtility(0);
        Controller.Wallet.Carry=0;
        Pack.Reset();
        Pack.Add({950001,uint8(Adrenaline),0,false});
        Pack.Add({950002,Tool,1,false});
        Runner->HP=50;
        Runner->AdrenalineReady=0;
        const auto Only=[&](const TCHAR* Case,bool bSupply,bool bTool)
        {
            const bool bGood=(Controller.Applying==Adrenaline)==bSupply && (Runner->Consuming==Adrenaline)==bSupply &&
                (Runner->Utility!=0)==bTool && !Runner->ReloadUntil && Pack.Num()==2;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_HANDS case=%s ok=%d applying=%d utility=%d"),Case,int32(bGood),Controller.Applying,int32(Runner->Utility));
            return bGood;
        };
        const auto Free=[&]
        {
            Runner->UtilitySwitch=-10;
            Runner->EquipUntil=Runner->SwapReady=0;
        };
        Free();
        Controller.ServerFieldUse(950002);
        bOk=Only(TEXT("grenade"),false,true);
        Controller.ServerFieldUse(950001);
        bOk&=Only(TEXT("drink_after_grenade"),true,false);
        Free();
        Controller.ServerFieldUse(950002);
        bOk&=Only(TEXT("grenade_after_drink"),false,true);
        Runner->ServerUtility(0);
        Runner->ReloadUntil=Runner->Clock()+2;
        Controller.ServerFieldUse(950001);
        bOk&=Only(TEXT("drink_after_reload"),true,false);
        Free();
        Runner->SelectDesign(uint8(Runner->DesignIndex()),true);
        bOk&=Only(TEXT("holster_after_drink"),false,false);
        Free();
        Runner->SelectDesign(uint8(Runner->DesignIndex()));
    }
    else if (Verb==TEXT("dosebar") && Parts.Num()==3 && Controller.FieldReady() && !Controller.FieldOpen())
    {
        const int32 Step=FCString::Atoi(*Parts[2]);
        auto& Keys=FShadyportFieldProbeAccess::Keys(Controller);
        if (Step==0 && Keys.IsValidIndex(2))
        {
            Controller.Wallet.Carry=0;
            auto& Pack=FShadyportFieldProbeAccess::Pack(Controller);
            Pack.Reset();
            FShadyportFieldProbeAccess::Pouch(Controller).Reset();
            Pack.Add({930003,ShadyportTrade::Plate,ShadyportFieldGrid::HotbarCell,false});
            Keys[2]=930003;
            Runner->Armor=100;
            Controller.CityMessage.Reset();
            Controller.ServerFieldUse(930003);
            const bool bKeptPlate=!Controller.Applying && Controller.CityMessage.IsEmpty() &&
                Pack.Num()==1 && Pack[0].Count==1 && Runner->Armor==100;
            Pack.Reset();
            Pack.Add({930001,ShadyportTrade::Pills,ShadyportFieldGrid::HotbarCell,false});
            Pack.Add({930002,ShadyportTrade::Pills,0,false});
            Keys[2]=930001;
            Runner->HP=100;
            Controller.CityMessage.Reset();
            Controller.ServerFieldUse(930001);
            bOk=bKeptPlate && !Controller.Applying && Controller.CityMessage.IsEmpty() && Pack.Num()==2;
            Runner->HP=30;
        }
        else
        {
            const auto View=Controller.FieldView();
            const auto* Slot=View.Hotbar.FindByPredicate([](const FItem& Entry){return Entry.Cell==2;});
            bOk=Slot && Slot->Id==930002 && Slot->Count==1 && !Controller.Applying;
            if (Step==1)
            {
                Controller.CityMessage.Reset();
                Controller.ServerFieldUse(930002);
                bOk=bOk && Slot->Wait>0 && Slot->Wait<=4 && Slot->WaitDuration==4 &&
                    !Controller.Applying && Controller.CityMessage.IsEmpty();
            }
            else bOk=bOk && Slot->Wait==0;
        }
    }
    else if (Verb==TEXT("pouchheal") && Parts.Num()==3 && Controller.FieldReady() && !Controller.FieldOpen())
    {
        // Uses from the pouch, with nothing in the backpack: pills by their id and the syringe while knocked.
        using namespace ShadyportFieldGrid;
        auto& Pouch=FShadyportFieldProbeAccess::Pouch(Controller);
        const int32 Step=FCString::Atoi(*Parts[2]);
        if (Step==0)
        {
            Controller.Wallet.Carry=0;
            FShadyportFieldProbeAccess::Pack(Controller).Reset();
            Pouch.Reset();
            Pouch.Add({920001,ShadyportTrade::Pills,0,false,0,0,2});
            Pouch.Add({920002,ShadyportTrade::Syringe,2,false});
            Runner->HP=50;
            Controller.ServerFieldUse(920001);
            bOk=Controller.Applying==ShadyportTrade::Pills;
        }
        else if (Step==4 || Step==5)
        {
            // A second dose is refused while the first is active, then allowed immediately after a hit.
            const bool bActive=Step==4;
            bOk=Runner->RecoveringFromPainkillers()==bActive && Units(Pouch,ShadyportTrade::Pills)==1;
            Controller.ServerFieldUse(920001);
            bOk&=bActive ? !Controller.Applying : Controller.Applying==ShadyportTrade::Pills;
            bOk&=Units(Pouch,ShadyportTrade::Pills)==1;
        }
        else if (Step==1) bOk=!Controller.Applying && Runner->HP==100 && Units(Pouch,ShadyportTrade::Pills)==1 && Pouch.Num()==2;
        else if (Step==2)
        {
            Runner->HP=0;
            World->GetAuthGameMode<AShadyportGameMode>()->Fall(Runner);
            bOk=Runner->Downed() && Runner->CarriesSyringe();
            Controller.BeginSyringeHold(*Runner);
            bOk&=Controller.Applying==ShadyportTrade::Syringe;
        }
        else bOk=!Runner->Downed() && !Runner->Out() && Runner->HP==100 && Pouch.Num()==1 && !Runner->CarriesSyringe();
    }
    else if (Verb==TEXT("testzonedeath") && Parts.Num()==2 && Controller.FieldReady() && !Controller.FieldOpen())
    {
        // Alone in the TestZone the kit does not come back after a death. Starting the practice again fills it.
        using namespace ShadyportFieldGrid;
        auto& Pack=FShadyportFieldProbeAccess::Pack(Controller);
        auto& Pouch=FShadyportFieldProbeAccess::Pouch(Controller);
        auto* Game=World->GetAuthGameMode<AShadyportGameMode>();
        const auto Own=[&Controller](int32 Kind){ return ShadyportTrade::Amount(Controller.Wallet.Carry,Kind); };
        const auto Move=[&](uint8 Kind,EZone To)
        {
            const auto* Item=Pack.FindByPredicate([Kind](const FShadyportFieldItem& Entry){return Entry.Kind==Kind;});
            Controller.ServerFieldMove(0,Item ? Item->Id : 0,uint8(To),INDEX_NONE);
        };
        const bool bKit=Own(ShadyportTrade::MedicKit)==ShadyportAlpha::Kits && Own(ShadyportTrade::Plate)==ShadyportAlpha::Plates;
        Controller.GrantFieldPouch(1);
        Controller.ServerFieldAccess(0,uint8(EMode::Player),nullptr);
        Move(PouchBase+1,EZone::Equipment);
        Move(ShadyportTrade::Plate,EZone::Pouch);
        Controller.ServerFieldAccess(0,0,nullptr);
        Game->Eliminate(Runner);
        Game->ResetRunner(Runner);
        const bool bKept=!Runner->Out() && !Controller.Wallet.Carry && Units(Pouch,ShadyportTrade::Plate)==ShadyportAlpha::Plates &&
            !Units(Pack,ShadyportTrade::MedicKit) && !Units(Pack,ShadyportTrade::Syringe) && Controller.FieldPouchSpaces()==4;
        Game->ResetRunner(Runner,true);
        Controller.ResetTestZoneInventory(*Runner);
        const bool bFilled=Own(ShadyportTrade::MedicKit)==ShadyportAlpha::Kits && Own(ShadyportTrade::Plate)==ShadyportAlpha::Plates && Pouch.IsEmpty();
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TESTZONE_DEATH kit=%d kept=%d filled=%d"),int32(bKit),int32(bKept),int32(bFilled));
        bOk=bKit && bKept && bFilled;
    }
    else if ((Verb==TEXT("repairkitmenu") || Verb==TEXT("armorplatemenu")) && Parts.Num()==2 && !Controller.FieldOpen())
    {
        auto& Menu=Controller.AdminMenu();
        Menu.RefreshCatalog();
        Menu.Tab=FShadyportAdminMenu::Gear;
        const bool bPlate=Verb==TEXT("armorplatemenu");
        const auto Item=bPlate ? ShadyportTrade::Plate : ShadyportTrade::RepairKit;
        Menu.Query=ShadyportTrade::ItemName(Item);
        Menu.Filter();
        Menu.SetOpen(Controller,true);
        UTexture* Card=nullptr;
        bOk=Menu.Visible.Num()==1 &&
            ShadyportStudio::Photo(ShadyportStudio::Gear(Item),Card)==ShadyportStudio::EState::Ready &&
            Card && Card->GetFName()==(bPlate ? TEXT("T_Supply_ArmorPlate_Card") : TEXT("T_Supply_RepairKit_Card"));
    }
    else if (Verb==TEXT("repairkit") && Parts.Num()==3)
    {
        const auto View=Controller.FieldView();
        const auto* Kit=Named(View.Pack,ShadyportTrade::ItemName(ShadyportTrade::RepairKit));
        bool Box=false,Tool=false;
        for (auto* Part:TInlineComponentArray<UStaticMeshComponent*>(Runner))
        {
            if (!Part->IsVisible() || !Part->GetStaticMesh()) continue;
            const FName Model=Part->GetStaticMesh()->GetFName();
            Box|=Model==TEXT("SM_RepairKit_Case") && Part->GetCollisionEnabled()==ECollisionEnabled::NoCollision;
            Tool|=Model==TEXT("SM_RepairKit");
        }
        if (Parts[2]==TEXT("icon")) bOk=Kit && Kit->Icon && Kit->Icon->GetPathName()==TEXT("/Game/Shadyport/Equipment/RepairKit/HD/T_Field_13.T_Field_13");
        if (Parts[2]==TEXT("active")) bOk=Box && Tool;
        if (Parts[2]==TEXT("clear")) bOk=!Box && !Tool;
    }
    else if (Verb==TEXT("pouchmenu") && Parts.Num()==2 && !Controller.FieldOpen())
    {
        auto& Menu=Controller.AdminMenu();
        Menu.RefreshCatalog();
        Menu.Tab=FShadyportAdminMenu::Gear;
        Menu.Query=TEXT("pouch");
        Menu.Filter();
        Menu.SetOpen(Controller,true);
        bOk=Menu.Visible.Num()==ShadyportFieldGrid::PouchCount;
    }
    else if (Verb==TEXT("cashmenu") && Parts.Num()==2 && !Controller.FieldOpen())
    {
        auto& Menu=Controller.AdminMenu();
        Menu.RefreshCatalog();
        Menu.Tab=FShadyportAdminMenu::Gear;
        Menu.Query=TEXT("cash");
        Menu.Filter();
        Menu.SetOpen(Controller,true);
        bOk=Menu.Visible.Num()==4;
    }
    else if (Verb==TEXT("health") && Parts.Num()==3)
    {
        Runner->SetHealthAfterDamage(FMath::Clamp(FCString::Atoi(*Parts[2]),1,100),Runner->Armor);
        bOk=true;
    }
    else if (Verb==TEXT("repairkitcar") && Parts.Num()==2 && !Controller.FieldOpen())
    {
        // Keep the fixture on the playable TestZone floor, beside the player's actual spawn.
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        TestCar=Runner->GetWorld()->SpawnActor<AShadyportCar>(Runner->GetActorLocation()+FVector(0,200,-28),
            FRotator::ZeroRotator,Params);
        if (TestCar.IsValid() && TestCar->SelectFleetCar(AShadyportCar::DefaultCar)) { TestCar->Integrity=45; bOk=true; }
    }
    else if (Verb==TEXT("repair") && Parts.Num()==2 && PlaceCar(Controller,*Runner,true))
    {
        TestCar=AShadyportCar::Near(Runner);
        if (TestCar.IsValid()) { TestCar->Integrity=45; bOk=true; }
    }
    else if (Verb==TEXT("backward") && Runner->Utility && !Runner->PreparingThrow())
    {
        Runner->SetActorRotation(FRotator(0.,Controller.GetControlRotation().Yaw+180.,0.));
        bOk=FVector::DotProduct(Runner->GetActorForwardVector(),Controller.GetControlRotation().Vector())<0.;
    }
    else if (Verb==TEXT("turnaim") && Runner->PreparingThrow())
    {
        Controller.SetControlRotation(Controller.GetControlRotation()+FRotator(0.,120.,0.));
        bOk=true;
    }
    else if (Verb==TEXT("held"))
    {
        const auto* Mesh=Runner->GetMesh();
        const FVector Delta=Mesh->GetSocketTransform(TEXT("hand_r"),RTS_Component).GetLocation()-
            Mesh->GetSocketTransform(TEXT("upperarm_r"),RTS_Component).GetLocation();
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_THROW pull=%.2f wrist=%s"),Runner->ThrowPull,*Delta.ToString());
        // Wound up on the right: the wrist is out beside the shoulder and above it.
        bOk=FMath::Abs(FRotator::NormalizeAxis(Runner->GetActorRotation().Yaw-Controller.GetControlRotation().Yaw))<1. &&
            Runner->PreparingThrow() && Runner->ThrowPull>.95f && Delta.X< -20. && Delta.Z>10.;
    }
    else if (Verb==TEXT("grenadekit") && Parts.Num()==3 && Controller.FieldReady())
    {
        using namespace ShadyportFieldGrid;
        using namespace ShadyportShops;
        auto& Pack=FShadyportFieldProbeAccess::Pack(Controller);
        const bool bTestZone=Parts[2]==TEXT("testzone");
        const auto Offers=Catalogue(EShop::BlackMarket);
        bOk=true;
        for (const auto Type:Caldera::Active)
        {
            const uint8 Kind=UtilityBase+Type;
            constexpr int32 Limit=5;
            bOk&=StackLimit(Kind)==Limit && Units(Pack,Kind)==(bTestZone ? Limit : 0);
            const auto* Offer=Offers.FindByPredicate([Kind](const FOffer& O){ return O.Kind==Kind; });
            if (!Offer) { bOk=false; break; }
            auto Profile=ShadyportProfile::Fresh();
            bOk&=Offer->Price==1500 && Offer->Units==1 &&
                Buy(Profile,EShop::BlackMarket,*Offer)==EResult::NotSold;
            Profile.bHouse=true;
            bOk&=Buy(Profile,EShop::Legal,*Offer)==EResult::NotSold;
            for (int32 I=0;I<=Limit;++I) bOk&=Buy(Profile,EShop::BlackMarket,*Offer)==EResult::Ok;
            bOk&=Profile.Pack.Num()==2 && Profile.Pack[0].Count==Limit && Profile.Pack[1].Count==1 &&
                Profile.Credits==FShadyportProfile::StartCredits-1500*(Limit+1);
            Profile.Credits=1499;
            bOk&=Buy(Profile,EShop::BlackMarket,*Offer)==EResult::NoCredits && Profile.Credits==1499;
            Profile.Credits=1500;
            for (int32 I=0;I<2*Capacity;++I) Profile.Stash.Add(FShadyportFieldItem{100+I,Cash,uint8(I)});
            bOk&=Buy(Profile,EShop::BlackMarket,*Offer,true)==EResult::NoSpace && Profile.Credits==1500;
            Profile.Stash.Pop();
            bOk&=Buy(Profile,EShop::BlackMarket,*Offer,true)==EResult::Ok && Profile.Stash.Last().Cell==2*Capacity-1;
        }
        // Seed the city input test only after proving the starting pack is empty of grenades.
        if (bOk && Parts[2]==TEXT("city"))
            bOk=AddUnits(Pack,UtilityBase,2,false,[World]{return World->GetAuthGameMode<AShadyportGameMode>()->AllocateFieldItem();});
    }
    else if (Verb==TEXT("grenadenext"))
    {
        const auto View=Controller.FieldView();
        const int32 Remaining=Parts.Num()==3 ? FCString::Atoi(*Parts[2]) : 1;
        bOk=View.Hotbar.ContainsByPredicate([Remaining](const FItem& Item)
            { return Item.UtilityIndex==Caldera::Mist && Item.Count==Remaining && Item.Wait==0; });
    }
    else if (Verb==TEXT("idle")) bOk=Runner->Utility!=0 && !Runner->PreparingThrow();
    else if (Verb==TEXT("thrown")) bOk=!Runner->Utility && !Runner->PreparingThrow() && Runner->ThrowAt>=0;
    else if (Verb==TEXT("utilities") && Controller.FieldReady())
    {
        Controller.ServerFieldAccess(0,uint8(EMode::Player),nullptr);
        TArray<int32> Ids;
        const auto Initial=Controller.FieldView();
        for (const auto& Card:Initial.Pack)
            if (Card.UtilityIndex!=INDEX_NONE) Ids.Add(Card.Id);
        if (Ids.Num()==UE_ARRAY_COUNT(Caldera::Active))
        {
            auto Bind=[&]()
            {
                for (int32 I=0;I<4;++I)
                    Controller.ServerFieldMove(0,Ids[I],uint8(EZone::Hotbar),I+2);
                return Controller.FieldView().UtilityCount;
            };
            using namespace ShadyportFieldGrid;
            using namespace ShadyportTrade;
            bOk=HotbarSize(Empty)==2 && HotbarSize(Duffel1)==3 && HotbarSize(Duffel2)==3 &&
                HotbarSize(Duffel3)==4 && HotbarSize(Duffel4)==5 && HotbarSize(Duffel5)==6;
            // Slot 1: any weapon but a pistol. Slot 2: pistols (PX9-S) only.
            bOk&=AcceptsShortcut(0,WeaponBase) && !AcceptsShortcut(0,WeaponBase+1) &&
                AcceptsShortcut(1,WeaponBase+1) && !AcceptsShortcut(1,WeaponBase) && IsPistol(WeaponBase+1) &&
                !IsPistol(WeaponBase) && FreeShortcut({0,0,0,0,0,0},WeaponBase+1)==1 && !AcceptsShortcut(1,Pills) &&
                AcceptsShortcut(4,UtilityBase) && !AcceptsShortcut(4,Plate) &&
                AcceptsShortcut(5,MedicKit) &&
                AcceptsShortcut(5,ShadyportTrade::Pills) &&
                !AcceptsShortcut(5,UtilityBase) && !AcceptsShortcut(5,Plate);
            const TArray<FShadyportFieldItem> Pack={{1,UtilityBase},{2,Plate}};
            const TArray<int32> Keys={0,0,2,0,1,0};
            bOk&=!CanBindShortcut(Keys,Pack,{},Pack[0],2) && CanBindShortcut(Keys,Pack,{},Pack[0],3);
            for (const auto Retired : {Caldera::Fire,Caldera::Flare,Caldera::Decoy})
            {
                const uint8 K=UtilityBase+Retired;
                bOk&=!IsUtility(K) && !ShadyportFieldGrid::Valid(K) && FreeShortcut(Keys,K)==INDEX_NONE;
            }
            const TArray<FShadyportFieldItem> GasItems={{3,UtilityBase+Caldera::Gas}};
            for (const int32 Backpack : {int32(Duffel4),int32(Duffel5)})
            {
                TArray<int32> Slots;
                Slots.Init(0,HotbarSize(Backpack));
                bOk&=FreeShortcut(Slots,GasItems[0].Kind)==4 &&
                    CanBindShortcut(Slots,GasItems,{},GasItems[0],4) &&
                    !CanBindShortcut(Slots,GasItems,{},GasItems[0],5);
            }
            bOk&=Bind()==Initial.UtilityCapacity;
            Controller.ServerFieldUse(Ids[0]);
            bOk&=Runner->Utility==1;
            Controller.ServerFieldMove(0,Ids.Last(),uint8(EZone::Hotbar),0);
            bOk&=Controller.FieldView().UtilityCount==Initial.UtilityCapacity;
        }
    }
    else if (Verb==TEXT("largepack") && Parts.Num()==2 && Controller.FieldReady())
    {
        Controller.Wallet.Owned|=1<<ShadyportTrade::Duffel5;
        Controller.Wallet.Pack=ShadyportTrade::Duffel5;
        Controller.FieldTick(*Runner);
        bOk=Controller.FieldView().SlotCount==6;
    }
    else if (Verb==TEXT("vest") && Parts.Num()==2 && Controller.HasAuthority())
    {
        const int32 Ticket=FShadyportFieldProbeAccess::NextRequest(Controller);
        Controller.ServerFieldAccess(Ticket,uint8(EMode::Player),nullptr);
        Controller.UpdateMarketVest(*Runner,ShadyportTrade::Harbor,true);
        const auto View=Controller.FieldView();
        const auto* Vest=View.Equipment.FindByPredicate([](const FItem& Entry){return Entry.Cell==2;});
        if (Vest && Runner->ApplyArmorPlate())
        {
            const int32 Remaining=Runner->Armor-3;
            Runner->Armor=Remaining;
            Controller.ServerFieldMove(Ticket,Vest->Id,uint8(EZone::Pack),INDEX_NONE);
            const bool Removed=Runner->Armor==0 && !Runner->PlateVest;
            Controller.ServerFieldMove(Ticket,Vest->Id,uint8(EZone::Equipment),2);
            bOk=Removed && Remaining>0 && Runner->Armor==Remaining && Runner->PlateVest==ShadyportTrade::Harbor &&
                Controller.FieldView().Equipment.ContainsByPredicate([Vest](const FItem& Entry){return Entry.Id==Vest->Id;});
        }
        UE_LOG(LogTemp,Display,TEXT("FIELD_VEST ticket=%d open=%d vest=%d armor=%d result=%d"),Ticket,int32(Controller.FieldOpen()),int32(Vest!=nullptr),Runner->Armor,int32(bOk));
        Controller.UpdateMarketVest(*Runner,0,true);
        Controller.ServerFieldAccess(Ticket,0,nullptr);
    }
    else if (Verb==TEXT("road") && Parts.Num()==2 && !Runner->Ride && !Controller.FieldOpen())
    {
        // The quay approach crosses the bank. Use the clear outer road for the sprint.
        Runner->StartLife(ClearRoad(World)+FVector(600,0,100),FRotator(0,180,0));
        Controller.SetControlRotation(FRotator(0,180,0));
        bOk=true;
    }
    else if (Verb==TEXT("house") && Parts.Num()==2) bOk=PlaceAtHouse(Controller,*Runner);
    else if (Verb==TEXT("board") && Parts.Num()==2 && Runner->HasAuthority() && !Runner->Ride)
    {
        Runner->ServerUseCar(Controller.GetControlRotation());
        bOk=Runner->Ride && !Runner->Ride->IsMotorcycle();
    }
    else if ((Verb==TEXT("car") || Verb==TEXT("carfront")) && Parts.Num()==2)
        bOk=PlaceCar(Controller,*Runner,Verb==TEXT("car"));
    else if (Verb==TEXT("carkey") && Parts.Num()==3)
        bOk=ShadyportKeys::Set(EShadyportAction::Car,KeyByName(Parts[2]))!=ShadyportKeys::EResult::Reserved;
    else if (Verb==TEXT("dual") && Parts.Num()==2)
    {
        using A=EShadyportAction;
        ShadyportKeys::FEditor Editor;
        Editor.bAlt=true;
        bOk=true;
        for (int32 I=0;I<ShadyportKeys::Count;++I)
        {
            Editor.Row=I;
            const FKey Original=ShadyportKeys::Get(A(I));
            Editor.Begin();
            Editor.Capture(EKeys::O);
            bOk &= ShadyportKeys::Get(A(I),true)==EKeys::O && ShadyportKeys::Get(A(I))==Original;
            Editor.Clear();
            bOk &= !ShadyportKeys::Get(A(I),true).IsValid();
        }
        Editor.Row=int32(A::Forward);
        Editor.Begin();
        Editor.Capture(EKeys::S);
        bOk &= Editor.bConfirm;
        Editor.Capture(EKeys::Escape);
        bOk &= ShadyportKeys::Get(A::Backward)==EKeys::S;
        for (const A Action : {A::Forward,A::Inventory,A::Map})
        {
            Editor.Row=int32(Action);
            Editor.Begin();
            Editor.Capture(Action==A::Forward ? EKeys::O : Action==A::Inventory ? EKeys::RightControl : EKeys::RightShift);
        }
        ShadyportKeys::Load();
        bOk &= ShadyportKeys::Get(A::Forward,true)==EKeys::O && ShadyportKeys::Get(A::Forward)==EKeys::W &&
            ShadyportKeys::Is(A::Inventory,EKeys::RightControl) && ShadyportKeys::Is(A::Map,EKeys::RightShift);
    }
    else if ((Verb==TEXT("bind") || Verb==TEXT("fast") || Verb==TEXT("altfast")) && Parts.Num()==3)
    {
        ShadyportKeys::FEditor Editor;
        const auto Binding=Verb==TEXT("bind") ? EShadyportAction::Inventory : EShadyportAction::FastMove;
        Editor.bAlt=Verb==TEXT("altfast");
        Editor.Row=int32(Binding);
        Editor.Begin();
        const FKey Key=KeyByName(Parts[2]);
        bOk=Editor.Capture(Key) && !Editor.bWarning && ShadyportKeys::Get(Binding,Editor.bAlt)==Key;
    }
    else if (Verb==TEXT("point") && Parts.Num()==4)
        bOk=PointAt(Controller,ZoneByName(Parts[2]),FCString::Atoi(*Parts[3]));
    else if (Verb==TEXT("wheel") && Parts.Num()==5)
    {
        const FKey Direction=KeyByName(Parts[4]);
        bOk=(Direction==EKeys::MouseScrollUp || Direction==EKeys::MouseScrollDown) &&
            PointAt(Controller,ZoneByName(Parts[2]),FCString::Atoi(*Parts[3]));
        if (bOk)
        {
            SendKey(Controller,*Client->Viewport,Direction,true);
            SendKey(Controller,*Client->Viewport,Direction,false);
        }
    }
    else if (Verb==TEXT("press") && Parts.Num()==5)
    {
        // Point and tap in one command, so the pointer cannot drift in between.
        const FKey Key=KeyByName(Parts[4]);
        bOk=Key.IsValid() && PointAt(Controller,ZoneByName(Parts[2]),FCString::Atoi(*Parts[3]));
        if (bOk)
        {
            SendKey(Controller,*Client->Viewport,Key,true);
            SendKey(Controller,*Client->Viewport,Key,false);
        }
    }
    else if (Verb==TEXT("pointer") && Parts.Num()==5)
    {
        bOk=PointAt(Controller,ZoneByName(Parts[2]),FCString::Atoi(*Parts[3]));
        if (bOk) SendKey(Controller,*Client->Viewport,EKeys::LeftMouseButton,Parts[4]==TEXT("on"));
    }
    else if (Verb==TEXT("key") && Parts.Num()==4)
    {
        const FKey Key=KeyByName(Parts[2]);
        if (Key.IsValid() && (Parts[3]==TEXT("on") || Parts[3]==TEXT("off")))
        {
            SendKey(Controller,*Client->Viewport,Key,Parts[3]==TEXT("on"));
            bOk=true;
        }
    }
    if (Controller.FieldPouchSpaces() && Controller.FieldOpen())
    {
        const auto Contents=Controller.FieldView();
        UE_LOG(LogTemp,Display,TEXT("FIELD_POUCH seq=%s rejected=%d ctrl=%d bag=%s pack=%s pulses=%d"),
            *Parts[0],int32(Controller.bVaultRejected),int32(Controller.IsInputKeyDown(EKeys::LeftControl)),
            *FString::JoinBy(Contents.Pouch,TEXT(","),[](const FItem& Entry){return FString::Printf(TEXT("%d@%d"),Entry.Id,Entry.Cell);}),
            *FString::JoinBy(Contents.Pack,TEXT(","),[](const FItem& Entry){return FString::Printf(TEXT("%d@%d"),Entry.Id,Entry.Cell);}),
            Contents.Pulses.Num());
    }
    State(Controller,*Runner,FCString::Atoi(*Parts[0]),bOk);
}
#endif
