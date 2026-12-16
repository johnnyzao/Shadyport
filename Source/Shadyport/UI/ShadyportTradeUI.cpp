#include "ShadyportTrade.h"
#include "ShadyportKeys.h"
#include "ShadyportConnection.h"
#include "ShadyportGame.h"
#include "ShadyportBrumaCanvas.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"

namespace
{
    constexpr int32 First[]={1,6,11,14,20};
    const TCHAR* const Tabs[]={TEXT("Backpacks"),TEXT("Vests"),TEXT("Utilities"),TEXT("Consumables")};
    const TCHAR* const Info[]={
        TEXT("Two pockets available."),TEXT("4 slots · First Wrap in 1.5 s"),
        TEXT("5 slots · Messenger bag"),TEXT("6 slots · Hiking backpack"),
        TEXT("8 slots · Above 6, using items takes 0.5 s longer"),
        TEXT("5 slots · The first Dockhand takes only 1"),
        TEXT("Common · full protection with 4 plates"),TEXT("Common · full protection with 4 plates"),
        TEXT("Rare · full protection with 3 plates"),TEXT("Epic · full protection with 2 plates"),
        TEXT("Legendary · full protection with one plate"),
        TEXT("Group signal not available yet"),TEXT("Group voice not available yet"),
        TEXT("Shows the way to the dock outside the map"),TEXT("Repairs a stopped car in 6 s"),
        TEXT("Cuts the wait between coffees by 15 s"),TEXT("Restores 15 health in 2 s"),
        TEXT("Restores 30 health over 12 s"),TEXT("Restores full health in 5 s"),
        TEXT("8% faster sprint for 15 s"),TEXT("One plate for any vest")
    };
    constexpr int32 Rarity[]={0,0,1,2,3,4,0,0,2,3,4,2,4,3,0,0,1,2,3,0};
    const TCHAR* const Levels[]={TEXT("Common"),TEXT("Uncommon"),TEXT("Rare"),TEXT("Epic"),TEXT("Legendary")};
    TArray<int32,TInlineAllocator<8>> Rows(const AShadyportPlayerController& User)
    {
        TArray<int32,TInlineAllocator<8>> Items;
        if (User.bShop)
        {
            for (int32 I=First[User.ShopTab];I<First[User.ShopTab+1];++I) Items.Add(I);
        }
        else
            for (int32 I=ShadyportTrade::Escuta;I<ShadyportTrade::Count;++I)
                if (ShadyportTrade::Amount(User.Wallet.Carry,I)) Items.Add(I);
        return Items;
    }
    const TCHAR* Action(const AShadyportPlayerController& User,int32 Id)
    {
        using namespace ShadyportTrade;
        if (!Id) return TEXT("Close");
        if (!User.bShop) return Id<=Norteiro ? TEXT("View") : TEXT("Use");
        const auto& Account=User.Wallet;
        if (Id==Account.Pack || Id==Account.Vest) return TEXT("Equipped");
        if (Account.Has(Id)) return TEXT("Equip");
        if (Amount(Account.Reserve,Id)) return TEXT("Collect");
        if (Id<=Norteiro && Amount(Account.Carry,Id)) return TEXT("In cargo");
        return Wear(Id) ? TEXT("Buy and equip") : TEXT("Buy");
    }
}

const TCHAR* ShadyportTrade::ItemName(int Id)
{
    static const TCHAR* const Names[]={
        TEXT("Pockets"),TEXT("Drybag"),TEXT("Courier"),TEXT("Expedition"),TEXT("Saddle"),TEXT("Carry-On"),
        TEXT("Fishmarket"),TEXT("Harbor"),TEXT("Shift##vest"),TEXT("Lookout"),TEXT("Riverside"),
        TEXT("Comms"),TEXT("Pathfinder"),TEXT("Dockhand"),TEXT("Spring"),TEXT("Wrap"),
        TEXT("Tin"),TEXT("Station 9"),TEXT("Midnight"),TEXT("Armor plate")
    };
    return Names[Valid(Id) ? Id : 0];
}

void AShadyportPlayerController::ClientMarket_Implementation()
{
    if (!SettingsOpen() && !MapOpen() && bHasBase)
    {
        CloseFieldInventory();
        TradeMenu(true,false);
    }
}

void AShadyportPlayerController::TradeMenu(bool Shop,bool Bag)
{
    bShop=Shop;
    bBagMenu=Bag;
    ShopRow=ShopTab=0;
    MessageUntil=0;
    if (Trading())
        if (auto* P=Cast<AShadyportCharacter>(GetPawn())) P->SuspendMatchInput();
    FlushPressedKeys();
    bShowMouseCursor=Trading();
    if (Trading())
        SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    else SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
}

void AShadyportPlayerController::TradeInput(FKey Key)
{
    if (Key==EKeys::Escape || ShadyportKeys::Is(EShadyportAction::Inventory,Key) || ShadyportKeys::Is(EShadyportAction::Use,Key))
    {
        TradeMenu(false,false); return;
    }
    const auto Items=Rows(*this);
    const int32 N=Items.Num();
    if (bShop && (Key==EKeys::Right || Key==EKeys::Left))
    {
        ShopTab=(ShopTab+(Key==EKeys::Right ? 1 : 3))%4;
        ShopRow=0;
        return;
    }
    if (Key==EKeys::Up || Key==EKeys::Down)
    {
        if (N) ShopRow=(ShopRow+(Key==EKeys::Up ? N-1 : 1))%N;
        return;
    }
    if (Key==EKeys::LeftMouseButton)
    {
        float X=0,Y=0;
        int32 W=0,H=0;
        if (!GetMousePosition(X,Y)) return;
        GetViewportSize(W,H);
        const float Scale=FMath::Min(W/1152.f,H/684.f);
        if (Scale<=0) return;
        X=(X-W*.5f)/Scale+425; Y=(Y-H*.5f)/Scale+283;
        if (X>785 && Y<74) { TradeMenu(false,false); return; }
        if (bShop && Y>=90 && Y<=134 && X>=32 && X<816)
        {
            ShopTab=FMath::Clamp(int32((X-32)/196),0,3); ShopRow=0; return;
        }
        if (X>=32 && X<475 && Y>=155 && Y<155+N*(bShop ? 47 : 38))
        {
            ShopRow=int32((Y-155)/(bShop ? 47 : 38)); return;
        }
        if (Y<464 || Y>516) return;
        if (X>=535 && X<818) Key=EKeys::Enter;
        else if (X>=325 && X<515) Key=EKeys::BackSpace;
        else return;
    }
    if (Key!=EKeys::Enter && Key!=EKeys::BackSpace) return;
    if (!Items.IsValidIndex(ShopRow)) { TradeMenu(false,false); return; }
    const int32 Id=Items[ShopRow];
    if (bShop) ServerTrade(Id,Key==EKeys::BackSpace,false);
    else if (Key==EKeys::Enter)
    {
        TradeMenu(false,false);
        ServerTrade(Id,false,true);
    }
}

void ShadyportTrade::Draw(const ShadyportHUDCanvas::FClay& B,const AShadyportPlayerController& User,AShadyportCharacter* Runner,float W,float H)
{
    using namespace ShadyportHUDCanvas;
    const auto& A=User.Wallet;
    const auto G=User.Goods();
    const int32 Used=A.Used()+G.Load();
    const double Now=User.GetWorld()->GetGameState()->GetServerWorldTimeSeconds();
    const bool Notice=User.GetWorld()->GetTimeSeconds()<User.MessageUntil;
    const float CX=W*.5f;
    if (!User.Trading())
    {
        const auto Here=Runner->GetActorLocation();
        const auto* PS=Runner->GetPlayerState<AShadyportPlayerState>();
        const bool Thief=PS && PS->Profile==ShadyportCity::Thief;
        const FString Summary=FString::Printf(TEXT("%s   %d/%d"),ItemName(A.Pack),Used,A.Capacity());
        const FBruma Scene{B};
        const float Right=W-73.f*FMath::Min(B.Canvas.SizeX/1600.f,B.Canvas.SizeY/900.f)/B.Scale;
        Scene.Say(Summary,Right,124,15,Paper,235,2);
        if (G.Any()) Scene.Say(FString::Printf(TEXT("To sell   %d cr"),G.Value()),Right,146,15,Sand,234,2);
        if (Amount(A.Carry,Norteiro))
        {
            const FVector Delta=User.GetWorld()->GetGameState<AShadyportGameState>()->Pier-Here;
            B.Icon(Pointer,CX-51,96,32,Delta.Rotation().Yaw-User.GetControlRotation().Yaw);
            B.Label(FString::Printf(TEXT("Dock  %.0f m"),Delta.Size()/100),CX-28,96,16,Mint,124);
        }
        FString Prompt;
        if (User.Applying) Prompt=FString::Printf(TEXT("%s   /   %.1f s"),ItemName(User.Applying),FMath::Max(0.,User.ApplyEnd-Now));
        else if (User.SaleStart>=0) Prompt=FString::Printf(TEXT("Selling at the dock   /   %d cr"),G.Value());
        else if (ShadyportCity::AtCounter(Here,ShadyportCity::Market)) Prompt=TEXT("Tide House   /   Buy equipment");
        else if (Thief && AShadyportConsignment::Nearby(Runner)) Prompt=TEXT("Pick up dropped goods");
        else if (Thief && ShadyportCity::AtCounter(Here,ShadyportCity::Raids[0])) Prompt=TEXT("Rob the fabric shop   /   Silk   ·   1 slot");
        else if (Thief && ShadyportCity::AtCounter(Here,ShadyportCity::Raids[1])) Prompt=TEXT("Rob the jewelry store   /   Watch   ·   2 slots");
        if (!Prompt.IsEmpty() && !Notice && Runner->OnFootNow())
        {
            B.Panel(CX-225,H-150,450,54,Night.CopyWithNewOpacity(.72f),3);
            B.Label(Prompt,CX,H-123,17,Ivory,413,true,true);
            if (User.SaleStart>=0) B.Bar(CX-184,H-106,368,4,FMath::Clamp(float(Now-User.SaleStart)/2,0.f,1.f),Mint);
        }
        return;
    }
    const float X=CX-425,Y=H*.5f-283;
    const bool Shop=User.bShop;
    const auto Items=Rows(User);
    const int32 Id=Items.IsValidIndex(User.ShopRow) ? Items[User.ShopRow] : 0;
    const FLinearColor Tints[]={Ivory,Mint,Blue,Paint(0xD9B3FC),Paint(0xFFBB69)};
    B.Shade();
    B.Panel(X,Y,850,566,Paint(0x112A38,.97f),22);
    B.Label(Shop ? TEXT("Tide House") : TEXT("Your cargo"),X+33,Y+43,31,Ivory,410,false,true);
    B.Label(FString::Printf(TEXT("%d credits"),A.Credits),X+660,Y+43,22,Yellow,232,true,true);
    B.Label(TEXT("×"),X+813,Y+42,30,Muted,28,true);
    if (Shop)
    {
        for (int I=0;I<4;++I)
        {
            const float Left=X+32+I*196;
            B.Label(Tabs[I],Left+94,Y+110,18,User.ShopTab==I ? Yellow : Muted,180,true,true);
            B.Line(Left,Y+134,Left+191,Y+134,User.ShopTab==I ? Yellow : Slate,3);
        }
    }
    else
    {
        B.Label(FString::Printf(TEXT("%s    ·    %s    ·    %d of %d slots"),ItemName(A.Pack),
            A.Vest ? ItemName(A.Vest) : TEXT("No vest"),Used,A.Capacity()),X+33,Y+107,20,Mint,760);
        if (Items.IsEmpty()) B.Label(TEXT("No personal items."),X+34,Y+184,18,Muted,416);
    }
    for (int I=0;I<Items.Num();++I)
    {
        const int J=Items[I],Step=Shop ? 47 : 38;
        const float Top=Y+155+I*Step;
        const bool Current=I==User.ShopRow;
        if (Current) B.Panel(X+32,Top,442,Step-4,Paint(0x2F5160),10);
        B.Shape(X+53,Top+Step*.5f-2,5,true,Tints[Rarity[J]]);
        B.Label(ItemName(J),X+74,Top+Step*.5f-2,19,Current ? Ivory : Muted,209,false,Current);
        const bool Worn=J==A.Pack || J==A.Vest;
        const FString Tag=!Shop ? FString::Printf(TEXT("× %d"),Amount(A.Carry,J)) :
            Worn ? TEXT("Equipped") : A.Has(J) ? TEXT("Purchased") : Amount(A.Reserve,J) ?
            FString::Printf(TEXT("Reserve × %d"),Amount(A.Reserve,J)) : J<=Norteiro && Amount(A.Carry,J) ?
            TEXT("In cargo") : FString::Printf(TEXT("%d cr"),Price[J]);
        B.Label(Tag,X+392,Top+Step*.5f-2,16,Worn ? Mint : Ivory,146,true);
    }
    B.Line(X+492,Y+155,X+492,Y+435,Slate,1);
    B.Label(Id ? Levels[Rarity[Id]] : TEXT("Cargo"),X+516,Y+176,16,Tints[Rarity[Id]],279);
    B.Label(Id ? ItemName(Id) : TEXT("Goods"),X+516,Y+211,27,Ivory,290,false,true);
    if (Id) B.Label(Info[Id],X+516,Y+251,17,Ivory,298);
    if (Id>=Lota && Id<=Ribeira)
        B.Label(Walk(Id) ? TEXT("You can put it on while walking") : TEXT("Stop to put on the vest"),X+516,Y+281,16,Muted,296);
    if (Id>=Escuta)
        B.Label(FString::Printf(TEXT("%d slots each   ·   Carrying %d"),Size[Id-Escuta],Amount(A.Carry,Id)),X+516,Y+281,16,Muted,290);
    B.Label(FString::Printf(TEXT("%s   ·   %d / %d"),ItemName(A.Pack),Used,A.Capacity()),X+516,Y+329,18,Ivory,290,false,true);
    for (int I=0;I<A.Capacity();++I)
        B.Panel(X+516+I*31,Y+349,26,10,I<A.Used() ? Mint : I<Used ? Yellow : Slate,3);
    B.Label(FString::Printf(TEXT("Silk × %d     Watches × %d"),G.Cloth,G.Watches),X+516,Y+391,16,Muted,290);
    B.Label(FString::Printf(TEXT("Dock sale   ·   %d cr"),G.Value()),X+516,Y+421,18,Yellow,295);
    B.Line(X+32,Y+451,X+818,Y+451,Slate,1);
    B.Label(TEXT("Personal equipment is protected"),X+33,Y+489,16,Muted,268);
    if (Shop)
    {
        B.Panel(X+325,Y+464,190,52,Slate,10);
        B.Label(TEXT("Store"),X+420,Y+490,17,Ivory,160,true,true);
    }
    B.Panel(X+535,Y+464,283,52,Yellow,10);
    B.Label(Action(User,Id),X+676,Y+490,18,Ink,255,true,true);
    const FString Status=User.Applying ? FString::Printf(TEXT("Applying %s   ·   %.1f s"),ItemName(User.Applying),FMath::Max(0.,User.ApplyEnd-Now)) :
        Notice ? User.CityMessage : Shop ? TEXT("Your reserve stays in the shop. Changing backpacks keeps your cargo.") : TEXT("Only stolen goods can be dropped.");
    B.Label(Status,X+34,Y+540,16,Notice ? Ivory : Muted,780);
}

void ShadyportTrade::DrawMap(const ShadyportHUDCanvas::FClay& B,const AShadyportPlayerController& User,const FVector& Position,float L,float T)
{
    using namespace ShadyportHUDCanvas;
    const FVector Places[]={ShadyportCity::Market,ShadyportCity::Raids[0],ShadyportCity::Raids[1],ShadyportCity::Exchange};
    const TCHAR* const Names[]={TEXT("Tide House"),TEXT("Fabric Shop"),TEXT("Jewelry Store"),TEXT("Dock · Sell")};
    for (int I=0;I<4;++I)
    {
        const auto& At=Places[I];
        const float X=L+655*(At.Y+27000)/150000.f,Y=T+655*(35100-At.X)/150000.f;
        const auto Tint=I==0 ? Mint : I==3 ? Yellow : Coral;
        B.Line(X,Y,X+19,Y-14,Tint,2);
        B.Panel(X+12,Y-29,23,23,Tint,7);
        B.Label(FString::FromInt(I+1),X+23,Y-18,15,Ink,16,true,true);
        B.Label(FString::Printf(TEXT("%d   %s"),I+1,Names[I]),L+689,T+165+I*39,19,Tint,183,false,false);
        B.Label(FString::Printf(TEXT("%.0f m"),FVector::Dist(Position,At)/100),L+921,T+165+I*39,16,Ivory,67,true);
    }
    B.Label(TEXT("Green · Buy    Coral · Rob"),L+689,T+332,15,Muted,246);
    B.Label(FString::Printf(TEXT("Balance   %d cr"),User.Wallet.Credits),L+689,T+382,18,Ivory,235);
    B.Label(FString::Printf(TEXT("To sell   %d cr"),User.Goods().Value()),L+689,T+416,18,Yellow,235);
}
