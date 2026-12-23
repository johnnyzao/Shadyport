#include "ShadyportStoreCase.h"
#include "ShadyportDrumMenu.h"
#include "ShadyportMenu.h"
#include "ShadyportProfile.h"
#include "ShadyportText.h"
#include "../Commerce/ShadyportLocalCommerce.h"

namespace ShadyportStoreCase
{
using namespace ShadyportSC;
using ShadyportHaze::RGB;

const FSpot Spots[SpotCount]={
#define STORE_SPOT(Name,X,Y,Z,RightX,RightY,RightZ,UpX,UpY,UpZ,Left,Top,Wide,High) \
    {FVector(X,Y,Z),FVector(RightX,RightY,RightZ),FVector(UpX,UpY,UpZ),FIntRect(Left,Top,Left+Wide,Top+High)},
#include "ShadyportStoreSpots.inl"
#undef STORE_SPOT
};

namespace
{
    constexpr float HoldLength=1, SetsUnit=1040, ListUnit=816;
    constexpr int32 SetsShown=5, ReceiptsShown=8, NoPack=INDEX_NONE-1;

    FCommerce& Wallet() { return Get(); }
    FOutfits& Looks() { return Outfits(); }
    EProfession Role() { return Looks().CurrentProfession(); }
    TArray<int32> Owned()
    {
        TArray<int32> Out;
        for (int32 I=0;I<CosmeticCount;++I) if (Wallet().Owns(I)) Out.Add(I);
        return Out;
    }
    int32 GiftShort(int32 Id) { return FMath::Max(0,Products()[Id].PriceSC-Wallet().Balance(EOrigin::Paid)); }
    const FOutfit* Chosen(const FCase& C)
    {
        const auto List=Looks().List(Role());
        const int32 I=C.SetPage*SetsShown+C.Row;
        return C.Row>=0 && C.Row<SetsShown && List.IsValidIndex(I) ? &List[I] : nullptr;
    }
    bool OnFinish(const FCase& C) { return C.At==EAt::Main && (C.Tab==TabFinishes || (C.Tab==TabCollection && !C.bSets)) && Item(C)>=0; }
    // The smallest pack that covers what is missing. A gift counts only purchased credits.
    int32 BestPack(const FCase& C)
    {
        const int32 Missing=Need(C);
        if (!Missing) return 1;
        const auto List=Packs();
        for (int32 I=0;I<List.Num();++I) if ((C.WantOp==EOp::Gift ? List[I].BaseCredits : List[I].Credits)>=Missing) return I;
        return List.Num()-1;
    }
    void Forget(FCase& C) { C.Want=INDEX_NONE; C.bSoft=false; C.PaidPack=NoPack; C.Paid=nullptr; }

    void Pick(FCase& C,int32& Value,int32 Next)
    {
        if (Value==Next) return;
        Value=Next;
        if (&Value==&C.Pack) { C.PaidPack=NoPack; C.Paid=nullptr; }
        C.Cue(TEXT("Pass"));
        C.bWrite=true;
    }
    void Refuse(FCase& C,const TCHAR* Note) { C.Note=Note; C.Cue(TEXT("Pencil")); C.bWrite=true; }

    void SetTab(FCase& C,int32 Next)
    {
        Next=(Next+TabCount)%TabCount;
        if (Next==C.Tab) return;
        C.Tab=Next;
        C.Note=nullptr;
        if (Next!=TabCredits) Forget(C);
        else if (C.Want<0)
        {
            C.Pack=1;
            if (!Wallet().Owns(C.Finish) && Wallet().Shortfall(C.Finish))
            {
                C.Want=C.Finish; C.WantOp=EOp::Buy; C.WantTab=TabFinishes; C.bSoft=true;
                C.Pack=BestPack(C);
            }
        }
        if (Next==TabCollection)
        {
            C.bSets=false; C.SetPage=0; C.Row=RowRole;
            const auto Have=Owned();
            if (!Have.Contains(C.Mini)) C.Mini=Have.IsEmpty() ? 0 : Have[0];
        }
        if (Next==TabReceipts) C.Receipt=C.ReceiptPage=0;
        C.Cue(TEXT("Page"));
        C.bWrite=true;
    }
    void Order(FCase& C,EOp Op)
    {
        const int32 Id=Item(C);
        if (Id<0 || Wallet().HasPending()) return;
        C.bOrder=true; C.bDone=false; C.OrderId=Id; C.Op=Op;
        C.At=EAt::Move;
        C.Cue(TEXT("Tag"));
        C.bWrite=true;
    }
    void Leave(FCase& C,TFunction<void(FCase&)> After=nullptr)
    {
        C.At=EAt::Move;
        C.bOrder=false;
        C.After=MoveTemp(After);
        C.Cue(TEXT("Return"));
        C.bWrite=true;
    }
    void ToCredits(FCase& C,int32 Id,EOp Op)
    {
        Forget(C);
        C.Want=Id; C.WantOp=Op; C.WantTab=C.Tab;
        C.Tab=TabCredits;
        C.Pack=BestPack(C);
        C.Cue(TEXT("Page"));
        C.bWrite=true;
    }
    // Back to what the credits were for.
    void Return(FCase& C,bool bResume)
    {
        if (C.Want<0) return;
        const int32 Id=C.Want;
        const bool bGift=C.WantOp==EOp::Gift;
        C.Tab=Id>=CosmeticCount ? TabOffers : C.WantTab==TabCollection ? TabCollection : TabFinishes;
        if (Id>=CosmeticCount) C.Offer=Id-CosmeticCount;
        else if (C.Tab==TabFinishes) C.Finish=Id;
        Forget(C);
        C.Cue(TEXT("Page"));
        if (bResume && bGift) C.GiftIn=.23f;
        C.bWrite=true;
    }
    void Claim(FCase& C)
    {
        if (Wallet().ClaimPass()!=EResult::Ok) return;
        C.Cue(TEXT("Stamp"));
        C.Cue(TEXT("Coin"),.24f);
        C.bWrite=true;
    }

    // ---- sets
    void StartName(FCase& C,int32 Id)
    {
        const auto List=Looks().List(Role());
        const auto Taken=[&](const FString& Name) { return List.ContainsByPredicate([&](const FOutfit& O) { return O.Name.Equals(Name,ESearchCase::IgnoreCase); }); };
        C.bNaming=C.bFresh=true;
        C.NameId=Id;
        C.Note=nullptr;
        if (const FOutfit* Known=List.FindByPredicate([Id](const FOutfit& O) { return O.Id==Id; })) C.Name=Known->Name;
        else for (int32 I=1;I<=OutfitsPerProfession+1;++I)
        {
            C.Name=ShadyportText::Show(FString::Printf(TEXT("Set %d"),I));
            if (!Taken(C.Name)) break;
        }
        C.bWrite=true;
    }
    void EndName(FCase& C,bool bKeep)
    {
        C.bWrite=true;
        if (bKeep)
        {
            const EResult Answer=C.NameId==INDEX_NONE ? Looks().Capture(Role(),C.Name) : Looks().Rename(Role(),C.NameId,C.Name);
            if (Answer!=EResult::Ok)
            {
                Refuse(C,Answer==EResult::Owned ? TEXT("This set name is already in use.") : Answer==EResult::Ineligible ? TEXT("This profession already has 20 sets.") :
                    TEXT("Enter a valid set name."));
                return;
            }
            C.Cue(TEXT("Tape"));
            if (C.NameId==INDEX_NONE)
            {
                const int32 Last=Looks().List(Role()).Num()-1;
                C.SetPage=Last/SetsShown;
                C.Row=Last%SetsShown;
            }
        }
        C.bNaming=false;
        C.Note=nullptr;
    }
    void SetGo(FCase& C)
    {
        C.Note=nullptr;
        C.bWrite=true;
        if (const FOutfit* Set=Chosen(C)) { Looks().Apply(Role(),Set->Id); C.Cue(TEXT("Weapon")); return; }
        switch (C.Row)
        {
        case RowSave:
            if (Looks().List(Role()).Num()>=OutfitsPerProfession) Refuse(C,TEXT("This profession already has 20 sets."));
            else StartName(C,INDEX_NONE);
            break;
        case RowAuto: Looks().SetRotationEnabled(Role(),!Looks().RotationEnabled(Role())); C.Cue(TEXT("Tape")); break;
        case RowRotate:
            if (!Looks().RotationEnabled(Role()) || !Looks().RotationMask(Role())) Refuse(C,TEXT("Choose a favorite and enable auto rotation."));
            else { Looks().Rotate(Role()); C.Cue(TEXT("Weapon")); }
            break;
        case RowRestore: Looks().Restore(Role()); C.Cue(TEXT("Weapon")); break;
        default: break;
        }
    }
    void SetRole(FCase& C,int32 Next)
    {
        C.bSets=true;
        C.Row=RowRole; C.SetPage=0;
        Looks().Select(EProfession(FMath::Clamp(Next,0,ProfessionCount-1)));
        C.Cue(TEXT("Page"));
        C.bWrite=true;
    }
    void LeaveSets(FCase& C)
    {
        if (Owned().IsEmpty()) return;
        C.bSets=false;
        C.Cue(TEXT("Pass"));
        C.bWrite=true;
    }
    void SetStep(FCase& C,int32 X,int32 Y)
    {
        const auto List=Rows(C);
        const int32 I=List.IndexOfByKey(C.Row),Last=List.Num()-4;
        const int32 Pages=FMath::DivideAndRoundUp(Looks().List(Role()).Num(),SetsShown);
        if (C.Note) { C.Note=nullptr; C.bWrite=true; }
        if (X)
        {
            if (C.Row==RowRole)
            {
                const int32 Next=int32(Role())+X;
                if (Next<0) LeaveSets(C);
                else if (Next<ProfessionCount) SetRole(C,Next);
            }
            else if (I>=Last)
            {
                const int32 Column=(I-Last)%2;
                if (X<0 && !Column) LeaveSets(C);
                else if (Column==(X>0 ? 0 : 1)) Pick(C,C.Row,List[I+X]);
            }
            else if (X<0) LeaveSets(C);
            return;
        }
        if (I>=Last)
        {
            const int32 To=I-Last+Y*2;
            if (To>=0 && To<4) Pick(C,C.Row,List[Last+To]);
            else if (Y<0) Pick(C,C.Row,List[Last-1]);
            return;
        }
        if (Y>0 && I==Last-1 && C.Row>=0 && C.SetPage<Pages-1) { ++C.SetPage; C.Row=INDEX_NONE-1; Pick(C,C.Row,0); return; }
        if (Y<0 && C.Row==0 && C.SetPage) { --C.SetPage; Pick(C,C.Row,SetsShown-1); return; }
        if (List.IsValidIndex(I+Y)) Pick(C,C.Row,List[I+Y]);
    }

    // ---- arrows
    void Step(FCase& C,int32 X,int32 Y)
    {
        if (C.At!=EAt::Main) return;
        switch (C.Tab)
        {
        case TabFinishes:
        {
            const int32 Column=C.Finish%3+X,Line=C.Finish/3+Y;
            if (Column>=0 && Column<3 && Line>=0 && Line<2) Pick(C,C.Finish,Line*3+Column);
            break;
        }
        case TabOffers: if (X) Pick(C,C.Offer,FMath::Clamp(C.Offer+X,0,2)); break;
        case TabCredits:
            if (Y<0 && ExactOn(C) && Need(C)) Pick(C,C.Pack,PackExact);
            else if (Y>0 && C.Pack==PackExact) Pick(C,C.Pack,BestPack(C));
            else if (X && C.Pack!=PackExact) Pick(C,C.Pack,FMath::Clamp(C.Pack+X,0,Packs().Num()-1));
            break;
        case TabCollection:
        {
            if (C.bSets) { SetStep(C,X,Y); break; }
            const auto Have=Owned();
            if (X>0 && (Have.IsEmpty() || C.Mini%2 || !Have.Contains(C.Mini+1))) { C.bSets=true; C.Cue(TEXT("Pass")); C.bWrite=true; }
            else if (X>0) Pick(C,C.Mini,C.Mini+1);
            else if (X<0) { if (C.Mini%2 && Have.Contains(C.Mini-1)) Pick(C,C.Mini,C.Mini-1); }
            else
            {
                int32 Best=INDEX_NONE,Least=100;
                for (const int32 Id : Have)
                {
                    const int32 Way=(Id/2-C.Mini/2)*Y;
                    if (const int32 Far=Way*10+FMath::Abs(Id%2-C.Mini%2);Way>0 && Far<Least) { Least=Far; Best=Id; }
                }
                if (Best>=0) Pick(C,C.Mini,Best);
            }
            break;
        }
        default:
        {
            const int32 Count=Wallet().History().Num(),Next=C.ReceiptPage*ReceiptsShown+C.Receipt+Y;
            if (Y && Next>=0 && Next<Count)
            {
                C.ReceiptPage=Next/ReceiptsShown;
                C.Receipt=INDEX_NONE;
                Pick(C,C.Receipt,Next%ReceiptsShown);
            }
            if (X && C.ReceiptPage+X>=0 && (C.ReceiptPage+X)*ReceiptsShown<Count)
            {
                C.ReceiptPage+=X; C.Receipt=0;
                C.Cue(TEXT("Page"));
                C.bWrite=true;
            }
        }
        }
    }

    // ---- hold for one second: nothing is ordered with a single press
    bool CanHold(const FCase& C,EAct Act)
    {
        if (C.bNaming) return false;
        if (C.At==EAt::Close) return Act==EAct::Go && !C.bDone && !(C.Op==EOp::Gift && GiftShort(C.OrderId));
        if (C.At!=EAt::Main) return false;
        if (Act==EAct::Go) return C.Tab==TabCredits && !Wallet().HasPending() && !(C.Want>=0 && !Need(C));
        return (Act==EAct::Update || Act==EAct::Delete) && C.Tab==TabCollection && C.bSets && Chosen(C);
    }
    bool Press(FCase& C,EAct Act)
    {
        if (C.Held!=EAct::None || !CanHold(C,Act)) return false;
        C.Held=Act;
        C.HeldFor=0;
        return true;
    }
    void Confirm(FCase& C)
    {
        const EResult Answer=C.Op==EOp::Buy ? Wallet().Buy(C.OrderId) : C.Op==EOp::Gift ? Wallet().Gift(C.OrderId) : Wallet().Refund(C.OrderId);
        C.bDone=true;
        C.Result=uint8(Answer);
        C.Cue(Answer==EResult::Ok ? TEXT("Stamp") : TEXT("Pencil"));
        if (Answer==EResult::Ok && C.OrderId>PassId) C.Cue(TEXT("Coin"),.26f);
    }
    void TopUp(FCase& C)
    {
        const EResult Answer=C.Pack==PackExact ? Wallet().LoadExact(C.Want,Need(C)) : Wallet().LoadPack(C.Pack);
        C.PaidPack=C.Pack;
        C.Paid=Answer==EResult::Ok ? TEXT("Paid") : Answer==EResult::Failed ? TEXT("payment declined") : Answer==EResult::Pending ? TEXT("payment pending") : TEXT("unavailable");
        C.Cue(Answer==EResult::Ok ? TEXT("Stamp") : TEXT("Pencil"));
        if (Answer==EResult::Ok) C.Cue(TEXT("Coin"),.24f);
    }
    void Complete(FCase& C,EAct Act)
    {
        C.bWrite=true;
        if (Act==EAct::Go) { if (C.At==EAt::Close) Confirm(C); else TopUp(C); return; }
        const FOutfit* Set=Chosen(C);
        if (!Set) return;
        if (Act==EAct::Update) { Looks().Update(Role(),Set->Id); C.Cue(TEXT("Tape")); }
        else { Looks().Remove(Role(),Set->Id); C.Row=RowRole; C.SetPage=0; C.Cue(TEXT("Page")); }
    }

    void Go(FCase& C)
    {
        const int32 Id=Item(C);
        if (C.At==EAt::Close)
        {
            const int32 Ordered=C.OrderId;
            if (!C.bDone)
            {
                if (C.Op==EOp::Gift && GiftShort(Ordered)) Leave(C,[Ordered](FCase& K) { ToCredits(K,Ordered,EOp::Gift); });
                return;
            }
            if (EResult(C.Result)!=EResult::Ok) return;
            if (C.Op==EOp::Buy && Ordered<CosmeticCount) { Wallet().SetEquipped(Ordered,true); C.Cue(TEXT("Weapon")); }
            Leave(C);
            return;
        }
        if (C.At!=EAt::Main) return;
        if (C.Tab==TabCredits) { if (C.Want>=0 && !Need(C)) Return(C,true); return; }
        if (C.Tab==TabCollection && C.bSets) { SetGo(C); return; }
        if (C.Tab==TabCollection && Id<0) { SetTab(C,TabFinishes); return; }
        if (Id<0 || Wallet().HasPending()) return;
        if (Wallet().Owns(Id))
        {
            if (Id<CosmeticCount) { Wallet().SetEquipped(Id,!Wallet().Equipped(Id)); C.Cue(TEXT("Weapon")); C.bWrite=true; }
            else if (Id==PassId) Claim(C);
        }
        else if (Wallet().Shortfall(Id)) ToCredits(C,Id,EOp::Buy);
        else Order(C,EOp::Buy);
    }
    void Act(FCase& C,EAct What)
    {
        const int32 Id=Item(C);
        const bool bFinish=OnFinish(C),bSet=C.At==EAt::Main && C.Tab==TabCollection && C.bSets && Chosen(C);
        switch (What)
        {
        case EAct::Go: if (!Press(C,What)) Go(C); break;
        case EAct::Update:
        case EAct::Delete: Press(C,What); break;
        case EAct::Claim: if (C.At==EAt::Main && C.Tab==TabOffers && C.Offer==0 && Wallet().PassReward()) Claim(C); break;
        case EAct::Return: if (C.At==EAt::Main) Return(C,true); break;
        case EAct::Previous: if (C.At==EAt::Main) SetTab(C,C.Tab-1); break;
        case EAct::Next: if (C.At==EAt::Main) SetTab(C,C.Tab+1); break;
        case EAct::Back:
            if (C.bNaming) EndName(C,false);
            else if (C.At==EAt::Inspect) { C.At=EAt::Move; C.Cue(TEXT("Weapon"),.38f); }
            else if (C.At==EAt::Close) Leave(C);
            else if (C.At==EAt::Main && C.Want>=0 && !C.bSoft) Return(C,false);
            // On the way in too, like the other pages.
            else if (C.At==EAt::Main || C.View.Lid<1 || !C.View.There())
            {
                C.bOpen=false;
                C.At=EAt::Move;
                Forget(C);
                C.Cue(TEXT("Return"));
            }
            break;
        case EAct::Favourite: if (C.At==EAt::Main && C.Tab==TabFinishes) { Wallet().ToggleFavorite(Id); C.Cue(TEXT("Tape")); C.bWrite=true; } break;
        case EAct::Rotation: if (bFinish && C.Tab==TabCollection) { Looks().ToggleRotationFavorite(Role(),Id); C.Cue(TEXT("Tape")); C.bWrite=true; } break;
        case EAct::Inspect:
            if (!bFinish) break;
            C.At=EAt::Inspect;
            C.View.bOriginal=false; C.View.Yaw=C.Spin=0; C.View.Zoom=1;
            C.Cue(TEXT("Tag"));
            C.bWrite=true;
            break;
        case EAct::Trial: if (bFinish) C.Trial=Id; break;
        case EAct::Gift: if (bFinish) Order(C,EOp::Gift); break;
        case EAct::Refund: if (bFinish && Wallet().CanRefund(Id)) Order(C,EOp::Refund); break;
        case EAct::Rename: if (bSet) StartName(C,Chosen(C)->Id); break;
        case EAct::Duplicate:
            if (!bSet) break;
            if (Looks().Duplicate(Role(),Chosen(C)->Id)==EResult::Ok) { C.Note=nullptr; C.Cue(TEXT("Tape")); C.bWrite=true; }
            else Refuse(C,TEXT("This profession already has 20 sets."));
            break;
        case EAct::Original: if (C.At==EAt::Inspect) { C.View.bOriginal=!C.View.bOriginal; C.Cue(TEXT("Tape")); } break;
        case EAct::TurnLeft: if (C.At==EAt::Inspect) C.Spin-=600; break;
        case EAct::TurnRight: if (C.At==EAt::Inspect) C.Spin+=600; break;
        case EAct::ZoomIn:
        case EAct::ZoomOut: if (C.At==EAt::Inspect) C.View.Zoom=FMath::Clamp(C.View.Zoom*(What==EAct::ZoomIn ? 1.12f : 1/1.12f),.7f,2.f); break;
        default: break;
        }
    }

    // ---- keys over the picture, each beside what it controls. Units are 1280 by 720.
    constexpr float KeyPx=15.5f/1.12f, ActionPx=17.5f/1.12f, KeyPad=7, KeyGap=6, KeyHigh=21;
    struct FHint
    {
        FVector2D Place;
        FString Key,Action;
        EAct Does=EAct::None;
        float Side=0;       // 0 starts at the place, .5 around it, 1 ends there
        bool bHold=false;
        FLinearColor Colour=ShadyportHaze::Ivory;
        float KeyWide() const { return Key.IsEmpty() ? 0 : ShadyportDrumMenu::FPen::Width(Key,KeyPx)+KeyPad*2; }
        float Wide() const { return KeyWide()+(Action.IsEmpty() ? 0 : (Key.IsEmpty() ? 0 : KeyGap)+ShadyportDrumMenu::FPen::Width(Action,ActionPx)); }
        float Left() const { return Place.X-Wide()*Side; }
    };
    TArray<FHint> Hints(const FCase& C)
    {
        TArray<FHint> Out;
        if (!C.bOpen || !C.bSeen) return Out;
        const auto Put=[&Out](double X,double Y,const TCHAR* Key,const FString& Action,EAct Does,float Side=0,bool bHold=false)
        {
            Out.Add({FVector2D(X,Y),FCString::Strlen(Key)>1 ? Say(Key) : FString(Key),Action,Does,Side,bHold});
        };
        const auto Tell=[&Out](double X,double Y,const FString& Text,float Side,FLinearColor Colour=ShadyportHaze::Ivory)
        {
            Out.Add({FVector2D(X,Y),FString(),Text,EAct::None,Side,false,Colour});
        };
        const TCHAR* const Enter=TEXT("Enter");
        const int32 Id=Item(C);
        const auto& W=Wallet();
        if (C.bNaming)
        {
            const FVector2D P=C.Seen[SpotSets].At(1,.2);
            Put(P.X+14,P.Y,Enter,Say(TEXT("Save")),EAct::None);
            return Out;
        }
        if (C.At==EAt::Main)
        {
            const FVector2D Left=C.Seen[SpotTab0].At(0,.5),Right=C.Seen[SpotTab4].At(1,.5);
            Put(Left.X-9,Left.Y,TEXT("Q"),FString(),EAct::Previous,1);
            Put(Right.X+9,Right.Y,TEXT("E"),FString(),EAct::Next);
            const bool bPending=W.HasPending();
            if (OnFinish(C))
            {
                const FVector2D Plate=C.Seen[(C.Tab==TabFinishes ? SpotPlate0 : SpotMini0)+Id].At(0,1);
                Put(Plate.X+9,Plate.Y+19,C.Tab==TabFinishes ? TEXT("F") : TEXT("V"),FString(),C.Tab==TabFinishes ? EAct::Favourite : EAct::Rotation);
                Put(155,504,TEXT("I"),Say(TEXT("Inspect##do")),EAct::Inspect);
                Put(155,533,TEXT("T"),Say(TEXT("Try in TestZone")),EAct::Trial);
                Put(155,562,TEXT("G"),Say(TEXT("Gift")),EAct::Gift);
                if (W.CanRefund(Id)) Put(155+Out.Last().Wide()+16,562,TEXT("R"),Say(TEXT("Refund")),EAct::Refund);
            }
            if (Id>=0 && !(C.Tab==TabCollection && C.bSets) && !bPending)
            {
                const TCHAR* Main=W.Owns(Id) ? Id<CosmeticCount ? W.Equipped(Id) ? TEXT("Unequip") : TEXT("Equip") : Id==PassId && W.PassReward() ? TEXT("Claim rewards") : nullptr :
                    W.Shortfall(Id) ? TEXT("Add SC") : TEXT("Buy");
                if (Main) Put(997,633,Enter,Say(Main),EAct::Go);
                if (Id==PassId && !W.Owns(Id) && W.PassReward()) Put(997,664,TEXT("C"),Say(TEXT("Claim rewards")),EAct::Claim);
            }
            if (C.Tab==TabCredits)
            {
                if (C.Want>=0 && !Need(C)) Put(640,640,Enter,Say(TEXT("Return to item")),EAct::Return,.5f);
                else if (!bPending)
                {
                    const bool bExact=C.Pack==PackExact;
                    const FVector2D P=C.Seen[bExact ? int32(SpotExact) : SpotPack0+C.Pack].At(.5,0);
                    Put(FMath::Clamp(P.X,220.,1040.),bExact ? P.Y+22 : 633,Enter,
                        ShadyportText::Show(FString::Printf(TEXT("Hold to add %s SC"),*Number(bExact ? Need(C) : Packs()[C.Pack].Credits))),EAct::Go,.5f,true);
                }
            }
            if (C.Tab==TabCollection && C.bSets)
            {
                const FVector2D P=C.Seen[SpotSets].At(1,.74);
                const double X=FMath::Min(1135.,P.X+15);
                double Y=P.Y-40;
                const auto Next=[&](const TCHAR* Key,const TCHAR* Text,EAct Does,bool bHold=false) { Put(X,Y,Key,Say(Text),Does,0,bHold); Y+=bHold ? 36 : 30; };
                if (Chosen(C))
                {
                    Next(Enter,TEXT("Apply"),EAct::Go);
                    Next(TEXT("N"),TEXT("Rename"),EAct::Rename);
                    Next(TEXT("D"),TEXT("Duplicate"),EAct::Duplicate);
                    Next(TEXT("U"),TEXT("Hold to update"),EAct::Update,true);
                    Next(TEXT("X"),TEXT("Hold to delete"),EAct::Delete,true);
                }
                else if (C.Row!=RowRole) Next(Enter,C.Row==RowAuto ? TEXT("Change") : TEXT("Select"),EAct::Go);
            }
            if (C.Tab==TabCollection && !C.bSets && Id<0)
            {
                Tell(640,497,Say(TEXT("No finishes yet.")),.5f);
                Put(640,533,Enter,Say(TEXT("Finishes")),EAct::Go,.5f);
            }
            if (bPending && C.Tab!=TabReceipts) Tell(998,633,Say(TEXT("Simulated payment pending")),0,ShadyportDrumMenu::Gold);
        }
        if (C.At==EAt::Close)
        {
            const FVector2D P=C.Seen[SpotTag].At(0,.08);
            const bool bShort=!C.bDone && C.Op==EOp::Gift && GiftShort(C.OrderId);
            if (!C.bDone) Put(P.X-27,P.Y,Enter,Say(bShort ? TEXT("Add SC") : C.Op==EOp::Buy ? TEXT("Hold to buy") : C.Op==EOp::Gift ? TEXT("Hold to gift") : TEXT("Hold to refund")),EAct::Go,1,!bShort);
            else if (EResult(C.Result)==EResult::Ok) Put(P.X-27,P.Y,Enter,Say(C.Op==EOp::Buy && C.OrderId<CosmeticCount ? TEXT("Equip now") : TEXT("Done")),EAct::Go,1);
        }
        if (C.At==EAt::Inspect && C.View.Hold>=1)
        {
            Put(573,667,TEXT("A"),FString(),EAct::TurnLeft,1);
            Put(577,667,TEXT("D"),Say(TEXT("Turn")),EAct::TurnRight);
            Put(673,667,TEXT("O"),Say(C.View.bOriginal ? TEXT("Finish") : TEXT("Original")),EAct::Original);
            Put(807,667,TEXT("W"),FString(),EAct::ZoomIn,1);
            Put(811,667,TEXT("S"),Say(TEXT("Zoom")),EAct::ZoomOut);
        }
        return Out;
    }
    constexpr float BackMid=676;
    FString BackText(const FCase& C)
    {
        return Say(C.bNaming ? TEXT("Cancel") : C.At==EAt::Close ? C.bDone && EResult(C.Result)==EResult::Ok ? TEXT("Keep shopping") : TEXT("Cancel") : TEXT("Back"));
    }

    // ---- pointer
    int32 SpotUnder(const FCase& C,FVector2D P,FVector2D& UV)
    {
        if (!C.bSeen) return INDEX_NONE;
        const auto On=[&](int32 First,int32 Count) { for (int32 I=First;I<First+Count;++I) if (C.Seen[I].Under(P,UV)) return I; return int32(INDEX_NONE); };
        TArray<TPair<int32,int32>,TInlineAllocator<5>> Here={{SpotTab0,int32(TabCount)}};
        if (C.Tab==TabFinishes) Here.Append({{SpotPlate0,6},{SpotTag,1}});
        if (C.Tab==TabOffers) Here.Append({{SpotOffer0,3},{SpotTag,1}});
        if (C.Tab==TabCredits) { Here.Add({SpotPack0,6}); if (ExactOn(C)) Here.Append({{SpotWant,1},{SpotExact,1}}); }
        if (C.Tab==TabCollection) { Here.Append({{SpotSets,1},{SpotMini0,6}}); if (Item(C)>=0) Here.Add({SpotTag,1}); }
        if (C.Tab==TabReceipts) Here.Add({SpotList,1});
        for (const auto& Group : Here) if (const int32 I=On(Group.Key,Group.Value);I>=0) return I;
        return INDEX_NONE;
    }
    // Row of the sheet of sets under the pointer, or INDEX_NONE-1.
    int32 SetUnder(const FCase& C,FVector2D UV)
    {
        const double Y=(1-UV.Y)*SetsUnit;
        if (Y<200) return RowRole;
        if (Y>=222 && Y<742)
        {
            const int32 I=FMath::FloorToInt32((Y-222)/104);
            return Rows(C).Contains(I) ? I : INDEX_NONE-1;
        }
        return Y>=780 && Y<964 ? RowSave+(Y<870 ? 0 : 2)+(UV.X>.5 ? 1 : 0) : INDEX_NONE-1;
    }
    bool OverWeapon(const FCase& C,FVector2D P) { return OnFinish(C) && FBox2D(FVector2D(198,418),FVector2D(896,576)).IsInside(P); }
    void Hover(FCase& C,FVector2D P)
    {
        FVector2D UV;
        const int32 Spot=SpotUnder(C,P,UV);
        // Only what is new under the pointer counts: the keyboard keeps its own choice.
        int32 Now=Spot;
        const int32 Line=Spot==SpotSets ? SetUnder(C,UV) : Spot==SpotList ? FMath::FloorToInt32(((1-UV.Y)*ListUnit-134)/78) : 0;
        if (Spot==SpotSets || Spot==SpotList) Now=Spot*100+Line+10;
        if (Now==C.Over) return;
        C.Over=Now;
        if (Spot>=SpotPlate0 && Spot<SpotPlate0+6) Pick(C,C.Finish,Spot-SpotPlate0);
        else if (Spot>=SpotPack0 && Spot<SpotPack0+6) Pick(C,C.Pack,Spot-SpotPack0);
        else if (Spot==SpotExact && Need(C)) Pick(C,C.Pack,PackExact);
        else if (Spot>=SpotMini0 && Spot<SpotMini0+6 && Wallet().Owns(Spot-SpotMini0))
        {
            if (C.bSets) { C.bSets=false; C.Mini=INDEX_NONE; }
            Pick(C,C.Mini,Spot-SpotMini0);
        }
        else if (Spot==SpotSets && Line>RowRole)
        {
            if (!C.bSets) { C.bSets=true; C.Row=INDEX_NONE-1; }
            C.Note=nullptr;
            Pick(C,C.Row,Line);
        }
        else if (Spot==SpotList && Line>=0 && Line<ReceiptsShown && C.ReceiptPage*ReceiptsShown+Line<Wallet().History().Num()) Pick(C,C.Receipt,Line);
    }
}

FVector2D FSeen::At(double U,double V) const
{
    const FVector P=Mid+Right*(2*U-1)+Up*(2*V-1);
    return P.X>1 ? FVector2D(640+640*P.Y/P.X,360-640*P.Z/P.X) : FVector2D(-1000);
}

bool FSeen::Under(FVector2D Point,FVector2D& UV) const
{
    const FVector Way(1,(Point.X-640)/640,(360-Point.Y)/640),Face=Right^Up;
    const double Flat=Way|Face,Size=Face|Face;
    if (FMath::Abs(Flat)<UE_DOUBLE_SMALL_NUMBER || Size<=0) return false;
    const FVector P=Way*((Mid|Face)/Flat)-Mid;
    UV=FVector2D(((P^Up)|Face)/Size,((Right^P)|Face)/Size)*.5+FVector2D(.5);
    return UV.X>=0 && UV.X<=1 && UV.Y>=0 && UV.Y<=1;
}

int32 Item(const FCase& C)
{
    return C.Tab==TabFinishes ? C.Finish : C.Tab==TabOffers ? PassId+C.Offer : C.Tab==TabCollection && Wallet().Owns(C.Mini) ? C.Mini : INDEX_NONE;
}
int32 Need(const FCase& C)
{
    return C.Want<0 ? 0 : C.WantOp==EOp::Gift ? GiftShort(C.Want) : Wallet().Owns(C.Want) ? 0 : Wallet().Shortfall(C.Want);
}
bool ExactOn(const FCase& C) { return C.Want>=0 && C.WantOp==EOp::Buy; }
TArray<int32> Rows(const FCase& C)
{
    TArray<int32> Out={RowRole};
    for (int32 I=0;I<FMath::Clamp(Looks().List(Role()).Num()-C.SetPage*SetsShown,0,SetsShown);++I) Out.Add(I);
    Out.Append({RowSave,RowAuto,RowRotate,RowRestore});
    return Out;
}
FString Say(const TCHAR* Text) { return ShadyportText::Show(Text); }
FString Number(int64 Value)
{
    FString Out=FString::Printf(TEXT("%lld"),FMath::Abs(Value));
    for (int32 I=Out.Len()-3;I>0;I-=3) Out.InsertAt(I,TEXT(' '));
    return Out;
}
FString Price(int32 Amount) { return Number(Amount)+TEXT(" SC"); }
FString Euros(int32 Cents) { return FString::Printf(TEXT("%d%c%02d €"),Cents/100,ShadyportText::Portuguese() ? TEXT(',') : TEXT('.'),Cents%100); }

UTexture* FCase::Paper() const { return Pad ? Picture(*Pad) : nullptr; }

void FCase::Cue(const TCHAR* Sound,float Wait)
{
    // Three takes of each, one after the other.
    int32& Take=Takes.FindOrAdd(Sound,INDEX_NONE);
    Take=(Take+1)%3;
    Cues.Add({Sound,Take,Wait});
}

void Open(FCase& C,int32 Finish,bool bAtOnce)
{
    const FView Was=C.View;
    const auto Pad=C.Pad;
    const float Bar=C.Rows;
    C=FCase();
    // Turning back before the camera is home: nothing jumps.
    C.View=Was;
    C.View.Close=C.View.Hold=0;
    C.Rows=Bar;
    C.Pad=Pad ? Pad : TSharedPtr<FPad>(MakePad());
    C.bOpen=true;
    C.Finish=FMath::Clamp(Finish,0,CosmeticCount-1);
    if (bAtOnce) { C.View.Fly=Length; C.View.Clock=LidTo; C.Rows=0; }
}

void Tick(FCase& C,float Dt)
{
    using namespace ShadyportWorldMap;
    FView& V=C.View;
    // A long frame must not swallow the shot.
    const float Slice=FMath::Min(Dt,.05f),Before=V.Fly;
    V.Fly=FMath::Clamp(V.Fly+(C.bOpen ? Slice : -1.2f*Slice),0.f,Length);
    const auto Ease=[Dt](float& Value,bool bIn,float In,float Out) { Value=FMath::Clamp(Value+(bIn ? Dt/In : -Dt/Out),0.f,1.f); };
    Ease(C.Rows,!C.bOpen && V.Fly<NearMenu,.42f,.31f);
    Ease(C.Back,C.bOpen && V.Fly>=LampAt,.3f,.14f);
    if (V.Fly<=0)
    {
        if (!C.bOpen && C.Pad) { const float Bar=C.Rows; C=FCase(); C.Rows=Bar; }
        return;
    }
    if (C.bOpen && Before<LampAt && V.Fly>=LampAt) C.Cues.Add({TEXT("Lamp"),INDEX_NONE,0});

    // Two latches and the lid. On leaving it shuts sooner, while the camera is still near.
    const float Was=V.Clock;
    if (!C.bOpen) V.Clock=FMath::Max(0.f,V.Clock-1.7f*Slice);
    else if (V.Fly>=CaseAt) V.Clock=FMath::Min(LidTo,V.Clock+Slice);
    const auto Passed=[&](float Time) { return Was<Time && V.Clock>=Time; };
    if (Passed(LatchOne) || Passed(LatchTwo)) C.Cue(TEXT("Latch"));
    if (Passed(LidFrom)) C.Cue(TEXT("Open"));
    if (Was>=LidFrom+.06f && V.Clock<LidFrom+.06f) C.Cue(TEXT("Shut"));
    V.Lid=FMath::SmoothStep(LidFrom,LidTo,V.Clock);

    // To the tag and back, to the hand and back.
    const bool bTag=C.bOpen && C.bOrder,bHand=C.bOpen && C.At==EAt::Inspect;
    Ease(V.Close,bTag,.62f,.52f);
    Ease(V.Hold,bHand,.42f,.38f);
    if (C.bOpen && C.At==EAt::Move && V.There() && V.Lid>=1)
    {
        if (bTag) { if (V.Close>=1) { C.At=EAt::Close; C.bWrite=true; } }
        else if (V.Close<=0 && V.Hold<=0)
        {
            C.At=EAt::Main;
            C.bWrite=true;
            V.bOriginal=false; V.Yaw=0; V.Zoom=1;
            C.Over=INDEX_NONE;
            if (const auto After=MoveTemp(C.After)) { C.After=nullptr; After(C); }
        }
    }
    if (C.GiftIn>=0 && (C.GiftIn-=Dt)<0 && OnFinish(C)) Order(C,EOp::Gift);

    if (C.At==EAt::Inspect)
    {
        C.Spin+=C.Turn*1620*Dt;
        V.Yaw=FMath::UnwindDegrees(V.Yaw+C.Spin*Dt);
        C.Spin*=FMath::Exp(-6.32f*Dt);
    }
    if (C.Held!=EAct::None)
    {
        const EAct Now=C.Held;
        if (!CanHold(C,Now)) C.Held=EAct::None;
        else if ((C.HeldFor+=Dt)>=HoldLength) { C.Held=EAct::None; Complete(C,Now); }
    }

    // What lies in the case. The tag is there while there is something to say about it.
    const int32 Id=Item(C);
    const bool bHistory=!Wallet().History().IsEmpty();
    const auto On=[](std::initializer_list<int32> Some) { uint32 Mask=0; for (const int32 Part : Some) Mask|=1u<<Part; return Mask; };
    V.Weapon=(C.Tab==TabFinishes || C.Tab==TabCollection) ? Id : INDEX_NONE;
    V.Parts=On({PartCase,PartLid,PartStruts,PartTabs});
    switch (C.Tab)
    {
    case TabFinishes: V.Parts|=On({PartFoam+Id,PartFinishes,PartTag}); break;
    case TabOffers: V.Parts|=On({PartOffer+C.Offer,PartOffers,PartCard,PartTag}); break;
    case TabCredits: V.Parts|=On({PartRolls,PartOrigins,PartPacks})|(ExactOn(C) ? On({PartWant}) : 0); break;
    case TabCollection: V.Parts|=On({PartCollection})|(Id>=0 ? On({PartFoam+Id,PartTag}) : On({PartBlank})); break;
    default: V.Parts|=On({PartList})|(bHistory ? On({PartSpikes,PartSlip}) : On({PartBlank})); break;
    }

    if (C.bPortuguese!=ShadyportText::Portuguese()) { C.bPortuguese=!C.bPortuguese; C.bWrite=true; }
    if (C.bWrite && C.bOpen && C.Pad) { C.bWrite=false; Write(*C.Pad,C); }
}

void Release(FCase& C) { C.Held=EAct::None; C.Turn=0; C.bDrag=false; C.Down=FVector2D(-1); }

void Key(FCase& C,const FKey& K,bool bRepeat)
{
    if (C.bNaming)
    {
        if (K==EKeys::BackSpace) { C.Name=C.bFresh ? FString() : C.Name.LeftChop(1); C.bFresh=false; C.bWrite=true; }
        else if (bRepeat) return;
        else if (K==EKeys::Enter) EndName(C,true);
        else if (K==EKeys::Escape) EndName(C,false);
        return;
    }
    if (C.At==EAt::Inspect)
    {
        if (K==EKeys::A || K==EKeys::Left) { C.Turn=-1; return; }
        if (K==EKeys::D || K==EKeys::Right) { C.Turn=1; return; }
        if (K==EKeys::W || K==EKeys::Up) { Act(C,EAct::ZoomIn); return; }
        if (K==EKeys::S || K==EKeys::Down) { Act(C,EAct::ZoomOut); return; }
    }
    if (K==EKeys::D && C.At==EAt::Main && C.Tab==TabCollection && C.bSets && Chosen(C))
    {
        if (!bRepeat) Act(C,EAct::Duplicate);
        return;
    }
    if (K==EKeys::Left || K==EKeys::A) { Step(C,-1,0); return; }
    if (K==EKeys::Right || K==EKeys::D) { Step(C,1,0); return; }
    if (K==EKeys::Up || K==EKeys::W) { Step(C,0,-1); return; }
    if (K==EKeys::Down || K==EKeys::S) { Step(C,0,1); return; }
    if (bRepeat) return;
    static const TPair<FKey,EAct> Keys[]={{EKeys::Enter,EAct::Go},{EKeys::SpaceBar,EAct::Go},{EKeys::Escape,EAct::Back},{EKeys::Q,EAct::Previous},{EKeys::E,EAct::Next},
        {EKeys::F,EAct::Favourite},{EKeys::V,EAct::Rotation},{EKeys::I,EAct::Inspect},{EKeys::T,EAct::Trial},{EKeys::G,EAct::Gift},{EKeys::R,EAct::Refund},
        {EKeys::C,EAct::Claim},{EKeys::N,EAct::Rename},{EKeys::U,EAct::Update},{EKeys::X,EAct::Delete},{EKeys::O,EAct::Original}};
    for (const auto& Pair : Keys)
    {
        if (Pair.Key!=K) continue;
        Act(C,Pair.Value);
        // The letter of the key that starts a name is not part of it.
        C.bSkip=C.bNaming && K!=EKeys::Enter;
        return;
    }
}

void KeyUp(FCase& C,const FKey& K)
{
    C.bSkip=false;
    if (K==EKeys::Enter || K==EKeys::SpaceBar || K==EKeys::U || K==EKeys::X) C.Held=EAct::None;
    if (K==EKeys::A || K==EKeys::D || K==EKeys::Left || K==EKeys::Right) C.Turn=0;
}

void Type(FCase& C,TCHAR Letter)
{
    if (!C.bNaming || Letter<TEXT(' ') || Letter==0x7f) return;
    if (C.bSkip) { C.bSkip=false; return; }
    if (C.bFresh) C.Name.Reset();
    C.bFresh=false;
    if (C.Name.Len()<OutfitNameLimit) C.Name.AppendChar(Letter);
    C.bWrite=true;
}

void MouseMove(FCase& C,FVector2D P)
{
    const float Way=float(P.X-C.Last.X);
    C.Last=P;
    if (C.At==EAt::Inspect && C.bDrag)
    {
        C.View.Yaw=FMath::UnwindDegrees(C.View.Yaw+Way/1280*440);
        C.Spin=FMath::Clamp(Way/1280*440*30,-500.f,500.f);
        return;
    }
    if (C.At!=EAt::Main || C.Held!=EAct::None || C.bNaming) return;
    // Pulling the weapon takes it out of the foam.
    if (C.Down.X>=0 && OverWeapon(C,C.Down) && FMath::Abs(P.X-C.Down.X)>15)
    {
        C.Down=FVector2D(-1);
        C.bDrag=true;
        Act(C,EAct::Inspect);
        return;
    }
    Hover(C,P);
}

void MouseDown(FCase& C,FVector2D P)
{
    C.Down=C.Last=P;
    if (C.Back>.5f && ShadyportHaze::In(P,ShadyportMenu::Edge-12,BackMid-16,170,32)) { Act(C,EAct::Back); return; }
    if (C.bNaming) { EndName(C,false); return; }
    for (const FHint& Hint : Hints(C))
        if (Hint.Does!=EAct::None && ShadyportHaze::In(P,Hint.Left()-5,Hint.Place.Y-15,Hint.Wide()+10,30)) { Act(C,Hint.Does); return; }
    if (C.At==EAt::Inspect) { C.bDrag=true; C.Spin=0; return; }
    if (C.At!=EAt::Main) return;
    FVector2D UV;
    const int32 Spot=SpotUnder(C,P,UV);
    if (Spot<0) return;
    if (Spot<=SpotTab4) { SetTab(C,Spot-SpotTab0); return; }
    if (Spot>=SpotOffer0 && Spot<SpotOffer0+3) { Pick(C,C.Offer,Spot-SpotOffer0); return; }
    if (Spot==SpotTag) { Go(C); return; }
    if (Spot==SpotWant) { Return(C,false); return; }
    C.Over=INDEX_NONE;
    Hover(C,P);
    if (Spot!=SpotSets) return;
    const int32 Line=SetUnder(C,UV);
    if (Line==RowRole) SetRole(C,FMath::FloorToInt32(UV.X*3));
    else if (Line>=RowSave) SetGo(C);
}

void MouseUp(FCase& C) { C.Held=EAct::None; C.bDrag=false; C.Down=FVector2D(-1); }

void Wheel(FCase& C,float Delta)
{
    if (C.At==EAt::Inspect) Act(C,Delta>0 ? EAct::ZoomIn : EAct::ZoomOut);
    else if (C.At==EAt::Main && C.Tab==TabReceipts) Step(C,0,Delta>0 ? -1 : 1);
}

int32 Draw(const FCase& C,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer)
{
    using ShadyportHaze::Ivory;
    using ShadyportDrumMenu::Gold;
    const FVector2f View(G.GetLocalSize());
    const float S=FMath::Max(.01f,FMath::Min(View.X/1280.f,View.Y/720.f));
    const ShadyportDrumMenu::FPen Pen(G,Out,Layer,S,nullptr);
    const auto Put=[&](const FHint& Hint,float A)
    {
        float X=Hint.Left();
        const float Mid=Hint.Place.Y;
        if (const float W=Hint.KeyWide();W>0)
        {
            Pen.Box(X,Mid-KeyHigh*.5f,W,KeyHigh,Gold.CopyWithNewOpacity(A),3.4f);
            Pen.Label(X+KeyPad,Mid,KeyPx,Hint.Key,RGB(0x0F0F0F,A));
            X+=W+KeyGap;
        }
        Pen.Label(X,Mid,ActionPx,Hint.Action,Hint.Colour.CopyWithNewOpacity(A),0,false,true);
        if (!Hint.bHold) return;
        // The line under the words fills while the key is held.
        const float Wide=Hint.Wide(),Part=C.Held==Hint.Does ? FMath::Clamp(C.HeldFor/HoldLength,0.f,1.f) : 0;
        Pen.Box(Hint.Left(),Mid+14,Wide,2.5f,Ivory.CopyWithNewOpacity(.28f*A),1);
        if (Part>0) Pen.Box(Hint.Left(),Mid+14,Wide*Part,2.5f,Gold.CopyWithNewOpacity(A),1);
    };
    if (C.Back>.005f) Put({FVector2D(ShadyportMenu::Edge,BackMid),Say(TEXT("Esc")),BackText(C)},C.Back);
    if (C.At!=EAt::Move && C.At!=EAt::Inspect && C.bOpen)
    {
        const FString Have=Price(Wallet().Balance()),Sim=Say(TEXT("Simulation only. No charges."));
        const float Left=ShadyportMenu::Right-Pen.Width(Have,24);
        Pen.Label(Left,30,24,Have,Gold,0,false,true);
        const FString Money=TEXT("$ ")+Number(ShadyportProfile::Local().Credits);
        Pen.Label(Left-16-Pen.Width(Money,24),30,24,Money,Ivory,0,false,true);
        Pen.Label(ShadyportMenu::Right-Pen.Width(Sim,14),54,14,Sim,Ivory.CopyWithNewOpacity(.85f),0,false,true);
    }
    for (const FHint& Hint : Hints(C)) Put(Hint,1);
    return Layer;
}
}
