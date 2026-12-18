#include "ShadyportTrade.h"
#include "ShadyportKeys.h"
#include "ShadyportConnection.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "ShadyportSfx.h"
#include "ShadyportStore.h"
#include "ShadyportTamborCanvas.h"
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
        TEXT("Cuts the wait between doses by 15 s"),TEXT("Restores 15 health in 2 s"),
        TEXT("Restores 30 health over 12 s"),TEXT("Restores full health in 5 s"),
        TEXT("15% faster sprint for 10 s"),TEXT("One plate for any vest"),
        TEXT("Stand up on your own while knocked, in 4 s")
    };
    constexpr int32 Rarity[]={0,0,1,2,3,4,0,0,2,3,4,2,4,3,0,0,1,2,3,0,4};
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
                if (I!=ShadyportTrade::Estiva && ShadyportTrade::Amount(User.Wallet.Carry,I)) Items.Add(I);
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
        TEXT("Tin"),TEXT("Station 9"),TEXT("Cocaine"),TEXT("Armor plate"),TEXT("Syringe")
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
    const auto Section=[&](int32 Next)
    {
        ShopTab=Next;
        ShopRow=0;
        ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Tab);
    };
    if (bShop && Key==EKeys::Tab)
    {
        Section((ShopTab+(IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift) ? 3 : 1))%4);
        return;
    }
    const int32 Before=ShopRow;
    if (ShadyportStore::Move(Key,ShopRow,N))
    {
        if (ShopRow!=Before) ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Move);
        return;
    }
    if (Key==EKeys::LeftMouseButton)
    {
        using ShadyportStore::EZone;
        ShadyportStore::FPage View;
        ShadyportTrade::Page(*this,View);
        const auto Hit=ShadyportStore::Under(View,ShadyportStore::Pointer(*this));
        if (Hit.Is(EZone::Back)) { ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Back); TradeMenu(false,false); return; }
        if (Hit.Is(EZone::Tab)) { if (Hit.Index!=ShopTab) Section(Hit.Index); return; }
        if (Hit.Is(EZone::Card))
        {
            // Credits are real here, so a card is only chosen. Buying takes the button or Enter.
            if (Hit.Index!=ShopRow) ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Move);
            ShopRow=Hit.Index;
            return;
        }
        if (Hit.Is(EZone::Action)) Key=EKeys::Enter;
        else if (Hit.Is(EZone::Second)) Key=EKeys::BackSpace;
        else return;
    }
    if (Key!=EKeys::Enter && Key!=EKeys::BackSpace) return;
    if (!Items.IsValidIndex(ShopRow)) { TradeMenu(false,false); return; }
    const int32 Id=Items[ShopRow];
    if (bShop)
    {
        // The server decides. The round only leaves when the same rules accept the order here.
        ShadyportTrade::Kit Trial=Wallet;
        if (Key==EKeys::Enter && ShadyportTrade::Order(Trial,Id,Goods().Load())==ShadyportTrade::Ok) ShadyportStore::Fire();
        ServerTrade(Id,Key==EKeys::BackSpace,false);
    }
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
            FTambor{{B}}.Band(CX,H-150,620,54);
            B.Label(Prompt,CX,H-123,17,Ivory,413,true);
            if (User.SaleStart>=0) B.Bar(CX-184,H-106,368,4,FMath::Clamp(float(Now-User.SaleStart)/2,0.f,1.f),Sand);
        }
    }
}

void ShadyportTrade::Page(const AShadyportPlayerController& User,ShadyportStore::FPage& Out)
{
    const auto& A=User.Wallet;
    const auto G=User.Goods();
    const bool Shop=User.bShop;
    const auto Items=Rows(User);
    const FLinearColor Tints[]={ShadyportBruma::RGB(0xA8BDD0),ShadyportBruma::RGB(0x85DCAC),ShadyportBruma::RGB(0x80C8FF),
        ShadyportBruma::RGB(0xD9B3FC),ShadyportBruma::RGB(0xFFBB69)};
    Out.Title=Shop ? TEXT("Tide House") : TEXT("Your cargo");
    Out.Corner=FString::Printf(TEXT("%d credits"),A.Credits);
    Out.Empty=TEXT("No personal items.");
    Out.Row=User.ShopRow;
    if (Shop)
    {
        Out.Tab=User.ShopTab;
        for (const auto* Name:Tabs) Out.Tabs.Add(Name);
    }
    for (const int32 Id:Items)
    {
        auto& Card=Out.Cards.AddDefaulted_GetRef();
        const bool Worn=Id==A.Pack || Id==A.Vest;
        Card.Photo=ShadyportStudio::Gear(Id);
        Card.Name=ItemName(Id);
        Card.Detail=Levels[Rarity[Id]];
        Card.Tint=Tints[Rarity[Id]];
        Card.Body=ShadyportText::Show(Info[Id]);
        if (Id>=Lota && Id<=Ribeira) Card.Body+=TEXT(". ")+ShadyportText::Show(Walk(Id) ? TEXT("You can put it on while walking") : TEXT("Stop to put on the vest"));
        if (Id>=Escuta) Card.Body+=TEXT(". ")+ShadyportText::Show(FString::Printf(TEXT("%d slots each   ·   Carrying %d"),Size[Id-Escuta],Amount(A.Carry,Id)));
        if (!Shop) Card.Price=FString::Printf(TEXT("× %d"),Amount(A.Carry,Id));
        else if (!A.Has(Id) && !Amount(A.Reserve,Id)) Card.Price=FString::Printf(TEXT("%d cr"),Price[Id]);
        if (Shop) Card.Mark=Worn ? FString(TEXT("Equipped")) : A.Has(Id) ? FString(TEXT("Purchased")) : Amount(A.Reserve,Id) ?
            FString::Printf(TEXT("Reserve × %d"),Amount(A.Reserve,Id)) : Id<=Norteiro && Amount(A.Carry,Id) ? FString(TEXT("In cargo")) : FString();
    }
    Out.Action=[&User,Items](int32 I) { return Items.IsValidIndex(I) ? FString(Action(User,Items[I])) : FString(); };
    if (Shop)
    {
        Out.Second=TEXT("Store");
        const int32 Id=Items.IsValidIndex(User.ShopRow) ? Items[User.ShopRow] : 0;
        Out.bSecondLive=Id && (Id==A.Pack || Id==A.Vest || Amount(A.Carry,Id));
    }
    auto& Load=Out.Load;
    Load.Cells=A.Capacity();
    Load.Own=A.Used();
    Load.Used=Load.Own+G.Load();
    Load.Name=ItemName(A.Pack);
    Load.Value=FString::Printf(TEXT("Dock sale   ·   %d cr"),G.Value());
    Load.Goods=FString::Printf(TEXT("Silk × %d     Watches × %d"),G.Cloth,G.Watches);
    Load.Note=ShadyportText::Show(Shop ? TEXT("Your reserve stays in the shop. Changing backpacks keeps your cargo.") : TEXT("Only stolen goods can be dropped."))+
        TEXT("  ·  ")+ShadyportText::Show(TEXT("Personal equipment is protected"));
    const auto* World=User.GetWorld();
    const double Now=World->GetGameState() ? World->GetGameState()->GetServerWorldTimeSeconds() : 0;
    if (User.Applying) Out.Status=FString::Printf(TEXT("Applying %s   ·   %.1f s"),ItemName(User.Applying),FMath::Max(0.,User.ApplyEnd-Now));
    else if (World->GetTimeSeconds()<User.MessageUntil) Out.Status=User.CityMessage;
    const int32 Chosen=Items.IsValidIndex(User.ShopRow) ? Items[User.ShopRow] : 0;
    if (!Chosen || (Chosen!=A.Pack && Chosen!=A.Vest)) Out.Hints.Add({TEXT("Enter"),Action(User,Chosen)});
    if (Shop)
    {
        Out.Hints.Add({TEXT("Backspace"),TEXT("Store")});
        Out.Hints.Add({TEXT("Tab"),TEXT("Section")});
    }
    Out.Hints.Add({TEXT("Esc"),TEXT("Close")});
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
        B.Label(FString::FromInt(I+1),X+23,Y-18,15,Ink,16,true);
        B.Label(FString::Printf(TEXT("%d   "),I+1)+ShadyportText::Show(Names[I]),L+689,T+165+I*39,19,Tint,183);
        B.Label(FString::Printf(TEXT("%.0f m"),FVector::Dist(Position,At)/100),L+921,T+165+I*39,16,Ivory,67,true);
    }
    B.Note(TEXT("Green · Buy    Coral · Rob"),L+689,T+332,15,Muted,246);
    B.Label(FString::Printf(TEXT("Balance   %d cr"),User.Wallet.Credits),L+689,T+382,18,Ivory,235);
    B.Label(FString::Printf(TEXT("To sell   %d cr"),User.Goods().Value()),L+689,T+416,18,Yellow,235);
}
