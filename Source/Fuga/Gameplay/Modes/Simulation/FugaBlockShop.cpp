#include "FugaBlockShop.h"
#include "FugaKeys.h"
#include "FugaBlock.h"
#include "FugaBrumaCanvas.h"
#include "FugaCity.h"
#include "FugaConnection.h"
#include "FugaEstaleiro.h"
#include "FugaGame.h"
#include "FugaSfx.h"
#include "FugaSlotArt.h"
#include "FugaAmmoCard.h"
#include "Engine/World.h"

namespace FugaDockStore
{
    constexpr int32 ShopItemCount=Estaleiro::Count+Facetas::Count;
    constexpr int32 Prices[]={1400,450,1100,2200,1650,950,1900,650,850,550};
    static_assert(ShopItemCount==10 && UE_ARRAY_COUNT(Prices)==ShopItemCount);
    int32 Digit(int32 I) { return (I+1)%10; }
    int32 Shortcut(const FKey& Key)
    {
        for (int32 I=0;I<Estaleiro::Count;++I) if (Key==Estaleiro::Keys[I]) return I;
        for (int32 I=0;I<Facetas::Count;++I) if (Key==Facetas::Keys[I]) return Estaleiro::Count+I;
        return INDEX_NONE;
    }
    const TCHAR* ItemName(int32 Id)
    {
        return Id<Estaleiro::Count ? Estaleiro::Designs[Id].Name : Facetas::Designs[Id-Estaleiro::Count].Name;
    }
    // Both drawing and hit testing use the same centred 1152 x 684 canvas.
    FVector2D Cell(int32 I) { return {136.+448*(I/5),146.+57*(I%5)}; }
    bool Inside(FVector2D Pt,double X,double Y,double W,double H)
    {
        return Pt.X>=X && Pt.X<X+W && Pt.Y>=Y && Pt.Y<Y+H;
    }
    FVector2D Cursor(const AFugaPlayerController& PC)
    {
        float X=0,Y=0;
        int32 W=0,H=0;
        PC.GetViewportSize(W,H);
        const float K=FMath::Min(W/1152.f,H/684.f);
        if (K<=0 || !PC.GetMousePosition(X,Y)) return {-1,-1};
        return {(X-W*.5)/K+576.,(Y-H*.5)/K+342.};
    }
    int32 Hover(FVector2D Pt)
    {
        for (int32 I=0;I<ShopItemCount;++I)
        {
            const auto XY=Cell(I);
            if (Inside(Pt,XY.X,XY.Y,432,51)) return I;
        }
        return INDEX_NONE;
    }
}

FFugaBlockShop* FFugaBlockShop::For(const AFugaCharacter& P)
{
    if (P.IsBot() || P.GetNetMode()!=NM_Standalone) return nullptr;
    const auto* GS=P.GetWorld()->GetGameState<AFugaGameState>();
    return GS && GS->Block ? &GS->Block->Shop : nullptr;
}

bool FFugaBlockShop::Near(const AFugaCharacter& P)
{
    const FVector Local=P.GetActorLocation()-FFugaBlock::Origin-Counter;
    return Local.X<=0 && Local.X>=-288 && FMath::Abs(Local.Y)<164 && FMath::Abs(Local.Z-95)<105;
}

bool FFugaBlockShop::Available(const AFugaCharacter& P)
{
    const auto* PS=P.GetPlayerState<AFugaPlayerState>();
    return P.OnFootNow() && !P.HasCase() && PS && PS->Profile!=FugaCity::Civil;
}

bool FFugaBlockShop::EmptyHands(const AFugaCharacter& P)
{
    const auto* S=For(P);
    if (!S || P.Utility) return false;
    const int32 Current=P.Facet ? Estaleiro::Count+P.Facet-1 : P.DesignIndex();
    return S->Selected!=Current;
}

void FFugaBlockShop::SetView(AFugaPlayerController& PC,EView Next)
{
    if (Next==View) return;
    View=Next;
    if (Open())
    {
        if (auto* P=Cast<AFugaCharacter>(PC.GetPawn())) P->SuspendMatchInput();
        Row=FMath::Max(0,View==EView::Shop ? Selected : Slots.IndexOfByKey(Selected));
    }
    PC.FlushPressedKeys();
    PC.bShowMouseCursor=Open();
    if (Open()) PC.SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)
        .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    else PC.SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
}

void FFugaBlockShop::Reset(AFugaPlayerController& PC,AFugaCharacter& P)
{
    SetView(PC,EView::Closed);
    Slots.Reset();
    Selected=Previous=INDEX_NONE;
    P.Facet=0;
    P.bCompact=false;
    P.PrimaryDesign=0;
}

void FFugaBlockShop::Select(int32 Id,AFugaCharacter& P)
{
    if (!Slots.Contains(Id) || !Available(P)) return;
    if (P.Utility) P.ServerUtility(0);
    if (Selected==Id) return;
    Previous=Selected;
    Selected=Id;
    P.ReloadUntil=0;
    P.EquipUntil=0;
}

bool FFugaBlockShop::Input(AFugaPlayerController& PC,const FKey& Key)
{
    using namespace FugaDockStore;
    auto* P=Cast<AFugaCharacter>(PC.GetPawn());
    if (!P || !Available(*P))
    {
        if (Open()) { SetView(PC,EView::Closed); return true; }
        return false;
    }
    const int32 Slot=Shortcut(Key);
    const bool Next=Key==EKeys::MouseScrollDown,Back=Key==EKeys::MouseScrollUp;
    if (!Open())
    {
        if (Key==FugaKeys::Get(EFugaAction::Use) && Near(*P)) SetView(PC,EView::Shop);
        else if (Key==FugaKeys::Get(EFugaAction::Inventory)) SetView(PC,EView::Inventory);
        else if (P->Utility) return false; // Caldeira handles its own selection.
        else if (Slot!=INDEX_NONE)
        {
            if (Slots.IsValidIndex(Slot)) Select(Slots[Slot],*P);
        }
        else if (Key==FugaKeys::Get(EFugaAction::Swap)) Select(Previous,*P);
        else if (Next || Back)
        {
            const int32 I=Slots.IndexOfByKey(Selected);
            if (I!=INDEX_NONE) Select(Slots[(I+Slots.Num()+(Next?1:-1))%Slots.Num()],*P);
        }
        else return false;
        return true;
    }

    const bool Buying=View==EView::Shop;
    if (Key==EKeys::Escape || Key==FugaKeys::Get(EFugaAction::Use) ||
        Key==FugaKeys::Get(EFugaAction::Inventory) || (Buying && !Near(*P)))
        SetView(PC,EView::Closed);
    else if (Key==EKeys::Down || Next) Row=(Row+1)%ShopItemCount;
    else if (Key==EKeys::Up || Back) Row=(Row+ShopItemCount-1)%ShopItemCount;
    else if (Key==EKeys::Left || Key==EKeys::Right) Row=(Row+ShopItemCount/2)%ShopItemCount;
    else if (Slot!=INDEX_NONE)
    {
        if (Buying)
        {
            const int32 From=Slots.IndexOfByKey(Row);
            if (From!=INDEX_NONE && Slots.IsValidIndex(Slot)) Slots.Swap(From,Slot);
        }
        else if (Slots.IsValidIndex(Slot)) { Row=Slot; Select(Slots[Slot],*P); }
    }
    else if (Key==EKeys::Enter || Key==EKeys::LeftMouseButton)
    {
        if (Key==EKeys::LeftMouseButton)
        {
            const auto Pt=Cursor(PC);
            if (Inside(Pt,776,552,240,48)) { SetView(PC,EView::Closed); return true; }
            const int32 Hit=Hover(Pt);
            if (Hit==INDEX_NONE) return true;
            Row=Hit;
        }
        // The entire local economy is this ordered list. No base wallet or trade RPC.
        if (Buying) Slots.AddUnique(Row);
        else if (!Slots.IsValidIndex(Row)) return true;
        Select(Buying ? Row : Slots[Row],*P);
        FugaSfx::MenuCue(&PC,true);
    }
    return true;
}

void FFugaBlockShop::Draw(const FugaHUDCanvas::FClay& Board,const AFugaPlayerController& PC) const
{
    using namespace FugaDockStore;
    using namespace FugaHUDCanvas;
    const FBruma B{Board};
    const float X=(B.Canvas.SizeX/B.Scale-1152)*.5f,Y=(B.Canvas.SizeY/B.Scale-684)*.5f;
    const auto Pt=Cursor(PC);
    const int32 Mouse=Hover(Pt);
    const bool Buying=View==EView::Shop;
    B.Box(0,0,B.Canvas.SizeX/B.Scale,B.Canvas.SizeY/B.Scale,Paint(0x04101A,.55f));
    B.Panel(X+109,Y+43,934,585,Paint(0x10232E,.97f),12);
    B.Say(TEXT("DOCA 09     /     SIMULAÇÃO"),X+136,Y+76,14,Sand);
    B.Say(Buying ? TEXT("Loja de treino") : TEXT("Inventário"),X+134,Y+108,34,Paper);
    B.Say(Buying ? TEXT("Saldo ilimitado") : FString::Printf(TEXT("%d de 10 atalhos"),Slots.Num()),
        X+1016,Y+83,20,Sand,255,2);
    B.Say(TEXT("Só nesta simulação"),X+1016,Y+109,16,Haze,232,2);
    for (int32 I=0;I<ShopItemCount;++I)
    {
        const auto XY=Cell(I);
        const float L=X+XY.X,T=Y+XY.Y;
        const int32 Id=Buying ? I : Slots.IsValidIndex(I) ? Slots[I] : INDEX_NONE;
        const bool On=I==Row;
        const auto Color=On ? Night : Paper;
        B.Panel(L,T,432,51,On ? Sand : Mouse==I ? Paint(0x36505F) : Paint(0x243945),4);
        if (I==Mouse) B.Frame(L,T,432,51,Sand,1.5f);
        if (Id==INDEX_NONE)
        {
            B.Say(FString::Printf(TEXT("%d     Livre"),Digit(I)),L+15,T+25,17,Color);
            continue;
        }
        const int32 Slot=Slots.IndexOfByKey(Id);
        B.Say(ItemName(Id),L+15,T+16,20,Color);
        const auto Type=Id<Estaleiro::Count ? Estaleiro::Designs[Id].Finish : Facetas::Designs[Id-Estaleiro::Count].Family;
        B.Say(FString(Id<Estaleiro::Count ? TEXT("Arma   /   ") : TEXT("Faca   /   "))+Type,
            L+15,T+36,14,On ? Night : Haze,202);
        if (Buying) B.Say(FString::Printf(TEXT("%d cr"),Prices[Id]),L+247,T+25,16,Color,84,1);
        const FString Action=Slot==INDEX_NONE ? TEXT("Comprar") :
            FString::Printf(TEXT("%s   ·   %d"),Id==Selected ? TEXT("Em uso") : TEXT("Equipar"),Digit(Slot));
        if (Slot==INDEX_NONE) B.Panel(L+307,T+10,112,31,On ? Night : Paint(0x354D59),4);
        B.Say(Action,L+363,T+25,16,On && Slot!=INDEX_NONE ? Night : Sand,108,1);
    }
    B.Say(Buying && Slots.Contains(Row) && Slots.Num()>1 ?
        TEXT("Para trocar a peça destacada de lugar, prime outro número ocupado.") :
        Buying ? TEXT("Cada compra ocupa o próximo atalho livre.") :
        TEXT("Para comprar mais peças, visita a loja à direita, depois do carro."),X+136,Y+456,16,Paper,850);
    for (int32 I=0;I<ShopItemCount;++I)
    {
        const int32 Id=Slots.IsValidIndex(I) ? Slots[I] : INDEX_NONE;
        const bool Active=Id!=INDEX_NONE && Id==Selected;
        const float L=X+136+89*I;
        B.Panel(L,Y+476,79,51,Active ? Sand : Paint(0x081722),4);
        B.Say(FString::FromInt(Digit(I)),L+39,Y+490,16,Active ? Night : Sand,0,1);
        B.Say(Id==INDEX_NONE ? TEXT("Livre") : ItemName(Id),L+39,Y+511,15,Active ? Night : Haze,74,1);
    }
    B.Say(Buying ? TEXT("Usa o rato ou as setas e Enter para comprar ou equipar.") :
        TEXT("Seleciona uma peça com o rato ou com o seu número."),X+136,Y+576,16,Haze,600);
    B.Panel(X+776,Y+552,240,48,Inside(Pt,776,552,240,48) ? Paper : Sand,5);
    B.Say(TEXT("Voltar à rua     Esc"),X+896,Y+576,18,Night,215,1);
}

void FFugaBlockShop::DrawGear(const FugaHUDCanvas::FBruma& B,const AFugaCharacter& P) const
{
    using namespace FugaDockStore;
    using namespace FugaHUDCanvas;
    const float W=B.Canvas.SizeX/B.Scale,H=B.Canvas.SizeY/B.Scale;
    if (P.Ride || P.HasCase() || P.Utility) return;
    if (Slots.IsEmpty())
    {
        B.Say(TEXT("Mãos vazias"),W-72,H-93,24,Paper,260,2);
        B.Say(TEXT("Loja à direita, depois do carro"),W-72,H-63,18,Sand,320,2);
        return;
    }
    for (int32 I=0;I<Slots.Num();++I)
    {
        const int32 Id=Slots[I];
        const float X=W-26-144*(FMath::Min(5,Slots.Num()-5*(I/5))-I%5);
        const float Y=H-96-(Slots.Num()>5 && I<5 ? 78 : 0);
        const bool Active=Selected==Id;
        const auto Color=Active ? Sand : Paper;
        B.Box(X,Y,138,72,Night.CopyWithNewOpacity(Active ? .84f : .65f));
        if (Active) B.Frame(X,Y,138,72,Sand,2);
        const float U=X+69,V=Y+26;
        FugaSlotArt::ItemGlyph(Id<Estaleiro::Count ? Id : -2,
            [&](float A,float D,float E,float F){B.Box(U+A,V+D,E,F,Color);},
            [&](float A,float D,float E,float F,float T){B.Line(U+A,V+D,U+E,V+F,Color,T);},
            [&](float A,float D,float R){B.Shape(U+A,V+D,R,false,Color);});
        if (Id<Estaleiro::Count) FFugaAmmoCard::For(P,Id).Draw(B,ItemName(Id),X,Y+72,138,Active,1.25f);
        else B.Say(ItemName(Id),U,Y+55,16,Color,124,1);
    }
}
