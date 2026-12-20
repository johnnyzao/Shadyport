#include "ShadyportHUDViews.h"
#include "ShadyportMaps.h"
#include "ShadyportTamborCanvas.h"
#include "ShadyportChart.h"
#include "ShadyportHeistMap.h"
#include "ShadyportBlock.h"
#include "ShadyportConnection.h"
#include "ShadyportTrade.h"
#include "ShadyportPings.h"
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "ShadyportCar.h"
#include "EngineUtils.h"

namespace ShadyportHUDCanvas
{
    const TCHAR* District(const UWorld* World,const FVector& Position)
    {
        const double X=Position.X*.01,Y=FMath::Abs(Position.Y)*.01;
        if (ShadyportMaps::IsTwin(World))
            return Position.Y>50000 && X<-440 ? TEXT("Middle Island") : Position.Y>51000 ? TEXT("Gaia") : TEXT("Porto");
        if (ShadyportMaps::IsMarina(World))
        {
            // Marina plan axes, turned 19.65 degrees from the world.
            const double East=X+180.,South=Position.Y*.01-1012.;
            const double U=East*.94174+South*.33633,V=South*.94174-East*.33633;
            return V>284 ? TEXT("Peninsula") : U>250 ? TEXT("Hillside") : TEXT("Marina");
        }
        if (Position.Y>88000) return TEXT("Marina");
        if (Position.Y>50000 && X<-425) return TEXT("Middle Island");
        if (Position.Y>50000) return TEXT("Gaia");
        if (Position.Y>26000) return TEXT("Porto");
        if (X>=163 && Y<18) return TEXT("Deck");
        if (X>=147 && Y<61) return TEXT("Loading Dock");
        if (X>112 || Y>202) return TEXT("Waterfront");
        if (X<-114 && Y>=102 && Y<128)
            return Position.Y<0 ? TEXT("West Garage") : TEXT("East Garage");
        if (X<-87) return TEXT("Avenue");
        if (X>=8 && X<15 && Y<18) return TEXT("Balcony");
        if (X>=-17 && X<8 && Y<13) return TEXT("Exchange");
        if (X>=-49 && X<8 && Y<15) return TEXT("Exchange Square");
        if (X>46 && Y<24) return TEXT("Fish Market");
        if (Y<24) return TEXT("Exchange Street");
        return Position.Y<0 ? TEXT("Downtown West") : TEXT("Downtown East");
    }

    namespace
    {
        void SheetTitle(const FBruma& B,float X,float Y,const AShadyportGameState& State,bool Table)
        {
            const float I=X+21;
            if (Table)
            {
                B.Line(I-11,Y-14,I+11,Y-14,Sand,3);
                for (int Sign : {-1,1})
                {
                    B.Line(I+11*Sign,Y-14,I+9*Sign,Y+1,Sand,3);
                    B.Line(I+9*Sign,Y+1,I,Y+7,Sand,3);
                    B.Line(I+11*Sign,Y-10,I+18*Sign,Y-10,Sand,3);
                    B.Line(I+18*Sign,Y-10,I+16*Sign,Y-2,Sand,3);
                    B.Line(I+16*Sign,Y-2,I+9*Sign,Y,Sand,3);
                }
                B.Box(I-1.5f,Y+6,3,9,Sand);
                B.Box(I-9,Y+14,18,3,Sand);
            }
            else
            {
                for (int J=0;J<4;++J)
                {
                    float U=X+4+J*11,V=Y-12-5*(J%2);
                    B.Box(U,V,2.7f,30,Sand);
                    if (J==3) break;
                    for (int Off : {0,29}) B.Line(U,V+Off,U+11,V+Off+(J%2 ? 5 : -5),Sand,2.6f);
                }
            }
            B.SayTitle(Table ? TEXT("Scoreboard") : ShadyportMaps::Name(State.GetWorld()),X+58,Y,48,Paper,700);
            B.Say(TEXT("Open city"),X+956,Y,31,Sand,225,2);
        }

        void Direction(const FBruma& B,float X,float Y,float Angle,float Size)
        {
            const FVector2D V=FVector2D(0,-Size).GetRotated(Angle);
            const FVector2D Tip=FVector2D(X,Y)+V;
            B.Shape(X,Y,Size+3,false,Night);
            for (float S : {-1.f,1.f})
            {
                const auto Edge=FVector2D(X,Y)+V.GetRotated(S*140.f);
                B.Line(Tip.X,Tip.Y,Edge.X,Edge.Y,Paper,2.6f);
                B.Line(Edge.X,Edge.Y,X-V.X*.34,Y-V.Y*.34,Paper,2.6f);
            }
        }

        void KeyIcon(const FBruma& B,float X,float Y,int Type,FLinearColor C)
        {
            if (Type==2 && B.BrumaIcon(EBrumaIcon::Car,X,Y,24)) return;
            if (Type==3 && B.BrumaIcon(EBrumaIcon::Luggage,X,Y,24)) return;
            if (Type==0) Direction(B,X,Y,35,11);
            if (Type==1)
            {
                B.Ring(X,Y-6,4,C,2);
                B.Line(X-8,Y+8,X-6,Y+3,C,2); B.Line(X-6,Y+3,X+6,Y+3,C,2); B.Line(X+6,Y+3,X+8,Y+8,C,2);
            }
            if (Type==2)
            {
                B.Frame(X-11,Y-3,22,9,C,2);
                B.Line(X-8,Y-3,X-5,Y-8,C); B.Line(X+8,Y-3,X+5,Y-8,C); B.Line(X-5,Y-8,X+5,Y-8,C);
                for (int S : {-1,1}) B.Shape(X+S*6,Y+6,3,false,C);
            }
            if (Type==3)
            {
                B.Frame(X-10,Y-6,20,14,C,2); B.Frame(X-4,Y-10,8,6,C,2); B.Line(X-9,Y,X+9,Y,C,2);
            }
            if (Type==4) { B.Ring(X,Y,9,C,2); B.Shape(X,Y,3,false,C); }
        }
    }

    FTeamOverlay::FTeamOverlay(const AShadyportCharacter& Player,const AShadyportGameState& State,bool IncludeAllies)
        : Markers(ShadyportPings::Active(Player))
    {
        if (!IncludeAllies) return;
        for (TActorIterator<AShadyportCharacter> It(Player.GetWorld());It;++It)
            if (*It!=&Player && (State.bCity ? ShadyportPings::AreAllies(Player,**It) : It->East()==Player.East()))
                Allies.Add(*It);
    }

    void DrawChart(const FBruma& B,UTexture2D* Map,const AShadyportCharacter& Player,
        const AShadyportPlayerController& PC,const AShadyportGameState& State,const FObjective& Target,
        const FTeamOverlay& Team,bool Mini)
    {
        const FShadyportChart Chart(B.Canvas.SizeX,B.Canvas.SizeY,false,State.bCity && !State.Block,false,Player.GetWorld());
        const FVector Loc=Player.GetActorLocation();
        // In play the chart sits in the cylinder. The schematic of the test dock stays square.
        const bool bRound=Mini && !State.Block;
        const float W=bRound ? 176.f : Mini ? 184.f : Chart.W,H=bRound ? 176.f : Mini ? 152.f : Chart.H;
        const float L=bRound ? 52.f : Mini ? 58.f : Chart.L,T=bRound ? 36.f : Mini ? 46.f : Chart.T;
        if (Mini && State.Block)
        {
            B.Panel(L-5,T-5,W+10,H+10,Night.CopyWithNewOpacity(.55f),12);
            B.Panel(L-2,T-2,W+4,H+4,Paper.CopyWithNewOpacity(.60f),9);
        }
        if (State.Block && Mini)
        {
            const FShadyportChart Dock(B.Canvas.SizeX,B.Canvas.SizeY,true);
            const auto XY=[&](FVector Pos)
            {
                auto Q=Dock.Project(Pos);
                return FVector2D(L+(Q.X-Dock.L)*W/Dock.W,T+(Q.Y-Dock.T)*H/Dock.H);
            };
            B.Box(L,T,W,H,Paint(0x7d817f,.94f));
            B.Box(L,T+H*.09f,W,H*.195f,Paint(0x495969));
            B.Box(L+W*.48f,T+H*.39f,W*.04f,H*.22f,Haze);
            B.Box(L+W*.27f,T+H*.73f,W*.43f,H*.18f,Paint(0xc5b6a2));
            B.Box(L+W*.86f,T+H*.65f,W*.13f,H*.14f,Paint(0xdacdb6));
            B.Frame(L,T,W,H,Haze);
            const auto A=XY(Target.Point);
            if (!B.BrumaIcon(Target.Icon,A.X,A.Y,16,true)) B.Ring(A.X,A.Y,7,Sand,2,4);
            const auto Q=XY(Loc);
            Direction(B,Q.X,Q.Y,90+PC.GetControlRotation().Yaw,9);
            for (const auto& M : Team.Markers)
            {
                const auto Dot=XY(M.Point);
                const float PX=FMath::Clamp(float(Dot.X),L+6,L+W-6),PY=FMath::Clamp(float(Dot.Y),T+6,T+H-6);
                B.Shape(PX,PY,7,false,Night);
                B.Ring(PX,PY,6,Sea,2);
                B.Shape(PX,PY,2,false,Sea);
            }
            return;
        }
        // A 128 m window follows the local player until the chart edge.
        const float Span=Chart.Bahia ? Chart.Span : 48000.f;
        const float West=Chart.Bahia ? Chart.West : -24000.f,North=Chart.Bahia ? Chart.North : 19000.f;
        const float Depth=Span*368.f/480.f;
        const float DU=Mini ? 12800.f/Span : 1.f,DV=DU*H/W*480.f/368.f;
        const float U=Mini ? FMath::Clamp(float((Loc.Y-West)/Span)-DU*.5f,0.f,1.f-DU) : 0;
        const float V=Mini ? FMath::Clamp(float((North-Loc.X)/Depth)-DV*.5f,0.f,1.f-DV) : 0;
        const auto Point=[&](const FVector& A)
        {
            if (!Mini) return Chart.Project(A);
            return FVector2D(L+W*((A.Y-West)/Span-U)/DU,T+H*((North-A.X)/Depth-V)/DV);
        };
        const auto In=[&](const FVector2D& Q)
        {
            if (bRound) return FVector2D::Distance(Q,FVector2D(L+W*.5,T+H*.5))<W*.5-9;
            return Q.X>L+9 && Q.X<L+W-9 && Q.Y>T+9 && Q.Y<T+H-9;
        };
        const auto Edge=[&](FVector2D Q)
        {
            const FVector2D Mid(L+W*.5,T+H*.5), D=Q-Mid;
            if (bRound) return Mid+D/FMath::Max(1.,D.Size()/(W*.5-9));
            return Mid+D/FMath::Max3(1.,FMath::Abs(D.X)/(W*.5-10),FMath::Abs(D.Y)/(H*.5-10));
        };
        if (!Mini)
        {
            B.Veil(L+478,T-132,753,1190);
            SheetTitle(B,L,T-60,State,false);
        }
        if (bRound)
        {
            // Steel rim with the eight chambers and a window on the chart.
            constexpr int32 Sides=56;
            const FVector2D Mid(L+W*.5,T+H*.5);
            const float R=W*.5f;
            const auto Rim=[&](float Radius,FLinearColor Top,FLinearColor Bottom)
            {
                TArray<FVector2D> Edges;
                for (int32 I=0;I<Sides;++I) Edges.Add(Mid+FVector2D(FMath::Sin(UE_TWO_PI*I/Sides),-FMath::Cos(UE_TWO_PI*I/Sides))*Radius);
                FTambor{B}.Fan(Edges,Top,Bottom);
            };
            Rim(R+13,Night.CopyWithNewOpacity(.55f),Night.CopyWithNewOpacity(.75f));
            Rim(R+10,Paint(0x6B7F99),Paint(0x25334A));
            Rim(R+1.5f,Night,Night);
            if (Map && Map->GetResource())
            {
                FCanvasTriangleItem Window(Mid,Mid,Mid,Map->GetResource());
                Window.BlendMode=SE_BLEND_Opaque;
                Window.TriangleList.Reset(Sides);
                const auto Put=[&](FVector2D Way,FVector2D& Pos,FVector2D& UV,FLinearColor& Color)
                {
                    Pos=(Mid+Way*R)*B.Scale;
                    UV=FVector2D(U+DU*(.5+.5*Way.X),V+DV*(.5+.5*Way.Y));
                    Color=FLinearColor(.76f,.78f,.82f,1);
                };
                for (int32 I=0;I<Sides;++I)
                {
                    const auto Way=[&](int32 K) { return FVector2D(FMath::Sin(UE_TWO_PI*K/Sides),-FMath::Cos(UE_TWO_PI*K/Sides)); };
                    auto& Tri=Window.TriangleList.AddDefaulted_GetRef();
                    Put(FVector2D::ZeroVector,Tri.V0_Pos,Tri.V0_UV,Tri.V0_Color);
                    Put(Way(I),Tri.V1_Pos,Tri.V1_UV,Tri.V1_Color);
                    Put(Way(I+1),Tri.V2_Pos,Tri.V2_UV,Tri.V2_Color);
                }
                B.Canvas.DrawItem(Window);
            }
            const FVector2D Way=(Point(Target.Point)-Mid).GetSafeNormal();
            for (int32 I=0;I<ShadyportTambor::Chambers;++I)
            {
                const FVector2D Out(FMath::Sin(ShadyportTambor::Notch*I),-FMath::Cos(ShadyportTambor::Notch*I)),At=Mid+Out*(R+5.8f);
                B.Shape(At.X,At.Y,I ? 2.6f : 3.6f,false,I ? Night : Paper);
            }
            // Gold tooth towards the objective.
            if (!Way.IsNearlyZero())
            {
                const FVector2D Side(-Way.Y,Way.X),Tip=Mid+Way*(R+15),Base=Mid+Way*(R+1);
                FTambor{B}.Fan({Base+Side*7,Tip,Base-Side*7},Paint(0xFFD24A),Paint(0xF2A60C));
            }
        }
        else if (!Mini || !Map) B.Box(L-3,T-3,W+6,H+6,Paint(0x081421,.65f));
        if (Map && !bRound)
        {
            B.HUD.DrawTexture(Map,L*B.Scale,T*B.Scale,W*B.Scale,H*B.Scale,U,V,DU,DV,Paper);
            B.Box(L,T,W,H,Night.CopyWithNewOpacity(.24f));
        }
        if (!bRound) B.Frame(L,T,W,H,Paper.CopyWithNewOpacity(.55f),1);
        if (!Mini)
        {
            const auto Place=[&](float A,float D,float Size,const TCHAR* Caption,EBrumaIcon Icon=EBrumaIcon::None)
            {
                const float X=L+A*W,Y=T+D*H;
                B.Box(X-Size/2,Y-15,Size,30,Night.CopyWithNewOpacity(.90f));
                const bool HasIcon=B.BrumaIcon(Icon,X-Size*.5f+14,Y,18);
                B.Say(Caption,X+(HasIcon ? 9 : 0),Y,19,Paper,Size-(HasIcon ? 28 : 10),1);
            };
            if (Chart.Bahia)
            {
                const auto Mark=[&](double X,double Y,float Size,const TCHAR* Caption,EBrumaIcon Icon=EBrumaIcon::None)
                {
                    Place((Y*100-Chart.West)/Chart.Span,(Chart.North-X*100)/Depth,Size,Caption,Icon);
                };
                if (ShadyportMaps::IsMarina(Player.GetWorld()))
                {
                    Mark(-345,1125,90,TEXT("Dock"),EBrumaIcon::Luggage); Mark(-180,960,99,TEXT("Marina"));
                    Mark(150,1080,96,TEXT("Hillside")); Mark(-350,1520,115,TEXT("Peninsula"));
                }
                else
                {
                    Mark(20,445,90,TEXT("Dock"),EBrumaIcon::Luggage); Mark(-175,600,90,TEXT("Dock"),EBrumaIcon::Luggage);
                    Mark(180,190,88,TEXT("Porto")); Mark(230,780,85,TEXT("Gaia")); Mark(-590,640,135,TEXT("Middle Island"));
                }
            }
            else
            {
            Place(.64f,.06f,90,TEXT("Ferry"),EBrumaIcon::Ferry); Place(.69f,.27f,96,TEXT("Market"));
            Place(.37f,.54f,92,TEXT("Exchange")); Place(.13f,.89f,84,TEXT("West")); Place(.87f,.89f,107,TEXT("East"));
            }
            const float A=L+689;
            B.Say(Target.Task,A,T+54,30,Sand,270);
            B.Say(FString::Printf(TEXT("%s  ·  %.0f m"),*Target.Detail,FVector::Dist(Loc,Target.Point)*.01),A,T+95,20,Haze,270);
            if (Chart.Bahia) DrawHeistMap(B,Chart,Player,PC);
            if (State.bCity) ShadyportTrade::DrawMap(B,PC,Loc,L,T);
            else
            {
                const TCHAR* Captions[]={TEXT("You"),TEXT("Team"),TEXT("Vehicle"),TEXT("Bag"),TEXT("Ping")};
                for(int J=0;J<5;++J)
                {
                    KeyIcon(B,A+12,T+159+49*J,J,J==4 ? Sea : Paper);
                    B.Say(Captions[J],A+40,T+159+49*J,23,Paper);
                }
            }
            B.SayNote(TEXT("Open city  ·  The game keeps running"),
                L,T+551,19,Haze,706);
            B.Frame(L+743,T+522,213,56,Haze);
            B.Say(TEXT("Back to match"),L+849,T+550,21,Paper,190,1);
        }
        else
        {
            if (bRound) B.Say(TEXT("N"),L+W*.5f,T+13,15,Paper,0,1);
            else B.Say(TEXT("N"),L+W-15,T+15,15,Paper,0,1);
            if (!bRound) B.Box(L+9,T+H-12,29,2,Night);
            if (!bRound) B.Box(L+9,T+H-13,29,1,Paper);
        }
        const auto Symbol=[&](const FVector& Pos,int Kind,FLinearColor Tint)
        {
            const auto Q=Point(Pos);
            if (!In(Q)) return;
            const auto Icon=Kind==2 ? EBrumaIcon::Car : Kind==3 ? EBrumaIcon::Luggage : EBrumaIcon::None;
            if (B.BrumaIcon(Icon,Q.X,Q.Y,Mini ? 16.f : 24.f,true)) return;
            if (Mini)
            {
                B.Shape(Q.X,Q.Y,6,Kind==2,Night);
                B.Shape(Q.X,Q.Y,4,Kind==2,Tint);
            }
            else
            {
                B.Shape(Q.X,Q.Y,16,false,Night);
                B.Ring(Q.X,Q.Y,16,Tint);
                KeyIcon(B,Q.X,Q.Y,Kind,Tint);
            }
        };
        if (!State.bCity)
            for (TActorIterator<AShadyportCar> It(Player.GetWorld());It;++It)
                if (It->bEast==Player.East()) Symbol(It->GetActorLocation(),2,Paper);
        for (const auto* Ally : Team.Allies)
            if (!Ally->Out()) Symbol(Ally->GetActorLocation(),1,Mint);
        if (!Mini && !State.bCity && !State.bLocked && !Player.HasCase() &&
            (Target.Icon!=EBrumaIcon::Luggage || !B.BrumaAtlas))
            Symbol((State.Cargo || State.Courier) ? State.Beacon : State.Bag,3,Sand);
        const auto Goal=Edge(Point(Target.Point));
        if (!B.BrumaIcon(Target.Icon,Goal.X,Goal.Y,Mini ? 16.f : 24.f,true))
        {
            B.Shape(Goal.X,Goal.Y,Mini ? 8 : 13,true,Night);
            B.Ring(Goal.X,Goal.Y,Mini ? 6 : 11,Sand,2.5f,4);
            B.Shape(Goal.X,Goal.Y,2,false,Sand);
        }
        if (!Player.Out())
        {
            const auto Q=Edge(Point(Loc));
            Direction(B,Q.X,Q.Y,PC.GetControlRotation().Yaw,Mini ? 9 : 12);
        }
        for (const auto& M : Team.Markers)
        {
            const auto Q=Edge(Point(M.Point));
            const auto C=M.bOwn ? Sea : Mint;
            const float R=Mini ? 6 : 11;
            const float Wave=FMath::Frac(float(M.ExpiresAt-Player.Clock()));
            B.Shape(Q.X,Q.Y,R+1,false,Night);
            B.Ring(Q.X,Q.Y,R,C,2.3f);
            B.Shape(Q.X,Q.Y,R*.47f,false,C);
            if (Wave>0) B.Ring(Q.X,Q.Y,R*(2-Wave),C.CopyWithNewOpacity(Wave),1.6f);
            if (!Mini)
            {
                const float TX=FMath::Clamp(float(Q.X),L+85,L+W-85);
                float TY=Q.Y<T+52 ? Q.Y+35 : Q.Y-35;
                const FVector2D Names[]={{.64,.06},{.69,.27},{.37,.54},{.13,.89},{.87,.89}};
                for (const auto& Name : Names)
                    if (FMath::Abs(TX-L-Name.X*W)<136 && FMath::Abs(TY-T-Name.Y*H)<35)
                    {
                        const float Other=Q.Y+(TY<Q.Y ? 35.f : -35.f);
                        if (Other>T+15 && Other<T+H-15) TY=Other;
                    }
                B.Box(TX-82,TY-15,164,30,Night.CopyWithNewOpacity(.92f));
                B.Say(FString::Printf(TEXT("%s  ·  %.0f m"),M.bOwn ? TEXT("You") : *M.Author,
                    FVector::Dist(Loc,M.Point)/100),TX,TY,18,C,152,1);
            }
        }
    }

}
