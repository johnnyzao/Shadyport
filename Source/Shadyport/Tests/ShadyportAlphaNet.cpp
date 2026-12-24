#include "ShadyportAlphaNet.h"

#if !UE_BUILD_SHIPPING
#include "ShadyportAdminMenu.h"
#include "ShadyportAdminProp.h"
#include "ShadyportAlpha.h"
#include "ShadyportPlayerState.h"
#include "ShadyportCombatKits.h"
#include "ShadyportCar.h"
#include "ShadyportBlock.h"
#include "ShadyportConnection.h"
#include "ShadyportShipyard.h"
#include "ShadyportFieldInventoryUI.h"
#include "ShadyportFieldCache.h"
#include "ShadyportGallery.h"
#include "ShadyportGameState.h"
#include "ShadyportGameMode.h"
#include "ShadyportCasings.h"
#include "ShadyportCharacter.h"
#include "ShadyportMenu.h"
#include "Containers/Ticker.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace
{
    bool bHost=false, bOver=false, bTeamsOnly=false;
    int32 Stage=0, MenuStage=0, Port=0, Visits=0;
    double Since=0;
    FString Folder;

    void Advance(int32& Value,const TCHAR* Name)
    {
        ++Value;
        Since=FPlatformTime::Seconds();
        UE_LOG(LogTemp,Display,TEXT("ALPHA_NET OK role=%s step=%s"),bHost ? TEXT("host") : TEXT("guest"),Name);
    }
    void Finish(const FString& Error=FString())
    {
        bOver=true;
        if (Error.IsEmpty()) UE_LOG(LogTemp,Display,TEXT("ALPHA_NET DONE role=%s"),bHost ? TEXT("host") : TEXT("guest"))
        else UE_LOG(LogTemp,Error,TEXT("ALPHA_NET FAIL role=%s stage=%d menu=%d %s"),bHost ? TEXT("host") : TEXT("guest"),Stage,MenuStage,*Error);
    }
    void Shot(const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(Folder/Name,true,false); }
    bool Waited(double Seconds) { return FPlatformTime::Seconds()-Since>=Seconds; }
    bool VaultTouched() { return IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/TEXT("SaveGames/Base-v1.txt"))); }
}

void FShadyportAlphaNet::Start(UShadyportConnection& Link)
{
    FString Role;
    if (!FParse::Value(FCommandLine::Get(),TEXT("ShadyportAlphaNet="),Role)) return;
    bHost=Role==TEXT("host");
    bTeamsOnly=FParse::Param(FCommandLine::Get(),TEXT("TestRoomTeams"));
    if (bTeamsOnly) MenuStage=2;
    FParse::Value(FCommandLine::Get(),TEXT("ShadyportAlphaPort="),Port);
    FParse::Value(FCommandLine::Get(),TEXT("ShadyportAlphaShots="),Folder);
    Since=FPlatformTime::Seconds();
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(&Link,[&Link](float)
    {
        if (!bOver) Tick(Link);
        return !bOver;
    }),.1f);
}

void FShadyportAlphaNet::Tick(UShadyportConnection& Link)
{
    UWorld* World=Link.GetGameInstance()->GetWorld();
    auto* Local=World ? World->GetFirstPlayerController() : nullptr;
    if (!Local || !World->HasBegunPlay()) return;
    if (auto* Gallery=Cast<AShadyportGallery>(Local)) { Menu(*Gallery); return; }
    auto* PC=Cast<AShadyportPlayerController>(Local);
    if (!PC) return;
    if (!ShadyportAlpha::Active(World))
    {
        if (World->GetNetMode()!=NM_Standalone || !PC->GetPawn() || !PC->FieldReady() || !Waited(1.)) return;
        if (MenuStage==2)
        {
            if (bTeamsOnly)
            {
                auto& Block=*World->GetGameState<AShadyportGameState>()->Block;
                if (FVector::Dist2D(PC->GetPawn()->GetActorLocation(),Block.Spawn(0))>10.)
                { Finish(TEXT("solo entry moved")); return; }
                UE_LOG(LogTemp,Display,TEXT("ALPHA_NET solo entry verified"));
                auto& Shop=Block.Shop;
                // Teams only exist inside a room.
                if (Shop.View!=FShadyportBlockShop::EView::CombatKits) { Finish(TEXT("missing kit menu")); return; }
                Shop.Row=bHost ? 2 : 0;
                Shop.Input(*PC,EKeys::Enter);
                if (Shop.View!=FShadyportBlockShop::EView::CarDraw) { Finish(TEXT("kit selection")); return; }
                // This fixture opens a room immediately, before solo practice starts.
                Shop.SetView(*PC,FShadyportBlockShop::EView::Closed);
            }
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::F4,IE_Pressed,1.f));
            if (!PC->bRoomOpen) { Finish(TEXT("room controls unavailable")); return; }
            if (!bHost)
            {
                PC->RoomInput(EKeys::Down);
                PC->RoomAddress=TEXT("999.1");
                PC->RoomInput(EKeys::Enter);
                PC->RoomInput(EKeys::Enter);
                if (PC->RoomStatus.IsEmpty() || PC->RoomRow!=1) { Finish(TEXT("bad address accepted")); return; }
                PC->RoomAddress=FString::Printf(TEXT("127.0.0.1:%d"),Port);
                PC->RoomInput(EKeys::Enter);
            }
            Shot(bHost ? TEXT("page-host.png") : TEXT("page-guest.png"));
            Advance(MenuStage,TEXT("page"));
        }
        else if (MenuStage==3)
        {
            Advance(MenuStage,TEXT("connect"));
            PC->RoomInput(EKeys::Enter);
        }
        else if (MenuStage==5)
        {
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::F4,IE_Pressed,1.f));
            if (!PC->bRoomOpen || PC->RoomAddress!=FString::Printf(TEXT("127.0.0.1:%d"),Port))
            { Finish(TEXT("address lost ")+PC->RoomAddress); return; }
            PC->RoomRow=2;
            Advance(MenuStage,TEXT("reconnect"));
            PC->RoomInput(EKeys::Enter);
        }
        return;
    }
    if (bTeamsOnly)
    {
        if (Waited(90.)) { Finish(TEXT("team replication timeout")); return; }
        if (!PC->FieldReady()) return;
        if (bHost && !Stage)
        {
            UE_LOG(LogTemp,Display,TEXT("ALPHA_NET room port=%d"),World->URL.Port);
            Advance(Stage,TEXT("waiting"));
        }
        const auto* Me=PC->GetPlayerState<AShadyportPlayerState>();
        if (!Me) return;
        static bool CheckingReturn=false,Arrived=false;
        if (!Arrived)
        {
            // Both arrive alone, join a team by its row and must read each other's name before going in.
            auto& Shop=World->GetGameState<AShadyportGameState>()->Block->Shop;
            const int32 Own=bHost ? 1 : 0;
            static bool Joined=false,Listed=false;
            if (Listed)
            {
                if (!Waited(1.)) return;
                Shop.Row=ShadyportCombatKits::ContinueRow;
                Shop.Input(*PC,EKeys::Enter);
                if (Shop.View!=FShadyportBlockShop::EView::CombatKits) { Finish(TEXT("arrival kit missing")); return; }
                Shop.Row=bHost ? 2 : 0;
                Shop.Input(*PC,EKeys::Enter);
                Arrived=true;
                Since=FPlatformTime::Seconds();
                return;
            }
            if (Shop.View!=FShadyportBlockShop::EView::Teams) return;
            if (!Joined)
            {
                if (Me->RoomTeam<ShadyportAlpha::FirstSolo || !ShadyportAlpha::Members(World,ShadyportAlpha::SoloChoice).Contains(Me))
                { Finish(TEXT("arrival is not solo")); return; }
                Shop.Row=Own;
                Shop.Input(*PC,EKeys::Enter);
                if (Shop.View!=FShadyportBlockShop::EView::Teams || Shop.Row!=ShadyportCombatKits::ContinueRow)
                { Finish(TEXT("joining left the team list")); return; }
                Joined=true;
                return;
            }
            const auto Mine=ShadyportAlpha::Members(World,Own),Theirs=ShadyportAlpha::Members(World,1-Own);
            if (Mine.Num()!=1 || Mine[0]!=Me || Theirs.Num()!=1 || Theirs[0]->GetPlayerName().IsEmpty()) return;
            Shot(bHost ? TEXT("team-host.png") : TEXT("team-guest.png"));
            Listed=true;
            Since=FPlatformTime::Seconds();
            return;
        }
        if (CheckingReturn)
        {
            auto& Shop=World->GetGameState<AShadyportGameState>()->Block->Shop;
            if (!bHost && Shop.View==FShadyportBlockShop::EView::Teams)
            {
                if (!PC->bChoosingReturn || !PC->bShowMouseCursor) { Finish(TEXT("return focus")); return; }
                // Same team as the host this time, seen in the list before returning.
                if (Me->RoomTeam!=ShadyportAlpha::FirstTeam+1)
                {
                    if (Shop.Row!=ShadyportCombatKits::ContinueRow || !Waited(.5)) return;
                    Shop.Row=1;
                    Shop.Input(*PC,EKeys::Enter);
                    Since=FPlatformTime::Seconds();
                    return;
                }
                if (ShadyportAlpha::Members(World,1).Num()!=2) return;
                Shop.Row=ShadyportCombatKits::ContinueRow;
                Shop.Input(*PC,EKeys::Enter);
                if (Shop.View!=FShadyportBlockShop::EView::CombatKits) { Finish(TEXT("return kit missing")); return; }
                Shop.Row=1;
                Shop.Input(*PC,EKeys::Enter);
                return;
            }
            if (!bHost && (PC->bChoosingReturn || Shop.Open())) return;
            for (TActorIterator<AShadyportPlayerController> It(World);It;++It)
            {
                if (bHost && *It==PC) continue;
                auto* Body=Cast<AShadyportCharacter>(It->GetPawn());
                if (!Body || Body->Out() || Me->RoomTeam!=ShadyportAlpha::FirstTeam+1 || ShadyportAlpha::Members(World,1).Num()!=2 || !It->FieldOwnsDesign(ShadyportCombatKits::Choices[1].Primary)) return;
                if (!Body->Ride || Body->Ride->Driver!=Body || Body->RideSeat!=0) return;
                if (!bHost && (Shop.DrawCars.IsEmpty() || Body->Ride->FleetIndex()!=Shop.DrawCars[0] || PC->bShowMouseCursor)) return;
                Advance(Stage,TEXT("death-team-kit-car"));
                Finish();
                return;
            }
            return;
        }
        static bool TestingSales=false;
        if (TestingSales)
        {
            static int32 Completed=0;
            if (VaultTouched() || (bHost && PC->PracticeCredits)) { Finish(TEXT("sale isolation")); return; }
            if (!bHost)
            {
                static int32 Opened=-1,Seen=-1;
                if (Opened!=Completed)
                {
                    for (TActorIterator<AShadyportFieldCache> Box(World);Box;++Box)
                    {
                        if (Box->Title!=FString::Printf(TEXT("Sale test %d"),Completed)) continue;
                        const auto* Pawn=Cast<AShadyportCharacter>(PC->GetPawn());
                        if (!Pawn || !Box->CanReach(*Pawn)) return;
                        PC->ServerFieldAccess(++PC->FieldRequest,uint8(ShadyportFieldInventoryUI::EMode::Loot),*Box);
                        Opened=Completed;
                        UE_LOG(LogTemp,Display,TEXT("ALPHA_NET guest opening bag %d"),Completed);
                        break;
                    }
                    return;
                }
                static double Retry=0;
                if (PC->FieldExternal.Num() && !PC->FieldLootValue() && World->GetTimeSeconds()>Retry)
                {
                    PC->ServerFieldMove(PC->FieldRequest,PC->FieldExternal[0].Id,uint8(ShadyportFieldInventoryUI::EZone::Pack),INDEX_NONE);
                    Retry=World->GetTimeSeconds()+.4;
                }
                if (PC->SaleStart>=0 && PC->FieldLootValue()==950 && Seen!=Completed)
                {
                    Seen=Completed;
                    Shot(*FString::Printf(TEXT("sale-%d.png"),Completed+1));
                }
                if (PC->PracticeCredits==(Completed+1)*950 && !PC->FieldLootValue() && PC->SaleStart<0)
                {
                    UE_LOG(LogTemp,Display,TEXT("ALPHA_NET OK guest sale %d credits=%d"),Completed+1,PC->PracticeCredits);
                    ++Completed;
                    if (Completed==3) Finish();
                }
                return;
            }
            for (TActorIterator<AShadyportPlayerController> It(World);It;++It)
            {
                if (*It==PC) continue;
                auto* Body=Cast<AShadyportCharacter>(It->GetPawn());
                if (!Body) return;
                static bool Started=false,Cancelled=false;
                static double Next=0;
                const double Now=World->GetTimeSeconds();
                if (Now<Next) return;
                if (Completed==3) { Finish(); return; }
                const FVector Centre=FShadyportBlock::Origin+ShadyportAlpha::SalePoints[Completed]+FVector(0,0,100);
                if (!Started)
                {
                    if (Cancelled && !Completed && (It->SaleStart>=0 || It->PracticeCredits || It->FieldLootValue()!=950))
                    { Finish(TEXT("sale cancellation")); return; }
                    static int32 Placed=-1;
                    if (Placed!=Completed)
                    {
                        auto* Mode=World->GetAuthGameMode<AShadyportGameMode>();
                        const FVector Approach=Centre-FVector(340,0,0);
                        if (!Body->TeleportTo(Approach,FRotator::ZeroRotator)) { Finish(TEXT("blocked sale approach")); return; }
                        TArray<FShadyportFieldItem> Stock;
                        if (!ShadyportFieldGrid::AddUnits(Stock,ShadyportFieldGrid::Watch,1,false,[Mode]{return Mode->AllocateFieldItem();}))
                        { Finish(TEXT("no space for watch")); return; }
                        AShadyportFieldCache::Create(*World,AShadyportFieldCache::Person,Approach+FVector(90,0,-96),
                            FString::Printf(TEXT("Sale test %d"),Completed),MoveTemp(Stock));
                        Placed=Completed;
                        return;
                    }
                    if (It->FieldLootValue()!=950) return;
                    if (It->FieldAuthorityMode) It->ServerFieldAccess(It->FieldAuthorityRequest,0,nullptr);
                    if (!Body->TeleportTo(Centre,FRotator::ZeroRotator))
                    { Finish(TEXT("sale setup")); return; }
                    Started=true;
                    Next=Now+.6;
                    return;
                }
                if (!Cancelled && It->SaleStart>=0)
                {
                    Body->TeleportTo(Centre+FVector(0,-340,0),FRotator::ZeroRotator);
                    Cancelled=true;
                    Started=false;
                    Next=Now+2.3;
                    return;
                }
                if (It->PracticeCredits!=(Completed+1)*950) return;
                if (!Cancelled || !It->FieldOwnsDesign(ShadyportCombatKits::Choices[0].Primary) ||
                    It->FieldLootValue() || It->SaleStart>=0 || FVector::Dist2D(Centre,Body->GetActorLocation())>150)
                { Finish(TEXT("incorrect sale")); return; }
                UE_LOG(LogTemp,Display,TEXT("ALPHA_NET OK server sale %d credits=%d"),Completed+1,It->PracticeCredits);
                ++Completed;
                Started=false;
                Next=Now+1.5;
                return;
            }
            return;
        }
        const auto* Own=PC->GetPlayerState<AShadyportPlayerState>();
        if (!Own) return;
        for (const auto& Entry:World->GetGameState<AShadyportGameState>()->PlayerArray)
        {
            const auto* Other=Cast<AShadyportPlayerState>(Entry.Get());
            if (!Other || Other==Own || Other->IsABot() || Other->IsInactive()) continue;
            const auto Kit=ShadyportCombatKits::Choices[bHost ? 2 : 0];
            auto& Shop=World->GetGameState<AShadyportGameState>()->Block->Shop;
            if (PC->bChoosingReturn || Shop.Open()) return;
            if (bHost)
                for (TActorIterator<AShadyportPlayerController> It(World);It;++It) if (It->bArrivalChoice) return;
            if (Own->bEast!=bHost || Other->bEast==bHost || Own->Profile==Other->Profile ||
                !PC->FieldOwnsDesign(Kit.Primary) || !PC->FieldOwnsDesign(Kit.Sidearm) ||
                PC->FieldReserve(Kit.Primary)!=ShadyportCombatKits::Reserve(Kit.Primary)) return;
            for (const auto Type:Caldera::Active)
                if (ShadyportFieldGrid::Units(PC->SeizablePack(),uint8(ShadyportFieldGrid::UtilityBase+Type))!=5) return;
            static bool DrawVerified=false,GuestSeated=false,ClearedDraw=false;
            if (!DrawVerified)
            {
                auto* MePawn=Cast<AShadyportCharacter>(PC->GetPawn());
                if (!MePawn || !MePawn->Ride || MePawn->Ride->Driver!=MePawn || MePawn->RideSeat!=0 ||
                    Shop.DrawCars.IsEmpty() || MePawn->Ride->FleetIndex()!=Shop.DrawCars[0] || PC->bShowMouseCursor) return;
                DrawVerified=true;
                UE_LOG(LogTemp,Display,TEXT("ALPHA_NET OK room car draw role=%s model=%d"),bHost ? TEXT("host") : TEXT("guest"),Shop.DrawCars[0]);
                if (!bHost) MePawn->ServerUseVehicle(nullptr,FRotator::ZeroRotator);
            }
            if (!ClearedDraw)
            {
                auto* MePawn=Cast<AShadyportCharacter>(PC->GetPawn());
                if (bHost)
                {
                    auto* GuestPawn=Cast<AShadyportCharacter>(Other->GetPawn());
                    if (!MePawn || !GuestPawn) return;
                    if (!GuestSeated)
                    {
                        if (!GuestPawn->Ride || GuestPawn->Ride->Driver!=GuestPawn) return;
                        GuestSeated=true;
                        return;
                    }
                    if (GuestPawn->Ride) return;
                    auto* Mode=World->GetAuthGameMode<AShadyportGameMode>();
                    Mode->ResetRunner(MePawn,true);
                    Mode->ResetRunner(GuestPawn,true);
                    Shop.ClearFleet();
                    ClearedDraw=true;
                }
                else
                {
                    if (!MePawn || MePawn->Ride) return;
                    ClearedDraw=true;
                }
            }
            if (FParse::Param(FCommandLine::Get(),TEXT("TestRoomCars")))
            {
                static bool Requested=false;
                if (!Requested)
                {
                    if (!PC->GetPawn()) return;
                    auto& Panel=PC->AdminMenu();
                    Panel.SetOpen(*PC,true);
                    Panel.Tab=FShadyportAdminMenu::Vehicles;
                    Panel.Filter();
                    PC->ServerTestZoneCar(-1);
                    Panel.Row=bHost ? 3 : 4;
                    Panel.Input(*PC,EKeys::Enter);
                    Panel.SetOpen(*PC,false);
                    Requested=true;
                    return;
                }
                int32 Found=0,Spots=0;
                for (TActorIterator<AShadyportCar> It(World);It;++It)
                {
                    const FVector P=It->GetActorLocation()-FShadyportBlock::Origin;
                    if (FMath::Abs(P.X+2300)>100 || FMath::Abs(P.Y)>1450) continue;
                    const int32 Slot=FMath::RoundToInt((P.Y+1320)/660.);
                    if (Spots & (1<<Slot)) { Finish(TEXT("duplicate car spot")); return; }
                    Spots|=1<<Slot;
                    if (It->FleetIndex()==AShadyportCar::GarageCars[3]) Found|=1;
                    if (It->FleetIndex()==AShadyportCar::GarageCars[4]) Found|=2;
                }
                if (Found!=3) return;
                if (Spots!=6) { Finish(TEXT("unexpected delivery spots")); return; }
                UE_LOG(LogTemp,Display,TEXT("ALPHA_NET OK two catalogue models in distinct spots"));
            }
            if (bHost)
            {
                auto* HostPawn=Cast<AShadyportCharacter>(PC->GetPawn());
                auto* GuestPawn=Cast<AShadyportCharacter>(Other->GetPawn());
                if (!HostPawn || !GuestPawn) return;
                const auto InRing=[](const AShadyportCharacter& Runner,bool East)
                {
                    return FVector::Dist2D(Runner.GetActorLocation(),ShadyportAlpha::EntryCentre(East))<=ShadyportAlpha::EntryRadius;
                };
                if (!InRing(*HostPawn,true) || !InRing(*GuestPawn,false))
                { Finish(TEXT("incorrect initial team entry")); return; }
                auto* Mode=World->GetAuthGameMode<AShadyportGameMode>();
                const FVector Occupied=GuestPawn->GetActorLocation();
                GuestPawn->SetActorLocation(HostPawn->GetActorLocation()+FVector(0,160,0));
                HostPawn->SetActorLocation(Occupied);
                Mode->ResetRunner(GuestPawn,true);
                const double Gap=FVector::Dist2D(HostPawn->GetActorLocation(),GuestPawn->GetActorLocation());
                if (!InRing(*GuestPawn,false) || Gap<120.)
                { Finish(TEXT("blocked west respawn")); return; }
                Mode->ResetRunner(HostPawn,true);
                if (!InRing(*HostPawn,true)) { Finish(TEXT("incorrect east respawn")); return; }
                UE_LOG(LogTemp,Display,TEXT("ALPHA_NET team entries and returns verified occupied gap=%.0f"),Gap);
            }
            Advance(Stage,TEXT("replicated-teams-and-kit"));
            if (FParse::Param(FCommandLine::Get(),TEXT("TestRoomSales"))) { TestingSales=true; return; }
            CheckingReturn=true;
            if (bHost) World->GetAuthGameMode<AShadyportGameMode>()->Eliminate(Cast<AShadyportCharacter>(Other->GetPawn()));
            return;
        }
        return;
    }
    if (bHost)
    {
        if (World->GetNetMode()!=NM_ListenServer) Finish(TEXT("the room did not open"));
        else Host(*World);
    }
    else if (auto* Runner=Cast<AShadyportCharacter>(PC->GetPawn())) Guest(*PC,*Runner);
}

void FShadyportAlphaNet::Menu(AShadyportGallery& Gallery)
{
    if (Gallery.IsMenuLoading()) { Gallery.Action(EKeys::Enter); Since=FPlatformTime::Seconds(); return; }
    if (!Waited(1.)) return;
    switch (MenuStage)
    {
    case 0:
        Gallery.MenuRow=ShadyportMenu::Map;
        Gallery.Action(EKeys::Enter);
        Gallery.Action(EKeys::Four);
        if (!Gallery.bMap || Gallery.WorldMap.Focus!=ShadyportWorldMap::TestZone) { Finish(TEXT("map destination")); return; }
        if (bHost) Shot(TEXT("menu.png"));
        Advance(MenuStage,TEXT("menu"));
        break;
    case 1:
        Advance(MenuStage,TEXT("enter-testzone"));
        if (!Gallery.WorldMap.There()) Gallery.Action(EKeys::Enter);
        Gallery.Action(EKeys::Enter);
        break;
    case 4:
        if (bHost || Visits!=1) { if (Waited(40.)) Finish(TEXT("travel failed: ")+Gallery.Status); return; }
        if (Gallery.MenuRow!=ShadyportMenu::Map) { Finish(TEXT("wrong return row")); return; }
        Advance(MenuStage,TEXT("back-in-menu"));
        Gallery.Action(EKeys::Enter);
        Gallery.Action(EKeys::Four);
        // The first one skips the camera move.
        Gallery.Action(EKeys::Enter);
        Gallery.Action(EKeys::Enter);
        break;
    case 6:
        if (Visits<2) { if (Waited(40.)) Finish(TEXT("rejoin failed")); return; }
        if (Gallery.MenuRow!=ShadyportMenu::Map) { Finish(TEXT("host loss selected wrong destination")); return; }
        if (VaultTouched()) { Finish(TEXT("vault written")); return; }
        Finish();
        break;
    }
}

FString FShadyportAlphaNet::Fault(const AShadyportPlayerController& PC,const AShadyportCharacter& Runner,int32 Plates)
{
    TMap<int32,int32> Count,Stacks;
    int32 Weapons=0;
    for (const auto* Items : {&PC.FieldPack,&PC.FieldEquipment,&PC.FieldPouch})
        for (const auto& Item : *Items)
            if (ShadyportFieldGrid::IsWeapon(Item.Kind)) ++Weapons;
            else
            {
                Count.FindOrAdd(Item.Kind)+=Item.Count;
                ++Stacks.FindOrAdd(Item.Kind);
            }
    // Every supply of the kit fits in one stack; the rifle and the pistol come at the top rarity.
    for (const int32 Kind : {int32(ShadyportTrade::Plate),int32(ShadyportTrade::MedicKit),
        int32(ShadyportTrade::Syringe),int32(ShadyportTrade::Cocaine),int32(ShadyportTrade::RepairKit)})
        if (Stacks.FindRef(Kind)!=1) return FString::Printf(TEXT("supply %d in %d stacks"),Kind,Stacks.FindRef(Kind));
    for (const auto& Item : PC.FieldEquipment)
        if (ShadyportFieldGrid::IsWeapon(Item.Kind) && Item.Rarity!=ShadyportFieldGrid::Legendary)
            return FString::Printf(TEXT("weapon %d rarity %d"),Item.Kind,Item.Rarity);
    int32 Keys=0;
    for (const int32 Key : PC.FieldShortcuts) Keys+=Key!=0;
    if (Weapons==2 && PC.FieldOwnsDesign(4) && PC.FieldOwnsDesign(1) && Count.FindRef(ShadyportTrade::Plate)==Plates && Keys==4 && PC.FieldShortcuts.Num()==6 &&
        Count.FindRef(ShadyportTrade::MedicKit)==ShadyportAlpha::Kits &&
        Count.FindRef(ShadyportTrade::Syringe)==ShadyportAlpha::Syringes && Count.FindRef(ShadyportTrade::Cocaine)==ShadyportAlpha::Cocaines &&
        Count.FindRef(ShadyportTrade::RepairKit)==ShadyportAlpha::RepairKits && Count.FindRef(ShadyportTrade::Lookout)==1 && Runner.PlateVest==ShadyportTrade::Lookout && PC.FieldOwnsDesign(Runner.DesignIndex())) return {};
    return FString::Printf(TEXT("kit weapons=%d plates=%d kits=%d syringes=%d cocaine=%d repair=%d vest=%d keys=%d"),Weapons,
        Count.FindRef(ShadyportTrade::Plate),Count.FindRef(ShadyportTrade::MedicKit),Count.FindRef(ShadyportTrade::Syringe),Count.FindRef(ShadyportTrade::Cocaine),Count.FindRef(ShadyportTrade::RepairKit),Runner.PlateVest,Keys);
}

void FShadyportAlphaNet::Host(UWorld& World)
{
    auto* PC=CastChecked<AShadyportPlayerController>(World.GetFirstPlayerController());
    auto* Own=Cast<AShadyportCharacter>(PC->GetPawn());
    AShadyportPlayerController* Remote=nullptr;
    for (TActorIterator<AShadyportPlayerController> It(&World);It;++It) if (*It!=PC) Remote=*It;
    auto* Rival=Remote ? Cast<AShadyportCharacter>(Remote->GetPawn()) : nullptr;
    auto& TestZone=*World.GetGameState<AShadyportGameState>()->Block;
    static FVector HostPracticeStart,GuestPracticeStart;
    static TWeakObjectPtr<AShadyportCar> HostCar;
    if (!Own) return;
    if (Waited(100.)) { Finish(TEXT("timeout")); return; }
    const auto Duel=[&]()->FString
    {
        if (const FString Error=Fault(*PC,*Own,ShadyportAlpha::Plates); !Error.IsEmpty()) return TEXT("host ")+Error;
        if (const FString Error=Fault(*Remote,*Rival,ShadyportAlpha::Plates); !Error.IsEmpty()) return TEXT("guest ")+Error;
        if (Own->East()==Rival->East()) return TEXT("same side");
        if (Rival->HP!=100 || Rival->Armor!=100) return TEXT("guest protection");
        const double Gap=FVector::Dist2D(Own->GetActorLocation(),Rival->GetActorLocation());
        if (Gap<120) return FString::Printf(TEXT("entries overlap %.0f"),Gap);
        for (const auto* Runner : {Own,Rival})
            if (const double Away=FVector::Dist2D(Runner->GetActorLocation(),ShadyportAlpha::EntryCentre(Runner->East())); Away>ShadyportAlpha::EntryRadius)
                return FString::Printf(TEXT("entry outside the circle %.0f"),Away);
        UE_LOG(LogTemp,Display,TEXT("ALPHA_NET entries gap=%.0f"),Gap);
        return {};
    };
    const auto Hit=[](AShadyportCharacter& From,AShadyportCharacter& To)
    {
        const FVector Contact=To.GetActorLocation();
        From.HitRunner(&To,MakeArrayView(&Contact,1),0);
    };
    switch (Stage)
    {
    case 0:
        if (!Waited(5.)) return;
        if (!PC->FieldReady()) { Finish(TEXT("host without kit")); return; }
        if (Own->ShieldUntil<ShadyportAlpha::EntryProtection) { Finish(FString::Printf(TEXT("host protection until %.1f"),Own->ShieldUntil)); return; }
        if (World.GetGameState<AShadyportGameState>()->BotCount!=FShadyportBlock::LabLast-FShadyportBlock::LabFirst+1 ||
            !TestZone.RigBots[0].IsValid() || !TestZone.RigBots[1].IsValid())
        {
            if (Waited(30.)) Finish(TEXT("missing practice bots before guest entry"));
            return;
        }
        if (!PC->AdminMode()) { Finish(TEXT("host without admin")); return; }
        Shot(TEXT("room-waiting.png"));
        UE_LOG(LogTemp,Display,TEXT("ALPHA_NET room port=%d"),World.URL.Port);
        Advance(Stage,TEXT("waiting"));
        break;
    case 1:
    {
        if (!Rival || !Remote->FieldReady() || !Rival->OnFootNow()) return;
        // Every tester gets the admin inventory and flight, also on the server's copy of the guest.
        if (!Remote->AdminMode()) { Finish(TEXT("guest without admin")); return; }
        // Give the guest time to see its full kit before the first hit.
        static double Arrived=0,Controlled=0;
        if (!Arrived)
        {
            Arrived=Rival->Clock();
            if (Rival->ShieldUntil<=Arrived) { Finish(TEXT("arrival without protection")); return; }
            Hit(*Own,*Rival);
            if (Rival->Armor!=100 || Rival->HP!=100) { Finish(TEXT("protection let damage through")); return; }
        }
        // A guest can take longer to load than the protection lasts, so both count from the moment it takes control.
        if (!Controlled)
        {
            if (Remote->AcknowledgedPawn!=Rival) return;
            Controlled=Rival->Clock();
            if (const double Left=Rival->ShieldUntil-Controlled; Left<ShadyportAlpha::EntryProtection-1.)
            { Finish(FString::Printf(TEXT("arrival protection %.1f"),Left)); return; }
            UE_LOG(LogTemp,Display,TEXT("ALPHA_NET entries loading=%.1f"),Controlled-Arrived);
        }
        if (Rival->Clock()<Controlled+ShadyportAlpha::EntryProtection+1.) return;
        if (const FString Error=Duel(); !Error.IsEmpty()) { Finish(Error); return; }
        Hit(*Rival,*Own);
        if (Own->Armor>=100) { Finish(TEXT("guest cannot hurt the host")); return; }
        for (int32 I=0;I<30 && Rival->Armor>50;++I) Hit(*Own,*Rival);
        if (Rival->Armor>=100 || Rival->Out()) { Finish(TEXT("host cannot hurt the guest")); return; }
        Advance(Stage,TEXT("damage-both-ways"));
        break;
    }
    case 2:
    {
        // The guest needs a moment to see the spent plate before the knockout.
        static double Spent=0;
        if (!Rival || ShadyportTrade::Amount(Remote->Wallet.Carry,ShadyportTrade::Plate)==ShadyportAlpha::Plates) return;
        if (!Spent) Spent=Rival->Clock();
        if (Rival->Clock()<Spent+2.) return;
        if (const FString Error=Fault(*Remote,*Rival,ShadyportAlpha::Plates-1); !Error.IsEmpty()) { Finish(Error); return; }
        for (int32 I=0;I<60 && !Rival->Out();++I) Hit(*Own,*Rival);
        if (!Rival->Out() || Own->KOs!=1) { Finish(TEXT("no knockout")); return; }
        Advance(Stage,TEXT("plate-and-knockout"));
        break;
    }
    case 3:
        if (!Rival || Rival->Out()) return;
        if (const double Left=Rival->ShieldUntil-Rival->Clock(); Left<ShadyportAlpha::EntryProtection-2.)
        { Finish(FString::Printf(TEXT("return protection %.1f"),Left)); return; }
        Own->Armor=100;
        if (const FString Error=Duel(); !Error.IsEmpty()) { Finish(Error); return; }
        Remote->ClientStatement(Remote->Wallet.Encode(),-2,0);
        Advance(Stage,TEXT("return-with-kit"));
        break;
    case 4:
    {
        // The guest fires before leaving: the host must see its empty case.
        static bool bCase=false;
        if (Rival) bCase|=ShadyportCasings::Count(*Rival)>0;
        if (Remote) break;
        if (!bCase) { Finish(TEXT("guest case not seen")); return; }
        Advance(Stage,TEXT("guest-left"));
        break;
    }
    case 5:
        if (!Rival || !Remote->FieldReady()) return;
        if (const FString Error=Duel(); !Error.IsEmpty()) { Finish(Error); return; }
        HostPracticeStart=Own->GetActorLocation();
        GuestPracticeStart=Rival->GetActorLocation();
        PC->ServerTestZoneCar(7);
        for (const auto& Entry:TestZone.Shop.Deliveries)
            if (Entry.Value.Get()==PC) HostCar=Entry.Key;
        if (!HostCar.IsValid()) { Finish(TEXT("missing host delivery")); return; }
        Advance(Stage,TEXT("guest-rejoined"));
        break;
    case 6:
    {
        if (!Rival || FVector::Dist2D(Rival->GetActorLocation(),FShadyportBlock::TargetAccess)>180) return;
        if (World.GetGameState<AShadyportGameState>()->BotCount!=FShadyportBlock::LabLast-FShadyportBlock::LabFirst+1 ||
            !TestZone.RigBots[0].IsValid() || !TestZone.RigBots[1].IsValid() ||
            !TestZone.RigCars[0].IsValid() || !TestZone.RigCars[1].IsValid())
        { Finish(TEXT("incomplete practice targets or rig")); return; }
        if (FVector::Dist2D(Own->GetActorLocation(),HostPracticeStart)>20) { Finish(TEXT("guest shortcut moved the host")); return; }
        bool GuestCar=false;
        for (const auto& Entry:TestZone.Shop.Deliveries)
            GuestCar|=Entry.Key.IsValid() && Entry.Value.Get()==Remote;
        if (!GuestCar) { Finish(TEXT("missing guest delivery")); return; }
        Advance(Stage,TEXT("guest-at-targets"));
        break;
    }
    case 7:
        if (!Rival || FVector::Dist2D(Rival->GetActorLocation(),GuestPracticeStart)>1600) return;
        if (!HostCar.IsValid() || FVector::Dist2D(Own->GetActorLocation(),HostPracticeStart)>20)
        { Finish(TEXT("guest practice reset affected the host")); return; }
        for (const auto& Entry:TestZone.Shop.Deliveries)
            if (Entry.Value.Get()==Remote) { Finish(TEXT("guest car was not cleared")); return; }
        if (const FString Error=Fault(*Remote,*Rival,ShadyportAlpha::Plates); !Error.IsEmpty()) { Finish(Error); return; }
        Advance(Stage,TEXT("practice-isolated"));
        break;
    default:
        if (!Waited(6.)) return;
        if (VaultTouched()) { Finish(TEXT("vault written")); return; }
        Finish();
        // The guest must return to the TestZone row when the host closes the game.
        FPlatformMisc::RequestExit(false);
    }
}

void FShadyportAlphaNet::Guest(AShadyportPlayerController& PC,AShadyportCharacter& Runner)
{
    if (Waited(100.)) { Finish(TEXT("timeout")); return; }
    if (!PC.FieldReady()) return;
    if (PC.bHasBase || !PC.LastSavedBase.IsEmpty()) { Finish(TEXT("vault opened")); return; }
    switch (Stage)
    {
    case 0:
        // The pawn replicates before the client takes possession, and possession puts it back to walking.
        if (!Waited(2.) || Runner.Armor!=100 || PC.AcknowledgedPawn!=&Runner) return;
        if (const FString Error=Fault(PC,Runner,ShadyportAlpha::Plates); !Error.IsEmpty()) { Finish(Error); return; }
        if (!Visits)
        {
            // The admin of a tester: a car from the TestZone desk, an object from the inventory and flight, all through the server.
            static double Asked=0;
            const FVector Bay=FShadyportBlock::Origin+FVector(-2300,-1320+660*2,73);
            int32 Cars=0,Props=0;
            for (TActorIterator<AShadyportCar> It(PC.GetWorld());It;++It) Cars+=FVector::Dist2D(It->GetActorLocation(),Bay)<400;
            for (TActorIterator<AShadyportAdminProp> It(PC.GetWorld());It;++It) ++Props;
            if (!Asked)
            {
                if (!PC.AdminMode()) { Finish(TEXT("guest without admin")); return; }
                Asked=Runner.Clock();
                PC.ServerTestZoneCar(7);
                PC.ServerAdminItem(FShadyportAdminMenu::AssetMesh,0,TEXT("/Game/Shadyport/Equipment/SM_Jack.SM_Jack"),TEXT("Repair kit"),false);
                if (!PC.ToggleAdminFlight(Runner)) { Finish(TEXT("flight did not start")); return; }
                return;
            }
            // The flight must hold from the first moment, not only when the car and the object arrive.
            if (!Runner.GetCharacterMovement()->IsFlying()) { Finish(TEXT("server corrected the flight")); return; }
            if (Runner.Clock()<Asked+1. || ((!Cars || !Props) && Runner.Clock()<Asked+6.)) return;
            if (!Cars || !Props) { Finish(FString::Printf(TEXT("admin requests cars=%d props=%d"),Cars,Props)); return; }
            PC.ToggleAdminFlight(Runner);
            UE_LOG(LogTemp,Display,TEXT("ALPHA_NET admin cars=%d props=%d flight=1"),Cars,Props);
        }
        ++Visits;
        Shot(TEXT("room-guest.png"));
        Advance(Stage,TEXT("kit"));
        break;
    case 1:
        {
            // The guest wears a pouch and puts the medkits of the kit inside, all through the server, before the knockout.
            using namespace ShadyportFieldGrid;
            static int32 Packed=0;
            const auto IdOf=[&PC](uint8 Kind)
            {
                const auto* Item=PC.FieldPack.FindByPredicate([Kind](const FShadyportFieldItem& Entry){ return Entry.Kind==Kind; });
                return Item ? Item->Id : 0;
            };
            if (!Packed)
            {
                PC.ServerAdminItem(FShadyportAdminMenu::PouchItem,0,FString(),TEXT("Pouch"),false);
                ++Packed;
            }
            else if (Packed==1 && IdOf(PouchBase) && IdOf(ShadyportTrade::MedicKit))
            {
                PC.ServerFieldAccess(0,uint8(ShadyportFieldInventoryUI::EMode::Player),nullptr);
                PC.ServerFieldMove(0,IdOf(PouchBase),uint8(ShadyportFieldInventoryUI::EZone::Equipment),INDEX_NONE);
                PC.ServerFieldMove(0,IdOf(ShadyportTrade::MedicKit),uint8(ShadyportFieldInventoryUI::EZone::Pouch),INDEX_NONE);
                PC.ServerFieldAccess(0,0,nullptr);
                ++Packed;
            }
            if (Packed==2 && PC.FieldPouch.Num()==1 && PC.FieldPouchSpaces()==2)
            {
                UE_LOG(LogTemp,Display,TEXT("ALPHA_NET pouch worn and filled"));
                ++Packed;
            }
            if (Packed<3)
            {
                if (Waited(12.)) Finish(FString::Printf(TEXT("pouch step=%d inside=%d"),Packed,PC.FieldPouch.Num()));
                return;
            }
        }
        if (Runner.Armor>=100 || Runner.Armor<=0 || !Waited(1.)) return;
        if (PC.FieldPack.ContainsByPredicate([](const FShadyportFieldItem& Item){ return Item.Kind==ShadyportTrade::Plate && Item.Count<ShadyportAlpha::Plates; }))
        { Advance(Stage,TEXT("plate-used")); return; }
        if (!PC.Applying)
            if (const auto* Plate=PC.FieldPack.FindByPredicate([](const FShadyportFieldItem& Item){ return Item.Kind==ShadyportTrade::Plate; }))
                PC.ServerFieldUse(Plate->Id);
        break;
    case 2:
        if (Runner.Out()) Advance(Stage,TEXT("out"));
        break;
    case 3:
        if (Runner.Out() || Runner.Armor!=100 || !Waited(1.)) return;
        if (const FString Error=Fault(PC,Runner,ShadyportAlpha::Plates); !Error.IsEmpty()) { if (Waited(8.)) Finish(Error); return; }
        if (PC.FieldPouchSpaces()!=2 || PC.FieldPouch.Num()!=1 || PC.FieldPouch[0].Kind!=ShadyportTrade::MedicKit || PC.FieldPouch[0].Count!=ShadyportAlpha::Kits)
        { Finish(FString::Printf(TEXT("pouch lost after the knockout: spaces=%d inside=%d"),PC.FieldPouchSpaces(),PC.FieldPouch.Num())); return; }
        Advance(Stage,TEXT("returned-with-pouch"));
        break;
    case 4:
        // By now the host has sent a statement with free equipment. The vault must stay closed.
        if (!Waited(2.)) return;
        {
            // A guest fires, reloads from the backpack and buys a stack. The server keeps the count of all three.
            using namespace ShadyportFieldGrid;
            static int32 Step=0;
            static double StepAt=0;
            const uint8 Rounds=AmmoOf(4),Bought=uint8(AmmoBase+SMGAmmo);
            const int32 Spare=Units(PC.FieldPack,Rounds),Extra=Units(PC.FieldPack,Bought);
            if (!StepAt) StepAt=Runner.Clock();
            if (Step<3 && Runner.Clock()>StepAt+8.)
            {
                Finish(FString::Printf(TEXT("reload step=%d loaded=%d spare=%d bought=%d"),Step,Runner.Ammo(),Spare,Extra));
                return;
            }
            if (Step==0)
            {
                if (Runner.Ammo()==30) { if (Spare==120) Runner.ServerViewAttempt(Runner.GetBaseAimRotation(),0,127); return; }
                StepAt=Runner.Clock();
                ++Step;
                return;
            }
            if (Step==1)
            {
                if (Runner.Clock()<StepAt+.5) return;
                Runner.Reload();
                PC.BuyTestZoneAmmo(SMGAmmo);
                ++Step;
                return;
            }
            if (Step==2)
            {
                if (Runner.ReloadUntil>0 || Runner.Ammo()!=30 || Spare>=120 || Extra!=StackLimit(Bought)) return;
                UE_LOG(LogTemp,Display,TEXT("ALPHA_NET reload loaded=%d spare=%d bought=%d"),Runner.Ammo(),Spare,Extra);
                ++Step;
            }
        }
        if (VaultTouched()) { Finish(TEXT("vault written")); return; }
        Advance(Stage,TEXT("vault-closed"));
        // The same path as the Leave key.
        PC.GetWorld()->GetGameState<AShadyportGameState>()->Block->Input(PC,ShadyportKeys::Get(EShadyportAction::Leave));
        break;
    case 5:
        if (!Waited(2.) || Runner.Armor!=100) return;
        if (const FString Error=Fault(PC,Runner,ShadyportAlpha::Plates); !Error.IsEmpty()) { Finish(Error); return; }
        ++Visits;
        PC.ServerTestZoneCar(7);
        PC.ServerTestZonePractice(EShadyportTestZonePractice::Targets);
        Advance(Stage,TEXT("rejoined"));
        break;
    case 6:
        if (!Waited(1.5) || FVector::Dist2D(Runner.GetActorLocation(),FShadyportBlock::TargetAccess)>180) return;
        PC.ServerTestZonePractice(EShadyportTestZonePractice::ClearCars);
        PC.ServerTestZonePractice(EShadyportTestZonePractice::Restart);
        Advance(Stage,TEXT("practice-reset-requested"));
        break;
    default: break;
    }
}
#endif
