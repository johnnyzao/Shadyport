#include "ShadyportBlockShop.h"
#include "ShadyportHomeMode.h"
#include "ShadyportKeys.h"
#include "Engine/Texture2D.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "ShadyportCar.h"
#include "ShadyportBlock.h"
#include "ShadyportBrumaCanvas.h"
#include "ShadyportCity.h"
#include "ShadyportConnection.h"
#include "ShadyportEstaleiro.h"
#include "ShadyportGame.h"
#include "ShadyportSfx.h"
#include "ShadyportSlotArt.h"
#include "ShadyportAmmoCard.h"
#include "Engine/World.h"

namespace ShadyportDockStore
{
    constexpr float CarStep=890.f/(AShadyportCar::LastGarageCar+1), CarWidth=CarStep-10.f;
    constexpr int32 ShopItemCount=Estaleiro::Count;
    constexpr int32 Prices[]={1400,450,1100,2200,1650,950,1900};
    static_assert(ShopItemCount==7 && UE_ARRAY_COUNT(Prices)==ShopItemCount);
    FString Digit(int32 I) { return ShadyportKeys::Name(ShadyportKeys::Slot(I)); }
    int32 Shortcut(const FKey& Key)
    {
        const int32 Slot=ShadyportKeys::SlotOf(Key);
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
    FVector2D Cursor(const AShadyportPlayerController& PC)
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

void FShadyportBlockShop::PreloadCarPhotos()
{
    TArray<FSoftObjectPath> Paths;
    for (int32 Id=0;Id<=AShadyportCar::LastGarageCar;++Id)
    {
        Paths.Emplace(FString::Printf(TEXT("/Game/Shadyport/Art/Barro/HUD/Patio/T_Car_%d.T_Car_%d"),Id,Id));
        CarPhotos.Emplace(Paths.Last());
    }
    // Keep the textures resident until this yard session ends.
    CarPhotoLoad=UAssetManager::GetStreamableManager().RequestAsyncLoad(MoveTemp(Paths));
}

UTexture2D* FShadyportBlockShop::ItemPhoto(int32 Id)
{
    static TMap<int32,TWeakObjectPtr<UTexture2D>> Images;
    auto& Entry=Images.FindOrAdd(Id);
    if (!Entry.IsValid())
    {
        const FString Name=FString::Printf(TEXT("T_Item_%d"),Id);
        Entry=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Shadyport/Art/Barro/HUD/Patio/%s.%s"),*Name,*Name));
    }
    return Entry.Get();
}

FShadyportBlockShop* FShadyportBlockShop::For(const AShadyportCharacter& P)
{
    if (P.IsBot() || P.GetNetMode()!=NM_Standalone) return nullptr;
    const auto* GS=P.GetWorld()->GetGameState<AShadyportGameState>();
    return GS && GS->Block ? &GS->Block->Shop : nullptr;
}

bool FShadyportBlockShop::Near(const AShadyportCharacter& P)
{
    if (const auto* Shop=For(P); Shop && Shop->bLab)
        return FVector::Dist(P.GetActorLocation(),FShadyportBlock::Origin+EquipmentDesk+FVector(0,0,95))<340;
    const FVector Local=P.GetActorLocation()-FShadyportBlock::Origin-Counter;
    return Local.X<=0 && Local.X>=-288 && FMath::Abs(Local.Y)<164 && FMath::Abs(Local.Z-95)<105;
}

bool FShadyportBlockShop::AtCars(const AShadyportCharacter& P) const
{
    return bLab && FVector::Dist(P.GetActorLocation(),FShadyportBlock::Origin+CarDesk+FVector(0,0,95))<340;
}

void FShadyportBlockShop::ClearFleet()
{
    for (auto& Car:Fleet) if (Car.IsValid()) Car->Destroy();
    Fleet.Reset();
}

void FShadyportBlockShop::BuyCar(AShadyportPlayerController& PC)
{
    if (!PC.AdminMode() || !bLab || Row<0 || Row>AShadyportCar::LastGarageCar) return;
    auto* World=PC.GetWorld();
    auto& Lab=*World->GetGameState<AShadyportGameState>()->Block;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(PatioDelivery),false);
    for (int32 I : {2,1,3,0,4})
    {
        const FVector Spot=FShadyportBlock::Origin+FVector(-2300,-1320+660*I,73);
        if (AShadyportCar::IsParkingBlocked(*World,Row,Spot,Query)) continue;
        auto* Car=World->SpawnActor<AShadyportCar>(Spot,FRotator::ZeroRotator);
        if (!Car) continue;
        if (!Car->SelectFleetCar(Row))
        {
            Car->Destroy();
            SetView(PC,EView::Closed);
            Lab.Announce(World,TEXT("Model unavailable"));
            return;
        }
        Car->SetGarageHome(Spot);
        Car->SetActorLocationAndRotation(Spot,FRotator::ZeroRotator);
        Car->ResetMotion();
        Fleet.Add(Car);
        ShadyportSfx::PurchaseCue(&PC);
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PATIO car=%d bay=%d"),Row,I+1);
        SetView(PC,EView::Closed);
        Lab.Announce(World,FString::Printf(TEXT("%s   /   Spot 0%d"),Car->FleetName(),I+1));
        return;
    }
    SetView(PC,EView::Closed);
    Lab.Announce(World,TEXT("Spots occupied   /   ")+ShadyportKeys::Name(EShadyportAction::Trial2)+TEXT(" to clear"));
}

bool FShadyportBlockShop::Available(const AShadyportCharacter& P)
{
    const auto* PS=P.GetPlayerState<AShadyportPlayerState>();
    return P.OnFootNow() && !P.HasCase() && PS && PS->Profile!=ShadyportCity::Civil;
}

bool FShadyportBlockShop::EmptyHands(const AShadyportCharacter& P)
{
    if (P.bHolstered && !P.Utility) return true;
    if (P.GetWorld() && P.GetWorld()->GetAuthGameMode<AShadyportHomeMode>()) return true;
    const auto* S=For(P);
    if (!S || P.Utility) return false;
    const int32 Current=P.DesignIndex();
    if (S->bLab)
    {
        const auto* PC=Cast<AShadyportPlayerController>(P.GetController());
        return !PC || !PC->FieldOwnsDesign(Current);
    }
    return S->Selected!=Current;
}

void FShadyportBlockShop::SetView(AShadyportPlayerController& PC,EView Next)
{
    if (Next==View) return;
    View=Next;
    if (Open())
    {
        if (auto* P=Cast<AShadyportCharacter>(PC.GetPawn())) P->SuspendMatchInput();
        Row=View==EView::Cars ? 0 : FMath::Max(0,View==EView::Shop ? Selected : Slots.IndexOfByKey(Selected));
    }
    PC.FlushPressedKeys();
    PC.bShowMouseCursor=Open();
    if (Open()) PC.SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)
        .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    else PC.SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
}

void FShadyportBlockShop::Reset(AShadyportPlayerController& PC,AShadyportCharacter& P)
{
    SetView(PC,EView::Closed);
    Slots.Reset();
    Selected=Previous=INDEX_NONE;
    P.bCompact=false;
    P.bHolstered=false;
    P.PrimaryDesign=0;
}

void FShadyportBlockShop::Select(int32 Id,AShadyportCharacter& P)
{
    if (!Slots.Contains(Id) || !Available(P)) return;
    if (P.Utility) P.ServerUtility(0);
    if (Selected==Id) return;
    Previous=Selected;
    Selected=Id;
    P.ReloadUntil=0;
    P.EquipUntil=0;
}

bool FShadyportBlockShop::Input(AShadyportPlayerController& PC,const FKey& Key)
{
    using namespace ShadyportDockStore;
    auto* P=Cast<AShadyportCharacter>(PC.GetPawn());
    if (!P || !Available(*P))
    {
        if (Open()) { SetView(PC,EView::Closed); return true; }
        return false;
    }
    if (bLab && PC.AdminMode())
    {
        if (ShadyportKeys::Is(EShadyportAction::YardCars,Key) || ShadyportKeys::Is(EShadyportAction::YardShop,Key))
        {
            const EView Target=ShadyportKeys::Is(EShadyportAction::YardCars,Key) ? EView::Cars : EView::Shop;
            SetView(PC,View==Target ? EView::Closed : Target);
            return true;
        }
        if (!Open() && AtCars(*P) && ShadyportKeys::Is(EShadyportAction::Use,Key))
        {
            SetView(PC,EView::Cars);
            return true;
        }
        if (View==EView::Cars)
        {
            constexpr int32 Count=AShadyportCar::LastGarageCar+1;
            if (Key==EKeys::Escape || ShadyportKeys::Is(EShadyportAction::Use,Key)) SetView(PC,EView::Closed);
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
    const bool Next=Open() ? Key==EKeys::MouseScrollDown : ShadyportKeys::Is(EShadyportAction::NextItem,Key);
    const bool Back=Open() ? Key==EKeys::MouseScrollUp : ShadyportKeys::Is(EShadyportAction::PreviousItem,Key);
    if (!Open())
    {
        if (ShadyportKeys::Is(EShadyportAction::Use,Key) && Near(*P)) SetView(PC,EView::Shop);
        else if (bLab) return false;
        else if (ShadyportKeys::Is(EShadyportAction::Inventory,Key)) SetView(PC,EView::Inventory);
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
        else if (ShadyportKeys::Is(EShadyportAction::Swap,Key)) Select(Previous,*P);
        else if (Next || Back)
        {
            const int32 I=Slots.IndexOfByKey(Selected);
            if (I!=INDEX_NONE) Select(Slots[(I+Slots.Num()+(Next?1:-1))%Slots.Num()],*P);
        }
        else return false;
        return true;
    }

    const bool Buying=View==EView::Shop;
    if (Key==EKeys::Escape || ShadyportKeys::Is(EShadyportAction::Use,Key) ||
        ShadyportKeys::Is(EShadyportAction::Inventory,Key) || (Buying && !bLab && !Near(*P)))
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
                if (bNewPurchase) ShadyportSfx::PurchaseCue(&PC);
                else ShadyportSfx::MenuCue(&PC,true);
            }
            else PC.CityNotice(TEXT("No space in backpack"));
            return true;
        }
        if (Buying) Slots.AddUnique(Row);
        else if (!Slots.IsValidIndex(Row)) return true;
        Select(Buying ? Row : Slots[Row],*P);
        if (bNewPurchase) { ShadyportSfx::PurchaseCue(&PC); return true; }
        ShadyportSfx::MenuCue(&PC,true);
    }
    return true;
}

void FShadyportBlockShop::Draw(const ShadyportHUDCanvas::FClay& Board,const AShadyportPlayerController& PC) const
{
    using namespace ShadyportDockStore;
    using namespace ShadyportHUDCanvas;
    const FBruma B{Board};
    const float X=(B.Canvas.SizeX/B.Scale-1152)*.5f,Y=(B.Canvas.SizeY/B.Scale-684)*.5f;
    const auto Pt=Cursor(PC);
    const int32 Mouse=Hover(Pt);
    const bool Buying=View==EView::Shop;
    B.Box(0,0,B.Canvas.SizeX/B.Scale,B.Canvas.SizeY/B.Scale,Paint(0x04101A,.55f));
    B.Panel(X+109,Y+43,934,585,Paint(0x10232E,.97f),12);
    const auto Cyan=Paint(0x4AD8E8);
    B.Say(bLab ? TEXT("RIVERMOUTH YARD     /     ADMIN") : TEXT("DOCK 09     /     SIMULATION"),X+136,Y+76,14,Cyan);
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
        B.SayTitle(TEXT("Buy car"),X+134,Y+111,34,Paper);
        B.Say(TEXT("Unlimited balance"),X+1016,Y+94,20,Cyan,255,2);
        static const TCHAR* Models[]={TEXT("Sports car"),TEXT("Compact"),TEXT("Van"),TEXT("Off-road"),TEXT("SUV"),TEXT("Sedan")};
        static_assert(UE_ARRAY_COUNT(Models)==AShadyportCar::LastGarageCar+1);
        for (int32 I=0;I<UE_ARRAY_COUNT(Models);++I)
        {
            const float L=X+136+CarStep*I,U=L+CarWidth*.5f;
            const bool Focus=I==Row || Inside(Pt,L-X,164,CarWidth,285);
            B.Panel(L,Y+164,CarWidth,285,Paint(0x203547),9);
            if (Focus) B.Frame(L,Y+164,CarWidth,285,Cyan,2);
            B.Say(FString::Printf(TEXT("0%d"),I+1),L+14,Y+187,15,Cyan);
            Image(true,I,L+4,Y+207,CarWidth-8,119);
            B.Say(AShadyportCar::FleetName(I),U,Y+342,23,Paper,CarWidth-10,1);
            B.Say(Models[I],U,Y+368,15,Haze,CarWidth-10,1);
            B.Panel(L+12,Y+396,CarWidth-24,38,Focus ? Cyan : Night,6);
            B.Say(TEXT("Buy"),U,Y+415,17,Focus ? Night : Paper,CarWidth-30,1);
        }
        B.SayNote(TEXT("Delivered to the first free spot.   ")+ShadyportKeys::Name(EShadyportAction::Trial2)+TEXT("   Clear cars"),X+136,Y+490,17,Paper,860);
        B.SayNote(TEXT("Arrows and Enter, or click, to buy"),X+136,Y+576,16,Haze,590);
        B.Panel(X+776,Y+552,240,48,Inside(Pt,776,552,240,48) ? Paper : Cyan,5);
        B.Say(TEXT("Close     Esc"),X+896,Y+576,18,Night,215,1);
        return;
    }
    B.SayTitle(Buying ? TEXT("Buy equipment") : TEXT("Inventory"),X+134,Y+108,34,Paper);
    B.Say(Buying ? TEXT("Unlimited balance") : FString::Printf(TEXT("%d of 10 shortcuts"),Slots.Num()),
        X+1016,Y+83,20,Sand,255,2);
    B.Say(TEXT("This session only"),X+1016,Y+109,16,Haze,232,2);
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
            B.Say(FString::Printf(TEXT("%s     Empty"),*Digit(I)),L+15,T+25,17,Color);
            continue;
        }
        const int32 Slot=Slots.IndexOfByKey(Id);
        Image(false,Id,L+3,T+2,79,47);
        B.Say(ItemName(Id),L+85,T+16,18,Color,136);
        B.Say(FString(TEXT("Weapon   /   "))+Estaleiro::Designs[Id].Finish,
            L+85,T+36,12,On ? Night : Haze,134);
        if (Buying) B.Say(FString::Printf(TEXT("%d cr"),Prices[Id]),L+261,T+25,15,Color,80,1);
        const FString Action=Slot==INDEX_NONE ? TEXT("Buy") : bLab ? (PC.FieldOwnsDesign(Id) ? TEXT("Equipped") : TEXT("Equip")) :
            FString::Printf(TEXT("%s   ·   %s"),Id==Selected ? TEXT("In use") : TEXT("Equip"),*Digit(Slot));
        if (Slot==INDEX_NONE) B.Panel(L+307,T+10,112,31,On ? Night : Paint(0x354D59),4);
        B.Say(Action,L+363,T+25,16,On && Slot!=INDEX_NONE ? Night : Sand,108,1);
    }
    if (bLab)
    {
        Image(false,Mouse==INDEX_NONE ? Row : Mouse,X+136,Y+438,194,105);
        B.Say(ItemName(Mouse==INDEX_NONE ? Row : Mouse),X+357,Y+473,23,Paper,420);
        B.SayNote(TEXT("Buying equips the item and stores the previous one in your backpack."),X+357,Y+509,16,Haze,655);
    }
    else
    {
    B.SayNote(Buying && Slots.Contains(Row) && Slots.Num()>1 ?
        TEXT("To move the highlighted item, press the key of another occupied slot.") :
        Buying ? TEXT("Each purchase takes the next free shortcut.") :
        bLab ? ShadyportKeys::Name(EShadyportAction::YardShop)+TEXT("   Buy equipment") : TEXT("To buy more items, visit the shop on the right, past the car."),X+136,Y+456,16,Paper,850);
    for (int32 I=0;I<ShopItemCount;++I)
    {
        const int32 Id=Slots.IsValidIndex(I) ? Slots[I] : INDEX_NONE;
        const bool Active=Id!=INDEX_NONE && Id==Selected;
        const float L=X+136+89*I;
        B.Panel(L,Y+476,79,51,Active ? Sand : Paint(0x081722),4);
        B.Say(Digit(I),L+39,Y+490,16,Active ? Night : Sand,74,1);
        B.Say(Id==INDEX_NONE ? TEXT("Empty") : ItemName(Id),L+39,Y+511,15,Active ? Night : Haze,74,1);
    }
    }
    B.SayNote(Buying ? TEXT("Use the mouse, or arrows and Enter, to buy or equip.") :
        TEXT("Select an item with the mouse or its key."),X+136,Y+576,16,Haze,600);
    B.Panel(X+776,Y+552,240,48,Inside(Pt,776,552,240,48) ? Paper : Sand,5);
    B.Say(TEXT("Close     Esc"),X+896,Y+576,18,Night,215,1);
}

void FShadyportBlockShop::DrawGear(const ShadyportHUDCanvas::FBruma& B,const AShadyportCharacter& P) const
{
    using namespace ShadyportDockStore;
    using namespace ShadyportHUDCanvas;
    const float W=B.Canvas.SizeX/B.Scale,H=B.Canvas.SizeY/B.Scale;
    if (P.Ride || P.HasCase() || P.Utility) return;
    if (Slots.IsEmpty())
    {
        B.Say(TEXT("Empty hands"),W-72,H-93,24,Paper,260,2);
        B.Say(bLab ? ShadyportKeys::Name(EShadyportAction::YardShop)+TEXT("   Equipment") : TEXT("Shop on the right, past the car"),W-72,H-63,18,Sand,320,2);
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
        ShadyportSlotArt::ItemGlyph(Id,
            [&](float A,float D,float E,float F){B.Box(U+A,V+D,E,F,Color);},
            [&](float A,float D,float E,float F,float T){B.Line(U+A,V+D,U+E,V+F,Color,T);},
            [&](float A,float D,float R){B.Shape(U+A,V+D,R,false,Color);});
        FShadyportAmmoCard::For(P,Id).Draw(B,ItemName(Id),X,Y+72,138,Active,1.25f);
    }
}
