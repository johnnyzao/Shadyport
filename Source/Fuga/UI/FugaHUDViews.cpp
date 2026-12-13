#include "FugaHUDViews.h"
#include "FugaChart.h"
#include "FugaBlock.h"
#include "FugaConnection.h"
#include "FugaTrade.h"
#include "FugaPings.h"
#include "FugaGame.h"
#include "FugaCar.h"
#include "EngineUtils.h"

namespace FugaHUDCanvas
{
    const TCHAR* District(const FVector& Position)
    {
        const double X=Position.X*.01,Y=FMath::Abs(Position.Y)*.01;
        if (Position.Y>88000) return TEXT("Marina");
        if (Position.Y>50000 && X<-425) return TEXT("Ilha do Meio");
        if (Position.Y>50000) return TEXT("Gaia");
        if (Position.Y>26000) return TEXT("Porto");
        if (X>=163 && Y<18) return TEXT("Convés");
        if (X>=147 && Y<61) return TEXT("Cais do ferry");
        if (X>112 || Y>202) return TEXT("Marginal");
        if (X<-114 && Y>=102 && Y<128)
            return Position.Y<0 ? TEXT("Garagem Poente") : TEXT("Garagem Nascente");
        if (X<-87) return TEXT("Avenida");
        if (X>=8 && X<15 && Y<18) return TEXT("Varanda");
        if (X>=-17 && X<8 && Y<13) return TEXT("Câmbio");
        if (X>=-49 && X<8 && Y<15) return TEXT("Largo do Câmbio");
        if (X>46 && Y<24) return TEXT("Mercado do Peixe");
        if (Y<24) return TEXT("Rua do Câmbio");
        return Position.Y<0 ? TEXT("Baixa Poente") : TEXT("Baixa Nascente");
    }

    FString RoundClock(const AFugaGameState& State)
    {
        const int32 Left=FMath::Clamp((FugaRules::Round::Limit+999-State.Elapsed())/1000,0,180);
        return FString::Printf(TEXT("%02d:%02d"),Left/60,Left%60);
    }

    namespace
    {
        void SheetTitle(const FBruma& B,float X,float Y,const AFugaGameState& State,bool Table)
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
            B.Say(Table ? TEXT("Classificações") : TEXT("Bahia"),X+58,Y,53,Paper,700,0,-18);
            B.Say(State.bCity ? FString(TEXT("Baía aberta")) : RoundClock(State),X+956,Y,31,Sand,225,2);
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

    FTeamOverlay::FTeamOverlay(const AFugaCharacter& Player,const AFugaGameState& State,bool IncludeAllies)
        : Markers(FugaPings::Active(Player))
    {
        if (!IncludeAllies) return;
        for (TActorIterator<AFugaCharacter> It(Player.GetWorld());It;++It)
            if (*It!=&Player && (State.bCity ? FugaPings::AreAllies(Player,**It) : It->East()==Player.East()))
                Allies.Add(*It);
    }

    void DrawChart(const FBruma& B,UTexture2D* Map,const AFugaCharacter& Player,
        const AFugaPlayerController& PC,const AFugaGameState& State,const FObjective& Target,
        const FTeamOverlay& Team,bool Mini)
    {
        const FFugaChart Chart(B.Canvas.SizeX,B.Canvas.SizeY,false,State.bCity && !State.Block);
        const FVector Loc=Player.GetActorLocation();
        const float W=Mini ? 184.f : Chart.W,H=Mini ? 152.f : Chart.H;
        const float L=Mini ? 58.f : Chart.L,T=Mini ? 46.f : Chart.T;
        if (State.Block && Mini)
        {
            const FFugaChart Dock(B.Canvas.SizeX,B.Canvas.SizeY,true);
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
        const float Span=Chart.Bahia ? 150000.f : 48000.f;
        const float West=Chart.Bahia ? -27000.f : -24000.f,North=Chart.Bahia ? 35100.f : 19000.f;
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
            return Q.X>L+9 && Q.X<L+W-9 && Q.Y>T+9 && Q.Y<T+H-9;
        };
        const auto Edge=[&](FVector2D Q)
        {
            const FVector2D Mid(L+W*.5,T+H*.5), D=Q-Mid;
            return Mid+D/FMath::Max3(1.,FMath::Abs(D.X)/(W*.5-10),FMath::Abs(D.Y)/(H*.5-10));
        };
        if (!Mini)
        {
            B.Veil(L+478,T-132,753,1190);
            SheetTitle(B,L,T-60,State,false);
        }
        B.Box(L-3,T-3,W+6,H+6,Paint(0x081421,.65f));
        if (Map)
        {
            B.HUD.DrawTexture(Map,L*B.Scale,T*B.Scale,W*B.Scale,H*B.Scale,U,V,DU,DV,Paper);
            B.Box(L,T,W,H,Night.CopyWithNewOpacity(.24f));
        }
        B.Frame(L,T,W,H,Paper.CopyWithNewOpacity(.55f),1);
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
                Place(.18f,.09f,90,TEXT("Ferry"),EBrumaIcon::Ferry);
                Place(.40f,.25f,88,TEXT("Porto")); Place(.64f,.38f,85,TEXT("Gaia"));
                Place(.85f,.68f,99,TEXT("Marina")); Place(.61f,.84f,135,TEXT("Ilha do Meio"));
            }
            else
            {
            Place(.64f,.06f,90,TEXT("Ferry"),EBrumaIcon::Ferry); Place(.69f,.27f,96,TEXT("Mercado"));
            Place(.37f,.54f,92,TEXT("Câmbio")); Place(.13f,.89f,84,TEXT("Poente")); Place(.87f,.89f,107,TEXT("Nascente"));
            }
            const float A=L+689;
            B.Say(Target.Task,A,T+54,30,Sand,270);
            B.Say(FString::Printf(TEXT("%s  ·  %.0f m"),*Target.Detail,FVector::Dist(Loc,Target.Point)*.01),A,T+95,20,Haze,270);
            if (State.bCity) FugaTrade::DrawMap(B,PC,Loc,L,T);
            else
            {
                const TCHAR* Captions[]={TEXT("Tu"),TEXT("Equipa"),TEXT("Maré GT"),TEXT("Mala"),TEXT("Ping")};
                for(int J=0;J<5;++J)
                {
                    KeyIcon(B,A+12,T+159+49*J,J,J==4 ? Sea : Paper);
                    B.Say(Captions[J],A+40,T+159+49*J,23,Paper);
                }
            }
            B.Say(State.bCity ? TEXT("Baía aberta  ·  O jogo continua") : TEXT("Último Ferry  ·  A entrega no convés demora 2 s"),
                L,T+551,19,Haze,706);
            B.Frame(L+743,T+522,213,56,Haze);
            B.Say(TEXT("Voltar à partida"),L+849,T+550,21,Paper,190,1);
        }
        else
        {
            B.Say(TEXT("N"),L+W-15,T+15,15,Paper,0,1);
            B.Box(L+9,T+H-12,29,2,Night);
            B.Box(L+9,T+H-13,29,1,Paper);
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
            for (TActorIterator<AFugaCar> It(Player.GetWorld());It;++It)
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
            const float Wave=Player.bComfort ? 0 : FMath::Frac(float(M.ExpiresAt-Player.Clock()));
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
                B.Say(FString::Printf(TEXT("%s  ·  %.0f m"),M.bOwn ? TEXT("Tu") : *M.Author,
                    FVector::Dist(Loc,M.Point)/100),TX,TY,18,C,152,1);
            }
        }
    }

    void DrawRanking(const FBruma& B,const AFugaCharacter& Player,const AFugaPlayerController& PC,const AFugaGameState& State)
    {
        const float CX=B.Canvas.SizeX*.5f/B.Scale,CY=B.Canvas.SizeY*.5f/B.Scale;
        const float X=CX-478,T=CY-204;
        B.Veil(CX,T-132,704,1190);
        SheetTitle(B,X,T-60,State,true);
        const auto Roster=State.Roster();
        if (State.bCity)
        {
            const auto* Local=Player.GetPlayerState<AFugaPlayerState>();
            int32 Population[3]{};
            for (const APlayerState* Entry : State.PlayerArray)
                if (const auto* PS=Cast<AFugaPlayerState>(Entry); PS && PS->Profile<=FugaCity::Civil) ++Population[PS->Profile];
            B.Say(TEXT("PERFIL"),X+18,T+33,21,Sand,0,0,80);
            B.Say(TEXT("JOGADORES"),X+930,T+33,21,Sand,0,2,80);
            B.Box(X,T+60,956,2,Sand);
            for (int I=0;I<3;++I)
            {
                const float V=T+116+94*I;
                if (Local && I==Local->Profile)
                {
                    B.Box(X,V-46,956,93,Paper.CopyWithNewOpacity(.10f));
                    B.Say(TEXT("TU"),X+260,V,17,Sand);
                }
                B.Say(FugaCity::Name(I),X+20,V,29,Paper);
                B.Say(FString::FromInt(Population[I]),X+927,V,30,Paper,80,2);
                B.Box(X,V+46,956,1,Paint(0x8a9eac,.4f));
            }
            B.Say(TEXT("Jogadores presentes na Baía"),X,T+426,20,Haze);
            return;
        }
        struct FRow { const AFugaPlayerState* PS; const AFugaCharacter* Runner; int32 Score; };
        for (int Team=0;Team<2;++Team)
        {
            const bool East=Team!=0,Ally=Player.East()==East;
            const auto Accent=East ? Paint(0xffc7a6) : Sand;
            const float Y=T+Team*232;
            TArray<FRow,TInlineAllocator<3>> Rows;
            for (int Seat=0;Seat<FugaTeams::SideSize;++Seat)
                if (const auto* PS=Roster.Players[Team*3+Seat])
                    Rows.Add(FRow{PS,Cast<AFugaCharacter>(PS->GetPawn()),PS->Knockouts});
            if (State.BotCount)
                for (TActorIterator<AFugaCharacter> It(Player.GetWorld());It;++It)
                    if (It->IsBot() && It->East()==East) Rows.Add(FRow{nullptr,*It,It->KOs});
            Rows.StableSort([](const FRow& A,const FRow& D){return A.Score>D.Score;});
            B.Say(East ? TEXT("NASCENTE") : TEXT("POENTE"),X+83,Y+23,23,Accent,280,0,60);
            const float Cols[]={567,717,817,903};
            const TCHAR* Heads[]={TEXT("ESTADO"),TEXT("VIDA"),TEXT("PING"),TEXT("KO")};
            for(int J=0;J<4;++J) B.Say(Heads[J],X+Cols[J],Y+23,21,Accent,105,1,40);
            B.Box(X,Y+49,956,2,Accent);
            for(int I=0;I<FugaTeams::SideSize;++I)
            {
                const float V=Y+77+I*53;
                B.Box(X,V+26,956,1,Paint(0x8a9eac,.37f));
                if (!Rows.IsValidIndex(I)) { B.Say(TEXT("Lugar livre"),X+83,V,21,Haze.CopyWithNewOpacity(.64f)); continue; }
                const auto& E=Rows[I];
                const auto* R=E.Runner;
                const bool Self=E.PS && E.PS==PC.PlayerState;
                const bool Out=E.PS ? E.PS->bReturning : R->Out();
                if (Self)
                {
                    B.Box(X,V-26,956,52,Paper.CopyWithNewOpacity(.11f));
                    B.Say(TEXT("TU"),X+403,V,16,Sand,43,1,50);
                }
                B.Say(FString::Printf(TEXT("%02d"),I+1),X+18,V,22,Paper);
                B.Say(E.PS ? E.PS->GetPlayerName() : FString::Printf(TEXT("Simulado %02d"),R->BotNumber),X+83,V,23,Paper,298);
                const bool Carry=R && R==State.Courier;
                B.Say(Out ? TEXT("De regresso") : Carry ? TEXT("Com a mala") : Ally && R && R->Ride ? TEXT("No carro") : TEXT("Em jogo"),
                    X+Cols[0],V,21,Out ? Alarm : Carry ? Sand : Paper,190,1);
                B.Say(Ally && R && !Out ? FString::FromInt(R->HP) : TEXT("—"),X+Cols[1],V,22,Paper,88,1);
                B.Say(E.PS && Player.GetNetMode()!=NM_Standalone ? FString::Printf(TEXT("%.0f ms"),E.PS->GetPingInMilliseconds()) : TEXT("—"),
                    X+Cols[2],V,21,Haze,90,1);
                B.Say(FString::FromInt(E.Score),X+Cols[3],V,22,Paper,60,1);
            }
        }
        B.Say(TEXT("3 contra 3  ·  A entrega da mala decide a ronda"),X,T+497,19,Haze,690);
        B.Say(FString::Printf(TEXT("%d / 6 em jogo"),Roster.Humans+State.BotCount),X+956,T+497,19,Haze,242,2);
    }
}
