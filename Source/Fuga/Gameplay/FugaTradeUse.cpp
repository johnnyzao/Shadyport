#include "FugaTrade.h"
#include "FugaConnection.h"
#include "FugaGame.h"
#include "FugaCar.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
    const TCHAR* Refusal(FugaTrade::Result Result)
    {
        switch (Result)
        {
        case FugaTrade::Full: return TEXT("Sem espaço. Guarda um artigo primeiro.");
        case FugaTrade::Poor: return TEXT("Saldo insuficiente");
        case FugaTrade::Already: return TEXT("Já levas este artigo");
        case FugaTrade::Missing: return TEXT("Artigo fora da carga");
        default: return TEXT("Pedido inválido");
        }
    }

    bool PaceAllowed(const AFugaCharacter& P,int32 Id)
    {
        return P.OnFootNow() && FugaTrade::CanContinueUse(Id,
            P.GetCharacterMovement()->IsMovingOnGround(),P.GetVelocity().Size2D());
    }
}

void AFugaPlayerController::FinishOrder(int32 Id,bool Store)
{
    using namespace FugaTrade;
    if (!Store && !Wear(Id) && !FieldFitsTradeItem(uint8(Id)))
    {
        CityNotice(TEXT("Sem espaço na mochila"));
        return;
    }
    const int32 Balance=Wallet.Credits;
    const auto Result=Order(Wallet,Id,Goods().Load(),Store);
    if (Result!=Ok) { CityNotice(Refusal(Result)); return; }
    if (auto* PS=GetPlayerState<AFugaPlayerState>())
    {
        PS->MarketPack=uint8(Wallet.Pack);
        PS->ForceNetUpdate();
    }
    if (Id>=Lota && Id<=Ribeira)
        if (auto* Runner=Cast<AFugaCharacter>(GetPawn())) UpdateMarketVest(*Runner,uint8(Wallet.Vest),true);
    CityNotice(FString::Printf(TEXT("%s   /   %s"),ItemName(Id),Store ? TEXT("Guardado na loja") :
        Wear(Id) ? TEXT("Equipado") : TEXT("Adicionado à carga")));
    ClientStatement(Wallet.Encode(),-2,Balance-Wallet.Credits);
}

void AFugaPlayerController::ServerTrade_Implementation(int32 Id,bool Store,bool Use)
{
    using namespace FugaTrade;
    const auto* GS=GetWorld()->GetGameState<AFugaGameState>();
    auto* P=Cast<AFugaCharacter>(GetPawn());
    const double Now=GetWorld()->GetTimeSeconds();
    if (!GS || !GS->bCity || GS->Block || !bHasBase || !P || !P->OnFootNow() ||
        !Valid(Id) || Applying || Now<NextTrade) return;
    NextTrade=Now+.15;
    if (Use)
    {
        if (!Store && Amount(Wallet.Carry,Id))
        {
            FieldApplying=0;
            StartUse(*P,Id);
        }
        return;
    }
    if (!FugaCity::AtCounter(P->GetActorLocation(),FugaCity::Market)) return;
    if (Id>=Lota && Id<=Ribeira && !Store)
    {
        if (Wallet.Vest==Id) { CityNotice(TEXT("Já tens este colete vestido")); return; }
        Kit Trial=Wallet;
        const auto Result=Order(Trial,Id,Goods().Load());
        if (Result!=Ok) { CityNotice(Refusal(Result)); return; }
        StartUse(*P,Id);
        return;
    }
    FinishOrder(Id,Store);
}

void AFugaPlayerController::StartUse(AFugaCharacter& Runner,int32 Id)
{
    using namespace FugaTrade;
    const double Now=GetWorld()->GetGameState()->GetServerWorldTimeSeconds();
    if (Id==Escuta) { CityNotice(TEXT("Voz de grupo ainda indisponível")); return; }
    if (Id==Norteiro) { CityNotice(TEXT("Rumo ao ferry ativo")); return; }
    if (Id==Dobra || Id==Posto || Id==Conserva)
    {
        if (Runner.HP>=100) { CityNotice(TEXT("Vida completa")); return; }
        if (Meals) { CityNotice(TEXT("Recuperação em curso")); return; }
    }
    if (Id==Cafe && Now<CoffeeReady)
    {
        CityNotice(FString::Printf(TEXT("Novo café em %d s"),FMath::CeilToInt32(CoffeeReady-Now)));
        return;
    }
    if (Id==Fonte && (bWaterUsed || Now>=CoffeeReady))
    {
        CityNotice(TEXT("Usa o cantil uma vez entre cafés")); return;
    }
    if (Id==Plate && (!FugaRules::VestPlates(Runner.PlateVest) ||
        Runner.Armor>=FugaRules::PlateCapacity(Runner.PlateVest)))
    {
        CityNotice(!FugaRules::VestPlates(Runner.PlateVest) ? TEXT("Veste primeiro um colete") : TEXT("Proteção completa"));
        return;
    }
    if (Id==Estiva)
    {
        double Best=360.;
        RepairTarget.Reset();
        for (TActorIterator<AFugaCar> It(GetWorld());It;++It)
        {
            if (!It->Integrity || It->Integrity>=100 || It->bBurnt || FMath::Abs(It->Speed)>5) continue;
            const double D=It->GetDistanceTo(&Runner);
            if (D<Best) { Best=D; RepairTarget=*It; }
        }
        if (!RepairTarget.IsValid()) { CityNotice(TEXT("Aproxima-te de um carro danificado e parado")); return; }
    }
    const bool Quick=Id==Dobra && ((Wallet.Pack==Bica && !Bandages) || (Wallet.Vest==Turno && Bandages<2));
    double Seconds=Id==Estiva ? 6. : Id==Posto ? 5. : Id==Plate ? FugaRules::PlateSeconds : Id==Dobra && Quick ? 1.5 :
        Id==Cafe || Id==Fonte ? 1. : 2.;
    if (Id!=Plate && !Wear(Id) && Wallet.Pack==Mareta && Wallet.Used()+Goods().Load()>6 &&
        !(Id==Dobra && Wallet.Vest==Turno && Quick)) Seconds+=.5;
    Applying=Id;
    ApplyEnd=Now+Seconds;
    // Everyone sees the use: the controller state replicates to its owner only.
    Runner.Consuming=uint8(Id);
    Runner.ConsumeStart=Now;
    Runner.ConsumeEnd=ApplyEnd;
    Runner.ForceNetUpdate();
    HealthAtUse=Runner.HP;
    ArmorAtUse=Runner.Armor;
}

void AFugaPlayerController::TradeTick(AFugaCharacter* Runner)
{
    using namespace FugaTrade;
    const double Now=GetWorld()->GetGameState()->GetServerWorldTimeSeconds();
#if !UE_BUILD_SHIPPING
    // The animation probe drives the host's replicated state without a purchase.
    static const bool bConsumeProbe=FParse::Param(FCommandLine::Get(),TEXT("FugaConsumeTest"));
    if (bConsumeProbe && Runner->IsLocallyControlled()) return;
#endif
    // Finished, interrupted or reset elsewhere: only changing equipment needs a draw delay.
    const auto FinishGesture=[Runner]()
    {
        if (!Runner->Consuming) return;
        if (Wear(Runner->Consuming)) Runner->EquipUntil=FMath::Max(Runner->EquipUntil,Runner->Clock()+.47);
        Runner->Consuming=0;
        Runner->ForceNetUpdate();
    };
    if (Runner->Consuming!=Applying) FinishGesture();
    if (Meals)
    {
        if (Runner->HP<HealthAtUse || Runner->Out() || Runner->HP>=100) Meals=0;
        else if (Now>=NextHeal)
        {
            Runner->HP=FMath::Min(100,Runner->HP+5);
            HealthAtUse=Runner->HP;
            NextHeal+=2.;
            --Meals;
        }
    }
    if (!Applying) return;
    const auto* Car=RepairTarget.Get();
    if (!PaceAllowed(*Runner,Applying) || Runner->HP<HealthAtUse || Runner->Armor<ArmorAtUse ||
        (Wear(Applying) && !FugaCity::AtCounter(Runner->GetActorLocation(),FugaCity::Market)) ||
        (Applying==Estiva && (!Car || Car->GetDistanceTo(Runner)>360 || Car->Integrity==0 ||
            Car->Integrity>=100 || FMath::Abs(Car->Speed)>5)))
    {
        Applying=FieldApplying=0;
        FinishGesture();
        CityNotice(TEXT("Interrompido   /   Artigo e saldo mantidos"));
        return;
    }
    HealthAtUse=Runner->HP;
    ArmorAtUse=Runner->Armor;
    if (Now<ApplyEnd) return;
    const int32 Id=Applying;
    Applying=0;
    FinishGesture();
    if (Wear(Id)) { FinishOrder(Id,false); return; }
    const auto* FieldItem=FieldPack.FindByPredicate([this](const FFugaFieldItem& Item){return Item.Id==FieldApplying;});
    const bool bFieldSupply=FieldItem && !FieldItem->bPersonal;
    if (bFieldSupply ? FieldItem->Kind!=Id : !Amount(Wallet.Carry,Id))
    {
        FieldApplying=0;
        return;
    }
    if ((Id==Dobra || Id==Conserva || Id==Posto) && Runner->HP>=100)
    {
        FieldApplying=0;
        CityNotice(TEXT("Vida completa   /   Artigo guardado")); return;
    }
    switch (Id)
    {
    case Dobra: Runner->HP=FMath::Min(100,Runner->HP+15); ++Bandages; break;
    case Posto: Runner->HP=100; break;
    case Conserva: Meals=6; NextHeal=Now+2; break;
    case Cafe: CoffeeUntil=Now+15.; CoffeeReady=Now+60.; bWaterUsed=false; break;
    case Plate: if (!Runner->ApplyArmorPlate()) { FieldApplying=0; return; } break;
    case Fonte: CoffeeReady-=15.; bWaterUsed=true; break;
    case Estiva: if (!RepairTarget->RepairInPlace()) return; break;
    default: return;
    }
    if (bFieldSupply)
    {
        if (ConsumeFieldSupply(Id)) CityNotice(FString::Printf(TEXT("%s   /   Concluído"),ItemName(Id)));
        return;
    }
    Wallet.Carry-=Unit(Id);
    if (FieldApplying)
    {
        for (int32& Key : FieldShortcuts) if (Key==FieldApplying) Key=0;
        FieldPack.RemoveAll([this](const FFugaFieldItem& Item){return Item.Id==FieldApplying;});
        FieldApplying=0;
    }
    CityNotice(FString::Printf(TEXT("%s   /   Concluído"),ItemName(Id)));
    if (!GetWorld()->GetGameState<AFugaGameState>()->Block) ClientStatement(Wallet.Encode(),-2,0);
}
