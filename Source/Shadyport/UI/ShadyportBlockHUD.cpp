#include "Misc/NetworkVersion.h"
#include "ShadyportAlpha.h"
#include "ShadyportBlock.h"
#include "ShadyportKeys.h"
#include "ShadyportHUDViews.h"
#include "ShadyportChart.h"
#include "ShadyportCaldeira.h"
#include "ShadyportCity.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "ShadyportTamborCanvas.h"
#include "ShadyportCar.h"
#include "ShadyportConnection.h"
#include "Engine/World.h"

void FShadyportBlock::Draw(const ShadyportHUDCanvas::FClay& B,const AShadyportPlayerController& PC,const AShadyportCharacter& P,
                      const AShadyportGameState& GS,float W,float H) const
{
    using namespace ShadyportHUDCanvas;
    const auto* PS=P.GetPlayerState<AShadyportPlayerState>();
    if (!PS) return;
    const uint8 Job=PS->Profile;
    const float Mid=W*.5f;
    const double Now=P.GetWorld()->GetTimeSeconds();
    const auto Light=Paint(0xFFFDF8),Gold=Paint(0xFFDB83),Red=Paint(0xFF8065),Black=Paint(0x101C29,.90f);
    const auto Label=[&](FString Text,float X,float Y,float Size,FLinearColor Color,float Limit,bool Centre=false)
    {
        B.Label(Text,X+1.2f,Y+1.4f,Size,Black,Limit,Centre);
        B.Label(Text,X,Y,Size,Color,Limit,Centre);
    };
    const auto Message=[&](FString Text,float X,float Y,float Size,FLinearColor Color,float Limit)
    {
        B.Note(Text,X+1.2f,Y+1.4f,Size,Black,Limit,true);
        B.Note(Text,X,Y,Size,Color,Limit,true);
    };
    const auto Tint=[](int32 Profile){return Profile==ShadyportCity::Civil ? Mint : Profile==ShadyportCity::Thief ? Yellow : Blue;};
    if (Shop.bLab)
    {
        const FBruma UI{{{B.HUD,B.Canvas,B.Scale},nullptr,B.BrumaAtlas}};
        const FTambor Strip{UI};
        UI.Fade(0,20,GS.bAlpha ? 760 : 580,72,.78f,0,true);
        Strip.Round(24,33,27,12);
        UI.Say(GS.bAlpha ? TEXT("TESTZONE     /     ROOM") : TEXT("TESTZONE     /     ADMIN"),59,39,16,Paper);
        const TPair<EShadyportAction,const TCHAR*> Alpha[]={{EShadyportAction::Inventory,TEXT("Inventory")},{EShadyportAction::Caldeira,TEXT("Utilities")},
            {EShadyportAction::TestZoneCars,TEXT("Cars")},{EShadyportAction::TestZoneShop,TEXT("Shop")},{EShadyportAction::Flight,TEXT("Flight")},{EShadyportAction::Leave,TEXT("Leave")}};
        const TPair<EShadyportAction,const TCHAR*> Admin[]={{EShadyportAction::TestZoneCars,TEXT("Cars")},{EShadyportAction::TestZoneShop,TEXT("Shop")},{EShadyportAction::Trial3,TEXT("Bots")},{EShadyportAction::Flight,TEXT("Flight")}};
        float Next=26;
        for (const auto& Hint:GS.bAlpha ? MakeArrayView(Alpha) : MakeArrayView(Admin)) Next=Strip.Key(Next,69,ShadyportKeys::Name(Hint.Key),Hint.Value,14);
        if (!GS.bAlpha && PC.GetNetMode()==NM_Standalone && P.GetWorld()->URL.HasOption(TEXT("Kit")))
            Strip.Key(Next,69,TEXT("F4"),TEXT("Room"),14);
        if (PC.bRoomOpen)
        {
            const float X=Mid-224,Y=H*.5f-104;
            UI.Panel(0,0,W,H,Paint(0x061021,.64f),0);
            UI.Panel(X-24,Y-64,496,338,Paint(0x0C1726,.98f),12);
            UI.Say(TEXT("TESTZONE     /     ROOM"),X,Y-33,19,Paper);
            UI.Say(FNetworkVersion::GetProjectVersion(),X+322,Y-33,14,Sand,126);
            const FString Labels[]={TEXT("Create room"),PC.RoomAddress,TEXT("Join room"),TEXT("Back")};
            for (int32 I=0;I<4;++I)
            {
                const bool Focus=I==PC.RoomRow;
                const float Top=Y+52*I;
                UI.Panel(X,Top,448,44,Focus ? Sand : Paint(0x1B304A),6);
                if (I==1) UI.Say(TEXT("IP AND PORT"),X+16,Top+22,12,Focus ? Black : Sand,116);
                UI.Say(Labels[I]+(I==1 && Focus ? TEXT("|") : TEXT("")),X+(I==1 ? 144 : 16),Top+22,17,Focus ? Black : Paper,290);
            }
            UI.Say(PC.RoomStatus.IsEmpty() ? TEXT("Opening a room restarts practice for up to 4 players.") : PC.RoomStatus,
                X,Y+219,14,Sand,448);
            UI.Say(TEXT("The host must stay in the room. Use the same game version."),X,Y+246,13,Paper,448);
            return;
        }
        int32 People=0;
        if (GS.bAlpha)
            for (const APlayerState* Player:GS.PlayerArray)
                if (Player && !Player->IsABot() && !Player->IsInactive() && ++People>=2) break;
        if (GS.bAlpha && People<2)
        {
            const UWorld* World=P.GetWorld();
            UI.Panel(24,95,321,62,Paint(0x0C1726,.88f),8);
            const bool Hosting=World->GetNetMode()==NM_ListenServer;
            UI.Say(Hosting ? TEXT("Waiting for the other player") : World->GetNetMode()==NM_Client ? TEXT("Alone in the room") : TEXT("Could not open the room"),40,113,15,Paper,289);
            if (Hosting)
            {
                // The private network address comes first. The port is the one the room really opened.
                const auto& Addresses=ShadyportAlpha::HostAddresses();
                UI.Say(Addresses.IsEmpty() ? TEXT("No local network available") :
                    FString::Printf(TEXT("%s:%d"),*Addresses[0],World->URL.Port),40,138,18,Sand,289);
            }
        }
        if (Shop.Available(P) && (Shop.Near(P) || Shop.AtCars(P)))
        {
            const FString Use=ShadyportKeys::Name(EShadyportAction::Use),What=Shop.AtCars(P) ? TEXT("Buy car") : TEXT("Buy equipment");
            Strip.Band(Mid,H*.5f+60,380,40);
            Strip.Key(Mid-(Strip.Wide(Use,18)+Strip.Wide(What,18)+26)*.5f,H*.5f+80,Use,What,18);
        }
        if (Now<NoticeUntil || Now<PC.MessageUntil)
            Strip.Band(Mid,H-208,620,36);
        if (Now<NoticeUntil || Now<PC.MessageUntil)
            Message(Now<PC.MessageUntil ? PC.CityMessage : Bulletin,Mid,H-190,20,Light,520);
        if (ShadyportKeys::Down(&PC,EShadyportAction::Scores) || PC.MapOpen())
        {
            UI.Panel(Mid-326,H*.5f-217,652,434,Paint(0x0C1726,.98f),12);
            UI.Say(TEXT("TESTZONE     /     CIRCUIT"),Mid-290,H*.5f-184,19,Paper);
            const FShadyportChart Chart(B.Canvas.SizeX,B.Canvas.SizeY,true,false,true);
            const auto Mark=[&](double X,double Y,const TCHAR* Caption)
            {
                const auto Pt=Chart.Project(Origin+FVector(X,Y,0));
                UI.Say(Caption,Pt.X,Pt.Y,15,Paper,135,1);
            };
            UI.Frame(Mid-255,H*.5f-154,510,308,Sand,3);
            Mark(-5000,0,TEXT("SHOPS")); Mark(3000,-3500,TEXT("RAMPS"));
            Mark(5200,5000,TEXT("IMPACT")); Mark(9560,-1800,*(GS.bAlpha ? FString(TEXT("TARGETS")) : ShadyportKeys::Name(EShadyportAction::Trial3)+TEXT("  TARGETS"))); Mark(-7000,4000,TEXT("SLALOM"));
            for (const auto& Agent:Agents) if (Agent.Pawn.IsValid())
            {
                const auto Pt=Chart.Project(Agent.Pawn->GetActorLocation());
                UI.Shape(Pt.X,Pt.Y,4,false,Agent.Pawn->Out() ? Muted : Mint);
            }
            for (const auto& Car:Shop.Fleet) if (Car.IsValid())
            {
                auto Pt=Chart.Project(Car->GetActorLocation());
                UI.Shape(Pt.X,Pt.Y,5,false,Gold);
            }
            auto Here=Chart.Project(P.GetActorLocation());
            B.Icon(Pointer,Here.X,Here.Y,24,90+PC.GetControlRotation().Yaw);
            if (GS.bAlpha) UI.Say(ShadyportKeys::Name(EShadyportAction::Leave)+TEXT("   Leave room"),Mid,H*.5f+185,17,Haze,600,1);
            else UI.Say(ShadyportKeys::Name(EShadyportAction::Trial1)+TEXT("   Restart      ")+ShadyportKeys::Name(EShadyportAction::Trial2)+TEXT("   Clear cars      ")+ShadyportKeys::Name(EShadyportAction::Leave)+TEXT("   Menu"),Mid,H*.5f+185,17,Haze,600,1);
        }
        return;
    }
    if (ShadyportKeys::Down(&PC,EShadyportAction::Scores) || PC.MapOpen())
    {
        FBruma{B}.Veil(Mid,H*.5f-238,476,1070);
        const float L=Mid-436,T=H*.5f-210;

        B.Label(TEXT("TESTZONE    /    ADMIN"),L+31,T+35,20,Light,460);
        B.Label(bPaused ? TEXT("Activity paused") : TEXT("Activity running"),L+627,T+35,17,Gold,212);
        const FShadyportChart Chart(B.Canvas.SizeX,B.Canvas.SizeY,true);
        const auto Point=[&](FVector At){ return Chart.Project(At); };
        B.Panel(L+46,T+64,516,318,Slate,5);
        B.Panel(L+110,T+112,388,220,Ink,5);
        B.Label(TEXT("CIRCUIT"),L+268,T+75,14,Gold,100);
        B.Label(TEXT("TARGETS"),L+260,T+133,14,Gold,90);
        B.Label(TEXT("SLALOM"),L+408,T+182,14,Mint,90);
        B.Label(TEXT("PRACTICE"),L+150,T+182,14,Mint,90);
        B.Label(TEXT("DOCK 09"),L+269,T+342,14,Gold,94);
        B.Label(ShadyportKeys::Name(EShadyportAction::Flight)+TEXT("  Flight    ")+ShadyportKeys::Name(EShadyportAction::Trial1)+TEXT("  Restart    ")+ShadyportKeys::Name(EShadyportAction::Trial2)+TEXT("  Role"),L+53,T+386,14,Light,490);
        const auto Store=Point(Origin+FShadyportBlockShop::Counter);
        B.Shape(Store.X,Store.Y,6,false,Sea);
        B.Label(TEXT("SHOP"),Store.X-18,Store.Y+10,13,Light,55);
        for (auto Spot : {Card,Vault,Dispatch,Depot})
        {
            const auto XY=Point(Spot);
            B.Shape(XY.X,XY.Y,5,true,Gold);
        }
        const auto Dock=Point(Ferry);
        if (!B.BrumaIcon(EBrumaIcon::Ferry,Dock.X,Dock.Y,22,true)) B.Shape(Dock.X,Dock.Y,5,true,Gold);
        for (auto Car : Cars)
            if (Car.IsValid())
            {
                const auto XY=Point(Car->GetActorLocation());
                if (!B.BrumaIcon(EBrumaIcon::Car,XY.X,XY.Y,24,true)) B.Icon(Motor,XY.X,XY.Y,30);
            }
        for (auto& Agent : Agents)
            if (auto* Bot=Agent.Pawn.Get(); Bot && Caldeira::CanSee(P,Bot->GetActorLocation()))
            {
                const auto XY=Point(Bot->GetActorLocation());
                const auto* Profile=Bot->GetPlayerState<AShadyportPlayerState>();
                if (Profile) B.Shape(XY.X,XY.Y,6,false,Bot->Out() ? Red : Tint(Profile->Profile));
            }
        const auto Here=Point(P.GetActorLocation());
        B.Icon(Pointer,Here.X,Here.Y,24,90+PC.GetControlRotation().Yaw);
        for (const auto& M : ShadyportPings::Active(P))
        {
            const auto XY=Point(M.Point);
            if (XY.X<L+46 || XY.X>L+562 || XY.Y<T+64 || XY.Y>T+382) continue;
            B.Shape(XY.X,XY.Y,9,false,Black);
            B.Shape(XY.X,XY.Y,6,false,Sea);
        }
        const int32 Counts[]={Crashes,Falls,Reports,Arrests,Deliveries,Hauls};
        const TCHAR* Captions[]={TEXT("Pair collisions"),TEXT("Downs"),TEXT("Reports"),TEXT("Arrests"),TEXT("Deliveries"),TEXT("Extractions")};
        for (int32 I=0;I<6;++I)
        {
            float Y=T+98+I*45;
            B.Label(Captions[I],L+603,Y,18,Light,188);
            B.Label(FString::FromInt(Counts[I]),L+806,Y,21,Gold,40,true);
        }
        B.Note(TEXT("Practice does not affect your vault."),L+603,T+369,15,Muted,240);
        return;
    }


    FVector Goal=Card;
    FString Objective;
    EBrumaIcon GoalIcon=EBrumaIcon::None;
    if (Job==ShadyportCity::Police)
    {
        const bool Alert=PC.ReportUntil>GS.GetServerWorldTimeSeconds();
        Goal=Alert ? PC.Report : Vault;
        Objective=Alert ? TEXT("Investigate the report") : TEXT("Patrol the bank");
    }
    else if (Job==ShadyportCity::Civil)
    {
        Goal=PC.bParcel ? Depot : Dispatch;
        Objective=PC.bParcel ? TEXT("Deliver to the dock") : TEXT("Pick up the package");
    }
    else if (P.HasCase() || (P.Ride && GS.Cargo==P.Ride))
    {
        Goal=Ferry;
        GoalIcon=EBrumaIcon::Ferry;
        Objective=P.Ride ? TEXT("Take the bag") : TEXT("Board the ferry");
    }
    else if (!GS.bLocked)
    {
        Goal=GS.Bag;
        GoalIcon=EBrumaIcon::Luggage;
        Objective=TEXT("Recover the bag");
    }
    else if (PC.bCard)
    {
        Goal=Vault;
        Objective=!GS.bSealBroken ? TEXT("Destroy the seal") : PC.Cipher ? TEXT("Decode the vault") : TEXT("Connect the decoder");
    }
    else Objective=TEXT("Pick up the keycard");
    const auto Delta=Goal-P.GetActorLocation();
    const FBruma Overlay{{{B.HUD,B.Canvas,FMath::Min(B.Canvas.SizeX/1600.f,B.Canvas.SizeY/900.f)},nullptr,B.BrumaAtlas}};
    const FObjective Target{Goal,ShadyportType::Upper(ShadyportCity::Name(Job)),Objective,
        Goal==Ferry || Goal==Depot ? TEXT("Dock") : TEXT("Bank"),GoalIcon};
    DrawBruma(Overlay,nullptr,P,PC,GS,Target);
    if (Shop.Available(P))
    {
        const bool Close=Shop.Near(P);
        FVector2D At;
        if (Close)
        {
            B.Panel(Mid-134,H*.5f+63,268,42,Black,6);
            Label(ShadyportKeys::Name(EShadyportAction::Use)+TEXT("    Practice shop"),Mid,H*.5f+84,19,Gold,244,true);
        }
        else if (Shop.Slots.IsEmpty() && PC.ProjectWorldLocationToScreen(Origin+FShadyportBlockShop::Counter+FVector(0,0,295),At))
        {
            At/=B.Scale;
            if (At.X>90 && At.X<W-90 && At.Y>112 && At.Y<H-110)
            {
                B.Panel(At.X-82,At.Y-16,164,32,Black,5);
                Label(TEXT("Practice shop"),At.X,At.Y,16,Gold,150,true);
            }
        }
    }
    FVector2D Screen;
    for (const auto& Agent : Agents)
    {
        auto* Bot=Agent.Pawn.Get();
        if (!Bot || Bot->Out() || FVector::Dist2D(P.GetActorLocation(),Bot->GetActorLocation())>2050 ||
            !P.GetController() || !P.GetController()->LineOfSightTo(Bot,P.GetPawnViewLocation()) ||
            !Caldeira::CanSee(P,Bot->GetActorLocation())) continue;
        const auto* Other=Bot->GetPlayerState<AShadyportPlayerState>();
        if (!Other || !PC.ProjectWorldLocationToScreen(Bot->GetActorLocation()+FVector(0,0,126),Screen)) continue;
        Screen/=B.Scale;
        if (Screen.Y<108 || Screen.Y>H-115) continue;
        Label(Other->bWanted ? TEXT("Wanted") : ShadyportCity::Name(Other->Profile),Screen.X,Screen.Y,15,
            Other->bWanted ? Red : Tint(Other->Profile),102,true);
    }
    if (PC.Cipher && GS.bLocked && PC.bCard && Delta.Size()<=ShadyportCity::Reach)
    {
        B.Panel(Mid-185,H*.5f+86,370,81,Black,10);
        B.Note(TEXT("From right to left"),Mid,H*.5f+109,16,Light,333,true);
        const TCHAR* Digits[]={TEXT(""),TEXT("LEFT"),TEXT("UP"),TEXT("RIGHT")};
        for (int32 I=0;I<3;++I)
            B.Label(Digits[PC.Cipher/(I==0 ? 1 : I==1 ? 10 : 100)%10],Mid+95-I*95,H*.5f+144,21,
                PC.Decoded>I ? Mint : Gold,84,true);
    }
    if (Now<PC.MessageUntil || Now<NoticeUntil)
        Message(Now<PC.MessageUntil ? PC.CityMessage : Bulletin,Mid,H-137,18,Light,490);
}
