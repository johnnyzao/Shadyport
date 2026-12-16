#include "FugaBlockShop.h"
#include "FugaHomeMode.h"
#include "FugaKeys.h"
#include "Engine/Texture2D.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "FugaCar.h"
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
    constexpr float CarStep=890.f/(AFugaCar::LastGarageCar+1), CarWidth=CarStep-10.f;
    constexpr int32 ShopItemCount=Estaleiro::Count;
    constexpr int32 Prices[]={1400,450,1100,2200,1650,950,1900};
    static_assert(ShopItemCount==7 && UE_ARRAY_COUNT(Prices)==ShopItemCount);
    FString Digit(int32 I) { return FugaKeys::Name(FugaKeys::Slot(I)); }
    int32 Shortcut(const FKey& Key)
    {
        const int32 Slot=FugaKeys::SlotOf(Key);
        return Slot<Estaleiro::Count ? Slot : INDEX_NONE;
    }
    const TCHAR* ItemName(int32 Id)
    {
        return Estaleiro::Designs[Id].Name;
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

void FFugaBlockShop::PreloadCarPhotos()
{
    TArray<FSoftObjectPath> Paths;
    for (int32 Id=0;Id<=AFugaCar::LastGarageCar;++Id)
    {
        Paths.Emplace(FString::Printf(TEXT("/Game/Fuga/Art/Barro/HUD/Patio/T_Car_%d.T_Car_%d"),Id,Id));
        CarPhotos.Emplace(Paths.Last());
    }
    // Keep the textures resident until this yard session ends.
    CarPhotoLoad=UAssetManager::GetStreamableManager().RequestAsyncLoad(MoveTemp(Paths));
}

UTexture2D* FFugaBlockShop::ItemPhoto(int32 Id)
{
    static TMap<int32,TWeakObjectPtr<UTexture2D>> Images;
    auto& Entry=Images.FindOrAdd(Id);
    if (!Entry.IsValid())
    {
        const FString Name=FString::Printf(TEXT("T_Item_%d"),Id);
        Entry=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Fuga/Art/Barro/HUD/Patio/%s.%s"),*Name,*Name));
    }
    return Entry.Get();
}

FFugaBlockShop* FFugaBlockShop::For(const AFugaCharacter& P)
{
    if (P.IsBot() || P.GetNetMode()!=NM_Standalone) return nullptr;
    const auto* GS=P.GetWorld()->GetGameState<AFugaGameState>();
    return GS && GS->Block ? &GS->Block->Shop : nullptr;
}

bool FFugaBlockShop::Near(const AFugaCharacter& P)
{
    if (const auto* Shop=For(P); Shop && Shop->bLab)
        return FVector::Dist(P.GetActorLocation(),FFugaBlock::Origin+EquipmentDesk+FVector(0,0,95))<340;
    const FVector Local=P.GetActorLocation()-FFugaBlock::Origin-Counter;
    return Local.X<=0 && Local.X>=-288 && FMath::Abs(Local.Y)<164 && FMath::Abs(Local.Z-95)<105;
}

bool FFugaBlockShop::AtCars(const AFugaCharacter& P) const
{
    return bLab && FVector::Dist(P.GetActorLocation(),FFugaBlock::Origin+CarDesk+FVector(0,0,95))<340;
}

void FFugaBlockShop::ClearFleet()
{
    for (auto& Car:Fleet) if (Car.IsValid()) Car->Destroy();
    Fleet.Reset();
}

void FFugaBlockShop::BuyCar(AFugaPlayerController& PC)
{
    if (!PC.AdminMode() || !bLab || Row<0 || Row>AFugaCar::LastGarageCar) return;
    auto* World=PC.GetWorld();
    auto& Lab=*World->GetGameState<AFugaGameState>()->Block;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(PatioDelivery),false);
    for (int32 I : {2,1,3,0,4})
    {
        const FVector Spot=FFugaBlock::Origin+FVector(-2300,-1320+660*I,73);
        if (AFugaCar::IsParkingBlocked(*World,Row,Spot,Query)) continue;
        auto* Car=World->SpawnActor<AFugaCar>(Spot,FRotator::ZeroRotator);
        if (!Car) continue;
        if (!Car->SelectFleetCar(Row))
        {
            Car->Destroy();
            SetView(PC,EView::Closed);
            Lab.Announce(World,TEXT("Modelo indisponível"));
            return;
        }
        Car->SetGarageHome(Spot);
        Car->SetActorLocationAndRotation(Spot,FRotator::ZeroRotator);
        Car->ResetMotion();
        Fleet.Add(Car);
        FugaSfx::PurchaseCue(&PC);
        UE_LOG(LogTemp,Display,TEXT("FUGA_PATIO car=%d bay=%d"),Row,I+1);
        SetView(PC,EView::Closed);
        Lab.Announce(World,FString::Printf(TEXT("%s   /   Lugar 0%d"),Car->FleetName(),I+1));
        return;
    }
    SetView(PC,EView::Closed);
    Lab.Announce(World,TEXT("Lugares ocupados   /   ")+FugaKeys::Name(EFugaAction::Trial2)+TEXT(" para limpar"));
}

bool FFugaBlockShop::Available(const AFugaCharacter& P)
{
    const auto* PS=P.GetPlayerState<AFugaPlayerState>();
    return P.OnFootNow() && !P.HasCase() && PS && PS->Profile!=FugaCity::Civil;
}

bool FFugaBlockShop::EmptyHands(const AFugaCharacter& P)
{
    if (P.bHolstered && !P.Utility) return true;
    if (P.GetWorld() && P.GetWorld()->GetAuthGameMode<AFugaHomeMode>()) return true;
    const auto* S=For(P);
    if (!S || P.Utility) return false;
    const int32 Current=P.DesignIndex();
    if (S->bLab)
    {
        const auto* PC=Cast<AFugaPlayerController>(P.GetController());
        return !PC || !PC->FieldOwnsDesign(Current);
    }
    return S->Selected!=Current;
}

void FFugaBlockShop::SetView(AFugaPlayerController& PC,EView Next)
{
    if (Next==View) return;
    View=Next;
    if (Open())
    {
        if (auto* P=Cast<AFugaCharacter>(PC.GetPawn())) P->SuspendMatchInput();
        Row=View==EView::Cars ? 0 : FMath::Max(0,View==EView::Shop ? Selected : Slots.IndexOfByKey(Selected));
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
    P.bCompact=false;
    P.bHolstered=false;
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
    if (bLab && PC.AdminMode())
    {
        if (FugaKeys::Is(EFugaAction::YardCars,Key) || FugaKeys::Is(EFugaAction::YardShop,Key))
        {
            const EView Target=FugaKeys::Is(EFugaAction::YardCars,Key) ? EView::Cars : EView::Shop;
            SetView(PC,View==Target ? EView::Closed : Target);
            return true;
        }
        if (!Open() && AtCars(*P) && FugaKeys::Is(EFugaAction::Use,Key))
        {
            SetView(PC,EView::Cars);
            return true;
        }
        if (View==EView::Cars)
        {
            constexpr int32 Count=AFugaCar::LastGarageCar+1;
            if (Key==EKeys::Escape || FugaKeys::Is(EFugaAction::Use,Key)) SetView(PC,EView::Closed);
            else if (Key==EKeys::Left || Key==EKeys::Up || Key==EKeys::MouseScrollUp) Row=(Row+Count-1)%Count;
            else if (Key==EKeys::Right || Key==EKeys::Down || Key==EKeys::MouseScrollDown) Row=(Row+1)%Count;
            else if (Key==EKeys::Enter) BuyCar(PC);
            else if (Key==EKeys::LeftMouseButton)
            {
                const auto Pt=Cursor(PC);
                if (Inside(Pt,776,552,240,48)) SetView(PC,EView::Closed);
                for (int32 I=0;I<Count;++I)
                    if (Inside(Pt,136+CarStep*I,164,CarWidth,285)) { Row=I; BuyCar(PC); break; }
            }
            return true;
        }
    }
    const int32 Slot=Shortcut(Key);
    // The wheel always scrolls an open panel. Outside, the chosen keys cycle the gear.
    const bool Next=Open() ? Key==EKeys::MouseScrollDown : FugaKeys::Is(EFugaAction::NextItem,Key);
    const bool Back=Open() ? Key==EKeys::MouseScrollUp : FugaKeys::Is(EFugaAction::PreviousItem,Key);
    if (!Open())
    {
        if (FugaKeys::Is(EFugaAction::Use,Key) && Near(*P)) SetView(PC,EView::Shop);
        else if (bLab) return false;
        else if (FugaKeys::Is(EFugaAction::Inventory,Key)) SetView(PC,EView::Inventory);
        else if (P->Utility) return false; // Caldeira handles its own selection.
        else if (Slot!=INDEX_NONE)
        {
            if (Slots.IsValidIndex(Slot))
            {
                const int32 Id=Slots[Slot];
                const bool bSame=Selected==Id;
                Select(Id,*P);
                if (Id<Estaleiro::Count && Id==P->DesignIndex())
                    P->SelectDesign(uint8(Id),bSame);
            }
        }
        else if (FugaKeys::Is(EFugaAction::Swap,Key)) Select(Previous,*P);
        else if (Next || Back)
        {
            const int32 I=Slots.IndexOfByKey(Selected);
            if (I!=INDEX_NONE) Select(Slots[(I+Slots.Num()+(Next?1:-1))%Slots.Num()],*P);
        }
        else return false;
        return true;
    }

    const bool Buying=View==EView::Shop;
    if (Key==EKeys::Escape || FugaKeys::Is(EFugaAction::Use,Key) ||
        FugaKeys::Is(EFugaAction::Inventory,Key) || (Buying && !bLab && !Near(*P)))
        SetView(PC,EView::Closed);
    else if (Key==EKeys::Down || Next) Row=(Row+1)%ShopItemCount;
    else if (Key==EKeys::Up || Back) Row=(Row+ShopItemCount-1)%ShopItemCount;
    else if (Key==EKeys::Left || Key==EKeys::Right) Row=(Row+ShopItemCount/2)%ShopItemCount;
    else if (Slot!=INDEX_NONE && !bLab)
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
        const bool bNewPurchase=Buying && !Slots.Contains(Row);
        if (bLab)
        {
            if (PC.EquipPatioItem(*P,Row))
            {
                Slots.AddUnique(Row);
                Selected=Row;
                if (bNewPurchase) FugaSfx::PurchaseCue(&PC);
                else FugaSfx::MenuCue(&PC,true);
            }
            else PC.CityNotice(TEXT("Sem espaço na mochila"));
            return true;
        }
        if (Buying) Slots.AddUnique(Row);
        else if (!Slots.IsValidIndex(Row)) return true;
        Select(Buying ? Row : Slots[Row],*P);
        if (bNewPurchase) { FugaSfx::PurchaseCue(&PC); return true; }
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
    const auto Cyan=Paint(0x4AD8E8);
    B.Say(bLab ? TEXT("PÁTIO DA FOZ     /     ADMIN") : TEXT("DOCA 09     /     SIMULAÇÃO"),X+136,Y+76,14,Cyan);
    const auto Image=[&](bool Car,int32 Id,float Left,float Top,float Width,float Height)
    {
        auto* Tex=Car ? (CarPhotos.IsValidIndex(Id) ? CarPhotos[Id].Get() : nullptr) : ItemPhoto(Id);
        if (!Tex) return;
        const float RW=Tex->GetSizeX(),RH=Tex->GetSizeY();
        const float K=FMath::Min(Width/RW,Height/RH);
        B.HUD.DrawTexture(Tex,(Left+(Width-K*RW)*.5f)*B.Scale,(Top+(Height-K*RH)*.5f)*B.Scale,
            K*RW*B.Scale,K*RH*B.Scale,0,0,1,1,FLinearColor::White);
    };
    if (View==EView::Cars)
    {
        B.Say(TEXT("Comprar carro"),X+134,Y+111,34,Paper);
        B.Say(TEXT("Saldo ilimitado"),X+1016,Y+94,20,Cyan,255,2);
        static const TCHAR* Models[]={TEXT("Desportivo"),TEXT("Compacto"),TEXT("Furgão"),TEXT("Todo-o-terreno"),TEXT("SUV"),TEXT("Berlina")};
        static_assert(UE_ARRAY_COUNT(Models)==AFugaCar::LastGarageCar+1);
        for (int32 I=0;I<UE_ARRAY_COUNT(Models);++I)
        {
            const float L=X+136+CarStep*I,U=L+CarWidth*.5f;
            const bool Focus=I==Row || Inside(Pt,L-X,164,CarWidth,285);
            B.Panel(L,Y+164,CarWidth,285,Paint(0x203547),9);
            if (Focus) B.Frame(L,Y+164,CarWidth,285,Cyan,2);
            B.Say(FString::Printf(TEXT("0%d"),I+1),L+14,Y+187,15,Cyan);
            Image(true,I,L+4,Y+207,CarWidth-8,119);
            B.Say(AFugaCar::FleetName(I),U,Y+342,23,Paper,CarWidth-10,1);
            B.Say(Models[I],U,Y+368,15,Haze,CarWidth-10,1);
            B.Panel(L+12,Y+396,CarWidth-24,38,Focus ? Cyan : Night,6);
            B.Say(TEXT("Comprar"),U,Y+415,17,Focus ? Night : Paper,CarWidth-30,1);
        }
        B.Say(TEXT("Entrega no primeiro lugar livre.   ")+FugaKeys::Name(EFugaAction::Trial2)+TEXT("   Limpar carros"),X+136,Y+490,17,Paper,860);
        B.Say(TEXT("Setas e Enter ou clique para comprar"),X+136,Y+576,16,Haze,590);
        B.Panel(X+776,Y+552,240,48,Inside(Pt,776,552,240,48) ? Paper : Cyan,5);
        B.Say(TEXT("Fechar     Esc"),X+896,Y+576,18,Night,215,1);
        return;
    }
    B.Say(Buying ? TEXT("Comprar equipamento") : TEXT("Inventário"),X+134,Y+108,34,Paper);
    B.Say(Buying ? TEXT("Saldo ilimitado") : FString::Printf(TEXT("%d de 10 atalhos"),Slots.Num()),
        X+1016,Y+83,20,Sand,255,2);
    B.Say(TEXT("Só nesta sessão"),X+1016,Y+109,16,Haze,232,2);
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
            B.Say(FString::Printf(TEXT("%s     Livre"),*Digit(I)),L+15,T+25,17,Color);
            continue;
        }
        const int32 Slot=Slots.IndexOfByKey(Id);
        Image(false,Id,L+3,T+2,79,47);
        B.Say(ItemName(Id),L+85,T+16,18,Color,136);
        B.Say(FString(TEXT("Arma   /   "))+Estaleiro::Designs[Id].Finish,
            L+85,T+36,12,On ? Night : Haze,134);
        if (Buying) B.Say(FString::Printf(TEXT("%d cr"),Prices[Id]),L+261,T+25,15,Color,80,1);
        const FString Action=Slot==INDEX_NONE ? TEXT("Comprar") : bLab ? (PC.FieldOwnsDesign(Id) ? TEXT("Equipado") : TEXT("Equipar")) :
            FString::Printf(TEXT("%s   ·   %s"),Id==Selected ? TEXT("Em uso") : TEXT("Equipar"),*Digit(Slot));
        if (Slot==INDEX_NONE) B.Panel(L+307,T+10,112,31,On ? Night : Paint(0x354D59),4);
        B.Say(Action,L+363,T+25,16,On && Slot!=INDEX_NONE ? Night : Sand,108,1);
    }
    if (bLab)
    {
        Image(false,Mouse==INDEX_NONE ? Row : Mouse,X+136,Y+438,194,105);
        B.Say(ItemName(Mouse==INDEX_NONE ? Row : Mouse),X+357,Y+473,23,Paper,420);
        B.Say(TEXT("A compra equipa a peça e guarda a anterior na mochila."),X+357,Y+509,16,Haze,655);
    }
    else
    {
    B.Say(Buying && Slots.Contains(Row) && Slots.Num()>1 ?
        TEXT("Para trocar a peça destacada de lugar, prime a tecla de outro lugar ocupado.") :
        Buying ? TEXT("Cada compra ocupa o próximo atalho livre.") :
        bLab ? FugaKeys::Name(EFugaAction::YardShop)+TEXT("   Comprar equipamento") : TEXT("Para comprar mais peças, visita a loja à direita, depois do carro."),X+136,Y+456,16,Paper,850);
    for (int32 I=0;I<ShopItemCount;++I)
    {
        const int32 Id=Slots.IsValidIndex(I) ? Slots[I] : INDEX_NONE;
        const bool Active=Id!=INDEX_NONE && Id==Selected;
        const float L=X+136+89*I;
        B.Panel(L,Y+476,79,51,Active ? Sand : Paint(0x081722),4);
        B.Say(Digit(I),L+39,Y+490,16,Active ? Night : Sand,74,1);
        B.Say(Id==INDEX_NONE ? TEXT("Livre") : ItemName(Id),L+39,Y+511,15,Active ? Night : Haze,74,1);
    }
    }
    B.Say(Buying ? TEXT("Usa o rato ou as setas e Enter para comprar ou equipar.") :
        TEXT("Seleciona uma peça com o rato ou com a sua tecla."),X+136,Y+576,16,Haze,600);
    B.Panel(X+776,Y+552,240,48,Inside(Pt,776,552,240,48) ? Paper : Sand,5);
    B.Say(TEXT("Fechar     Esc"),X+896,Y+576,18,Night,215,1);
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
        B.Say(bLab ? FugaKeys::Name(EFugaAction::YardShop)+TEXT("   Equipamento") : TEXT("Loja à direita, depois do carro"),W-72,H-63,18,Sand,320,2);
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
        FugaSlotArt::ItemGlyph(Id,
            [&](float A,float D,float E,float F){B.Box(U+A,V+D,E,F,Color);},
            [&](float A,float D,float E,float F,float T){B.Line(U+A,V+D,U+E,V+F,Color,T);},
            [&](float A,float D,float R){B.Shape(U+A,V+D,R,false,Color);});
        FFugaAmmoCard::For(P,Id).Draw(B,ItemName(Id),X,Y+72,138,Active,1.25f);
    }
}
