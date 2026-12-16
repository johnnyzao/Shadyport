#include "FugaHomeMode.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"
#include "FugaGame.h"
#if !UE_BUILD_SHIPPING
#include "FugaDamageNet.h"
#endif
#include "FugaCaldeira.h"
#include "FugaCity.h"
#include "FugaBahia.h"
#include "FugaTrade.h"
#include "FugaFieldInventoryUI.h"
#include "FugaFieldCache.h"
#include "FugaBlock.h"
#include "FugaEstaleiro.h"
#include "FugaCar.h"
#include "FugaConnection.h"
#include "FugaAdminMenu.h"
#include "FugaHUDViews.h"
#include "FugaCrosshair.h"
#include "FugaFpsRules.h"
#include "FugaPings.h"
#include "FugaShot.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

namespace
{
    using namespace FugaHUDCanvas;

    const TCHAR* TeamName(bool bEast) { return bEast ? TEXT("Nascente") : TEXT("Poente"); }
    const FLinearColor& TeamPaint(bool bEast) { return bEast ? Coral : Mint; }

    // Only the local player has a crosshair, so one state per process is enough.
    struct FCrosshairState
    {
        float Move=0;
        bool bAlly=false;
        double NextLook=0;
    };

    void DrawCrosshair(UCanvas& Canvas,const APlayerController& PC,const AFugaCharacter& P,bool bThroughSight,float MoveSpread,double ShotAge)
    {
        static FCrosshairState State;
        const FugaCrosshair::FStyle& Style=FugaCrosshair::Current();
        UWorld* World=P.GetWorld();
        const double Now=World->GetTimeSeconds();
        const float Pixel=FMath::Min(Canvas.SizeX/1920.f,Canvas.SizeY/1080.f);
        const float Dot=FMath::Min(Canvas.SizeX/1152.f,Canvas.SizeY/684.f);

        // The same spread the server applies to the shot, projected with the current field of view.
        const double Spread=MoveSpread*FMath::Max(.012,FugaFps::Patterns[P.DesignIndex()].Drift);
        const float Fov=PC.PlayerCameraManager ? PC.PlayerCameraManager->GetFOVAngle() : 94.f;
        const float Target=float(Spread/FMath::Tan(FMath::DegreesToRadians(Fov*.5f))*Canvas.SizeX*.5/FMath::Max(.01f,Pixel));
        State.Move=FMath::FInterpTo(State.Move,Target,World->GetDeltaSeconds(),18.f);

        if (!Style.bAllyWarning) State.bAlly=false;
        else if (Now>=State.NextLook || Now<State.NextLook-1.)
        {
            State.NextLook=Now+.08;
            FVector Eye;
            FRotator Look;
            PC.GetPlayerViewPoint(Eye,Look);
            FHitResult Hit;
            uint8 Kind=0;
            uint64 Address=0;
            FugaShot::Resolve(World,Eye,Eye+Look.Vector()*20000.,FCollisionQueryParams(SCENE_QUERY_STAT(FugaCrosshair),false,&P),Hit,Kind,Address);
            const auto* Other=Cast<AFugaCharacter>(Hit.GetActor());
            State.bAlly=Other && FugaPings::AreAllies(P,*Other);
        }

        TArray<FugaCrosshair::FVertex> Points;
        if (State.bAlly) FugaCrosshair::BuildWarning(Pixel,Points);
        else FugaCrosshair::Build(Style,bThroughSight,Pixel,Dot,FugaCrosshair::Opening(Style,State.Move,ShotAge),Points);
        if (Points.Num()<3) return;
        const FVector2f Centre(Canvas.SizeX*.5f,Canvas.SizeY*.5f);
        FCanvasTriangleItem Item(FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector,GWhiteTexture);
        Item.TriangleList.SetNum(Points.Num()/3);
        Item.BlendMode=SE_BLEND_Translucent;
        for (int32 I=0;I<Item.TriangleList.Num();++I)
        {
            FCanvasUVTri& Tri=Item.TriangleList[I];
            const FugaCrosshair::FVertex* V=&Points[I*3];
            Tri.V0_Pos=FVector2D(Centre+V[0].At);
            Tri.V1_Pos=FVector2D(Centre+V[1].At);
            Tri.V2_Pos=FVector2D(Centre+V[2].At);
            Tri.V0_UV=Tri.V1_UV=Tri.V2_UV=FVector2D::ZeroVector;
            Tri.V0_Color=V[0].Color;
            Tri.V1_Color=V[1].Color;
            Tri.V2_Color=V[2].Color;
        }
        Canvas.DrawItem(Item);
    }

    void DrawDamageFeedback(UCanvas& Canvas,float Scale,double Age)
    {
        constexpr float Duration=.65f;
        if (Age<0 || Age>=Duration) return;

        const float W=Canvas.SizeX,H=Canvas.SizeY;
        const float Inset=48.f*Scale;
        const FVector2D Edge[]={{0,0},{W,0},{W,H},{0,H}};
        const FVector2D Inner[]={{Inset,Inset},{W-Inset,Inset},{W-Inset,H-Inset},{Inset,H-Inset}};
        const float Fade=1.f-FMath::SmoothStep(.14f,Duration,float(Age));
        const auto Tint=Alarm.CopyWithNewOpacity(.94f*Fade);
        const auto Clear=Tint.CopyWithNewOpacity(0.f);

        FCanvasTriangleItem Frame(Edge[0],Edge[1],Inner[0],GWhiteTexture);
        Frame.BlendMode=SE_BLEND_Translucent;
        Frame.TriangleList.Reset(8);
        const auto AddTriangle=[&](FVector2D A,FVector2D B,FVector2D C,FLinearColor AtB)
        {
            auto& Tri=Frame.TriangleList.AddDefaulted_GetRef();
            Tri.V0_Pos=A; Tri.V1_Pos=B; Tri.V2_Pos=C;
            Tri.V0_UV=Tri.V1_UV=Tri.V2_UV=FVector2D::ZeroVector;
            Tri.V0_Color=Tint; Tri.V1_Color=AtB; Tri.V2_Color=Clear;
        };
        for (int32 I=0;I<4;++I)
        {
            const int32 Next=(I+1)%4;
            AddTriangle(Edge[I],Edge[Next],Inner[Next],Tint);
            AddTriangle(Edge[I],Inner[Next],Inner[I],Clear);
        }
        Canvas.DrawItem(Frame);
    }
}

void AFugaHUD::BeginPlay()
{
    Super::BeginPlay();
    MareSheet=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Fuga/Art/Barro/HUD/Mare12.Mare12"));
    BrumaPoints=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Fuga/Art/Barro/HUD/BrumaPoints.BrumaPoints"));
    Relief=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Fuga/Art/Barro/HUD/Barro.Barro"));
    const auto* State=GetWorld()->GetGameState<AFugaGameState>();
    Chart=LoadObject<UTexture2D>(nullptr,State && State->bCity && !State->Block ?
        TEXT("/Game/Fuga/Art/Barro/HUD/CartaBahia.CartaBahia") : TEXT("/Game/Fuga/Art/Barro/HUD/CartaBruma.CartaBruma"));
    BrumaIcons=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Fuga/Art/Barro/HUD/BrumaIcons.BrumaIcons"));
}

void AFugaHUD::DrawHUD()
{
    Super::DrawHUD();
    UWorld* World=GetWorld();
    auto* PC=GetOwningPlayerController();
    auto* P=PC ? Cast<AFugaCharacter>(PC->GetPawn()) : nullptr;
    const auto* GS=World ? World->GetGameState<AFugaGameState>() : nullptr;
    if (!Canvas || !P || !GS || Canvas->SizeX<=0 || Canvas->SizeY<=0) return;
    const auto* Menu=Cast<AFugaPlayerController>(PC);
    const bool bMenu=Menu && Menu->SettingsOpen();

    using namespace FugaHUDCanvas;
    const float W=Canvas->SizeX,H=Canvas->SizeY;
    const float Scale=FMath::Min(W/1152.f,H/684.f);
    const float Width=W/Scale,Height=H/Scale;
    const float X=W*.5f,Y=H*.5f;
    const float CX=Width*.5f,CY=Height*.5f;
    const FLinearColor ReticleShadow(.008f,.016f,.038f,.85f),ReticleLight(.94f,.96f,1);
    const FClay Board{{*this,*Canvas,Scale},Relief.Get(),BrumaIcons.Get()};
    const double Now=P->Clock();
    if (Menu && GS->Block && GS->Block->Shop.Open())
    {
        GS->Block->Shop.Draw(Board,*Menu);
        DrawDamageFeedback(*Canvas,Scale,Now-P->HurtAt);
        return;
    }
    if (Menu && Menu->Admin && Menu->Admin->bOpen)
    {
        Menu->Admin->Draw(Board,*Menu,Width,Height);
        return;
    }
    if (World->GetAuthGameMode<AFugaHomeMode>()) return;
    const int32 Time=GS->Elapsed();
    // Keep pause controls accessible above the occlusion layer.
    bool bOccluded=false;
    if (!P->Out() && Now<P->BlindUntil)
    {
        const float A=FMath::Clamp(float((P->BlindUntil-Now)/.6),0.f,1.f);
        DrawRect(FLinearColor::White.CopyWithNewOpacity(A),0,0,W,H);
        bOccluded=true;
    }
    else if (!P->Out() && PC->PlayerCameraManager)
    {
        const FVector Eye=PC->PlayerCameraManager->GetCameraLocation();
        if (Caldeira::Obscured(World,Eye,Eye))
        {
            const float Fog=.38f+.03f*FMath::Sin(float(Now)*2.1f);
            DrawRect(FLinearColor(Fog,Fog+.06f,Fog+.1f),0,0,W,H);
            bOccluded=true;
        }
    }
    if (!bOccluded && !bMenu && !P->Out() && (Now<P->BurnUntil || Now<P->GasUntil))
    {
        const bool Hot=Now<P->BurnUntil;
        const FLinearColor Tint=Caldeira::Color(Hot?Caldeira::Fire:Caldeira::Gas);
        DrawRect(Tint.CopyWithNewOpacity(.13f),0,0,W,H);
        Board.Slab(CX-68,Height-151,136,35,Petrol,12);
        Board.Label(Hot?TEXT("A arder"):TEXT("Gás"),CX,Height-134,17,Tint,120,true,true);
    }
    DrawDamageFeedback(*Canvas,Scale,Now-P->HurtAt);
    if (bOccluded && !bMenu && Menu && Menu->FieldOpen())
        FugaFieldInventoryUI::Draw(Board,Menu->FieldView(),Width,Height);
    if (bOccluded || bMenu) return;
    const bool bOwn=P->HasCase(),bDriving=P->Ride!=nullptr,bEast=P->East();
    const bool bTeams=FugaKeys::Down(PC,EFugaAction::Scores);
    const bool bTransport=bDriving && GS->Cargo==P->Ride;
    if (!Menu) return;
    const FBruma Bruma{{{*this,*Canvas,FMath::Min(W/1600.f,H/900.f)},nullptr,BrumaIcons.Get()}};
    const bool bMap=Menu->MapOpen();

    const auto DrawNotice=[&](float Top)
    {
        if (GetNetMode()!=NM_Standalone) return;
        auto* Link=World->GetGameInstance()->GetSubsystem<UFugaConnection>();
        if (!Link || Link->Notice.IsEmpty()) return;
        if (FugaKeys::Pressed(PC,EFugaAction::Trial4))
        {
            Link->Notice.Reset();
            return;
        }
        Board.Slab(CX-300,Top,600,65,Petrol,13);
        Board.Text(Link->Notice,CX,Top+7,Coral,1.17f,565,true);
        Board.Text(TEXT("Sai do jogo e volta a ligar com Join."),CX,Top+37,Ivory,.94f,565,true);
    };
    if (!GS->Block && bTeams && !Menu->Trading() && !Menu->FieldOpen() && !bMap)
    {
        DrawRanking(Bruma,*P,*Menu,*GS);
        DrawNotice(14);
        return;
    }
    DrawNotice(100);
    if (GS->Outcome)
    {
        const auto Result=static_cast<FugaRules::Result>(GS->Outcome);
        const bool Expired=Result==FugaRules::Result::Expired;
        const bool bWinnerEast=Result==FugaRules::Result::East;
        Board.Slab(CX-216,CY-58,432,116,Petrol,20);
        if (!Expired) Board.Shape(CX,CY-34,6,bWinnerEast,TeamPaint(bWinnerEast));
        Board.Text(Expired ? TEXT("O ferry partiu sem a mala") :
            FString::Printf(TEXT("%s ganhou"),TeamName(bWinnerEast)),CX,CY-20,
            Expired ? Ivory : TeamPaint(bWinnerEast),1.6f,392,true);
        Board.Text(TEXT("Nova ronda em instantes"),CX,CY+25,Muted,1.f,392,true);
        return;
    }
    if (P->Out() && !bMap)
    {
        Board.Slab(CX-143,CY+70,286,68,Petrol,15);
        Board.Text(TEXT("Fora de jogo"),CX,CY+77,Coral,1.14f,260,true);
        Board.Text(FString::Printf(TEXT("Voltas em %d s"),FMath::Max(0,FMath::CeilToInt(float(P->ReturnAt-Now)))),
            CX,CY+108,Ivory,1.06f,260,true);
        return;
    }

    if (P->Utility && P->Utility<=Caldeira::Count && !bDriving && !bOwn && !bMap)
    {
        const int32 Slot=P->Utility-1;
        const float T=Height-193;
        const double Wait=P->UtilityReady.IsValidIndex(Slot)?P->UtilityReady[Slot]-Now:0;
        Board.Panel(CX-203,T,406,80,Night.CopyWithNewOpacity(.79f),3);
        Board.Label(Caldeira::Label(Slot),CX-181,T+23,20,Caldeira::Color(Slot),224,false,true);
        Board.Label(Wait>0 ? FString::Printf(TEXT("%.1f s"),Wait):FString(TEXT("Pronta")),CX+137,T+24,15,Ivory,88,true);
        const TCHAR* UtilityLabels[]={TEXT("Fumo"),TEXT("HE"),TEXT("Flash"),TEXT("Fogo"),TEXT("Sinal"),TEXT("Gás"),TEXT("Isco")};
        for(int32 I=0;I<Caldeira::Count;++I)
        {
            const float L=CX-190+I*55;
            const bool Cooling=P->UtilityReady.IsValidIndex(I) && P->UtilityReady[I]>Now;
            Board.Panel(L,T+43,51,26,I==Slot ? Sand : Night,2);
            Board.Label(UtilityLabels[I],L+25,T+56,13,I==Slot?Ink:Cooling?Muted:Caldeira::Color(I),46,true,true);
        }
    }
    const auto* LocalProfile=P->GetPlayerState<AFugaPlayerState>();
    if (!bMap && !Menu->FieldOpen() && !bOwn && !bDriving && !FFugaBlockShop::EmptyHands(*P) &&
        !(GS->bCity && LocalProfile && LocalProfile->Profile==FugaCity::Civil))
    {
        // Keep the centre clear when looking through the sight.
        const bool bThroughSight=P->ShowsFirstPerson() && P->Aim>.8f;
        if (bThroughSight)
        {
            Estaleiro::Lens(P->DesignIndex(),P->Aim,[&](float A,float B,float C,float D,float W,FLinearColor Color){
                DrawLine(X+A*Scale,Y+B*Scale,X+C*Scale,Y+D*Scale,Color,W*Scale);
            });
        }
        DrawCrosshair(*Canvas,*PC,*P,bThroughSight,P->CrosshairSpread(),P->ShotAge());
        if (P->MarkerSeconds>0)
        {
            const float Duration=P->bLastCleared ? .25f : .14f;
            const float Life=FMath::Clamp(P->MarkerSeconds/Duration,0.f,1.f);
            const float Radius=(4+12*Life*Life)*Scale;
            const FLinearColor Signal=ReticleLight.CopyWithNewOpacity(FMath::Min(1.f,Life*3.5f));
            for (int32 DX : {-1,1})
            for (int32 DY : {-1,1})
            {
                const float End=Radius+(P->bLastCleared ? 12 : 7)*Scale;
                DrawLine(X+DX*Radius,Y+DY*Radius,X+DX*End,Y+DY*End,ReticleShadow.CopyWithNewOpacity(Signal.A*.82f),5.f*Scale);
                DrawLine(X+DX*Radius,Y+DY*Radius,X+DX*End,Y+DY*End,Signal,(P->bLastCleared ? 3.f : 2.f)*Scale);
                if (P->bLastCleared)
                {
                    const float R=End+(1-Life)*12*Scale;
                    DrawLine(X+DX*R,Y+DY*R,X+DX*(R+6*Scale),Y+DY*R,Signal,2*Scale);
                    DrawLine(X+DX*R,Y+DY*R,X+DX*R,Y+DY*(R+6*Scale),Signal,2*Scale);
                }
            }
        }
    }

    if (!bMap && !Menu->FieldOpen())
    {
        const float Unit=FMath::Min(W/960.f,H/540.f);
        P->Feedback.Badge(Now,[&](UTexture2D* Sheet,int32 Frame,const FString& Title,float Alpha)
        {
            DrawTexture(Sheet,X-64*Unit,Y+38*Unit,128*Unit,128*Unit,
                (Frame%8)*.125f,(Frame/8)*.125f,.125f,.125f,
                FLinearColor::White);
            if (Title.IsEmpty()) return;
            const float K=Unit/Scale;
            Board.Label(Title,CX,CY+154*K,14*K,FLinearColor(0,0,0,Alpha),300*K,true,true);
            Board.Label(Title,CX,CY+152*K,14*K,Ivory.CopyWithNewOpacity(Alpha),300*K,true,true);
        });
        static TStrongObjectPtr<UTexture2D> PlateSheet(LoadObject<UTexture2D>(
            nullptr,TEXT("/Game/Fuga/Art/Barro/HUD/PlacaV1.PlacaV1")));
        // Follow the breaking hit's trajectory on its own clock, even during a burst.
        const float BreakAge=float(Now-P->Feedback.ArmorBreakAt);
        constexpr float BreakDuration=.93f;
        if (PlateSheet.IsValid() && P->Feedback.ArmorBreakAt>=0. && BreakAge>=0.f && BreakAge<BreakDuration)
        {
            const float Progress=BreakAge/BreakDuration;
            const int32 Cell=FMath::Min(43,FMath::FloorToInt(44.f*Progress));
            const float Right=-69.f-14.f*FMath::Min(1.f,BreakAge/.39f);
            const float Top=-20.f-47.f*(1.f-FMath::Exp(-5.f*BreakAge));
            const float Size=76.f*Unit;
            const float CenterX=X+(Right+29.f)*Unit;
            // The animated atlas already contains the fade.
            const float Opacity=1.f;
            DrawTexture(PlateSheet.Get(),CenterX-Size*.5f,Y+Top*Unit-Size*.5f,Size,Size,
                (Cell%8)*.125f,(Cell/8)*.125f,.125f,.125f,FLinearColor(1,1,1,Opacity));
        }
        P->Feedback.Draw(Now,[&](bool Mare,int32 Tile,float DX,float DY,float Side,float Alpha)
        {
            UTexture2D* Sheet=Mare ? MareSheet.Get() : BrumaPoints.Get();
            if (!Sheet) return;
            // Bruma tiles 0-51 are hit markers. Only 52-61 are body digits.
            const bool BlueDigit=P->Feedback.ArmorHit && !Mare && Tile>=52 && Tile<=61;
            const FLinearColor Tint=BlueDigit ? FLinearColor(.018f,.64f,1.f,Alpha) : FLinearColor(1,1,1,Alpha);
            DrawTexture(Sheet,X+(DX-Side*.5f)*Unit,Y+(DY-Side*.5f)*Unit,Side*Unit,Side*Unit,
                (Tile%8)*.125f,(Tile/8)*.125f,.125f,.125f,Tint);
#if !UE_BUILD_SHIPPING
            if (FFugaDamageNet::Enabled()) FFugaDamageNet::ObserveTile(Mare,Tile,P->Feedback.HitAt);
#endif
        });
    }
    if (GS->Block && GS->Block->Shop.bLab)
    {
        const FObjective Target{P->GetActorLocation(),TEXT("ADMIN"),TEXT("Pátio da Foz"),TEXT("Ensaio livre"),EBrumaIcon::None};
        if (!bMap && !bTeams)
        {
            DrawBruma(Bruma,nullptr,*P,*Menu,*GS,Target);
            if (Menu->FieldReady()) FugaFieldInventoryUI::Draw(Board,Menu->FieldView(),Width,Height);
            if (Menu->FieldOpen()) return;
            if (Menu->FieldNearbyBoot(*P)) Board.Label(TEXT("Abrir bagageira"),CX,CY+64,17,Ivory,230,true,true);
        }
        GS->Block->Draw(Board,*Menu,*P,*GS,Width,Height);
        return;
    }
    if (GS->Block)
    {
        if (const auto* User=Cast<AFugaPlayerController>(PC)) GS->Block->Draw(Board,*User,*P,*GS,Width,Height);
        return;
    }
    if (GS->bCity)
    {
        using namespace FugaCity;
        const auto* User=Cast<AFugaPlayerController>(PC);
        const auto* PS=P->GetPlayerState<AFugaPlayerState>();
        if (!User || !PS) return;
        if (User->Trading())
        {
            FugaTrade::Draw(Board,*User,P,Width,Height);
            return;
        }
        const uint8 Job=PS->Profile;
        const FLinearColor Tint=Job==Thief ? Yellow : Job==Police ? Blue : Mint;
        const bool Alert=User->ReportUntil>GS->GetServerWorldTimeSeconds();
        FVector Goal=Vault;
        FString Task,Detail;
        EBrumaIcon GoalIcon=EBrumaIcon::None;
        if (Job==Police)
        {
            if (Alert) Goal=User->Report;
            Task=Alert ? TEXT("Investiga a denúncia") : TEXT("Patrulha o banco");
            Detail=Alert ? TEXT("Última posição conhecida") : TEXT("Detém suspeitos de perto");
        }
        else if (Job==Civil)
        {
            Goal=User->bParcel ? Depot : Dispatch;
            Task=User->bParcel ? TEXT("Entrega a encomenda") : TEXT("Recolhe uma encomenda");
            Detail=User->bParcel ? TEXT("Cais de descarga") : TEXT("Balcão verde do banco");
        }
        else if (bOwn || bTransport)
        {
            Goal=GS->Pier;
            GoalIcon=EBrumaIcon::Ferry;
            Task=bTransport ? TEXT("Estaciona no cais") : TEXT("Entra no ferry");
            Detail=bTransport ? TEXT("Retira a mala e segue a pé") : TEXT("Cais de descarga");
        }
        else if (User->Goods().Value()+User->FieldLootValue()>0 && !User->bCard)
        {
            Goal=GS->Pier;
            GoalIcon=EBrumaIcon::Ferry;
            Task=TEXT("Vende o saque no ferry");
            Detail=TEXT("Convés de carga");
        }
        else
        {
            const auto& Entry=FugaBahia::NearestLoot(P->GetActorLocation());
            Goal=Entry.Loot();
            Task=TEXT("Explora a Bahia");
            Detail=Entry.Name;
        }
        const FVector Delta=Goal-P->GetActorLocation();
        const FObjective Target{Goal,FString(FugaCity::Name(Job)).ToUpper(),Task,Detail,GoalIcon};
        if (bMap) { DrawChart(Bruma,Chart.Get(),*P,*Menu,*GS,Target,FTeamOverlay(*P,*GS),false); return; }
        DrawBruma(Bruma,Chart.Get(),*P,*Menu,*GS,Target);
        if (!User->FieldOpen()) FugaTrade::Draw(Board,*User,P,Width,Height);
        if (User->FieldReady())
        {
            FugaFieldInventoryUI::Draw(Board,User->FieldView(),Width,Height);
            if (User->FieldOpen()) return;
            if (const auto* Cache=AFugaFieldCache::Nearby(*P))
                Board.Label(FString::Printf(TEXT("Abrir %s"),AFugaFieldCache::Label(
                    static_cast<AFugaFieldCache::EKind>(Cache->Kind))),CX,CY+64,17,Ivory,230,true,true);
            else if (User->FieldNearbyBoot(*P))
                Board.Label(TEXT("Abrir bagageira"),CX,CY+64,17,Ivory,230,true,true);
        }
        if (Job!=Thief)
        {
            for (TActorIterator<AFugaCharacter> It(World);It;++It)
            {
                const auto* Suspect=It->GetPlayerState<AFugaPlayerState>();
                if (!Suspect || !Suspect->bWanted || !It->OnFootNow()) continue;
                const double Range=FVector::Dist(It->GetActorLocation(),P->GetActorLocation());
                if (Range>2500 || !PC->LineOfSightTo(*It,P->GetPawnViewLocation()) || !Caldeira::CanSee(*P,It->GetActorLocation())) continue;
                FVector2D Pixel;
                if (!PC->ProjectWorldLocationToScreen(It->GetActorLocation()+FVector(0,0,124),Pixel)) continue;
                const float PX=Pixel.X/Scale,PY=Pixel.Y/Scale;
                Board.Panel(PX-68,PY-15,136,30,Night.CopyWithNewOpacity(.72f),3);
                Board.Label(Job==Civil ? TEXT("Denunciar") : Range<=210 ? TEXT("Deter") : TEXT("Suspeito"),PX,PY,16,Coral,118,true,true);
            }
        }
        if (Job==Thief && User->Cipher && GS->bLocked && Delta.Size()<=Reach && !bDriving)
        {
            Board.Panel(CX-201,CY+64,402,121,Night.CopyWithNewOpacity(.8f),3);
            Board.Label(TEXT("Decifra da direita para a esquerda"),CX,CY+90,17,Ivory,366,true,true);
            const TCHAR* Symbols[]={TEXT(""),TEXT("ESQ"),TEXT("CIMA"),TEXT("DIR")};
            for (int32 I=0;I<3;++I)
            {
                const int32 Digit=User->Cipher/(I==0 ? 1 : I==1 ? 10 : 100)%10;
                Board.Panel(CX+53-I*105,CY+114,104,47,I<User->Decoded ? Mint : Night,3);
                Board.Label(Symbols[Digit],CX+105-I*105,CY+138,20,I<User->Decoded ? Ink : Yellow,94,true,true);
            }
        }
        else if (bOwn && GS->HoldStart>=0)
        {
            Board.Panel(CX-155,CY+110,310,64,Night.CopyWithNewOpacity(.72f),3);
            Board.Label(TEXT("A embarcar"),CX,CY+133,18,Ivory,270,true,true);
            Board.Bar(CX-127,CY+153,254,6,float(Time-GS->HoldStart)/FugaRules::Round::Hold,Mint);
        }
        if (World->GetTimeSeconds()<User->MessageUntil)
        {
            Board.Panel(CX-221,Height-150,442,56,Night.CopyWithNewOpacity(.7f),3);
            Board.Label(User->CityMessage,CX,Height-122,17,Ivory,408,true,true);
        }
        if (User->AdminMode())
        {
            Board.Panel(22,Height-115,216,32,Night.CopyWithNewOpacity(.78f),4);
            Board.Label(TEXT("ADMIN  ·  K Inventário"),130,Height-99,14,Mint,200,true,true);
        }
        return;
    }

    constexpr float Margin=20;
    const float Lower=Height-101;
    const float WeaponX=Width-Margin-214;
    const bool bHandsFree=!bOwn && !bDriving && !P->Utility;
    if (Time<0)
    {
        Board.Slab(CX-115,CY-111,230,62,Petrol,16);
        Board.Text(TEXT("ÚLTIMO FERRY"),CX,CY-104,Muted,.9f,206,true);
        Board.Text(FString::FromInt((-Time+999)/1000),CX,CY-87,Ivory,1.65f,206,true);
    }
    const FVector Goal=(bOwn || bTransport) ? GS->Pier : (GS->Courier || GS->Cargo) ? GS->Beacon : GS->Bag;
    const FVector Delta=Goal-P->GetActorLocation();
    const bool AllyHas=(GS->Cargo && GS->Cargo->bEast==bEast) || (GS->Courier && GS->Courier->East()==bEast);
    const TCHAR* Task=bOwn ? TEXT("Leva a mala ao ferry") : bTransport ? TEXT("Vai até ao cais") :
        GS->bLocked ? TEXT("Abre o cofre") : GS->bFlying ? TEXT("Segue a mala") :
        AllyHas ? TEXT("Escolta a mala") : GS->Cargo || GS->Courier ? TEXT("Recupera a mala") : TEXT("Apanha a mala");
    const TCHAR* Destination=(bOwn || bTransport) ? TEXT("Ferry") : GS->bLocked ? TEXT("Varanda") :
        GS->Cargo ? TEXT("No carro") : GS->Courier ? (AllyHas ? TEXT("Com a equipa") : TEXT("Com o rival")) :
        GS->bFlying ? TEXT("No ar") : TEXT("No chão");
    const auto GoalIcon=bOwn || bTransport ? EBrumaIcon::Ferry : GS->bLocked ? EBrumaIcon::None : EBrumaIcon::Luggage;
    const FObjective Target{Goal,TEXT("ÚLTIMO FERRY"),Task,Destination,GoalIcon};
    if (bMap) { DrawChart(Bruma,Chart.Get(),*P,*Menu,*GS,Target,FTeamOverlay(*P,*GS),false); return; }
    DrawBruma(Bruma,Chart.Get(),*P,*Menu,*GS,Target);
    if (!P->bShowGuide) return;
    if (bHandsFree && P->GetActorLocation().X < -11400 && (P->Cleared || P->Chain))
    {
        const double SinceClear=Now-P->LastClear;
        const FString Chain=P->Chain && SinceClear<3. ? FString::Printf(TEXT("  ×%d"),P->Chain) : TEXT("");
        Bruma.Say(FString::Printf(TEXT("Placas  %02d%s"),P->Cleared,*Chain),W/Bruma.Scale-73,157,21,Sand,246,2);
    }
    const bool bInReach=bHandsFree && !GS->bFlying && !GS->Courier && Delta.Size()<235;
    if (bInReach || P->UseStart>0 || GS->HoldStart>=0)
    {
        const TCHAR* Prompt=GS->HoldStart>=0 ? TEXT("Mantém a mala no convés") :
            GS->bLocked ? TEXT("Abrir o cofre · 2 s") :
            GS->Cargo ? TEXT("Retirar a mala · 1 s") :
            bOwn ? TEXT("Guardar a mala") : TEXT("Apanhar a mala");
        Bruma.Say(Prompt,W*.5f/Bruma.Scale,H/Bruma.Scale-128,19,Paper,355,1);
        if (GS->HoldStart>=0 || P->UseStart>0)
        {
            const float Progress=GS->HoldStart>=0 ? float(Time-GS->HoldStart)/FugaRules::Round::Hold :
                float((Now-P->UseStart)/(GS->bLocked ? 2 : 1));
            Board.Bar(CX-122,Height-78,244,4,Progress,Sand);
        }
    }

    TArray<FVector2D,TInlineAllocator<6>> Nameplates;
    for (TActorIterator<AFugaCharacter> It(World);It;++It)
    {
        if (*It==P || !It->OnFootNow()) continue;
        const FVector Loc=It->GetActorLocation()+FVector(0,0,155);
        if (FVector::DistSquared(P->GetActorLocation(),Loc)>FMath::Square(3600.) || !PC->LineOfSightTo(*It) || !Caldeira::CanSee(*P,Loc)) continue;
        FVector2D Screen;
        if (!PC->ProjectWorldLocationToScreen(Loc,Screen)) continue;
        Screen/=Scale;
        if (Screen.X<56 || Screen.X>Width-56 || Screen.Y<113 || Screen.Y>Lower-14) continue;
        const bool bOtherEast=It->East(),bAlly=bOtherEast==bEast,bCarrier=It->HasCase();
        const FLinearColor Identity=TeamPaint(bOtherEast);
        if (!bCarrier && FVector::DistSquared(P->GetActorLocation(),Loc)>FMath::Square(1800.))
        {
            Board.Shape(Screen.X,Screen.Y-8,6,bOtherEast,Ink);
            Board.Shape(Screen.X,Screen.Y-8,4,bOtherEast,Identity);
            continue;
        }
        float Top=Screen.Y-28;
        while (Top>=93 && Nameplates.ContainsByPredicate([&](FVector2D Q) {
            return FMath::Abs(Q.X-Screen.X)<100 && FMath::Abs(Q.Y-Top)<28;
        })) Top-=28;
        if (Top<93) continue;
        Nameplates.Emplace(Screen.X,Top);
        Board.Panel(Screen.X-49,Top,98,27,Night.CopyWithNewOpacity(.65f),2);
        Board.Shape(Screen.X-38,Top+11,4,bOtherEast,Identity);
        Board.Text(bCarrier ? TEXT("Mala") : It->IsBot() ? (bAlly ? TEXT("Equipa IA") : TEXT("Rival IA")) :
            bAlly ? TEXT("Equipa") : TEXT("Rival"),Screen.X-29,Top+1,bCarrier ? Yellow : Ivory,.88f,73);
        if (bAlly) Board.Bar(Screen.X-37,Top+21,74,3,It->HP*.01f,Identity);
    }

    if (bDriving) return;
#if !UE_BUILD_SHIPPING
    const auto* Mode=World->GetAuthGameMode<AFugaGameMode>();
    if (Mode && Mode->bVaranda)
    {
        const TCHAR* Trial=Mode->Trial==2 ? TEXT("Interceção") : Mode->Trial==3 ? TEXT("Ressalto") : TEXT("Passe");
        const TCHAR* State=GS->bFlying ? TEXT("No ar") : GS->Cargo ?
            (GS->Cargo->bEast==bEast ? TEXT("Receção da equipa") : TEXT("Interceção rival")) :
            bOwn ? TEXT("Mala pronta a lançar") : TEXT("Mala pronta a recolher");
        const float GuideX=Margin+236,GuideWidth=WeaponX-GuideX-12,GuideY=Lower-78;
        Board.Slab(GuideX,GuideY,GuideWidth,68);
        Board.Text(FString::Printf(TEXT("Varanda · %s"),Trial),GuideX+14,GuideY+9,Ivory,.96f,GuideWidth-28);
        Board.Text(State,GuideX+14,GuideY+37,Muted,.91f,GuideWidth-28);
        return;
    }
#endif
    const auto* Nearby=AFugaCar::Near(const_cast<AFugaCharacter*>(P));
    if (!bOwn && Nearby && Nearby->bEast==bEast)
    {
        const float LabelX=W*.5f/Bruma.Scale,LabelY=H/Bruma.Scale-78;
        Bruma.BrumaIcon(EBrumaIcon::Car,LabelX-113,LabelY,21,true);
        Bruma.Say(TEXT("Maré GT por perto"),LabelX,LabelY,20,Paper,222,1);
    }
}
