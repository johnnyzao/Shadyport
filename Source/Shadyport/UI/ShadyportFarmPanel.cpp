#include "ShadyportFarmPanel.h"
#include "ShadyportOrbit.h"
#include "Farm/ShadyportFarmRules.h"
#include "Farm/ShadyportFarmStore.h"
#include "ShadyportAccessories.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportKeys.h"
#include "ShadyportSfx.h"
#include "ShadyportStore.h"
#include "ShadyportDrumCanvas.h"

namespace
{
    using namespace ShadyportFarm;
    using EPage=FShadyportFarmPanel::EPage;
    using ECue=ShadyportSfx::EMenu;

    constexpr float ListX=80, ListW=684, Top=184, Step=47;
    constexpr float ButtonX=816, ButtonW=370, ButtonY=507, SecondY=570;
    constexpr int UpgradeCount=UE_ARRAY_COUNT(Rules.UpgradeCost);
    constexpr const TCHAR* Upgrades[]={
        TEXT("Extra pots"), TEXT("Floodlights"), TEXT("Ventilation"),
        TEXT("Irrigation"), TEXT("Second processing bench"), TEXT("Larger shelf")
    };
    static_assert(UE_ARRAY_COUNT(Upgrades)==UpgradeCount);
    constexpr const TCHAR* Categories[]={TEXT("Bags"),TEXT("Attachments"),TEXT("Weapon blueprints")};

    const TCHAR* PartName(int I)
    {
        return ShadyportAccessories::Name(I/3,I%3+1);
    }

    const TCHAR* Heading(EPage Page)
    {
        switch (Page)
        {
        case EPage::Processing: return TEXT("Processing bench");
        case EPage::Weapons: return TEXT("Weapons bench");
        case EPage::Upgrades: return TEXT("Upgrades");
        case EPage::Shelf: return TEXT("Shelf");
        case EPage::Locker: return TEXT("Attachment locker");
        default: return TEXT("Cargo");
        }
    }

    constexpr int Tabs(EPage Station)
    {
        if (Station==EPage::Shelf || Station==EPage::Locker) return 4;
        return Station==EPage::Cargo ? 3 : 1;
    }

    // The local shelf/locker stays at tab zero. The other tabs edit only the departure list.
    constexpr int CargoTab(EPage Station,int Tab)
    {
        return Tabs(Station)==1 ? INDEX_NONE : Station==EPage::Cargo ? Tab : Tab-1;
    }

    constexpr int Rows(EPage Station,int Category)
    {
        if (Category>=0) return Category==0 ? 1 : PartCount;
        if (Station==EPage::Upgrades) return UpgradeCount;
        return Station==EPage::Weapons || Station==EPage::Locker ? PartCount : 1;
    }

    static_assert(CargoTab(EPage::Shelf,0)==INDEX_NONE && CargoTab(EPage::Locker,0)==INDEX_NONE);
    static_assert(CargoTab(EPage::Shelf,1)==0 && CargoTab(EPage::Locker,3)==2);
    static_assert(CargoTab(EPage::Cargo,0)==0 && CargoTab(EPage::Weapons,0)==INDEX_NONE);
    static_assert(PartCount==ShadyportAccessories::Rows*(ShadyportAccessories::Columns-1));
    static_assert(Top+PartCount*Step<=SecondY+38);

    int Quantity(const Stock& Items,int Category,int I)
    {
        return Category==0 ? Items.Bags : Category==1 ? Items.Parts[I] : Items.Plans[I];
    }

    int Total(const int (&Items)[PartCount])
    {
        int Count=0;
        for (int N : Items) Count+=N;
        return Count;
    }

    FString Duration(ShadyportFarm::Time Seconds)
    {
        const int Remaining=int(FMath::Clamp<ShadyportFarm::Time>(Seconds,0,MAX_int32));
        return FString::Printf(TEXT("%02d:%02d:%02d"),Remaining/3600,(Remaining/60)%60,Remaining%60);
    }

    FString Ratio(int Value,int Limit) { return FString::Printf(TEXT("%d / %d"),Value,Limit); }
    FString Price(int Cost) { return FString::Printf(TEXT("%d credits"),Cost); }

    FString Effect(int I)
    {
        switch (I)
        {
        case 0: return FString::Printf(TEXT("Extra pots per level: %d"),Rules.ExtraPots);
        case 1: return FString::Printf(TEXT("Growth time: %s"),*Duration(Rules.Crops[0].LitGrowth));
        case 2: return FString::Printf(TEXT("Automatic harvest: +%d"),Rules.VentBonus);
        case 3: return FString::Printf(TEXT("Automatic harvest: +%d"),Rules.WaterBonus);
        case 4: return FString::Printf(TEXT("Time per bag: %s"),*Duration(Rules.FastBagDuration));
        default: return FString::Printf(TEXT("Bag capacity: %d"),Rules.LargeShelf);
        }
    }

    struct FChoice
    {
        Command Primary{Action::Process},Secondary{Action::Process};
        FString Verb,Other,Reason;
        bool bOther=false;
    };

    // Drawing and input share the same command, price and reason for a disabled button.
    FChoice Choice(const State& S,EPage Station,int Category,int I,int Credits)
    {
        FChoice C;
        int Cost=0;
        if (Category>=0)
        {
            const int Kind=Category==0 ? 0 : (Category==1 ? Attachment : Blueprint)+I;
            C.Primary={Action::Pack,Kind};
            C.Secondary={Action::Unpack,Kind};
            C.Verb=TEXT("Add to cargo");
            C.Other=TEXT("Return to storage");
            C.bOther=Quantity(S.Cargo,Category,I)>0;
            if (!Quantity(S.Depot,Category,I)) C.Reason=TEXT("None in storage");
            else
            {
                State Test=S;
                int Unused=0;
                if (!Apply(Test,C.Primary,Unused) || !ValidCargo(Test.Cargo)) C.Reason=TEXT("Cargo limit reached");
            }
        }
        else if (Station==EPage::Processing)
        {
            C.Verb=FString::Printf(TEXT("Hold to finish (%d s)"),Rules.ManualSeconds);
            if (S.Bags>=ShelfCapacity(S)) C.Reason=TEXT("Shelf full");
            else if (!S.BagDue) C.Reason=TEXT("Waiting for leaves");
        }
        else if (Station==EPage::Weapons)
        {
            if (!(S.Learned & (1u<<I)))
            {
                C.Primary={Action::Learn,I};
                C.Verb=TEXT("Use job card");
                if (!S.Depot.Cards[I]) C.Reason=TEXT("Job card required");
            }
            else
            {
                C.Primary={Action::Craft,I};
                C.Verb=TEXT("Queue attachment");
                Cost=Rules.CraftCost;
                if (S.Queued>=Rules.QueueCapacity) C.Reason=TEXT("Queue full");
            }
        }
        else if (Station==EPage::Upgrades)
        {
            C.Primary={Action::Upgrade,I};
            C.Verb=TEXT("Buy");
            Cost=Rules.UpgradeCost[I];
            if (S.Upgrades[I]>=Rules.UpgradeLevels[I]) C.Reason=TEXT("Fully upgraded");
        }
        else
        {
            const bool bShelf=Station==EPage::Shelf;
            const int Available=bShelf ? S.Bags : S.Locker[I];
            C.Primary={bShelf ? Action::CollectBag : Action::CollectPart,I};
            C.Secondary=C.Primary;
            C.Secondary.Count=Available;
            C.Verb=TEXT("Store one");
            C.Other=TEXT("Store all of this item");
            C.bOther=Available>1;
            if (!Available) C.Reason=TEXT("Nothing to collect");
        }
        if (Cost>0 && C.Reason.IsEmpty() && Credits<Cost)
            C.Reason=Credits<0 ? TEXT("Balance unavailable") : TEXT("Not enough credits");
        return C;
    }

    const TCHAR* Result(Action Op)
    {
        switch (Op)
        {
        case Action::Learn: return TEXT("Attachment learned");
        case Action::Craft: return TEXT("Added to queue");
        case Action::Upgrade: return TEXT("Upgrade installed");
        case Action::Process: return TEXT("Bag ready on the shelf");
        case Action::Pack: return TEXT("Added to cargo");
        default: return TEXT("Moved to storage");
        }
    }

    bool Over(FVector2D Pt,float X,float Y,float W,float H)
    {
        return ShadyportHaze::In(Pt,X,Y,W,H);
    }

    int HitRow(FVector2D Pt,int Count)
    {
        return Over(Pt,ListX,Top,ListW,Count*Step) ? int((Pt.Y-Top)/Step) : INDEX_NONE;
    }
}

void FShadyportFarmPanel::Open(AShadyportPlayerController& PC,EPage Page)
{
    if (bOpen) return;
    bOpen=true;
    Station=Page;
    OpenFrame=GFrameCounter;
    Tab=Row=0;
    BalanceAt=Credits=-1;
    bAwaitRelease=false;
    HeldBag=0;
    ChangedAt=FPlatformTime::Seconds();
    FeedbackUntil=0;
    if (auto* Runner=Cast<AShadyportCharacter>(PC.GetPawn())) Runner->SuspendMatchInput();
    if (APawn* Pawn=PC.GetPawn(); Pawn && Pawn->InputEnabled())
    {
        Suspended=Pawn;
        Pawn->DisableInput(&PC);
    }
    PC.SetIgnoreMoveInput(true);
    PC.SetIgnoreLookInput(true);
    // Keep the physical Interact key down so holding it at the bench starts a manual job.
    PC.bShowMouseCursor=true;
    PC.SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)
        .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    ShadyportDrumMenu::Warm();
    ShadyportSfx::Menu(&PC,ECue::Tab);
}

void FShadyportFarmPanel::Close(AShadyportPlayerController& PC)
{
    if (!bOpen) return;
    bOpen=false;
    HeldBag=0;
    PC.FlushPressedKeys();
    PC.SetIgnoreMoveInput(false);
    PC.SetIgnoreLookInput(false);
    if (Suspended.IsValid() && Suspended.Get()==PC.GetPawn()) Suspended->EnableInput(&PC);
    Suspended.Reset();
    PC.bShowMouseCursor=false;
    PC.SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    ShadyportSfx::Menu(&PC,ECue::Back);
}

void FShadyportFarmPanel::Returned(const ShadyportFarm::Report& Report)
{
    Summary=Report;
    ReturnUntil=(Report.Leaves || Report.Bags || Report.Parts || Report.LeavesFull || Report.ShelfFull || Report.LockerFull)
        ? FPlatformTime::Seconds()+9.0 : 0;
}

void FShadyportFarmPanel::Tick(AShadyportPlayerController& PC,ShadyportFarm::Store& Farm,
    ShadyportFarm::Wallet& Account,ShadyportFarm::Time Now)
{
    if (!bOpen || OpenFrame==GFrameCounter) return;
    const auto Press=[&](const FKey& Key){ return PC.WasInputKeyJustPressed(Key); };
    const FVector2D Pt=ShadyportStore::Pointer(PC);
    const bool Click=Press(EKeys::LeftMouseButton);
    if (Press(EKeys::Escape) || (Click && Over(Pt,1090,30,112,54)) || !PC.GetPawn())
    {
        Close(PC);
        return;
    }

    const double At=FPlatformTime::Seconds();
    const int Count=Tabs(Station);
    const auto Changed=[&](ECue Cue)
    {
        ChangedAt=At;
        FeedbackUntil=0;
        ShadyportSfx::Menu(&PC,Cue);
    };
    if (Count>1)
    {
        int Next=Tab;
        if (Press(EKeys::Tab) || Press(EKeys::Right) || Press(EKeys::Left))
        {
            const bool Back=Press(EKeys::Left) || (Press(EKeys::Tab) &&
                (PC.IsInputKeyDown(EKeys::LeftShift) || PC.IsInputKeyDown(EKeys::RightShift)));
            Next=(Tab+Count+(Back ? -1 : 1))%Count;
        }
        if (Click && Over(Pt,ListX,101,Count*250,42)) Next=int((Pt.X-ListX)/250);
        if (Next!=Tab)
        {
            Tab=Next;
            Row=0;
            Changed(ECue::Tab);
            return;
        }
    }

    const int Category=CargoTab(Station,Tab);
    const int N=Rows(Station,Category);
    const int Hit=HitRow(Pt,N);
    int NextRow=Row;
    if (Press(EKeys::Down) || Press(EKeys::MouseScrollDown)) NextRow=(Row+1)%N;
    if (Press(EKeys::Up) || Press(EKeys::MouseScrollUp)) NextRow=(Row+N-1)%N;
    if (Click && Hit!=INDEX_NONE) NextRow=Hit;
    if (NextRow!=Row)
    {
        Row=NextRow;
        Changed(ECue::Move);
        return;
    }

    if ((Station==EPage::Weapons || Station==EPage::Upgrades) && BalanceAt!=Now)
    {
        if (!Account.Read(Credits)) Credits=INDEX_NONE;
        BalanceAt=Now;
    }
    const auto& S=Farm.View();
    const bool OnButton=Over(Pt,ButtonX,ButtonY,ButtonW,50);
    const bool Other=Press(EKeys::BackSpace) || (Click && Over(Pt,ButtonX,SecondY,ButtonW,38));
    if (Station==EPage::Processing)
    {
        const bool Holding=ShadyportKeys::Down(&PC,EShadyportAction::Use) || PC.IsInputKeyDown(EKeys::Enter) ||
            (OnButton && PC.IsInputKeyDown(EKeys::LeftMouseButton));
        if (!Holding)
        {
            bAwaitRelease=false;
            HeldBag=0;
            return;
        }
        if (bAwaitRelease) return;
        if (!S.BagDue || Now>=S.BagDue || (HeldBag && HeldBag!=S.BagDue))
        {
            HeldBag=0;
            bAwaitRelease=true;
            return;
        }
        if (!HeldBag) { HeldBag=S.BagDue; HoldStart=At; }
        if (At-HoldStart<ShadyportFarm::Rules.ManualSeconds) return;
        bAwaitRelease=true;
        HeldBag=0;
    }
    else if (!Other && !Press(EKeys::Enter) && !(Click && OnButton)) return;

    const FChoice C=Choice(S,Station,Category,Row,Credits);
    if (Other ? !C.bOther : !C.Reason.IsEmpty()) return;
    const auto Cmd=Other ? C.Secondary : C.Primary;
    bError=!Farm.Execute(Now,Cmd,Account);
    if (!bError) Feedback=Result(Cmd.Op);
    else
    {
        Feedback=ShadyportFarm::StoreWarning();
        if (Feedback.IsEmpty()) Feedback=TEXT("Action unavailable. Check storage and balance.");
    }
    FeedbackUntil=At+2.6;
    if (Station==EPage::Weapons || Station==EPage::Upgrades)
        if (!Account.Read(Credits)) Credits=INDEX_NONE;
    ShadyportSfx::Menu(&PC,bError ? ECue::Back : ECue::Latch);
}

void FShadyportFarmPanel::Draw(AHUD& HUD,UCanvas& Canvas,const AShadyportPlayerController& PC,
    const ShadyportFarm::State& S) const
{
    using namespace ShadyportHUDCanvas;
    using namespace ShadyportFarm;
    const double At=FPlatformTime::Seconds();
    if ((!bOpen && At>=ReturnUntil) || Canvas.SizeX<=0 || Canvas.SizeY<=0) return;
    const float Scale=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
    const float W=Canvas.SizeX/Scale,H=Canvas.SizeY/Scale,X=(W-1280)*.5f,Y=(H-720)*.5f;
    const FClay Board{{HUD,Canvas,Scale},nullptr,nullptr};
    const FDrum P{{Board}};
    if (!bOpen)
    {
        const float A=FMath::Clamp(float(ReturnUntil-At)*2.f,0.f,1.f);
        const float CX=W*.5f;
        P.Band(CX,Y+30,920,100,.88f*A);
        P.SayTitle(TEXT("While you were away"),CX,Y+52,21,Sand.CopyWithNewOpacity(A),550,1);
        P.Say(FString::Printf(TEXT("Leaves harvested: %d   ·   Bags made: %d   ·   Attachments ready: %d"),
            Summary.Leaves,Summary.Bags,Summary.Parts),CX,Y+81,20,Paper.CopyWithNewOpacity(A),700,1);
        TArray<FString> Stops;
        if (Summary.LeavesFull) Stops.Add(TEXT("Leaf storage full"));
        if (Summary.ShelfFull) Stops.Add(TEXT("Shelf full"));
        if (Summary.LockerFull) Stops.Add(TEXT("Locker full"));
        P.SayNote(FString::Join(Stops,TEXT("   ·   ")),CX,Y+108,16,Alarm.CopyWithNewOpacity(A),700,1);
        return;
    }

    const int Category=CargoTab(Station,Tab);
    const bool Cargo=Category>=0;
    const int Count=Tabs(Station),N=Rows(Station,Category);
    const auto Pt=ShadyportStore::Pointer(PC);
    const FChoice C=Choice(S,Station,Category,Row,Credits);
    const float Motion=ShadyportDrumMenu::Out(float(At-ChangedAt),0,.22f);
    const auto Upper=[](const FString& Text){ return ShadyportType::Upper(ShadyportText::Show(Text)); };
    P.Fade(0,0,W,H,.88f,.97f);
    P.Wheel(X+113,Y+57,34,ShadyportDrumMenu::Notch*(Row+Tab+Motion-1),255);
    P.SayTitle(Upper(Heading(Cargo ? EPage::Cargo : Station)),X+165,Y+57,40,Paper,660);
    if ((Station==EPage::Weapons || Station==EPage::Upgrades) && Credits>=0)
        P.Say(Price(Credits),X+1063,Y+57,22,Haze,200,2);
    P.Say(TEXT("BACK"),X+1192,Y+57,21,Over(Pt,1090,30,112,54) ? Sand : Paper,96,2);
    if (Count>1)
    {
        for (int I=0;I<Count;++I)
        {
            const int Cat=CargoTab(Station,I);
            const float Left=ListX+I*250;
            if (Tab==I) P.Round(X+Left,Y+103,240,38);
            P.Say(Upper(Cat<0 ? Heading(Station) : Categories[Cat]),X+Left+20,Y+122,19,
                Tab==I ? Night : Over(Pt,Left,101,250,42) ? Sand : Paper,176);
        }
    }
    else
    {
        const FString Intro=Station==EPage::Processing ? TEXT("Automatic processing") :
            Station==EPage::Weapons ? FString::Printf(TEXT("Time per attachment: %s"),*Duration(Rules.CraftSeconds)) :
            FString(TEXT("Equipment"));
        P.Say(Intro,X+ListX,Y+122,23,Sand,ListW);
    }
    P.Box(X+ListX,Y+148,1120,1,Steel);
    P.Panel(X+796,Y+166,410,460,Night.CopyWithNewOpacity(.95f),8);

    // All list rows fit without scrolling, including the nine variants of each attachment.
    if (N>1)
    {
        const bool Guns=Station==EPage::Weapons,Upgrade=Station==EPage::Upgrades;
        const auto Column=[&](const FString& Name,float Left,int Align,float Limit)
        {
            P.Say(Upper(Name),X+Left,Y+168,15,Haze,Limit,Align);
        };
        Column(Upgrade ? TEXT("Equipment") : Category==2 ? TEXT("Weapon Blueprint") : TEXT("Attachment"),100,0,295);
        Column(Guns ? TEXT("Job Card") : Upgrade ? TEXT("Level") : Cargo ? TEXT("Storage") : TEXT("In locker"),497,2,140);
        Column(Guns ? TEXT("Status") : Upgrade ? TEXT("Cost") : Cargo ? TEXT("In cargo") : TEXT("Storage"),744,2,212);
        for (int I=0;I<N;++I)
        {
            const float Mid=Y+Top+(I+.5f)*Step;
            const bool Focus=I==Row;
            if (Focus || I==HitRow(Pt,N))
                P.Box(X+ListX,Mid-Step*.5f,ListW,Step-1,Focus ? Sand.CopyWithNewOpacity(.12f) : Steel.CopyWithNewOpacity(.45f));
            if (Focus) P.Box(X+ListX,Mid-20,4,40,Sand);
            P.Box(X+ListX,Mid+Step*.5f-1,ListW,1,Steel.CopyWithNewOpacity(.56f));
            P.Say(Upgrade ? Upgrades[I] : PartName(I),X+100,Mid,22,Focus ? Sand : Paper,300);
            FString Middle,EndText;
            if (Guns)
            {
                Middle=FString::FromInt(S.Depot.Cards[I]);
                EndText=(S.Learned & (1u<<I)) ? TEXT("Learned") : S.Depot.Cards[I] ? TEXT("Card available") : TEXT("Job card required");
            }
            else if (Upgrade)
            {
                Middle=Ratio(S.Upgrades[I],Rules.UpgradeLevels[I]);
                EndText=S.Upgrades[I]>=Rules.UpgradeLevels[I] ? FString(TEXT("Installed")) : Price(Rules.UpgradeCost[I]);
            }
            else
            {
                Middle=FString::FromInt(Cargo ? Quantity(S.Depot,Category,I) : S.Locker[I]);
                EndText=FString::FromInt(Cargo ? Quantity(S.Cargo,Category,I) : S.Depot.Parts[I]);
            }
            P.Say(Middle,X+497,Mid,21,Paper,90,2);
            P.Say(EndText,X+744,Mid,19,Focus ? Sand : Haze,216,2);
        }
    }
    else
    {
        const bool Process=Station==EPage::Processing;
        P.SayTitle(Upper(TEXT("Cocaine")),X+100,Y+243,34,Paper,625);
        P.Say(Process ? TEXT("Time remaining") : Cargo ? TEXT("In cargo") : TEXT("Shelf"),X+100,Y+307,23,Haze,600);
        const FString Main=Process ? (S.BagDue ? Duration(S.BagDue-S.Now) : C.Reason) :
            Cargo ? FString::FromInt(S.Cargo.Bags) : Ratio(S.Bags,ShelfCapacity(S));
        P.Say(Main,X+100,Y+373,72,Sand,618);
        const float Fraction=Process ? (S.BagDue ? 1.f-float(S.BagDue-S.Now)/BagSeconds(S) : 0.f) :
            float(S.Bags)/ShelfCapacity(S);
        if (!Cargo)
        {
            P.Box(X+100,Y+434,618,5,Steel);
            P.Box(X+100,Y+434,618*FMath::Clamp(Fraction,0.f,1.f),5,Sand);
        }
        P.Say(Process ? TEXT("Coca Leaves") : TEXT("Storage"),X+100,Y+510,23,Haze,355);
        P.Say(Process ? Ratio(S.Leaves,Rules.LeafCapacity) : FString::FromInt(S.Depot.Bags),X+718,Y+510,28,Paper,220,2);
        if (Process)
            P.SayNote(FString::Printf(TEXT("Time per bag: %s"),*Duration(BagSeconds(S))),X+100,Y+560,18,Paper,615);
    }

    const auto Stat=[&](float Mid,const TCHAR* Caption,const FString& Value,FLinearColor Color)
    {
        P.Say(Caption,X+ButtonX,Y+Mid,19,Haze,200);
        P.Say(Value,X+ButtonX+ButtonW,Y+Mid,22,Color,162,2);
    };
    const auto Note=[&](float Mid,const FString& Line,FLinearColor Color)
    {
        P.SayNote(Line,X+ButtonX,Y+Mid,17,Color,ButtonW);
    };
    if (Cargo)
    {
        P.SayTitle(TEXT("Cargo for Bahia"),X+ButtonX,Y+203,26,Paper,ButtonW);
        Stat(259,Categories[0],FString::FromInt(S.Cargo.Bags),Sand);
        Stat(300,Categories[1],FString::FromInt(Total(S.Cargo.Parts)),Sand);
        Stat(341,Categories[2],FString::FromInt(Total(S.Cargo.Plans)),Sand);
        Note(401,TEXT("Space is checked when you enter Bahia."),Haze);
        Note(430,TEXT("You lose this cargo if you die."),Alarm);
    }
    else if (Station==EPage::Weapons)
    {
        Stat(200,TEXT("Queue"),Ratio(S.Queued,Rules.QueueCapacity),Paper);
        Stat(237,TEXT("Attachment locker"),Ratio(LockerCount(S),Rules.LockerCapacity),Paper);
        P.Box(X+ButtonX,Y+260,ButtonW,1,Steel);
        if (!S.Queued) Note(290,TEXT("No attachments queued"),Haze);
        for (int I=0;I<S.Queued;++I)
        {
            P.Say(PartName(S.Queue[I]),X+ButtonX,Y+287+I*32,21,I ? Haze : Sand,214);
            if (!I)
                P.Say(S.PartDue ? Duration(S.PartDue-S.Now) : FString(TEXT("Locker full")),
                    X+ButtonX+ButtonW,Y+287,22,S.PartDue ? Paper : Alarm,148,2);
        }
        Stat(401,TEXT("Cost per attachment"),Price(Rules.CraftCost),Sand);
        Note(436,C.Primary.Op==Action::Learn ? TEXT("A job card unlocks this attachment for good.") :
            TEXT("You pay when you place the order."),Haze);
    }
    else if (Station==EPage::Upgrades)
    {
        Stat(203,TEXT("Pots"),FString::FromInt(PotCount(S)),Paper);
        Stat(243,TEXT("Growth time"),Duration(GrowthSeconds(S)),Paper);
        Stat(283,TEXT("Automatic harvest"),FString::FromInt(AutoYield(S)),Paper);
        Stat(323,TEXT("Time per bag"),Duration(BagSeconds(S)),Paper);
        Stat(363,TEXT("Shelf"),Ratio(S.Bags,ShelfCapacity(S)),Paper);
        P.Box(X+ButtonX,Y+397,ButtonW,1,Steel);
        Note(432,Effect(Row),Sand);
    }
    else
    {
        const bool Locker=Station==EPage::Locker;
        if (Locker) Stat(209,TEXT("Attachment locker"),Ratio(LockerCount(S),Rules.LockerCapacity),Paper);
        else if (Station==EPage::Shelf) Stat(209,TEXT("In cargo"),FString::FromInt(S.Cargo.Bags),Paper);
        else Stat(209,TEXT("Shelf"),Ratio(S.Bags,ShelfCapacity(S)),Paper);
        if (Station==EPage::Processing)
        {
            Note(280,TEXT("Each finished bag goes to the shelf."),Haze);
            Note(313,TEXT("Collect bags there to free up space."),Haze);
            if ((HeldBag && HeldBag==S.BagDue) || (!bError && FeedbackUntil>At && At-HoldStart>=Rules.ManualSeconds))
                ShadyportOrbit::Draw(Board,X+ButtonX+ButtonW*.5f,Y+401,TEXT("Processing bench"),
                    At-HoldStart,Rules.ManualSeconds,Sand);
        }
        else
        {
            Note(280,TEXT("Collected items go into storage."),Haze);
            Note(313,TEXT("Use the other tabs to pack for Bahia."),Haze);
            if (Locker && S.Queued && !S.PartDue) Note(396,TEXT("Locker full"),Alarm);
            if (!Locker && S.Bags>=ShelfCapacity(S)) Note(396,TEXT("Shelf full"),Alarm);
        }
    }

    if (At<FeedbackUntil) Note(474,Feedback,bError ? Alarm : Sea);
    else if (*StoreWarning()) Note(474,StoreWarning(),Alarm);
    else if (!C.Reason.IsEmpty() && Station!=EPage::Processing) Note(474,C.Reason,Alarm);

    const bool Live=C.Reason.IsEmpty();
    const bool Hover=Over(Pt,ButtonX,ButtonY,ButtonW,50);
    if (Live) P.Round(X+ButtonX,Y+ButtonY,ButtonW,50,Hover ? 1.f : .92f);
    else P.Panel(X+ButtonX,Y+ButtonY,ButtonW,50,Steel,5);
    P.Say(Upper(C.Verb),X+ButtonX+ButtonW*.5f-(Live ? 20 : 0),Y+ButtonY+25,22,
        Live ? Night : Haze,ButtonW-80,1);
    if (!C.Other.IsEmpty())
    {
        const bool Lit=C.bOther && Over(Pt,ButtonX,SecondY,ButtonW,38);
        P.Frame(X+ButtonX,Y+SecondY,ButtonW,38,Lit ? Sand : Steel);
        P.Say(C.Other,X+ButtonX+ButtonW*.5f,Y+SecondY+19,18,Lit ? Sand : C.bOther ? Paper : Haze,ButtonW-24,1);
    }
    float Left=X+ListX;
    const auto Hint=[&](const FString& Key,const FString& Label){ Left=P.Key(Left,Y+674,Key,Label,15); };
    if (Count>1) Hint(TEXT("Tab"),TEXT("Section"));
    if (N>1) Hint(TEXT("↑ ↓"),TEXT("Select"));
    if (Station==EPage::Processing) Hint(ShadyportKeys::Name(EShadyportAction::Use),TEXT("Hold"));
    else Hint(TEXT("Enter"),TEXT("Confirm"));
    if (!C.Other.IsEmpty()) Hint(TEXT("Backspace"),C.Other);
    Hint(TEXT("Esc"),TEXT("Close"));
}
