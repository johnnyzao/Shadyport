#include "ShadyportTrade.h"
#include "ShadyportSfx.h"
#include "ShadyportAlpha.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportGameMode.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportPort.h"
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

AShadyportConsignment* AShadyportConsignment::Nearby(AShadyportCharacter* Runner)
{
    double Best=FMath::Square(185.);
    AShadyportConsignment* Found=nullptr;
    for (TActorIterator<AShadyportConsignment> It(Runner->GetWorld());It;++It)
    {
        const double Distance=FVector::DistSquared(Runner->GetActorLocation(),It->GetActorLocation());
        if (Distance>=Best || !IsValid(*It)) continue;
        FCollisionQueryParams Trace(SCENE_QUERY_STAT(TradeParcel),false,Runner);
        if (Runner->GetWorld()->LineTraceTestByChannel(Runner->GetPawnViewLocation(),It->GetActorLocation(),
            ECC_Visibility,Trace)) continue;
        Found=*It;
        Best=Distance;
    }
    return Found;
}

void AShadyportPlayerController::ClientAskBase_Implementation()
{
    ShadyportCity::FBase Home;
    if (!Home.Load()) { CityNotice(TEXT("Vault unreadable. Purchases and deposits suspended.")); return; }
    LastSavedBase=Home.Encode();
    ServerEnterCity(LastSavedBase);
}

void AShadyportPlayerController::ServerEnterCity_Implementation(const FString& Data)
{
    const auto* GS=GetWorld()->GetGameState<AShadyportGameState>();
    if (!GS || !GS->bCity || GS->Block || !bAskedForBase || bHasBase || !Wallet.Decode(Data)) return;
    bHasBase=true;
    if (auto* PS=GetPlayerState<AShadyportPlayerState>()) PS->MarketPack=uint8(Wallet.Pack);
    if (auto* Runner=Cast<AShadyportCharacter>(GetPawn())) UpdateMarketVest(*Runner,uint8(Wallet.Vest),true);
    ClientStatement(Wallet.Encode(),-1,0);
}

void AShadyportPlayerController::ClientStatement_Implementation(const FString& Data,int32 Job,int32 Value)
{
    // The free equipment of an Alpha-Tester room or the test zone never reaches the vault on this computer.
    if (ShadyportAlpha::Equips(GetWorld())) return;
    ShadyportCity::FBase NewBase;
    if (!NewBase.Decode(Data)) return;
    Wallet=NewBase;
    bHasBase=true;
    if (Job==-1) return;
    ShadyportCity::FBase Disk;
    // Refuse to overwrite another active window's profile or a damaged save.
    const bool Saved=Disk.Load() && Disk.Encode()==LastSavedBase && Wallet.Save();
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CITY payout=%d saved=%d credits=%d value=%d pack=%d"),
        Job,int32(Saved),Wallet.Credits,Value,Wallet.Pack);
    if (!Saved) { CityNotice(TEXT("Vault changed or inaccessible. Transaction not saved.")); return; }
    LastSavedBase=Data;
    if (Job==-2 && Value>0) ShadyportSfx::PurchaseCue(this);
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

void AShadyportPlayerController::LoseGoods(AShadyportCharacter* Runner,bool Drop)
{
    if (!HasAuthority()) return;
    ClearFieldLoot(Runner,Drop);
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
    Applying=Meals=0;
    RepairTarget.Reset();
}

bool AShadyportGameMode::TradeAction(AShadyportCharacter* Player,bool Drop)
{
    using namespace ShadyportCity;
    auto* PC=Cast<AShadyportPlayerController>(Player->GetController());
    auto* PS=Player->GetPlayerState<AShadyportPlayerState>();
    if (!PC || !PS) return false;
    const FVector Here=Player->GetActorLocation();
    const double Now=GetWorld()->GetTimeSeconds();
    if (Drop)
    {
        if (Holder.Get()==Player || !PC->Goods().Any()) return false;
        PC->LoseGoods(Player,true);
        PC->CityNotice(TEXT("Goods dropped"));
        return true;
    }
    if (!PC->bHasBase) return true;
    if (AtCounter(Here,Market))
    {
        PC->ClientMarket();
        return true;
    }
    if (PS->Profile!=Thief) return false;
    const int32 Free=PC->Wallet.Capacity()-PC->Wallet.Used()-PC->Goods().Load();
    if (auto* Box=AShadyportConsignment::Nearby(Player))
    {
        if (Free<1 || (!Box->Contents.Cloth && Free<2))
        {
            PC->CityNotice(TEXT("No space for the goods"));
            return true;
        }
        const int32 W=FMath::Min(Free/2,Box->Contents.Watches);
        const int32 C=FMath::Min(Free-2*W,Box->Contents.Cloth);
        PC->Watches+=W;
        PC->Cloth+=C;
        Box->Contents.Watches-=W;
        Box->Contents.Cloth-=C;
        if (!Box->Contents.Any()) Box->Destroy();
        PS->bWanted=true;
        PC->CityNotice(TEXT("Goods picked up   /   Sell at the dock"));
        return true;
    }
    for (int32 I=0;I<2;++I)
    {
        if (!AtCounter(Here,Raids[I])) continue;
        if (Now<RefillAt[I]) PC->CityNotice(FString::Printf(TEXT("Shop empty   /   Reopens in %d s"),FMath::CeilToInt32(RefillAt[I]-Now)));
        else if (Free<1+I) PC->CityNotice(I ? TEXT("You need two free slots") : TEXT("You need one free slot"));
        else
        {
            ++(I ? PC->Watches : PC->Cloth);
            PS->bWanted=true;
            RefillAt[I]=Now+60.;
            PC->CityNotice(I ? TEXT("Watch   /   Worth 950 at the dock") : TEXT("Silk   /   Worth 450 at the dock"));
        }
        return true;
    }
    return false;
}

void AShadyportGameMode::TradeStep()
{
    auto* GS=GetGameState<AShadyportGameState>();
    for (TActorIterator<AShadyportPlayerController> It(GetWorld());It;++It)
    {
        auto* Runner=Cast<AShadyportCharacter>(It->GetPawn());
        if (!Runner) continue;
        if (!It->bAskedForBase)
        {
            It->bAskedForBase=true;
            It->ClientAskBase();
        }
        if (!It->bHasBase) continue;
        It->TradeTick(Runner);
        It->FieldTick(*Runner);
        const FVector Here=Runner->GetActorLocation();
        // Goods alone can be sold at the side desk or in the main extraction strip.
        // The bank case always uses the central delivery lane.
        const bool Desk=FVector::DistSquared(Here,ShadyportCity::Exchange)<FMath::Square(135.);
        if (It->Goods().Value()+It->FieldLootValue()<=0 || Holder.Get()==Runner || !Runner->OnFootNow() ||
            !Runner->GetCharacterMovement()->IsMovingOnGround() || (!Desk && !ShadyportPort::AtQuay(Here)))
        {
            It->SaleStart=-1;
            continue;
        }
        const double Now=GS->GetServerWorldTimeSeconds();
        if (It->SaleStart<0) It->SaleStart=Now;
        if ((Now-It->SaleStart)*1000<ShadyportRules::CaseState::Hold) continue;
        const int32 Sale=It->Goods().Value()+It->FieldLootValue();
        ClearJob(Runner);
        It->SellFieldPouch();
        if (GetNetMode()==NM_ListenServer && It->IsLocalController()) ResetRunner(Runner);
        It->CityReward(ShadyportCity::Thief,Sale);
    }
}
