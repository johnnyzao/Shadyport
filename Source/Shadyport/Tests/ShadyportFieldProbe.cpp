#include "ShadyportFieldProbe.h"

#if !UE_BUILD_SHIPPING
#include "ShadyportBlock.h"
#include "ShadyportFpsRules.h"
#include "ShadyportGameMode.h"
#include "ShadyportGameState.h"
#include "ShadyportAdminMenu.h"
#include "ShadyportCasings.h"
#include "ShadyportCar.h"
#include "Engine/Texture2D.h"
#include "ShadyportCaldeira.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ShadyportConnection.h"
#include "ShadyportEstaleiro.h"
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
    static TArray<FShadyportFieldItem>& Pack(AShadyportPlayerController& PC) { return PC.FieldPack; }
    static TArray<FShadyportFieldItem>& Equipment(AShadyportPlayerController& PC) { return PC.FieldEquipment; }
    static TArray<FShadyportFieldItem>& Pouch(AShadyportPlayerController& PC) { return PC.FieldPouch; }
};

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

    bool PlaceAtHouse(AShadyportPlayerController& PC,AShadyportCharacter& Runner)
    {
        if (Runner.Ride || PC.FieldOpen()) return false;
        auto* World=Runner.GetWorld();
        for (TActorIterator<AShadyportFieldCache> It(World);It;++It)
        {
            if (It->Kind!=AShadyportFieldCache::House) continue;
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
            // Outer road beyond the blocks. Leave room for both moves at full throttle.
            It->SetActorLocationAndRotation(FVector(11000,21400,73),FRotator(0,180,0));
            It->ResetMotion();
            Runner.StartLife(FVector(bAtBoot ? 11185 : 10815,21230,100),FRotator(0,180,0));
            return AShadyportCar::Near(&Runner)==*It;
        }
        return false;
    }

    const FItem* Named(const TArray<FItem>& Items,const TCHAR* Name)
    {
        return Items.FindByPredicate([Name](const FItem& Item){return Item.Name==Name;});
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
        const FItem* Candidate=Named(View.Pack,Estaleiro::Designs[2].Name);
        const FItem* Primary=View.Equipment.FindByPredicate([](const FItem& Item){return Item.Cell==0;});
        const FItem* Grenade=View.Pack.FindByPredicate([](const FItem& Item){return Item.UtilityIndex==0;});
        const FItem* GrenadeOut=View.External.FindByPredicate([](const FItem& Item){return Item.UtilityIndex==0;});
        const FItem* Hot5=View.Hotbar.FindByPredicate([](const FItem& Item){return Item.Cell==4;});
        const FItem* Hot3=View.Hotbar.FindByPredicate([](const FItem& Item){return Item.Cell==2;});
        const FItem* PackWide=Named(View.Pack,TEXT("Carry-On"));
        const FItem* ExternalWide=Named(View.External,TEXT("Carry-On"));
        const FItem* Dobra=Named(View.External,TEXT("Wrap"));
        const auto* Wide=PackWide ? PackWide : ExternalWide;
        const auto* Boot=PC.FieldNearbyBoot(Runner);
        const auto* Supply=SupplyKind ? Named(View.Pack,ShadyportTrade::ItemName(SupplyKind)) : nullptr;
        int32 Props=0;
        for (auto* Part:TInlineComponentArray<UStaticMeshComponent*>(&Runner))
            if ((Part->GetFName()==TEXT("SupplyView") || Part->GetFName()==TEXT("SupplyBody")) &&
                Part->GetStaticMesh()) ++Props;
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_FIELD_PROBE seq=%d ok=%d ready=%d view=%d cursor=%d ")
            TEXT("w=%d shift=%d pawn_speed=%d sliding=%d crouched=%d vz=%d ride=%d car_speed=%d driver=%d boot_open=%d ammo=%d design=%d ")
            TEXT("pack=%d external=%d weapon=%d weapon_cell=%d primary=%d hot3=%d selected=%d dragged=%d can_drop=%d ")
            TEXT("pack_wide=%d pack_cell=%d source_wide=%d source_cell=%d wide_w=%d wide_h=%d ")
            TEXT("pack_fit=%d source_fit=%d dobra=%d dobra_cell=%d ")
            TEXT("hp=%d armor=%d applying=%d gesture=%d meshes=%d zoom=%d stock=%d supply=%d cell=%d ")
            TEXT("cocaine=%d water=%d meals=%d integrity=%d grenade=%d grenade_cell=%d grenade_out=%d grenade_out_cell=%d hot5=%d reserve=%d capacity=%d reloading=%d"),
            Seq,int32(bOk),int32(PC.FieldReady()),int32(View.Mode),int32(PC.bShowMouseCursor),
            int32(PC.IsInputKeyDown(EKeys::W)),int32(PC.IsInputKeyDown(EKeys::LeftShift)),
            FMath::RoundToInt32(Runner.GetVelocity().Size2D()),int32(Runner.Sliding()),int32(Runner.bIsCrouched),
            FMath::RoundToInt32(Runner.GetVelocity().Z),int32(Runner.Ride!=nullptr),
            Runner.Ride ? FMath::RoundToInt(Runner.Ride->Speed) : 0,int32(Runner.Ride && Runner.Ride->Driver==&Runner),
            int32(Boot && Boot->bOpen),Runner.Ammo(),int32(Runner.DesignIndex()),
            View.Pack.Num(),View.External.Num(),Id(Candidate),At(Candidate),Id(Primary),Id(Hot3),View.Selected,
            View.Dragged,int32(View.bCanDrop),Id(PackWide),At(PackWide),Id(ExternalWide),At(ExternalWide),
            Wide ? int32(Wide->Width) : 0,Wide ? int32(Wide->Height) : 0,
            FreePair(View.Pack),FreePair(View.External),Id(Dobra),At(Dobra),
            int32(Runner.HP),int32(Runner.Armor),PC.Applying,int32(Runner.Consuming),Props,
            FMath::RoundToInt(Runner.Aim*100.f),
            ShadyportTrade::Amount(PC.Wallet.Carry,SupplyKind),Id(Supply),At(Supply),
            int32(PC.CocaineUntil>Runner.Clock()),int32(PC.bWaterUsed),PC.Meals,TestCar.IsValid() ? int32(TestCar->Integrity) : -1,
            Id(Grenade),At(Grenade),Id(GrenadeOut),At(GrenadeOut),Id(Hot5),
            Runner.Reserve(),Runner.Capacity(),int32(Runner.ReloadUntil>Runner.Clock()));
    }
}

void ShadyportFieldProbe::Run(AShadyportPlayerController& Controller,const FString& Command)
{
    auto* World=Controller.GetWorld();
    if (!World || !Controller.HasAuthority() || World->GetNetMode()!=NM_Standalone ||
        !FParse::Param(FCommandLine::Get(),TEXT("ShadyportFieldTest"))) return;
    auto* Runner=Cast<AShadyportCharacter>(Controller.GetPawn());
    auto* Client=World->GetGameViewport();
    if (!Runner || !Client || !Client->Viewport) return;
    TArray<FString> Parts;
    Command.ParseIntoArrayWS(Parts);
    if (Parts.Num()<2) return;

    const FString& Verb=Parts[1];
    bool bOk=false;
    if (Verb==TEXT("state") && Parts.Num()==2) bOk=true;
    else if (Verb==TEXT("supply") && Parts.Num()==3 && !Controller.Applying && !Controller.FieldOpen())
    {
        using namespace ShadyportTrade;
        const int32 Kind=FCString::Atoi(*Parts[2]);
        if (Kind>=Estiva && Kind<Count && Controller.FieldReady())
        {
            SupplyKind=Kind;
            Controller.Wallet.Owned|=(1<<Calafate)|(1<<Lota);
            Controller.Wallet.Pack=Calafate;
            Controller.Wallet.Carry=Unit(Kind);
            Controller.UpdateMarketVest(*Runner,Lota,true);
            Controller.FieldTick(*Runner);
            bOk=Controller.Wallet.Check();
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
            Controller.Wallet.Owned|=1<<Calafate;
            Controller.Wallet.Pack=Calafate;
            Controller.Wallet.Carry=Unit(Plate)*7+Unit(Seringa)*2+Unit(Cocaine)*10;
            Controller.FieldTick(*Runner);
            Controller.ServerFieldAccess(0,uint8(EMode::Loot),Box);
            const auto Stored=[Box](int32 Kind)
            {
                TArray<int32> Result;
                for (const auto& Item : Box->Stock) if (Item.Kind==Kind) Result.Add(Item.Count);
                Result.Sort(TGreater<>());
                return Result;
            };
            const auto Pack=[&](int32 Kind){ return Counts(Controller.FieldView().Pack,Kind); };
            bOk=Expect(TEXT("plates"),Pack(Plate),{5,2}) && Expect(TEXT("syringes"),Pack(Seringa),{1,1}) &&
                Expect(TEXT("cocaine"),Pack(Cocaine),{10});
            const auto Move=[&](int32 Kind,int32 Units)
            {
                const auto View=Controller.FieldView();
                if (const auto* Item=View.Pack.FindByPredicate([&](const FItem& Entry){return Entry.Name==ItemName(Kind) && Entry.Count==Units;}))
                    Controller.ServerFieldMove(0,Item->Id,uint8(EZone::External),INDEX_NONE);
            };
            Move(Plate,2);
            bOk&=Expect(TEXT("stored two"),Stored(Plate),{2}) && Amount(Controller.Wallet.Carry,Plate)==5;
            Move(Plate,5);
            bOk&=Expect(TEXT("stored seven"),Stored(Plate),{5,2}) && !Amount(Controller.Wallet.Carry,Plate) && Pack(Plate).IsEmpty();
            for (const auto Item : TArray<FShadyportFieldItem>(Box->Stock))
                if (Item.Kind==Plate) Controller.ServerFieldMove(0,Item.Id,uint8(EZone::Pack),INDEX_NONE);
            bOk&=Expect(TEXT("taken back"),Pack(Plate),{5,2}) && Stored(Plate).IsEmpty();
            // Dropping one bandage on another inside the box joins them.
            const auto Loose=Box->Stock.FilterByPredicate([](const FShadyportFieldItem& Item){return Item.Kind==Dobra;});
            if (Loose.Num()==2) Controller.ServerFieldMove(0,Loose[0].Id,uint8(EZone::External),Loose[1].Cell);
            bOk&=Expect(TEXT("joined"),Stored(Dobra),{2});
            Controller.ServerFieldAccess(0,0,nullptr);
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
        // Every life: a legendary Dune and Ember, both full, with one stack each. Nothing else to shoot with.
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
        if (Design>=0 && Design<Estaleiro::Count)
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
        // The yard shop: the ammunition section, one purchase of each calibre and the page left open.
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
        // A backpack for the pointer: the pouch asked for in cell 0, then cash and silk.
        using namespace ShadyportFieldGrid;
        auto& Pack=FShadyportFieldProbeAccess::Pack(Controller);
        Controller.AdminMenu().SetOpen(Controller,false);
        Controller.Wallet.Carry=0;
        Pack.Reset();
        FShadyportFieldProbeAccess::Pouch(Controller).Reset();
        FShadyportFieldProbeAccess::Equipment(Controller).RemoveAll([](const FShadyportFieldItem& Item){return IsPouch(Item.Kind);});
        int32 Next=900000;
        bOk=Controller.GrantFieldPouch(FCString::Atoi(*Parts[2])) && Controller.GrantFieldCash(12000) &&
            AddUnits(Pack,Silk,2,false,[&Next]{return ++Next;});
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
        Controller.Wallet.Carry=0;
        Pack.Reset();
        Pouch.Reset();
        Worn.RemoveAll([](const FShadyportFieldItem& Item){return IsPouch(Item.Kind);});
        Controller.ServerFieldAccess(0,uint8(EMode::Player),nullptr);
        Give(Pack,Silk,1);
        Move(IdOf(Pack,Silk),EZone::Pouch);
        Check(TEXT("no pouch"),Pouch.IsEmpty() && Pack.Num()==1);
        for (int32 Grade=0;Grade<PouchCount;++Grade)
        {
            const uint8 Kind=uint8(PouchBase+Grade);
            const int32 Spaces=2*(Grade+1);
            Pack.Reset();
            Controller.GrantFieldPouch(Grade);
            Give(Pack,Silk,Spaces+1);
            Move(IdOf(Pack,Kind),EZone::Equipment);
            Check(TEXT("worn"),IdOf(Worn,Kind) && Controller.FieldPouchSpaces()==Spaces);
            for (int32 I=Pouch.Num();I<=Spaces;++I) Move(IdOf(Pack,Silk),EZone::Pouch);
            Check(TEXT("spaces"),Pouch.Num()==Spaces && IdOf(Pack,Silk));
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
        // Refused: a pouch, objects of more than one cell and what the player keeps anyway.
        Pouch.Reset();
        Pack.Reset();
        Controller.GrantFieldPouch(1);
        Give(Pack,Watch,1);
        Give(Pack,UtilityBase,1,true);
        for (const int32 Kind : {int32(PouchBase+1),int32(Watch),int32(UtilityBase)}) Move(IdOf(Pack,Kind),EZone::Pouch);
        Check(TEXT("refused"),Pouch.IsEmpty() && Pack.Num()==3);
        // Stacks join inside, two objects trade places and nothing inside takes a key.
        Pack.Reset();
        Give(Pack,Cash,CashStack+20000);
        Move(IdOf(Pack,Cash),EZone::Pouch,1);
        Check(TEXT("cash in"),Pouch.Num()==1 && Pouch[0].Cell==1 && Pouch[0].Count==CashStack);
        if (Pouch.Num()) Pouch[0].Count=40000;
        Move(IdOf(Pack,Cash),EZone::Pouch,1);
        Check(TEXT("cash joined"),Pouch.Num()==1 && Pouch[0].Count==CashStack && Pack.Num()==1 && Pack[0].Count==10000);
        Move(IdOf(Pack,Cash),EZone::Pouch);
        Check(TEXT("second stack"),Pouch.Num()==2 && Pack.IsEmpty());
        if (Pouch.Num()==2)
        {
            Pouch[1].Count=CashStack;
            const int32 Moved=Pouch[0].Id;
            Move(Moved,EZone::Pouch,0);
            Check(TEXT("traded places"),Pouch[0].Cell==0 && Pouch[1].Cell==1);
            Move(Moved,EZone::Pouch,2);
            Check(TEXT("outside the spaces"),Pouch[0].Cell==0);
            Move(Moved,EZone::Hotbar,2);
            Check(TEXT("no key"),!Controller.FieldView().Hotbar.ContainsByPredicate([Moved](const FItem& Item){return Item.Id==Moved;}));
        }
        Controller.ServerFieldAccess(0,0,nullptr);
        if (Box)
        {
            // Straight from a box, and back into it.
            Pouch.Reset();
            Controller.ServerFieldAccess(0,uint8(EMode::Loot),Box);
            Box->Stock.Reset();
            Give(Box->Stock,ShadyportTrade::Dobra,1);
            Move(IdOf(Box->Stock,ShadyportTrade::Dobra),EZone::Pouch);
            Check(TEXT("from the box"),Pouch.Num()==1 && Box->Stock.IsEmpty());
            if (Pouch.Num()) Move(Pouch[0].Id,EZone::External);
            Check(TEXT("to the box"),Pouch.IsEmpty() && Box->Stock.Num()==1);
            Controller.ServerFieldAccess(0,0,nullptr);
        }
        // A knockout drops the backpack, with a spare pouch. The pouch worn stays, through the respawn too.
        Pouch.Reset();
        Pack.Reset();
        Give(Pack,Silk,2);
        Give(Pack,Cash,9000);
        Controller.GrantFieldPouch(2);
        Controller.ServerFieldAccess(0,uint8(EMode::Player),nullptr);
        Move(IdOf(Pack,Silk),EZone::Pouch);
        Move(IdOf(Pack,Cash),EZone::Pouch);
        Controller.ServerFieldAccess(0,0,nullptr);
        Check(TEXT("value"),Controller.FieldLootValue()==9000+ShadyportTrade::Goods{2,0}.Value());
        Game->Eliminate(Runner);
        Check(TEXT("death"),Runner->Out() && IdOf(Worn,PouchBase) && Pouch.Num()==2 && !IdOf(Pack,Silk) && !IdOf(Pack,PouchBase+2));
        Game->ResetRunner(Runner,true);
        Check(TEXT("respawn"),!Runner->Out() && IdOf(Worn,PouchBase) && Pouch.Num()==2);
        // The dock pays for the valuables inside once. Anything else stays.
        Pouch.SetNum(FMath::Min(Pouch.Num(),1));
        Give(Pouch,ShadyportTrade::Dobra,1);
        Controller.SellFieldPouch();
        Check(TEXT("sale"),!Controller.FieldLootValue() && Pouch.Num()==1);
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
        Runner->HP=FMath::Clamp(FCString::Atoi(*Parts[2]),1,100);
        bOk=true;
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
        bOk=FMath::Abs(FRotator::NormalizeAxis(Runner->GetActorRotation().Yaw-Controller.GetControlRotation().Yaw))<1. &&
            Runner->PreparingThrow() && Runner->ThrowPull>.95f && Delta.Y< -10. && Delta.Z>10.;
    }
    else if (Verb==TEXT("idle")) bOk=Runner->Utility!=0 && !Runner->PreparingThrow();
    else if (Verb==TEXT("thrown")) bOk=!Runner->Utility && !Runner->PreparingThrow() && Runner->UtilityReady.Num()>0;
    else if (Verb==TEXT("utilities") && Controller.FieldReady())
    {
        Controller.ServerFieldAccess(0,uint8(EMode::Player),nullptr);
        TArray<int32> Ids;
        const auto Initial=Controller.FieldView();
        for (const auto& Card:Initial.Pack)
            if (Card.UtilityIndex!=INDEX_NONE) Ids.Add(Card.Id);
        if (Ids.Num()==7)
        {
            auto Bind=[&]()
            {
                for (int32 I=0;I<4;++I)
                    Controller.ServerFieldMove(0,Ids[I],uint8(EZone::Hotbar),I+2);
                return Controller.FieldView().UtilityCount;
            };
            using namespace ShadyportFieldGrid;
            using namespace ShadyportTrade;
            bOk=HotbarSize(Empty)==2 && HotbarSize(Bica)==3 && HotbarSize(Vazante)==3 &&
                HotbarSize(Giro)==4 && HotbarSize(Mareta)==5 && HotbarSize(Calafate)==6;
            // Slot 1: any weapon but a pistol. Slot 2: pistols (Ember) only.
            bOk&=AcceptsShortcut(0,WeaponBase) && !AcceptsShortcut(0,WeaponBase+1) &&
                AcceptsShortcut(1,WeaponBase+1) && !AcceptsShortcut(1,WeaponBase) && IsPistol(WeaponBase+1) &&
                !IsPistol(WeaponBase) && FreeShortcut({0,0,0,0,0,0},WeaponBase+1)==1 && !AcceptsShortcut(1,Dobra) &&
                AcceptsShortcut(4,UtilityBase) && !AcceptsShortcut(4,Plate) &&
                AcceptsShortcut(5,Dobra) && AcceptsShortcut(5,Posto) && AcceptsShortcut(5,Conserva) &&
                !AcceptsShortcut(5,UtilityBase) && !AcceptsShortcut(5,Plate);
            const TArray<FShadyportFieldItem> Pack={{1,UtilityBase},{2,Plate}};
            const TArray<int32> Keys={0,0,2,0,1,0};
            bOk&=!CanBindShortcut(Keys,Pack,{},Pack[0],2) && CanBindShortcut(Keys,Pack,{},Pack[0],3);
            const TArray<FShadyportFieldItem> Decoys={{3,UtilityBase+Caldeira::Decoy}};
            for (const int32 Backpack : {int32(Mareta),int32(Calafate)})
            {
                TArray<int32> Slots;
                Slots.Init(0,HotbarSize(Backpack));
                bOk&=FreeShortcut(Slots,Decoys[0].Kind)==4 &&
                    CanBindShortcut(Slots,Decoys,{},Decoys[0],4) &&
                    !CanBindShortcut(Slots,Decoys,{},Decoys[0],5);
            }
            bOk&=Bind()==Initial.UtilityCapacity;
            Controller.ServerFieldUse(Ids[0]);
            bOk&=Runner->Utility==1;
            Controller.ServerFieldMove(0,Ids[4],uint8(EZone::Hotbar),0);
            bOk&=Controller.FieldView().UtilityCount==Initial.UtilityCapacity;
        }
    }
    else if (Verb==TEXT("largepack") && Parts.Num()==2 && Controller.FieldReady())
    {
        Controller.Wallet.Owned|=1<<ShadyportTrade::Calafate;
        Controller.Wallet.Pack=ShadyportTrade::Calafate;
        Controller.FieldTick(*Runner);
        bOk=Controller.FieldView().SlotCount==6;
    }
    else if (Verb==TEXT("vest") && Parts.Num()==2 && Controller.HasAuthority())
    {
        Controller.ServerFieldAccess(0,uint8(EMode::Player),nullptr);
        Controller.UpdateMarketVest(*Runner,ShadyportTrade::Lota,true);
        const auto View=Controller.FieldView();
        const auto* Vest=View.Equipment.FindByPredicate([](const FItem& Entry){return Entry.Cell==2;});
        if (Vest && Runner->ApplyArmorPlate())
        {
            const int32 Remaining=Runner->Armor-3;
            Runner->Armor=Remaining;
            Controller.ServerFieldMove(0,Vest->Id,uint8(EZone::Pack),INDEX_NONE);
            const bool Removed=Runner->Armor==0 && !Runner->PlateVest;
            Controller.ServerFieldMove(0,Vest->Id,uint8(EZone::Equipment),2);
            bOk=Removed && Remaining>0 && Runner->Armor==Remaining && Runner->PlateVest==ShadyportTrade::Lota &&
                Controller.FieldView().Equipment.ContainsByPredicate([Vest](const FItem& Entry){return Entry.Id==Vest->Id;});
        }
        Controller.UpdateMarketVest(*Runner,0,true);
        Controller.ServerFieldAccess(0,0,nullptr);
    }
    else if (Verb==TEXT("road") && Parts.Num()==2 && !Runner->Ride && !Controller.FieldOpen())
    {
        Runner->StartLife(FVector(13500,0,100),FRotator(0,180,0));
        bOk=true;
    }
    else if (Verb==TEXT("house") && Parts.Num()==2) bOk=PlaceAtHouse(Controller,*Runner);
    else if ((Verb==TEXT("car") || Verb==TEXT("carfront")) && Parts.Num()==2)
        bOk=PlaceCar(Controller,*Runner,Verb==TEXT("car"));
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
    State(Controller,*Runner,FCString::Atoi(*Parts[0]),bOk);
}
#endif
