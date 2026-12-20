#include "ShadyportHeistMap.h"
#include "ShadyportBrumaCanvas.h"
#include "ShadyportChart.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportRoles.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportCity.h"
#include "Heists/ShadyportHouse.h"
#include "Heists/TierOne.h"
#include "Heists/Missions/HeistMissions.h"
#include "Heists/Events/HeistEvents.h"
#include "EngineUtils.h"

namespace ShadyportHUDCanvas
{
    namespace HeistMap
    {
        enum class EPage { One, Two, Three, Four, Missions };
        constexpr int TabCount=5;
        constexpr int Third=31,Fourth=35,Count=37;
        using FOwner=TWeakObjectPtr<const AShadyportPlayerController>;
        static TMap<FOwner,EPage> Pages;

        struct FButton
        {
            float X,Y,W,H;
            bool Hit(const FVector2D& P) const
            {
                return P.X>=X && P.X<X+W && P.Y>=Y && P.Y<Y+H;
            }
            void Draw(const FBruma& B,const FVector2D& Mouse,const TCHAR* Caption,bool Selected=false) const
            {
                B.Box(X,Y,W,H,Selected ? Sand : Hit(Mouse) ? Steel : Steel.CopyWithNewOpacity(.45f));
                B.Say(Caption,X+W*.5f,Y+H*.5f,17,Selected ? Night : Paper,W-8,1);
            }
        };

        struct FPanel
        {
            float X,Top;
            bool CanRob;
            EPage Page;
            FPanel(const FShadyportChart& Chart,const AShadyportCharacter& Player,const AShadyportPlayerController& PC)
                : X(Chart.L-302),Top(Chart.T-188),CanRob(ShadyportRoles::CanRob(Player)),
                  Page(CanRob ? Pages.FindRef(FOwner(&PC)) : EPage::Missions) {}
            FButton Tab(int I) const { return {X+6+49*I,Top+6,I==4 ? 74.f : 47.f,32}; }
            float OfferTop(int Slot) const { return Top+128+Slot*232; }
            FButton Accept(int Slot) const { return {X+12,OfferTop(Slot)+188,258,38}; }
            FButton Next() const { return {X+12,Top+48,258,34}; }
            FButton Cancel() const { return {X+12,Top+354,258,38}; }
        };

        static void DrawMissions(const FBruma& B,const FPanel& Panel,const FVector2D& Mouse,
            const UHeistMissions* Missions)
        {
            const float X=Panel.X+12;
            // Wrap after translation. Keep every line inside its own offer, even for long objectives.
            const auto Paragraph=[&](const FString& Text,float Y,int MaxLines)
            {
                TArray<FString> Words;
                ShadyportText::Show(Text).ParseIntoArrayWS(Words);
                FString Line;
                int Row=0;
                for (const FString& Word : Words)
                {
                    if (Row+1<MaxLines && !Line.IsEmpty() && Line.Len()+1+Word.Len()>29)
                    {
                        B.SayNote(Line,X,Y+Row*21,17,Haze,258);
                        ++Row;
                        Line.Reset();
                    }
                    if (!Line.IsEmpty()) Line+=TEXT(" ");
                    Line+=Word;
                }
                B.SayNote(Line,X,Y+Row*21,17,Haze,258);
            };
            const FString Active=Missions ? Missions->ActiveName() : FString();
            if (!Active.IsEmpty())
            {
                B.SayTitle(Active,X,Panel.Top+78,23,Paper,258);
                Paragraph(Missions->ProgressText(),Panel.Top+118,9);
                B.SayNote(TEXT("Cancelling starts a 2 min wait."),X,Panel.Top+327,16,Haze,258);
                Panel.Cancel().Draw(B,Mouse,TEXT("Cancel mission"));
                return;
            }
            if (Missions) Paragraph(Missions->ProgressText(),Panel.Top+84,2);
            for (int Slot=0;Slot<3;++Slot)
            {
                const float Y=Panel.OfferTop(Slot);
                const FString Name=Missions ? Missions->OfferName(Slot) : FString();
                if (Name.IsEmpty())
                {
                    B.SayNote(TEXT("No mission available"),X,Y+18,17,Haze,258);
                    continue;
                }
                B.SayTitle(Name,X,Y+18,22,Paper,258);
                Paragraph(Missions->OfferDetail(Slot),Y+50,6);
                Panel.Accept(Slot).Draw(B,Mouse,TEXT("Accept mission"));
            }
        }
    }

    void ResetHeistMap(const AShadyportPlayerController& PC)
    {
        for (auto It=HeistMap::Pages.CreateIterator();It;++It)
            if (!It.Key().IsValid() || It.Key().Get()==&PC) It.RemoveCurrent();
    }

    bool ClickHeistMap(const FShadyportChart& Chart,const AShadyportCharacter& Player,
        AShadyportPlayerController& PC,float MouseX,float MouseY)
    {
        using namespace HeistMap;
        const FPanel Panel(Chart,Player,PC);
        const FVector2D Mouse(MouseX/Chart.Scale,MouseY/Chart.Scale);
        if (Panel.CanRob)
            for (int I=0;I<TabCount;++I)
                if (Panel.Tab(I).Hit(Mouse))
                {
                    Pages.Add(FOwner(&PC),static_cast<EPage>(I));
                    return true;
                }
        if (Panel.Page!=EPage::Missions) return false;
        auto* Missions=PC.FindComponentByClass<UHeistMissions>();
        if (!Missions) return false;
        if (!Missions->ActiveName().IsEmpty())
        {
            if (!Panel.Cancel().Hit(Mouse)) return false;
            Missions->CancelMission();
            return true;
        }
        if (Panel.Next().Hit(Mouse)) { Missions->NextOffers(); return true; }
        for (int Slot=0;Slot<3;++Slot)
            if (Panel.Accept(Slot).Hit(Mouse) && !Missions->OfferName(Slot).IsEmpty())
            {
                Missions->Choose(Slot);
                return true;
            }
        return false;
    }

    void DrawHeistMap(const FBruma& B,const FShadyportChart& Chart,
        const AShadyportCharacter& Player,const AShadyportPlayerController& PC)
    {
        using namespace HeistMap;
        const FPanel Panel(Chart,Player,PC);
        const float X=Panel.X,Top=Panel.Top;
        float MX=0,MY=0;
        const bool Cursor=PC.GetMousePosition(MX,MY);
        const FVector2D Mouse=Cursor ? FVector2D(MX/Chart.Scale,MY/Chart.Scale) : FVector2D(-1,-1);
        B.Panel(X,Top,282,838,Night.CopyWithNewOpacity(.95f),12);
        if (const auto* Events=AHeistEvents::Find(Player.GetWorld()))
        {
            const FString News=Events->Summary();
            if (!News.IsEmpty())
            {
                B.Panel(Chart.L,Top+6,620,34,Night,7);
                B.Say(News,Chart.L+310,Top+23,17,Sand,600,1);
                FVector Point;
                if (Events->Marker(Point))
                {
                    const auto Center=Chart.Project(Point);
                    B.Panel(Center.X-10,Center.Y-10,20,20,Night,8);
                    B.Say(TEXT("!"),Center.X,Center.Y,18,Sand,20,1);
                }
            }
        }
        if (Panel.CanRob)
        {
            const TCHAR* Tabs[TabCount]={TEXT("Tier 1"),TEXT("Tier 2"),TEXT("Tier 3"),TEXT("Tier 4"),TEXT("Missions")};
            for (int I=0;I<TabCount;++I) Panel.Tab(I).Draw(B,Mouse,Tabs[I],Panel.Page==static_cast<EPage>(I));
        }
        else B.SayTitle(TEXT("Missions"),X+12,Top+24,22,Paper,258);
        if (Panel.Page==EPage::Missions)
        {
            auto* Board=PC.FindComponentByClass<UHeistMissions>();
            DrawMissions(B,Panel,Mouse,Board);
            if (Board && Board->ActiveName().IsEmpty()) Panel.Next().Draw(B,Mouse,TEXT("More missions"));
            const auto* State=Player.GetPlayerState<AShadyportPlayerState>();
            if (!State || State->Profile!=ShadyportCity::Police) return;
            const TCHAR* Notices[]={TEXT("Alarm / Hospital"),TEXT("Alarm / Jewelry Store"),
                TEXT("Alarm / Dock Warehouse"),TEXT("Alarm / Marina Yacht"),TEXT("Alarm / Police Station"),TEXT("Alarm / Bay Bank")};
            static_assert(UE_ARRAY_COUNT(Notices)==Count-Third);
            // Keep active sites visible even if a camera updates the last reported position.
            for (TActorIterator<AShadyportHouse> It(Player.GetWorld());It;++It)
            {
                if (It->SiteId<Third || It->SiteId>=Count || It->SiteStatus!=2 || It->SitePoint.IsZero()) continue;
                const auto Q=Chart.Project(It->SitePoint);
                B.Ring(Q.X,Q.Y,9,Night,6);
                B.Ring(Q.X,Q.Y,9,Alarm,3);
                if (Cursor && FVector2D::Distance(Mouse,Q)<11)
                {
                    const float Center=FMath::Clamp(float(Q.X),Chart.L+125,Chart.L+Chart.W-125);
                    const float Y=Q.Y<Chart.T+44 ? Q.Y+28 : Q.Y-28;
                    B.Box(Center-125,Y-14,250,28,Night);
                    B.Say(Notices[It->SiteId-Third],Center,Y,16,Paper,240,1);
                }
            }
            const auto* GS=Player.GetWorld()->GetGameState<AShadyportGameState>();
            if (GS && PC.ReportUntil>0)
            {
                const auto Q=Chart.Project(PC.Report);
                B.Shape(Q.X,Q.Y,6,false,Night);
                B.Shape(Q.X,Q.Y,3.5f,false,Alarm);
            }
            return;
        }

        constexpr int Split=BahiaHeists::TierOneCount;
        static_assert(Split==25,"Review map groups when adding heist sites");
        const bool Second=Panel.Page==EPage::Two;
        const bool FourthPage=Panel.Page==EPage::Four;
        const bool ThirdPage=Panel.Page==EPage::Three || FourthPage;
        const int First=FourthPage ? Fourth : ThirdPage ? Third : Second ? Split : 0,End=FourthPage ? Count : ThirdPage ? Fourth : Second ? Third : Split;
        B.SayTitle(FourthPage ? TEXT("Heists · Tier 4") : ThirdPage ? TEXT("Heists · Tier 3") : Second ? TEXT("Heists · Tier 2") : TEXT("Heists · Tier 1"),X+12,Top+57,21,Paper,258);
        const AShadyportHouse* Sites[Count]={};
        bool HasSites=false;
        for (TActorIterator<AShadyportHouse> It(Player.GetWorld());It;++It)
        {
            const int Id=It->SiteId;
            if (Id>=First && Id<End && It->SiteStatus<=2 && !It->SitePoint.IsZero())
            {
                Sites[Id]=*It;
                HasSites=true;
            }
        }
        if (!HasSites)
        {
            B.SayNote(TEXT("No sites available"),X+12,Top+90,17,Haze,258);
            return;
        }

        struct FGroup { int First,End; const TCHAR* Name; const TCHAR* Risk; const TCHAR* Tool; };
        const FGroup Groups[]={
            {0,6,TEXT("Small House"),TEXT("Silent alarm possible"),TEXT("Safe · Lockpick")},
            {6,9,TEXT("Corner Store"),TEXT("Sensor · 20 s"),TEXT("Safe · Store key")},
            {9,11,TEXT("Gas Station"),TEXT("Sensor · 20 s"),TEXT("Workshop · Crowbar")},
            {11,15,TEXT("ATM"),TEXT("Immediate alarm"),TEXT("Crowbar")},
            {15,Split,TEXT("Street crate"),TEXT("No alarm"),TEXT("No tool needed")},
            {25,28,TEXT("Townhouse"),TEXT("Alarm panel · 30 s"),TEXT("Lockpick")},
            {28,29,TEXT("Fabric Shop"),TEXT("Sensor"),TEXT("Stockroom · Lockpick")},
            {29,30,TEXT("Electronics Store"),TEXT("Glass alarm"),TEXT("Crowbar")},
            {30,31,TEXT("Pawn Shop"),TEXT("Sensor"),TEXT("Lockpick or key")},
            {31,32,TEXT("Hospital"),TEXT("Pharmacy · Silent alarm"),TEXT("Staff only · Medical pass")},
            {32,33,TEXT("Jewelry Store"),TEXT("First broken display triggers alarm"),TEXT("Crowbar · Drill for safe")},
            {33,34,TEXT("Dock Warehouse"),TEXT("Cameras · Crowbar for entry"),TEXT("Container · Dispatch code or drill")},
            {34,35,TEXT("Marina Yacht"),TEXT("Silent alarm"),TEXT("Lockpick · Drill for safe")},
            {35,36,TEXT("Police Station"),TEXT("Immediate alarm"),TEXT("Police pass")},
            {36,37,TEXT("Bay Bank"),TEXT("Silent alarm"),TEXT("Bank pass and drill")}
        };
        const TCHAR* Labels[]={TEXT("Ready"),TEXT("Robbed"),TEXT("Alarm")};
        const FLinearColor Colors[]={Sea,Haze,Alarm};
        const FVector Origin=Player.GetActorLocation();
        int Focus=INDEX_NONE;
        double Best=11;
        for (int Id=First;Cursor && Id<End;++Id)
        {
            if (!Sites[Id]) continue;
            const double D=FVector2D::Distance(Mouse,Chart.Project(Sites[Id]->SitePoint));
            if (D<Best) { Best=D; Focus=Id; }
        }

        // The list also gives overlapping markers an independent hover target.
        float Y=Top+72;
        const float Row=Second || ThirdPage ? 32.f : 21.f;
        for (const auto& Group : Groups)
        {
            if (Group.First<First || Group.First>=End) continue;
            if (ThirdPage && !Sites[Group.First]) continue;
            B.Say(Group.Name,X+12,Y+13,18,Shield,258);
            if (ThirdPage)
            {
                B.SayNote(Group.Risk,X+12,Y+36,16,Haze,258);
                B.SayNote(Group.Tool,X+12,Y+58,16,Paper,258);
                Y+=74;
            }
            else
            {
                B.SayNote(Group.Risk,X+12,Y+34,15,Haze,126);
                B.SayNote(Group.Tool,X+270,Y+34,15,Paper,126,2);
                Y+=48;
            }
            for (int Id=Group.First;Id<Group.End;++Id,Y+=Row)
            {
                const auto* Site=Sites[Id];
                if (!Site) continue;
                if (Cursor && Mouse.X>=X && Mouse.X<X+282 && Mouse.Y>=Y && Mouse.Y<Y+Row)
                    Focus=Id;
                if (Focus==Id) B.Box(X+5,Y,272,Row,Steel);
                const float Mid=Y+Row*.5f;
                const auto Status=Site->SiteStatus;
                B.Say(FString::FromInt(Id-Group.First+1),X+12,Mid,16,Paper,32);
                B.Say(Labels[Status],X+54,Mid,16,Colors[Status],120);
                B.Say(FString::Printf(TEXT("%.0f m"),FVector::Dist2D(Origin,Site->SitePoint)*.01),
                    X+270,Mid,16,Paper,85,2);
                const auto Q=Chart.Project(Site->SitePoint);
                B.Shape(Q.X,Q.Y,6,false,Night);
                B.Shape(Q.X,Q.Y,3.5f,false,Colors[Status]);
            }
        }
        if (Focus!=INDEX_NONE)
        {
            const auto Q=Chart.Project(Sites[Focus]->SitePoint);
            B.Ring(Q.X,Q.Y,10,Night,5);
            B.Ring(Q.X,Q.Y,10,Shield,2);
        }
    }
}
