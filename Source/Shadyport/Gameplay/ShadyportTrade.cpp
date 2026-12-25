#include "ShadyportTrade.h"
#include "ShadyportInteraction.h"
#include "ShadyportMaps.h"
#include "ShadyportCar.h"
#include "ShadyportVault.h"
#include "ShadyportRoles.h"
#include "Heists/HouseRules.h"
#include "Heists/Missions/HeistMissions.h"
#include "Heists/ShadyportCaseWatch.h"
#include "ShadyportSfx.h"
#include "ShadyportAlpha.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportGameMode.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportPort.h"
#if !UE_BUILD_SHIPPING
#include "../Tests/ShadyportPlateDeadline.h"
#endif
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"

AShadyportConsignment::AShadyportConsignment()
{
    bReplicates=true;
    SetReplicateMovement(true);
    auto* Parcel=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mercadoria"));
    SetRootComponent(Parcel);
    Parcel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Parcel->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    Parcel->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Palette/M_timber.M_timber")));
    Parcel->SetRelativeScale3D(FVector(.43,.36,.25));
    auto* Band=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cinta"));
    Band->SetupAttachment(Parcel);
    Band->SetStaticMesh(Parcel->GetStaticMesh());
    Band->SetRelativeScale3D(FVector(.24,1.02,1.02));
    Band->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Palette/M_bag.M_bag")));
    Band->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    InitialLifeSpan=120;
}

bool AShadyportConsignment::CanTake(const AShadyportCharacter& Runner) const
{
    if (!Runner.OnFootNow() || FVector::DistSquared(Runner.GetActorLocation(),GetActorLocation())>FMath::Square(185.)) return false;
    FCollisionQueryParams Trace(SCENE_QUERY_STAT(TradeParcel),false,&Runner);
    return !GetWorld()->LineTraceTestByChannel(Runner.GetPawnViewLocation(),GetActorLocation(),ECC_Visibility,Trace);
}

AShadyportConsignment* AShadyportConsignment::Nearby(AShadyportCharacter* Runner)
{
    const FShadyportInteractionRay Ray(*Runner);
    double Best=DBL_MAX;
    AShadyportConsignment* Found=nullptr;
    for (TActorIterator<AShadyportConsignment> It(Runner->GetWorld());It;++It)
    {
        const double Score=Ray.Score(It->GetActorLocation(),FVector(21.5,18,12.5),It->GetActorQuat());
        if (Score>=Best || !It->CanTake(*Runner)) continue;
        Found=*It;
        Best=Score;
    }
    return Found;
}

void AShadyportPlayerController::ServerUseLoose_Implementation(int32 Revision,AActor* Target)
{
    auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    auto* GM=GetWorld()->GetAuthGameMode<AShadyportGameMode>();
    if (Runner && GM && IsValid(Target)) GM->Interact(Runner,Revision,false,Target);
}

void AShadyportPlayerController::ClientAskBase_Implementation()
{
    if (ShadyportAlpha::Equips(GetWorld()) || VaultSession || bVaultRejected) return;
    VaultSession=MakeShared<FShadyportVaultSession>();
    if (!VaultSession->Open())
    {
        const bool Busy=!VaultSession->Locked();
        const bool Recovery=VaultSession->NeedsRecovery();
        VaultSession.Reset();
        ServerVaultResult(-1,false);
        CityNotice(Busy ? TEXT("Vault in use or unavailable. Close the other session and rejoin.") :
            Recovery ? TEXT("Unresolved vault transaction. Keep the pending receipt for recovery.") :
            TEXT("Vault unreadable. Purchases and deposits suspended."));
        return;
    }
    LastSavedBase=VaultSession->Journal.Current;
    ServerEnterCity(LastSavedBase);
}

void AShadyportPlayerController::ServerEnterCity_Implementation(const FString& Data)
{
    const auto* GS=GetWorld()->GetGameState<AShadyportGameState>();
    if (!GS || !GS->bCity || GS->Block || !bAskedForBase || bHasBase || bVaultRejected ||
        VaultPicks || !Wallet.Decode(Data)) return;
    auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    if (Runner && Wallet.MissionPicks>0 && ShadyportRoles::CanRob(*Runner))
    {
        // No field inventory or economic actions until the owner confirms the debit.
        VaultPicks=FMath::Min(5,Wallet.MissionPicks);
        auto Debited=Wallet;
        Debited.MissionPicks-=VaultPicks;
        ClientStatement(Debited.Encode(),ShadyportVault::Reserve,VaultPicks);
        return;
    }
    bHasBase=true;
    if (auto* PS=GetPlayerState<AShadyportPlayerState>()) PS->MarketPack=uint8(Wallet.Pack);
    if (Runner) UpdateMarketVest(*Runner,uint8(Wallet.Vest),true);
    ClientStatement(Wallet.Encode(),-1,0);
}

void AShadyportPlayerController::ServerVaultResult_Implementation(int32 Operation,bool Saved)
{
    const auto* GS=GetWorld()->GetGameState<AShadyportGameState>();
    if (!GS || !GS->bCity || GS->Block || !bAskedForBase || bVaultRejected) return;
    if (!Saved)
    {
        bVaultRejected=true;
        bHasBase=false;
        VaultSale=VaultPicks=0;
        SaleStart=-1;
        return;
    }
    if (Operation==ShadyportVault::Quote && VaultSale>0 && bHasBase)
    {
        // TradeStep rechecks the cargo, position and hold before accepting this quote.
        VaultSale=-VaultSale;
        return;
    }
    if (Operation!=ShadyportVault::Reserve || bHasBase || VaultPicks<=0 || VaultPicks>Wallet.MissionPicks) return;
    Wallet.MissionPicks-=VaultPicks;
    bHasBase=true;
    if (auto* PS=GetPlayerState<AShadyportPlayerState>()) PS->MarketPack=uint8(Wallet.Pack);
    if (auto* Runner=Cast<AShadyportCharacter>(GetPawn())) UpdateMarketVest(*Runner,uint8(Wallet.Vest),true);
    ClientStatement(Wallet.Encode(),-1,0);
}

void AShadyportPlayerController::DeliverReservedPicks(AShadyportCharacter& Runner)
{
    if (!HasAuthority() || !bHasBase || bVaultRejected || VaultPicks<=0) return;
    const int32 Count=VaultPicks;
    VaultPicks=0;
    auto* Game=GetWorld()->GetAuthGameMode<AShadyportGameMode>();
    if (!Game || !ShadyportRoles::CanRob(Runner) || !ShadyportFieldGrid::AddUnits(
        FieldPack,BayHeists::PickKind,Count,false,[Game]{return Game->AllocateFieldItem();}))
        Wallet.MissionPicks+=Count;
    ClientStatement(Wallet.Encode(),ShadyportVault::Delivered,0);
}

void AShadyportPlayerController::ClientStatement_Implementation(const FString& Data,int32 Job,int32 Value)
{
    // The free equipment of an Alpha-Tester room or the TestZone never reaches the vault on this computer.
    if (ShadyportAlpha::Equips(GetWorld()) || !VaultSession) return;
    ShadyportCity::FBase NewBase;
    auto& Journal=VaultSession->Journal;
    bool Valid=NewBase.Decode(Data) && NewBase.Encode()==Data;
    if (Job==ShadyportVault::Reserve || Job==ShadyportVault::Quote)
    {
        ShadyportCity::FBase Expected;
        Valid=Valid && Expected.Decode(Journal.Current) && Value>0;
        if (Job==ShadyportVault::Reserve && Valid && Value==FMath::Min(5,Expected.MissionPicks))
            Expected.MissionPicks-=Value;
        else if (Job==ShadyportVault::Quote && Valid && Value<=ShadyportTrade::Limit-Expected.Credits)
            Expected.Credits+=Value;
        else Valid=false;
        Valid=Valid && Expected.Encode()==Data;
    }
    if (Job==-1 && Valid && !Journal.Rejected && Data==Journal.Current)
    {
        Wallet=NewBase;
        bHasBase=true;
        return;
    }
    const bool Saved=Valid && Job!=-1 && Journal.Apply(*VaultSession,Data,Job);
    if (!Saved)
    {
        Journal.Reject();
        ServerVaultResult(Job,false);
        bVaultRejected=true;
        bHasBase=false;
        UE_LOG(LogTemp,Warning,TEXT("SHADYPORT_CITY payout=%d saved=0 credits=%d value=%d"),Job,NewBase.Credits,Value);
        CityNotice(Journal.Conflict && Journal.Pending ? TEXT("Unresolved vault transaction. Keep the pending receipt for recovery.") :
            Journal.Pending ? TEXT("Vault payment pending. Rejoin to retry.") :
            TEXT("Vault changed or inaccessible. Transaction not saved."));
        return;
    }
    LastSavedBase=Journal.Current;
    if (Job==ShadyportVault::Reserve || Job==ShadyportVault::Quote)
    {
        ServerVaultResult(Job,true);
        return;
    }
    if (Job==ShadyportVault::Cancel) return;
    Wallet=NewBase;
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CITY payout=%d saved=%d credits=%d value=%d pack=%d"),
        Job,int32(Saved),Wallet.Credits,Value,Wallet.Pack);
    if (Job==-2 && Value>0) ShadyportSfx::PurchaseCue(this);
    if (Job==-2 && Value==-ShadyportRoles::SalaryPay) CityNotice(FString::Printf(TEXT("Police salary   +%d"),-Value));
    if (Job<0) return;
    if (Job==ShadyportCity::Thief && GetNetMode()!=NM_ListenServer)
    {
        GetGameInstance()->GetSubsystem<UShadyportConnection>()->LastSale=
            FString::Printf(TEXT("Dock sale   +%d credits   ·   Balance updated"),Value);
        UGameplayStatics::OpenLevel(this,TEXT("/Game/Shadyport/Maps/Menu"),true,TEXT("Base"));
        return;
    }
    CityNotice(FString::Printf(TEXT("%s   +%d"),Job==ShadyportCity::Civil ? TEXT("Package delivered") :
        Job==ShadyportCity::Police ? TEXT("Arrest confirmed") : TEXT("Dock sale"),Value));
}

void AShadyportPlayerController::CityReward(uint8 Job,int32 Sale,bool Bank)
{
    using namespace ShadyportCity;
    if (!HasAuthority() || !bHasBase || Job>Civil) return;
    const int32 Value=Job==Thief ? Sale+(Bank ? 1200 : 0) : Job==Police ? 450 : 300;
    if (Value<=0) return;
    if (Bank && Wallet.Hauls<ShadyportTrade::Limit) ++Wallet.Hauls;
    if (Job==Police && Wallet.Arrests<ShadyportTrade::Limit) ++Wallet.Arrests;
    if (Job==Civil && Wallet.Deliveries<ShadyportTrade::Limit) ++Wallet.Deliveries;
    const int32 Paid=FMath::Min(Value,ShadyportTrade::Limit-Wallet.Credits);
    Wallet.Credits+=Paid;
    ClientStatement(Wallet.Encode(),Job,Paid);
}

void AShadyportPlayerController::LoseGoods(AShadyportCharacter* Runner,bool Drop,bool bDeath)
{
    if (!HasAuthority()) return;
    ClearFieldLoot(Runner,Drop,bDeath);
    if (Drop && Goods().Any() && Runner && !Runner->Ride)
    {
        FVector Point=Runner->GetActorLocation();
        FHitResult Floor;
        FCollisionQueryParams Trace(SCENE_QUERY_STAT(TradeFloor),false,Runner);
        if (GetWorld()->LineTraceSingleByChannel(Floor,Point,Point-FVector(0,0,350),ECC_Visibility,Trace))
        {
            Point=Floor.ImpactPoint+FVector(0,0,14);
            if (auto* Box=GetWorld()->SpawnActor<AShadyportConsignment>(Point,FRotator::ZeroRotator))
                Box->Contents=Goods();
        }
    }
    Cloth=Watches=0;
    SaleStart=-1;
    Applying=0;
    RepairTarget.Reset();
}

bool AShadyportGameMode::TradeAction(AShadyportCharacter* Player,bool Drop,AActor* Target)
{
    using namespace ShadyportCity;
    auto* PC=Cast<AShadyportPlayerController>(Player->GetController());
    auto* PS=Player->GetPlayerState<AShadyportPlayerState>();
    if (!PC || !PS || PC->bVaultRejected) return false;
    const FVector Here=Player->GetActorLocation();
    if (Drop)
    {
        if (Holder.Get()==Player || !PC->Goods().Any()) return false;
        PC->LoseGoods(Player,true);
        return true;
    }
    if (!PC->bHasBase) return true;
    if (!Target && ShadyportMaps::AtMarket(GetWorld(),Here))
    {
        PC->ClientMarket();
        return true;
    }
    if (PS->Profile!=Thief) return false;
    if (auto* Box=Cast<AShadyportConsignment>(Target); Box && Box->CanTake(*Player))
    {
        // Simulate the same insertion order as SyncFieldPack, including fragmented rows.
        PC->FieldTick(*Player);
        auto Grid=PC->SeizablePack();
        int32 TemporaryId=MAX_int32;
        const auto Fit=[&](uint8 Kind,int32 Available)
        {
            int32 Taken=0;
            while (Taken<Available && ShadyportFieldGrid::Insert(Grid,{TemporaryId--,Kind,0,true})) ++Taken;
            return Taken;
        };
        const int32 W=Fit(ShadyportFieldGrid::Watch,Box->Contents.Watches);
        const int32 C=Fit(ShadyportFieldGrid::Silk,Box->Contents.Cloth);
        if (!C && !W)
        {
            PC->CityNotice(TEXT("No space for the goods"),true);
            return true;
        }
        PC->Watches+=W;
        PC->Cloth+=C;
        PC->FieldTick(*Player);
        Box->Contents.Watches-=W;
        Box->Contents.Cloth-=C;
        if (!Box->Contents.Any()) Box->Destroy();
        PS->bWanted=true;
        PC->CityNotice(TEXT("Goods picked up   /   Sell at the dock"));
        return true;
    }
    return false;
}

void AShadyportGameMode::TradeStep()
{
    auto* GS=GetGameState<AShadyportGameState>();
    for (TActorIterator<AShadyportPlayerController> It(GetWorld());It;++It)
    {
        // A slow listen host and a remote client can advance at different rates.
        // Expire the fixed report on the same clock that issued it.
        if (GS && GS->bCity && !GS->Block && It->ReportUntil>0 && It->ReportUntil<=GS->GetServerWorldTimeSeconds())
        {
            It->ReportUntil=0;
            It->ForceNetUpdate();
        }
        auto* Runner=Cast<AShadyportCharacter>(It->GetPawn());
        It->Shift.Step(*It,GS,It->GetPlayerState<AShadyportPlayerState>(),Runner);
        if (!Runner) continue;
        if (!It->bAskedForBase)
        {
            It->bAskedForBase=true;
            It->ClientAskBase();
        }
        if (!It->bHasBase || It->bVaultRejected) continue;
#if !UE_BUILD_SHIPPING
        if (ShadyportPlateDeadline::Subject.Get()==Runner &&
            GS && ShadyportPlateDeadline::Ready(**It,GS->GetServerWorldTimeSeconds()))
            ShadyportPlateDeadline::Tick(**It,*Runner,GS->GetServerWorldTimeSeconds());
        else
#endif
            It->TradeTick(Runner);
        It->FieldTick(*Runner);
        if (!It->bHasBase || It->bVaultRejected) continue;
        const FVector Here=Runner->GetActorLocation();
        // Goods alone can be sold at the side desk or in the main extraction strip.
        // The bank case always uses the central delivery lane.
        const bool Desk=ShadyportMaps::AtExchange(GetWorld(),Here);
        const int32 Sale=It->Goods().Value()+It->FieldLootValue();
        const bool AtDock=Sale>0 && Holder.Get()!=Runner && Runner->OnFootNow() &&
            Runner->GetCharacterMovement()->IsMovingOnGround() && (Desk || ShadyportPort::AtQuay(GetWorld(),Here));
        const bool OverLimit=AtDock && Sale>ShadyportTrade::Limit-It->Wallet.Credits;
        if (!AtDock || OverLimit || (It->VaultSale<0 && (Sale!=-It->VaultSale || It->SaleStart<0)))
        {
            if (It->VaultSale<0)
            {
                It->VaultSale=0;
                It->ClientStatement(It->Wallet.Encode(),ShadyportVault::Cancel,0);
            }
            if (OverLimit && It->SaleStart!=-2) It->CityNotice(TEXT("Balance limit reached. You kept the loot."));
            It->SaleStart=OverLimit ? -2 : -1;
            continue;
        }
        if (It->VaultSale>0) continue;
        const double Now=GS->GetServerWorldTimeSeconds();
        if (It->SaleStart<0) It->SaleStart=Now;
        if ((Now-It->SaleStart)*1000<ShadyportRules::CaseState::Hold) continue;
        if (!It->VaultSale)
        {
            auto Offer=It->Wallet;
            Offer.Credits+=Sale;
            It->VaultSale=Sale;
            It->ClientStatement(Offer.Encode(),ShadyportVault::Quote,Sale);
            continue;
        }
        It->VaultSale=0;
        // First Night may issue its own reliable statement inside Sale. It must
        // include the dock credit even if persistence fails before the next RPC.
        It->Wallet.Credits+=Sale;
        if (auto* Missions=It->FindComponentByClass<UHeistMissions>()) Missions->Sale(Sale);
        if (auto* Dossier=UShadyportCaseWatch::Of(*It)) Dossier->Sold(Sale);
        ClearJob(Runner);
        if (GetNetMode()==NM_ListenServer && It->IsLocalController()) ResetRunner(Runner);
        It->ClientStatement(It->Wallet.Encode(),ShadyportCity::Thief,Sale);
    }
}
