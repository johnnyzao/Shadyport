#include "ShadyportStoreCase.h"
#include "ShadyportHaze.h"
#include "ShadyportFonts.h"
#include "ShadyportText.h"
#include "../Commerce/ShadyportLocalCommerce.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Slate/WidgetRenderer.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SLeafWidget.h"

// Everything printed in the hard case of the STORE page. Each function writes one sheet, in the units of the approved
// preview, on its own place of the one picture. The light of the room does the rest.
namespace ShadyportStoreCase
{
using namespace ShadyportSC;
using ShadyportHaze::RGB;
using ShadyportType::EFace;

namespace
{
    const FLinearColor Ink=RGB(0x1A1818),Red=RGB(0x9E1C18),Brown=RGB(0x5C3E22),Green=RGB(0x185434),Paper=RGB(0xCEC4AE),
        Gold=RGB(0xFFC01A),Dark=RGB(0x1E1F22),Soft=RGB(0x54483A),Faint=RGB(0x6B5B46),Steel=RGB(0x7A7C80);
    // Places on T_StoreArt (2048 by 1536), from Assets/Interface/Menu/Basement/Store/textures.py.
    const FBox2f Kraft(FVector2f(1252,0),FVector2f(1692,595)),Sheet(FVector2f(1252,600),FVector2f(2012,1020)),Coin(FVector2f(1704,0),FVector2f(2024,320)),
        Star(FVector2f(1704,330),FVector2f(1834,450)),Loop(FVector2f(1834,330),FVector2f(1964,450));
    constexpr float InkRoom=12, InkBase=68, InkHigh=98;
    struct FWord { const TCHAR* Text; float Left,Top,Wide; };
    const FWord Words[]={
#define STORE_INK(Text,Left,Top,Wide) {Text,Left,Top,Wide},
#include "ShadyportStoreSpots.inl"
#undef STORE_INK
    };
    const FWord* Pencilled(const FString& Text) { for (const FWord& Word : Words) if (Text==Word.Text) return &Word; return nullptr; }

    FString Loud(const TCHAR* Text) { return ShadyportType::Upper(Say(Text)); }
    FString NameOf(int32 Id) { return Say(Products()[Id].Name); }
    FString WeaponOf(int32 Id) { return Id<CosmeticCount ? ShadyportType::Upper(Products()[Id].Weapon) : FString(); }
    FString PriceOf(int32 Id) { return Products()[Id].PriceSC ? Price(Products()[Id].PriceSC) : Euros(Products()[Id].PriceCents); }
    FString Day(const FDateTime& Time)
    {
        static const TCHAR* const Months[]={TEXT("Jan##month"),TEXT("Feb##month"),TEXT("Mar##month"),TEXT("Apr##month"),TEXT("May##month"),TEXT("Jun##month"),
            TEXT("Jul##month"),TEXT("Aug##month"),TEXT("Sep##month"),TEXT("Oct##month"),TEXT("Nov##month"),TEXT("Dec##month")};
        return FString::Printf(TEXT("%d %s"),Time.GetDay(),*Loud(Months[Time.GetMonth()-1]));
    }

    struct FTag
    {
        FString Sub,Name,Price,Foot,Stamp;
        TArray<TPair<FString,FString>,TInlineAllocator<3>> Rows;
        TArray<FString,TInlineAllocator<3>> Pencil;
        FLinearColor StampInk=Green;
        bool bGold=false;
    };
    FTag TagOf(const FCase& C,int32 Id)
    {
        const auto& W=Get();
        const auto& P=Products()[Id];
        FTag T;
        static const TCHAR* const Kinds[]={TEXT("Season"),TEXT("Monthly"),TEXT("One-time")};
        T.Sub=Id<CosmeticCount ? WeaponOf(Id) : Loud(Kinds[Id-PassId]);
        T.Name=ShadyportType::Upper(NameOf(Id));
        T.Price=PriceOf(Id);
        T.Foot=Id<CosmeticCount ? Say(TEXT("COSMETIC ONLY. WEAPON STATS STAY THE SAME.")) : Id==PassId ? FString() :
            Say(Id==ClubId ? TEXT("PASS NOT INCLUDED.") : TEXT("ONE-TIME PACK."));
        const auto Row=[&T](const TCHAR* Label,const FString& Value) { T.Rows.Emplace(Loud(Label),Value); };
        const auto Two=[&](int32 Now,int32 Next) { Row(TEXT("You have"),Price(Now)); Row(TEXT("After"),Price(Next)); };
        const auto Short=[&T](int32 Missing)
        {
            if (ShadyportText::Portuguese()) T.Pencil={TEXT("faltam"),Number(Missing),TEXT("SC")};
            else T.Pencil={Number(Missing),TEXT("SC short")};
        };
        const bool bAnswered=C.bOrder && C.bDone,bPaid=bAnswered && EResult(C.Result)==EResult::Ok;
        const int32 Have=W.Balance(),Level=W.PassLevel();
        const FString Reached=FString::Printf(TEXT("%d / %d"),Level,PassLevels);
        if (C.bOrder && C.Op==EOp::Gift)
        {
            T.Foot=Say(TEXT("GIFTS USE PURCHASED SC ONLY. UP TO 5 PER DAY."));
            Row(TEXT("Gift to"),Loud(TEXT("Test recipient")));
            Row(TEXT("Purchased SC"),Price(W.Balance(EOrigin::Paid)));
            if (bPaid) T.Stamp=Loud(TEXT("Gift sent##stamp"));
            else if (const int32 Missing=P.PriceSC-W.Balance(EOrigin::Paid);Missing>0 && !bAnswered) Short(Missing);
        }
        else if (C.bOrder && C.Op==EOp::Refund)
        {
            T.Foot=Say(TEXT("REFUND. WITHIN 7 DAYS. UP TO 3 PER YEAR."));
            T.Price=TEXT("+")+Price(P.PriceSC);
            if (bPaid) T.Stamp=Loud(TEXT("Refunded"));
            else Two(Have,Have+P.PriceSC);
        }
        else if (bPaid) T.Stamp=Loud(TEXT("Paid"));
        else if (W.Owns(Id))
        {
            T.bGold=W.Equipped(Id);
            T.Price=Loud(T.bGold ? TEXT("Equipped") : TEXT("Owned"));
            if (Id<CosmeticCount)
            {
                const FDateTime Bought=W.BoughtAt(Id);
                if (Bought.GetTicks()) Row(TEXT("Bought"),Day(Bought)); else Row(TEXT("Unlocked"),FString());
                if (W.CanRefund(Id)) Row(TEXT("Refund until"),Day(Bought+FTimespan::FromDays(7)));
            }
            else if (Id==PassId)
            {
                Row(TEXT("Level"),Reached);
                Row(TEXT("Rewards"),W.PassReward() ? TEXT("+")+Price(W.PassReward()) : W.ClaimedPremium() ? Loud(TEXT("Claimed")) : Price(700));
            }
            else if (Id==ClubId) Row(TEXT("Active until"),Day(W.ClubUntil()));
        }
        else if (Id>PassId)
        {
            const int32 Given=Id==ClubId ? 1000 : 1500;
            Row(TEXT("You get"),Price(Given));
            Row(TEXT("After"),Price(Have+Given));
        }
        else
        {
            if (Id==PassId) Row(TEXT("Level"),Reached);
            if (const int32 Missing=W.Shortfall(Id)) Short(Missing);
            else Two(Have,Have-P.PriceSC);
        }
        const TCHAR* Bad=nullptr;
        if (bAnswered && !bPaid) switch (EResult(C.Result))
        {
        case EResult::Failed: Bad=TEXT("payment declined"); break;
        case EResult::Pending: Bad=TEXT("payment pending"); break;
        case EResult::Owned: Bad=TEXT("already owned"); break;
        case EResult::Unavailable: Bad=TEXT("unavailable"); break;
        default: Bad=TEXT("not eligible"); break;
        }
        else if (!bAnswered && W.HasPending() && W.PendingProduct()==Id) Bad=TEXT("payment pending");
        if (Bad)
        {
            T.Pencil={Say(Bad)};
            if (T.Rows.Num()>1) T.Rows.SetNum(1);
        }
        return T;
    }

    enum class ESide : uint8 { Left, Middle, Right };
    struct FPress
    {
        const FGeometry& G;
        FSlateWindowElementList& Out;
        int32& Layer;
        UTexture2D* Art;
        FVector2f Origin=FVector2f::ZeroVector;
        float S=1,Wide=0,High=0;
        // Turned pieces: the angle and the point they turn around.
        float Angle=0;
        FVector2f Around=FVector2f::ZeroVector;

        // W is the width of the sheet in its own units.
        void At(int32 Spot,float W)
        {
            const FIntRect& Area=Spots[Spot].Area;
            Origin=FVector2f(Area.Min);
            S=Area.Width()/W; Wide=W; High=Area.Height()/S;
            Angle=0;
        }
        FPaintGeometry Place(float X,float Y,float W,float H,float K=1) const
        {
            const FVector2f Size(W,H);
            const FSlateLayoutTransform Where(S*K,Origin+FVector2f(X,Y)*S);
            if (Angle==0) return G.ToPaintGeometry(Size,Where);
            const FVector2f Pivot((Around.X-X)/FMath::Max(1.f,W*K),(Around.Y-Y)/FMath::Max(1.f,H*K));
            return G.ToPaintGeometry(Size,Where,FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(Angle))),FVector2D(Pivot));
        }
        void Box(float X,float Y,float W,float H,FLinearColor C,float R=0) const
        {
            const FSlateRoundedBoxBrush Brush(FLinearColor::White,R);
            FSlateDrawElement::MakeBox(Out,++Layer,Place(X,Y,W,H),&Brush,ESlateDrawEffect::None,C);
        }
        void Ring(float X,float Y,float W,float H,FLinearColor C,float Thick,float R=0,FLinearColor Fill=FLinearColor::Transparent) const
        {
            const FSlateRoundedBoxBrush Brush(Fill,R,C,Thick);
            FSlateDrawElement::MakeBox(Out,++Layer,Place(X,Y,W,H),&Brush,ESlateDrawEffect::None,FLinearColor::White);
        }
        void Rule(float X0,float Y,float X1,float Thick=6,FLinearColor C=Ink) const { Box(X0,Y-Thick*.5f,X1-X0,Thick,C); }
        // A part of T_StoreArt.
        void Print(const FBox2f& From,float X,float Y,float W,float H,FLinearColor Tint=FLinearColor::White) const
        {
            if (!Art) return;
            FSlateBrush Brush;
            Brush.SetResourceObject(Art);
            const FVector2f Full(2048,1536);
            Brush.SetUVRegion(FBox2f((From.Min+FVector2f(.5f))/Full,(From.Max-FVector2f(.5f))/Full));
            FSlateDrawElement::MakeBox(Out,++Layer,Place(X,Y,W,H),&Brush,ESlateDrawEffect::None,Tint);
        }
        void Plate(int32 Id,float X,float Y,float W,float H,float A=1) const
        {
            const FVector2f Corner(Id%2*624,Id/2*288);
            Print(FBox2f(Corner,Corner+FVector2f(620,280)),X,Y,W,H,FLinearColor(1,1,1,A));
        }
        static FSlateFontInfo Font(EFace Face,float Px) { return ShadyportType::Font(Face,Px*.75f/ShadyportType::Fit(Face)); }
        static float Width(const FString& Text,EFace Face,float Px) { return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text,Font(Face,Px)).X; }
        // Text already in the language of the player, on its baseline. Returns the width it took.
        float Text(float X,float Base,const FString& What,EFace Face,float Px,FLinearColor C=Ink,ESide Side=ESide::Left,float Limit=0) const
        {
            if (What.IsEmpty()) return 0;
            const FSlateFontInfo Type=Font(Face,Px);
            const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
            const float W=Measure->Measure(What,Type).X,K=Limit>0 && W>Limit ? Limit/W : 1.f;
            const float Rise=Measure->GetMaxCharacterHeight(Type)+Measure->GetBaseline(Type);
            const float Left=X-(Side==ESide::Middle ? W*K*.5f : Side==ESide::Right ? W*K : 0);
            FSlateDrawElement::MakeText(Out,++Layer,Place(Left,Base-Rise*K,W+4,Px*2,K),What,Type,ESlateDrawEffect::None,C);
            return W*K;
        }
        float Big(float X,float Base,const FString& What,float Px,FLinearColor C=Ink,ESide Side=ESide::Left,float Limit=0) const { return Text(X,Base,What,EFace::Title,Px,C,Side,Limit); }
        float Lean(float X,float Base,const FString& What,float Px,FLinearColor C=Ink,ESide Side=ESide::Left,float Limit=0) const { return Text(X,Base,What,EFace::Label,Px,C,Side,Limit); }

        // The strip with the name and the price of a plate.
        void Strip(const FString& Name,const FString& Sub,const FString& Right,bool bGold) const
        {
            const float K=Wide/1240,Y=High-130*K;
            Box(28*K,Y,Wide-56*K,104*K,bGold ? Gold : Paper);
            const float R=Lean(Wide-52*K,Y+75*K,Right,66*K,Ink,ESide::Right,Wide*.36f);
            const float N=Big(52*K,Y+74*K,Name,56*K,Ink,ESide::Left,Wide*(Sub.IsEmpty() ? .55f : .44f));
            Lean(72*K+N,Y+74*K,Sub,58*K,RGB(0x463A2E),ESide::Left,FMath::Max(30.f,Wide-R-N-150*K));
        }
        void Frame(float Thick) const { Ring(0,0,Wide,High,Gold,Thick); }
        void Stamped(const FString& What,FLinearColor C,float Y)
        {
            Angle=-9; Around=FVector2f(510,Y);
            C.A=.9f;
            const float Px=150*FMath::Min(1.f,780/FMath::Max(1.f,Width(What,EFace::Title,150))),W=Width(What,EFace::Title,Px)*.5f+46;
            Ring(510-W,Y-112,W*2,220,C,15,20);
            Big(510,Y+Px*.36f,What,Px,C,ESide::Middle);
            Angle=0;
            // Worn ink.
            uint64 Q=7;
            const auto Next=[&Q](int32 Range) { Q=Q*16807%2147483647; return float(Q%Range); };
            for (int32 I=0;I<150;++I)
            {
                const float X=100+Next(820),Low=Y-130+Next(260);
                Box(X,Low,3+Next(7),2+Next(5),RGB(0xA88050,.55f));
            }
        }
        // Handwriting: words of the picture, one after the other, around the middle.
        void Pencil(TConstArrayView<FString> Line,float X,float Y)
        {
            struct FLetter { const FWord* Word; float At; };
            TArray<FLetter,TInlineAllocator<16>> Letters;
            float Full=0;
            bool bKnown=true;
            for (const FString& Part : Line)
            {
                if (Full>0) Full+=20;
                if (const FWord* Word=Pencilled(Part)) { Letters.Add({Word,Full}); Full+=Word->Wide-2*InkRoom; continue; }
                for (const TCHAR Letter : Part)
                {
                    if (Letter==TEXT(' ')) { Full+=16; continue; }
                    const FWord* Word=Pencilled(FString::Chr(Letter));
                    if (!Word) { bKnown=false; break; }
                    Letters.Add({Word,Full});
                    Full+=Word->Wide-2*InkRoom;
                }
            }
            Angle=-3; Around=FVector2f(X,Y);
            if (!bKnown || Full<=0) { Big(X,Y+44,FString::Join(Line,TEXT(" ")),90,Red,ESide::Middle,850); Angle=0; return; }
            const float K=FMath::Min(134.f/62,850/Full),Left=X-Full*K*.5f;
            for (const FLetter& One : Letters)
                Print(FBox2f(FVector2f(One.Word->Left,One.Word->Top),FVector2f(One.Word->Left+One.Word->Wide,One.Word->Top+InkHigh)),
                    Left+(One.At-InkRoom)*K,Y+44-InkBase*K,One.Word->Wide*K,InkHigh*K,Red);
            Box(Left,Y+78,Full*K,9,Red,4);
            Angle=0;
        }

        // ---- sheets
        void Tab(int32 I,const TCHAR* Name,bool bOn)
        {
            At(SpotTab0+I,600);
            Box(0,0,Wide,High,bOn ? Gold : Dark);
            Big(300,78,Loud(Name),60,bOn ? Ink : RGB(0xDEDEDA),ESide::Middle,540);
        }
        void Finish(int32 Spot,int32 Id,bool bCollection,bool bChosen)
        {
            const auto& W=Get();
            At(Spot,930);
            const FString Name=ShadyportType::Upper(NameOf(Id));
            if (bCollection && !W.Owns(Id))
            {
                Box(0,0,Wide,High,RGB(0x17181A));
                Plate(Id,0,0,Wide,High,.16f);
                Big(465,370,Name,42,RGB(0x6D7075),ESide::Middle,820);
                return;
            }
            Plate(Id,0,0,Wide,High);
            Strip(Name,WeaponOf(Id),W.Equipped(Id) ? Loud(TEXT("Equipped")) : W.Owns(Id) ? Loud(TEXT("Owned")) : PriceOf(Id),W.Equipped(Id));
            const auto& Looks=Outfits();
            if (bCollection ? (Looks.RotationMask(Looks.CurrentProfession())>>Id&1)!=0 : W.IsFavorite(Id)) Print(bCollection ? Loop : Star,828,27,78,72);
            if (bChosen) Frame(16);
        }
        void Pass(float Title,float First,float R,float Digit,float Low)
        {
            const int32 Level=Get().PassLevel();
            Box(0,0,1240,High,RGB(0xD6C498));
            Big(60,Title,Loud(TEXT("Season Pass")),Title*.7f,Ink,ESide::Left,1120);
            Rule(60,Title+43,1180);
            for (int32 I=0;I<PassLevels;++I)
            {
                const float X=150+I%5*235,Y=First+I/5*(R*2.55f);
                const bool bGot=I<Level;
                Ring(X-R,Y-R,R*2,R*2,Ink,7,R,bGot ? Ink : I==PassLevels-1 ? Gold : FLinearColor::Transparent);
                Big(X,Y+Digit*.36f,FString::FromInt(I+1),Digit,bGot ? Gold : Ink,ESide::Middle);
            }
            Lean(60,Low,Say(TEXT("LEVEL 10   UP TO 700 SC")),92,RGB(0x802818),ESide::Left,1120);
        }
        void Club(float Bottom)
        {
            Box(0,0,1240,High,RGB(0x141416));
            Print(Coin,70,250,420,420);
            Big(540,430,TEXT("SHADY"),160,Gold,ESide::Left,640);
            Big(540,600,TEXT("CLUB"),160,Gold);
            Lean(544,700,Say(TEXT("30 DAYS")),84,RGB(0xBEBEBA));
            Ring(26,26,1188,Bottom-26,RGB(0xB88A1C),7,34);
        }
        void Founder(float Up)
        {
            Box(0,0,1240,High,RGB(0x60181A));
            Big(620,300-Up,Say(TEXT("FOUNDER'S")),160,RGB(0xEEE2C4),ESide::Middle,1080);
            Big(620,480-Up,Say(TEXT("PACK##founder")),160,RGB(0xEEE2C4),ESide::Middle,1080);
            Box(90,555-Up,1060,10,Gold);
            Lean(620,740-Up,Price(1500),190,Gold,ESide::Middle);
            Lean(620,850-Up,Loud(TEXT("One-time")),80,RGB(0xD6C4AA),ESide::Middle);
        }
        void Offer(int32 I,bool bChosen)
        {
            const auto& W=Get();
            const int32 Id=PassId+I;
            At(SpotOffer0+I,1240);
            // The chosen one lies in the case: its place in the lid stays empty.
            if (bChosen) { Box(0,0,Wide,High,RGB(0x0C0C0E)); return; }
            if (I==0) Pass(180,370,88,84,840); else if (I==1) Club(970); else Founder(0);
            Strip(ShadyportType::Upper(NameOf(Id)),FString(),W.Owns(Id) ? Loud(TEXT("Owned")) : PriceOf(Id),W.Owns(Id));
        }
        void Card(int32 I)
        {
            At(SpotCard,1240);
            if (I==0) Pass(150,310,80,78,720); else if (I==1) Club(754); else Founder(140);
        }
        void Tag(const FTag& T)
        {
            At(SpotTag,1020);
            Print(Kraft,0,0,Wide,High);
            if (T.bGold) Box(0,515,Wide,240,Gold);
            Box(422,54,176,176,RGB(0x963A28),88);
            Box(470,102,80,80,RGB(0x0E0D0D),40);
            Lean(510,316,T.Sub,84,Brown,ESide::Middle,890);
            Big(510,458,T.Name,150,Ink,ESide::Middle,890);
            Rule(70,508,950);
            Lean(510,705,T.Price,214,Ink,ESide::Middle,890);
            float Y=838;
            for (const auto& Row : T.Rows)
            {
                Rule(70,Y+24,950,3,RGB(0x806039));
                const float R=Lean(942,Y,Row.Value,92,Ink,ESide::Right,620);
                Lean(78,Y,Row.Key,84,RGB(0x48321E),ESide::Left,850-R);
                Y+=116;
            }
            Lean(510,1314,T.Foot,50,RGB(0x604428),ESide::Middle,890);
            if (!T.Pencil.IsEmpty()) Pencil(T.Pencil,510,T.Rows.IsEmpty() ? 1010 : 1130+(T.Rows.Num()>2 ? 60 : 0));
            if (!T.Stamp.IsEmpty()) Stamped(T.Stamp,T.StampInk,T.Rows.Num()>1 ? 1130 : 1060);
        }
        void Pack(int32 I,const FCase& C)
        {
            const auto& P=Packs()[I];
            At(SpotPack0+I,640);
            Print(Sheet,0,0,Wide,High);
            Big(320,150,Price(P.Credits),112,Ink,ESide::Middle,590);
            Lean(320,292,Euros(P.PriceCents),138,Ink,ESide::Middle);
            if (P.Credits>P.BaseCredits) Lean(320,388,Number(P.Credits-P.BaseCredits)+TEXT(" ")+Say(TEXT("BONUS")),76,Red,ESide::Middle);
            if (C.Paid && C.PaidPack==I)
            {
                const bool bPaid=!FCString::Strcmp(C.Paid,TEXT("Paid"));
                const FString Note=Loud(C.Paid);
                Box(20,170,600,240,RGB(0xCEC4AE,.8f));
                Angle=-5.7f; Around=FVector2f(320,290);
                const float Px=100*FMath::Min(1.f,500/FMath::Max(1.f,Width(Note,EFace::Title,100))),W=Width(Note,EFace::Title,Px)*.5f+26;
                Ring(320-W,216,W*2,140,bPaid ? Green : Red,9);
                Big(320,290+Px*.36f,Note,Px,bPaid ? Green : Red,ESide::Middle);
                Angle=0;
            }
            if (C.Pack==I) Frame(14);
        }
        void Exact(const FCase& C)
        {
            const int32 Missing=Need(C);
            At(SpotExact,1240);
            Print(FBox2f(Kraft.Min+FVector2f(0,65),Kraft.Max-FVector2f(0,55)),0,0,Wide,High);
            Big(70,165,Loud(TEXT("Exact amount")),104,Ink,ESide::Left,1100);
            Rule(70,205,1170);
            float Y=335;
            const TPair<FString,FString> Lines[]={{ShadyportType::Upper(NameOf(C.Want)),PriceOf(C.Want)},{Loud(TEXT("You have")),Price(Get().Balance())},{Loud(TEXT("Missing")),Price(Missing)}};
            for (const auto& Line : Lines)
            {
                const float R=Lean(1168,Y,Line.Value,104,Ink,ESide::Right);
                Lean(72,Y,Line.Key,99,RGB(0x54402A),ESide::Left,1060-R);
                Y+=140;
            }
            Box(70,730,1100,320,Paper);
            const bool bPaid=C.Paid && C.PaidPack==PackExact;
            if (bPaid || !Missing)
            {
                const FString Note=Loud(bPaid ? C.Paid : TEXT("Nothing missing"));
                Big(620,925,Note,110,!Missing ? Green : Red,ESide::Middle,1020);
            }
            else
            {
                Big(620,865,Price(Missing),120,Ink,ESide::Middle);
                Lean(620,1015,Euros(Missing),140,Ink,ESide::Middle);
            }
            if (C.Pack==PackExact) Frame(18);
        }
        void Origins(const FCase& C)
        {
            const auto& W=Get();
            At(SpotOrigins,1240);
            Print(Sheet,0,0,Wide,High);
            Big(70,160,Loud(TEXT("Your credits")),104,Ink,ESide::Left,1100);
            Rule(70,196,1170);
            static const TCHAR* const Names[]={TEXT("Test credits"),TEXT("Purchased##credits"),TEXT("Bonus"),TEXT("Pass"),TEXT("Shady Club"),TEXT("Founder's Pack")};
            static_assert(UE_ARRAY_COUNT(Names)==OriginCount);
            for (int32 I=0;I<OriginCount;++I)
            {
                const float Y=310+I*124,R=Lean(1168,Y,Number(W.Balance(EOrigin(I))),88,Ink,ESide::Right);
                Lean(72,Y,Loud(Names[I]),82,Soft,ESide::Left,1050-R);
            }
            FString Sum=Loud(TEXT("Total"))+TEXT("  ")+Price(W.Balance());
            if (!W.HasPending()) Sum+=TEXT("   ")+Loud(TEXT("After"))+TEXT("  ")+Price(W.Balance()+(C.Pack==PackExact ? Need(C) : Packs()[C.Pack].Credits));
            Lean(620,1085,Sum,92,Red,ESide::Middle,1100);
        }
        void Sets(const FCase& C)
        {
            const auto& W=Get();
            const auto& Looks=Outfits();
            const EProfession Role=Looks.CurrentProfession();
            const auto List=Looks.List(Role);
            const int32 Focus=C.bSets ? C.Row : INDEX_NONE-1;
            At(SpotSets,1560);
            Print(Sheet,0,0,Wide,High);
            const FLinearColor Mark=Gold.CopyWithNewOpacity(.9f);
            static const TCHAR* const Roles[]={TEXT("Thief"),TEXT("Police"),TEXT("Civilian")};
            for (int32 I=0;I<ProfessionCount;++I)
            {
                const float X=50+I*490;
                const bool bOn=I==int32(Role);
                if (bOn) Box(X,82,470,96,Ink);
                Big(X+235,156,Loud(Roles[I]),62,bOn ? Paper : RGB(0x6F6353),ESide::Middle,430);
                if (bOn && Focus==RowRole) Ring(X-8,74,486,112,RGB(0xE0A000),10);
            }
            Rule(50,205,1510);
            if (List.IsEmpty()) Lean(780,470,Say(TEXT("No saved sets for this profession.")),58,RGB(0x5C5042),ESide::Middle,1400);
            for (int32 I=0;I<5 && List.IsValidIndex(C.SetPage*5+I);++I)
            {
                const FOutfit& Set=List[C.SetPage*5+I];
                const float Y=222+I*104;
                if (Focus==I) Box(50,Y,1460,98,Mark);
                const bool bWriting=C.bNaming && C.NameId==Set.Id;
                const float N=Name(74,Y+68,Set.Name,bWriting ? &C : nullptr,52,760);
                TArray<FString> Parts;
                uint32 Worn=0;
                for (int32 Id=0;Id<CosmeticCount;++Id)
                {
                    if (W.Equipped(Id)) Worn|=1u<<Id;
                    if (Set.EquippedMask>>Id&1 && W.Owns(Id)) Parts.Add(NameOf(Id));
                }
                Lean(1470,Y+68,Parts.IsEmpty() ? Say(TEXT("Original finishes")) : FString::Join(Parts,TEXT(" / ")),48,Soft,ESide::Right,1360-N);
                if (Set.EquippedMask==Worn) Box(1484,Y+8,20,20,Green,10);
            }
            Rule(50,762,1510);
            const bool bAuto=Looks.RotationEnabled(Role);
            struct FCell { int32 Row; const TCHAR* Text; FString Value; FLinearColor C; };
            const FCell Cells[]={{RowSave,TEXT("Save set"),FString::Printf(TEXT("%d / %d"),List.Num(),OutfitsPerProfession),Soft},
                {RowAuto,TEXT("Auto rotation"),Say(bAuto ? TEXT("ON##rotation") : TEXT("OFF##rotation")),bAuto ? Green : Soft},
                {RowRotate,TEXT("Rotate now"),FString(),Soft},{RowRestore,TEXT("Restore manual set"),FString(),Soft}};
            for (int32 I=0;I<4;++I)
            {
                const float X=50+I%2*740,Y=780+I/2*92;
                if (Focus==Cells[I].Row) Box(X,Y,720,86,Mark);
                if (I==0 && C.bNaming && C.NameId==INDEX_NONE) { Name(X+22,Y+62,C.Name,&C,52,660); continue; }
                const float R=Lean(X+700,Y+62,Cells[I].Value,52,Cells[I].C,ESide::Right);
                Lean(X+22,Y+62,Loud(Cells[I].Text),58,Ink,ESide::Left,670-R);
            }
            if (C.Note) Lean(780,1014,Say(C.Note),46,Red,ESide::Middle,1300);
            if (List.Num()>5) Lean(1510,1014,FString::Printf(TEXT("%d / %d"),C.SetPage+1,FMath::DivideAndRoundUp(List.Num(),5)),46,Soft,ESide::Right);
        }
        // The name of a set, or the one being written with its caret.
        float Name(float X,float Base,const FString& Known,const FCase* C,float Px,float Limit)
        {
            const FString& Now=C ? C->Name : Known;
            const float W=FMath::Min(Limit,Width(Now,EFace::Title,Px));
            if (C)
            {
                Box(X-12,Base-Px*1.05f,Limit+24,Px*1.45f,RGB(0xF4EEDF));
                if (C->bFresh) Box(X-4,Base-Px*.9f,W+8,Px*1.15f,Gold);
                else Box(X+W+5,Base-Px*.88f,4,Px*1.1f,Ink);
            }
            Big(X,Base,Now,Px,Ink,ESide::Left,Limit);
            return C ? Limit : W;
        }
        static FString Delta(const FReceipt& R) { return R.Delta ? (R.Delta>0 ? TEXT("+") : TEXT("-"))+Number(R.Delta) : FString(TEXT("0")); }
        static FString KindOf(const FReceipt& R) { return Say(R.Kind==EReceipt::Refund ? TEXT("Refund##receipt") : ReceiptText(R.Kind)); }
        void List(const FCase& C,TConstArrayView<FReceipt> History)
        {
            At(SpotList,2400);
            Print(Sheet,0,0,Wide,High);
            struct FColumn { float X; const TCHAR* Name; bool bRight; };
            for (const FColumn& One : {FColumn{70,TEXT("Date"),false},{330,TEXT("Receipt"),false},{1000,TEXT("Item"),false},{1750,TEXT("Credits"),true},{2060,TEXT("Price"),true},{2330,TEXT("Balance"),true}})
                Lean(One.X,104,Loud(One.Name),48,Faint,One.bRight ? ESide::Right : ESide::Left);
            Rule(60,122,2340);
            if (History.IsEmpty()) Big(1200,470,Say(TEXT("No transactions yet.")),76,RGB(0x5C5042),ESide::Middle);
            for (int32 I=0;I<8;++I)
            {
                const int32 At=History.Num()-1-(C.ReceiptPage*8+I);
                if (At<0) break;
                const FReceipt& R=History[At];
                const float Y=134+I*78;
                if (I==C.Receipt) Box(60,Y,2280,74,Gold);
                Lean(70,Y+56,Day(R.TimeUtc),56);
                Lean(330,Y+56,KindOf(R),56,Ink,ESide::Left,640);
                if (R.ProductId>=0) Big(1000,Y+56,ShadyportType::Upper(NameOf(R.ProductId)),48,Ink,ESide::Left,480);
                Lean(1750,Y+56,Delta(R),58,R.Delta<0 ? Red : Green,ESide::Right);
                if (R.PriceCents) Lean(2060,Y+56,Euros(R.PriceCents),56,Ink,ESide::Right);
                Lean(2330,Y+56,Number(R.Balance),56,Ink,ESide::Right);
            }
            if (History.Num()>8) Lean(2330,800,FString::Printf(TEXT("%d / %d"),C.ReceiptPage+1,FMath::DivideAndRoundUp(History.Num(),8)),44,Soft,ESide::Right);
        }
        void Slip(const FReceipt& R)
        {
            At(SpotSlip,1400);
            Print(Sheet,0,0,Wide,High);
            Big(70,130,ShadyportType::Upper(KindOf(R)),84,Ink,ESide::Left,960);
            Lean(1330,130,FString::Printf(TEXT("#%lld"),R.Id),76,Brown,ESide::Right);
            Rule(70,170,1330);
            const int32 Id=R.ProductId;
            if (Id>=0 && Id<CosmeticCount)
            {
                Plate(Id,70,220,580,262);
                Big(70,560,ShadyportType::Upper(NameOf(Id)),66,Ink,ESide::Left,580);
                Lean(70,634,WeaponOf(Id),62,Brown);
            }
            else if (Id>=0) Big(70,360,ShadyportType::Upper(NameOf(Id)),92,Ink,ESide::Left,580);
            else Print(Coin,200,220,320,320);
            float Y=280;
            const auto Row=[&](const TCHAR* Label,const FString& Value)
            {
                const float Used=Lean(1330,Y,Value,84,Ink,ESide::Right);
                Lean(720,Y,Loud(Label),74,Soft,ESide::Left,590-Used);
                Rule(720,Y+24,1330,3,RGB(0xA39780));
                Y+=108;
            };
            Row(TEXT("Date"),Day(R.TimeUtc));
            if (R.PriceCents) Row(TEXT("Price"),Euros(R.PriceCents));
            Row(TEXT("Credits"),Delta(R)+TEXT(" SC"));
            Row(TEXT("Balance"),Price(R.Balance));
            Lean(700,745,Loud(TEXT("Simulation only. No charges.")),44,Faint,ESide::Middle);
        }
    };

    class SWriting : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SWriting) {}
            SLATE_ARGUMENT(const FCase*,Case)
            SLATE_ARGUMENT(UTexture2D*,Art)
        SLATE_END_ARGS()
        void Construct(const FArguments& Args) { Case=Args._Case; Art=Args._Art; }
        virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(SheetWide,SheetHigh); }
        virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
        {
            const FCase& C=*Case;
            FPress P{G,Out,Layer,Art};
            // The rivets of the sheets take their colour from this corner.
            P.Box(2032,0,16,10,Steel);
            static const TCHAR* const Tabs[]={TEXT("Finishes"),TEXT("Offers"),TEXT("Credits"),TEXT("Collection"),TEXT("Receipts")};
            for (int32 I=0;I<TabCount;++I) P.Tab(I,Tabs[I],I==C.Tab);
            const int32 Id=Item(C);
            const bool bFrame=!C.bOrder;
            switch (C.Tab)
            {
            case TabFinishes: for (int32 I=0;I<CosmeticCount;++I) P.Finish(SpotPlate0+I,I,false,bFrame && I==Id); break;
            case TabOffers:
                for (int32 I=0;I<3;++I) P.Offer(I,I==C.Offer);
                P.Card(C.Offer);
                break;
            case TabCredits:
                if (ExactOn(C))
                {
                    if (C.Want<CosmeticCount) P.Finish(SpotWant,C.Want,false,false);
                    else
                    {
                        P.At(SpotWant,930);
                        P.Box(0,0,P.Wide,P.High,RGB(0x141416));
                        P.Print(Coin,345,30,240,240);
                        P.Strip(ShadyportType::Upper(NameOf(C.Want)),FString(),PriceOf(C.Want),false);
                    }
                    P.Exact(C);
                }
                P.Origins(C);
                for (int32 I=0;I<Packs().Num();++I) P.Pack(I,C);
                break;
            case TabCollection:
                for (int32 I=0;I<CosmeticCount;++I) P.Finish(SpotMini0+I,I,true,!C.bSets && I==Id);
                P.Sets(C);
                break;
            default:
            {
                const auto History=Get().History();
                P.List(C,History);
                if (const int32 At=History.Num()-1-(C.ReceiptPage*8+C.Receipt);History.IsValidIndex(At)) P.Slip(History[At]);
            }
            }
            if (Id>=0) P.Tag(TagOf(C,Id));
            return Layer;
        }
    private:
        const FCase* Case=nullptr;
        UTexture2D* Art=nullptr;
    };
}

// One picture for the whole case, made when the page opens and let go on leaving.
class FPad
{
public:
    FPad() :Renderer(false,true),Target(NewObject<UTextureRenderTarget2D>()),
        Art(LoadObject<UTexture2D>(nullptr,TEXT("/Game/Shadyport/Art/Menu/Basement/T_StoreArt.T_StoreArt")))
    {
        Target->ClearColor=FLinearColor(.004f,.004f,.004f);
        Target->InitCustomFormat(SheetWide,SheetHigh,PF_B8G8R8A8,true);
        Target->UpdateResourceImmediate(true);
    }
    void Write(const FCase& C) { Renderer.DrawWidget(Target.Get(),SNew(SWriting).Case(&C).Art(Art.Get()),FVector2D(SheetWide,SheetHigh),0.f); }
    UTexture* Picture() const { return Target.Get(); }
private:
    FWidgetRenderer Renderer;
    TStrongObjectPtr<UTextureRenderTarget2D> Target;
    TStrongObjectPtr<UTexture2D> Art;
};

TSharedRef<FPad> MakePad() { return MakeShared<FPad>(); }
void Write(FPad& Pad,const FCase& C) { Pad.Write(C); }
UTexture* Picture(const FPad& Pad) { return Pad.Picture(); }
}
