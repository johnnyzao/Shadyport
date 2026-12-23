#include "ShadyportCity.h"
#include "ShadyportMaps.h"
#include "Heists/ShadyportHouse.h"
#include "Heists/Missions/HeistMissions.h"
#include "Heists/ShadyportCaseWatch.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportGameMode.h"
#include "ShadyportCharacter.h"
#include "ShadyportCaldera.h"
#include "ShadyportBlock.h"
#include "ShadyportConnection.h"
#include "ShadyportPort.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

void AShadyportPlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AShadyportPlayerController,bParcel);
    DOREPLIFETIME(AShadyportPlayerController,Cloth);
    DOREPLIFETIME(AShadyportPlayerController,Watches);
    DOREPLIFETIME(AShadyportPlayerController,SaleStart);
    DOREPLIFETIME(AShadyportPlayerController,PracticeCredits);
    DOREPLIFETIME(AShadyportPlayerController,Applying);
    DOREPLIFETIME(AShadyportPlayerController,ApplyEnd);
    DOREPLIFETIME(AShadyportPlayerController,CocaineUntil);
    DOREPLIFETIME(AShadyportPlayerController,CocaineReady);
    DOREPLIFETIME(AShadyportPlayerController,bCard);
    DOREPLIFETIME(AShadyportPlayerController,Cipher);
    DOREPLIFETIME(AShadyportPlayerController,Decoded);
    DOREPLIFETIME(AShadyportPlayerController,Report);
    DOREPLIFETIME(AShadyportPlayerController,ReportUntil);
    DOREPLIFETIME(AShadyportPlayerController,bFieldReady);
    DOREPLIFETIME(AShadyportPlayerController,FieldPack);
    DOREPLIFETIME(AShadyportPlayerController,FieldEquipment);
    DOREPLIFETIME(AShadyportPlayerController,FieldPouch);
    DOREPLIFETIME(AShadyportPlayerController,FieldShortcuts);
    DOREPLIFETIME(AShadyportPlayerController,FieldExternal);
    DOREPLIFETIME(AShadyportPlayerController,FieldClosed);
    DOREPLIFETIME(AShadyportPlayerController,FieldPace);
    DOREPLIFETIME(AShadyportPlayerController,FieldTitle);
    DOREPLIFETIME(AShadyportPlayerController,FieldSubtitle);
    DOREPLIFETIME(AShadyportPlayerController,FieldContainerCells);
    DOREPLIFETIME(AShadyportPlayerController,FieldOwnerTag);
    DOREPLIFETIME(AShadyportPlayerController,FieldOwner);
}

void AShadyportPlayerController::CityNotice_Implementation(const FString& Message,bool bRefused)
{
    CityMessage=Message;
    bMessageRefused=bRefused;
    MessageUntil=GetWorld()->GetTimeSeconds()+3.5;
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CITY notice=%s"),*Message);
}


void AShadyportPlayerController::ServerCityAction_Implementation(int32 Choice)
{
    if (Choice<1 || Choice>4) return;
    if (auto* GM=GetWorld()->GetAuthGameMode<AShadyportGameMode>())
        GM->CityAction(Cast<AShadyportCharacter>(GetPawn()),Choice);
}

void AShadyportGameMode::ClearJob(AShadyportCharacter* Player)
{
    if (auto* PS=Player->GetPlayerState<AShadyportPlayerState>()) PS->bWanted=false;
    // Rig rivals in the TestZone keep ids beyond the agents and have no job to clear.
    if (auto* GS=GetGameState<AShadyportGameState>(); GS->Block && Player->IsBot() &&
        Player->BotNumber<UE_ARRAY_COUNT(GS->Block->Agents))
    {
        auto& Visit=GS->Block->Agents[Player->BotNumber];
        Visit.bCard=Visit.bParcel=false;
        Visit.Cipher=Visit.Decoded=0;
    }
    if (auto* PC=Cast<AShadyportPlayerController>(Player->GetController()))
    {
        PC->LoseGoods(Player,false);
        PC->bCard=PC->bParcel=false;
        PC->Cipher=PC->Decoded=0;
    }
}

void AShadyportGameMode::ResetBank()
{
    auto* GS=GetGameState<AShadyportGameState>();
    if (Rules.Owner>=0) Rules.Drop(Rules.Owner);
    else ++Rules.Revision;
    Holder.Reset();
    GS->Cargo=nullptr;
    GS->bLocked=true;
    GS->bSealBroken=GS->bFlying=false;
    GS->Bag=CaseStart;
    GS->BagYaw=0;
    BankTimeout=0;
    if (GS->Block)
        for (auto& Agent : GS->Block->Agents) Agent.Cipher=Agent.Decoded=0;
    for (TActorIterator<AShadyportPlayerController> It(GetWorld());It;++It)
    {
        It->Cipher=It->Decoded=0;
        if (auto* P=Cast<AShadyportCharacter>(It->GetPawn())) P->UseStart=0;
    }
    Publish();
}

void AShadyportGameMode::CityAction(AShadyportCharacter* Player,int32 Choice)
{
    using namespace ShadyportCity;
    auto* GS=GetGameState<AShadyportGameState>();
    if (!GS->bCity || !Player || !Player->OnFootNow()) return;
    auto* PC=Cast<AShadyportPlayerController>(Player->GetController());
    auto* PS=Player->GetPlayerState<AShadyportPlayerState>();
    const double Now=GetWorld()->GetTimeSeconds();
    auto* Block=GS->Block.Get();
    if (Block && Block->Shop.bLab) return;
    auto* Agent=Block && Player->IsBot() ? &Block->Agents[Player->BotNumber] : nullptr;
    if (!PS || (!PC && !Agent)) return;
    if (!Block && !PC->bHasBase) return;
    auto& NextAction=Agent ? Agent->NextAction : PC->NextAction;
    auto& NextReport=Agent ? Agent->NextReport : PC->NextReport;
    auto& bParcel=Agent ? Agent->bParcel : PC->bParcel;
    auto& bCard=Agent ? Agent->bCard : PC->bCard;
    auto& Cipher=Agent ? Agent->Cipher : PC->Cipher;
    auto& Decoded=Agent ? Agent->Decoded : PC->Decoded;
    const auto Notify=[&](const TCHAR* Message,bool bRefused=false){ if (PC) PC->CityNotice(Message,bRefused); };
    const auto Credit=[&](uint8 Job)
    {
        if (Block) Block->Reward(*this,Job);
        else PC->CityReward(Job);
    };
    if (Now<NextAction) return;
    NextAction=Now+.08;
    const FVector Here=Player->GetActorLocation();
    const auto Near=[&](FVector Point){return FVector::DistSquared(Here,Point)<=Reach*Reach;};
    if (PS->Profile==Civil && Choice==0)
    {
        if (!bParcel && Near(Block ? FShadyportBlock::Dispatch : ShadyportMaps::Dispatch(GetWorld())))
        {
            if (!Block)
                for (TActorIterator<AShadyportHouse> It(GetWorld());It;++It)
                    if (It->SiteId==36 && It->SiteStatus==2)
                    {
                        Notify(TEXT("Bank counter closed during alarm"),true);
                        return;
                    }
            bParcel=true;
            Notify(TEXT("Package picked up   /   Deliver to the dock"));
        }
        else if (bParcel && Near(Block ? FShadyportBlock::Depot : ShadyportMaps::Depot(GetWorld(),Here)))
        {
            auto* Board=!Block && PC ? PC->FindComponentByClass<UHeistMissions>() : nullptr;
            if (!Board || !Board->DeliverParcel()) Credit(Civil);
            bParcel=false;
        }
        return;
    }
    if ((PS->Profile==Civil && Choice==4) || (PS->Profile==Police && Choice==0))
    {
        const bool Witness=PS->Profile==Civil;
        if (Witness && Now<NextReport) { Notify(TEXT("Wait before reporting again"),true); return; }
        AShadyportCharacter* Suspect=nullptr;
        double Distance=Witness ? 2500. : 210.;
        for (TActorIterator<AShadyportCharacter> It(GetWorld());It;++It)
        {
            const auto* Other=It->GetPlayerState<AShadyportPlayerState>();
            if (!Other || Other->Profile!=Thief || !Other->bWanted || !It->OnFootNow()) continue;
            const double D=FVector::Dist(Here,It->GetActorLocation());
            if (D>Distance || !Caldera::CanSee(*Player,It->GetActorLocation())) continue;
            if (PC)
            {
                if (!PC->LineOfSightTo(*It,Player->GetPawnViewLocation())) continue;
            }
            else
            {
                FCollisionQueryParams Sight(SCENE_QUERY_STAT(VisitSight),false,Player);
                Sight.AddIgnoredActor(*It);
                if (GetWorld()->LineTraceTestByChannel(Player->GetPawnViewLocation(),It->GetActorLocation(),ECC_Visibility,Sight)) continue;
            }
            Suspect=*It;
            Distance=D;
        }
        if (!Suspect) { Notify(TEXT("No visible suspect nearby"),true); return; }
        if (Witness)
        {
            NextReport=Now+10;
            int32 Receivers=0;
            if (Block) { Block->ReportCrime(GetWorld()); ++Receivers; }
            for (TActorIterator<AShadyportPlayerController> It(GetWorld());It;++It)
            {
                const auto* Officer=It->GetPlayerState<AShadyportPlayerState>();
                if (!Officer || Officer->Profile!=Police) continue;
                It->Report=Suspect->GetActorLocation();
                It->ReportUntil=GS->GetServerWorldTimeSeconds()+30;
                It->CityNotice(TEXT("Civilian report   /   Last position marked"));
                ++Receivers;
            }
            if (Receivers && !Block && PC)
                if (auto* Board=PC->FindComponentByClass<UHeistMissions>()) Board->Reported(Suspect);
            Notify(Receivers ? TEXT("Report sent to the police") : TEXT("No officers on duty"));
        }
        else
        {
            if (!Block && PC)
                if (const auto* Other=Cast<AShadyportPlayerController>(Suspect->GetController()))
                {
                    const int32 Value=Other->Goods().Value()+Other->FieldLootValue(false);
                    UHeistMissions::Arrested(PC,Suspect,Value);
                    if (auto* Dossier=UShadyportCaseWatch::Of(Other)) Dossier->Night.Arrest();
                    // Only goods that ClearJob is about to confiscate can enter evidence.
                    for (TActorIterator<AShadyportHouse> It(GetWorld());It;++It)
                        if (It->SiteId==35)
                        {
                            for (const auto& Item:Other->SeizablePack())
                                if (!Item.bPersonal && ShadyportFieldGrid::IsValuable(Item.Kind) &&
                                    It->AddEventLoot(0,Item.Kind,Item.Count)) break;
                            break;
                        }
                }
            const bool Seized=Holder.Get()==Suspect;
            ClearJob(Suspect);
            if (Seized) ResetBank();
            // An arrest is not an elimination for whoever knocked the suspect.
            Suspect->DownCredit={};
            Eliminate(Suspect,true);
            if (auto* Other=Cast<AShadyportPlayerController>(Suspect->GetController()))
                Other->CityNotice(TEXT("Arrested   /   Loot seized, equipment kept"));
            if (PC) PC->ReportUntil=0;
            Credit(Police);
        }
        return;
    }
    if (!Block || PS->Profile!=Thief || !GS->bLocked) return;
    if (!Choice && Near(Block ? FShadyportBlock::Card : Card))
    {
        bCard=true;
        PS->bWanted=true;
        return;
    }
    if (!Near(Block ? FShadyportBlock::Vault : Vault) || !bCard) return;
    if (!Choice)
    {
        if (!GS->bSealBroken)
        {
            GS->bSealBroken=true;
            BankTimeout=Now+90;
            Notify(TEXT("Seal destroyed   /   Connect the decoder"));
        }
        else if (!Cipher)
        {
            Cipher=100*FMath::RandRange(1,3)+10*FMath::RandRange(1,3)+FMath::RandRange(1,3);
            Decoded=0;
        }
        return;
    }
    if (!Cipher || !GS->bSealBroken || Choice>3) return;
    // The safe displays the encrypted symbols backwards. Decode from the right.
    const int32 Divisor=Decoded==0 ? 1 : Decoded==1 ? 10 : 100;
    if (Choice!=Cipher/Divisor%10)
    {
        Decoded=0;
        Notify(TEXT("Wrong sequence   /   Start again from the right"),true);
        return;
    }
    if (++Decoded<3) return;
    if (!Block && !PC->FieldFitsCase())
    {
        Decoded=2;
        Notify(TEXT("Free a two-by-two area for the bag"),true);
        return;
    }
    if (!Rules.Pickup(PS->GetPlayerId(),Rules.Revision)) return;
    Holder=Player;
    Cipher=Decoded=0;
    bCard=false;
    GS->bLocked=false;
    BankTimeout=0;
    Publish();
    Notify(TEXT("Vault open   /   Take the bag to the loading dock"));
}

void AShadyportGameMode::CityTick(float Dt)
{
    auto* GS=GetGameState<AShadyportGameState>();
    const double Now=GetWorld()->GetTimeSeconds();
    if (!GS->Block) TradeStep();
    if (GS->bLocked)
    {
        if (BankTimeout>0 && Now>=BankTimeout) ResetBank();
        return;
    }
    AdvanceBag(Dt);
    if (Rules.Owner>=0 && (!Holder.IsValid() || (!Holder->GetController() && !(GS->Block && Holder->IsBot())))) DropCase(true);
    auto* Runner=Holder.Get();
    if (!Runner)
    {
        if (BankTimeout<=0) BankTimeout=Now+120;
        if (Now>=BankTimeout) ResetBank();
        return;
    }
    BankTimeout=0;
    if (!Runner->OnFootNow() || !Runner->GetCharacterMovement()->IsMovingOnGround() ||
        !(GS->Block ? GS->Block->Aboard(Runner->GetActorLocation()) : ShadyportPort::AtQuay(GetWorld(),Runner->GetActorLocation())))
    {
        if (Rules.Started>=0) { Rules.Started=-1; Publish(); }
        return;
    }
    if (Rules.Started<0) { Rules.Started=GS->Elapsed(); Publish(); return; }
    if (GS->Elapsed()-Rules.Started<ShadyportRules::CaseState::Hold) return;
    auto* PC=Cast<AShadyportPlayerController>(Runner->GetController());
    const int32 Sale=PC ? PC->Goods().Value()+PC->FieldLootValue() : 0;
    if (!GS->Block && (!PC || !PC->bHasBase)) return;
    ClearJob(Runner);
    ResetBank();
    if (GS->Block)
    {
        GS->Block->Reward(*this,ShadyportCity::Thief);
        ResetRunner(Runner);
        return;
    }
    if (PC)
    {
        if (GetNetMode()==NM_ListenServer && PC->IsLocalController()) ResetRunner(Runner);
        PC->CityReward(ShadyportCity::Thief,Sale,true);
    }
}
