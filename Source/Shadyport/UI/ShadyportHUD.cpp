#include "ShadyportHUD.h"
#include "ShadyportMaps.h"
#include "ShadyportPort.h"
#include "ShadyportGuild.h"
#include "Misc/ScopeExit.h"
#include "ShadyportHomeMode.h"
#include "ShadyportText.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#if !UE_BUILD_SHIPPING
#include "ShadyportDamageNet.h"
#endif
#include "ShadyportCaldeira.h"
#include "ShadyportCity.h"
#include "ShadyportBahia.h"
#include "ShadyportTrade.h"
#include "ShadyportFieldInventoryUI.h"
#include "ShadyportFieldCache.h"
#include "Heists/HeistCatalog.h"
#include "ShadyportRoles.h"
#include "ShadyportBlock.h"
#include "ShadyportEstaleiro.h"
#include "ShadyportCar.h"
#include "ShadyportConnection.h"
#include "ShadyportAdminMenu.h"
#include "ShadyportHUDViews.h"
#include "ShadyportCrosshair.h"
#include "ShadyportFpsRules.h"
#include "ShadyportPings.h"
#include "ShadyportNametags.h"
#include "ShadyportShot.h"
#include "ShadyportContact.h"
#include "ShadyportShoulderCover.h"
#include "ShadyportStore.h"
#include "ShadyportTamborCanvas.h"
#include "ShadyportNametags.h"
#include "ShadyportKillFeed.h"
#include "ShadyportDownRules.h"
#include "ShadyportKeys.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

namespace
{
    using namespace ShadyportHUDCanvas;


    // Only the local player has a crosshair, so one state per process is enough.
    struct FCrosshairState
    {
        float Move=0;
        bool bAlly=false;
        double NextLook=0;
    };

    void DrawCrosshair(UCanvas& Canvas,const APlayerController& PC,const AShadyportCharacter& P,float MoveSpread,double ShotAge)
    {
        static FCrosshairState State;
        const ShadyportCrosshair::FStyle& Style=ShadyportCrosshair::Current();
        UWorld* World=P.GetWorld();
        const double Now=World->GetTimeSeconds();
        const float Pixel=FMath::Min(Canvas.SizeX/1920.f,Canvas.SizeY/1080.f);
        const float Dot=FMath::Min(Canvas.SizeX/1152.f,Canvas.SizeY/684.f);

        // The same spread the server applies to the shot, projected with the current field of view.
        const double Spread=MoveSpread*FMath::Max(.012,ShadyportFps::Patterns[P.DesignIndex()].Drift);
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
            ShadyportShot::Resolve(World,Eye,Eye+Look.Vector()*20000.,FCollisionQueryParams(SCENE_QUERY_STAT(ShadyportCrosshair),false,&P),Hit,Kind,Address);
            const auto* Other=Cast<AShadyportCharacter>(Hit.GetActor());
            State.bAlly=Other && ShadyportPings::AreAllies(P,*Other);
        }

        TArray<ShadyportCrosshair::FVertex> Points;
        if (State.bAlly) ShadyportCrosshair::BuildWarning(Pixel,Points);
        else if (P.ScopeView()) return;
        else ShadyportCrosshair::Build(Style,Pixel,Dot,ShadyportCrosshair::Opening(Style,State.Move,ShotAge),Points);
        if (Points.Num()<3) return;
        const FVector2f Centre(Canvas.SizeX*.5f,Canvas.SizeY*.5f);
        FCanvasTriangleItem Item(FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector,GWhiteTexture);
        Item.TriangleList.SetNum(Points.Num()/3);
        Item.BlendMode=SE_BLEND_Translucent;
        for (int32 I=0;I<Item.TriangleList.Num();++I)
        {
            FCanvasUVTri& Tri=Item.TriangleList[I];
            const ShadyportCrosshair::FVertex* V=&Points[I*3];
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

    UTexture2D* SupplyIcon(int32 Id)
    {
        static TStrongObjectPtr<UTexture2D> Icons[ShadyportTrade::Count];
        if (!ShadyportTrade::Valid(Id)) return nullptr;
        if (!Icons[Id].IsValid())
            Icons[Id].Reset(LoadObject<UTexture2D>(nullptr,
                Id==ShadyportTrade::Estiva ? TEXT("/Game/Shadyport/Equipamento/Estiva/HD/T_Field_13.T_Field_13") :
                *FString::Printf(TEXT("/Game/Shadyport/Art/Barro/HUD/Inventario/T_Field_%d.T_Field_%d"),Id,Id)));
        return Icons[Id].Get();
    }

    // The Crag's scope: a round glass over a dark mask, with its own reticle. The rest of the HUD draws on top.
    void DrawScope(UCanvas& Canvas,float Blend)
    {
        const FVector2D Centre(Canvas.SizeX*.5,Canvas.SizeY*.5);
        const double R=Canvas.SizeY*.465,Far=Centre.Size()+4.,Px=FMath::Max(1.,Canvas.SizeY/1080.);
        const FLinearColor Mask(.0035f,.005f,.008f,1.f),Clear=Mask.CopyWithNewOpacity(0.f);
        FCanvasTriangleItem Glass(FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector,GWhiteTexture);
        Glass.TriangleList.Reset();
        Glass.BlendMode=SE_BLEND_Translucent;
        const auto Tri=[&](const FVector2D& A,const FVector2D& B,const FVector2D& C,const FLinearColor& CA,const FLinearColor& CB,const FLinearColor& CC)
        {
            FCanvasUVTri& T=Glass.TriangleList.AddDefaulted_GetRef();
            T.V0_Pos=A; T.V1_Pos=B; T.V2_Pos=C;
            T.V0_UV=T.V1_UV=T.V2_UV=FVector2D::ZeroVector;
            T.V0_Color=CA; T.V1_Color=CB; T.V2_Color=CC;
        };
        constexpr int32 Sides=128;
        const auto Ring=[&](double Near,double Out,const FLinearColor& In,const FLinearColor& Edge)
        {
            for (int32 I=0;I<Sides;++I)
            {
                const double A=2.*UE_DOUBLE_PI*I/Sides,B=2.*UE_DOUBLE_PI*(I+1)/Sides;
                const FVector2D U(FMath::Cos(A),FMath::Sin(A)),V(FMath::Cos(B),FMath::Sin(B));
                Tri(Centre+U*Near,Centre+U*Out,Centre+V*Out,In,Edge,Edge);
                Tri(Centre+U*Near,Centre+V*Out,Centre+V*Near,In,Edge,In);
            }
        };
        // The glass clears as the eye settles, which covers the cut from the shoulder.
        const float Dark=FMath::Square(1.f-FMath::Clamp(Blend*1.5f,0.f,1.f));
        if (Dark>.002f) Ring(0.,R,Mask.CopyWithNewOpacity(Dark),Mask.CopyWithNewOpacity(Dark));
        Ring(R*.80,R*.97,Clear,Mask.CopyWithNewOpacity(.55f));
        Ring(R*.97,R,Mask.CopyWithNewOpacity(.55f),Mask);
        Ring(R,Far,Mask,Mask);
        const auto Bar=[&](double X0,double Y0,double X1,double Y1,const FLinearColor& Color)
        {
            const FVector2D A=Centre+FVector2D(X0,Y0),B=Centre+FVector2D(X1,Y1);
            Tri(A,FVector2D(B.X,A.Y),B,Color,Color,Color);
            Tri(A,B,FVector2D(A.X,B.Y),Color,Color,Color);
        };
        // Dark lines with a pale edge, to read over the sand and in the shade. The middle stays open around the dot.
        const FLinearColor Line(.004f,.007f,.012f,.95f),Halo(.94f,.96f,1.f,.22f);
        for (const bool bEdge : {true,false})
        {
            const double G=bEdge ? Px : 0.;
            const FLinearColor& Color=bEdge ? Halo : Line;
            const double Thin=.75*Px+G,Post=2.5*Px+G,Gap=11.*Px-G,Knee=R*.52,End=R*.985;
            const double Tick=R*.1;
            for (const int32 Sign : {-1,1})
            {
                const auto Across=[&](double From,double To,double Half) { Bar(Sign>0 ? From : -To,-Half,Sign>0 ? To : -From,Half,Color); };
                const auto Down=[&](double From,double To,double Half) { Bar(-Half,Sign>0 ? From : -To,Half,Sign>0 ? To : -From,Color); };
                Across(Gap,Knee,Thin);
                Across(Knee-G,End,Post);
                // No post above, and the line stops short of the compass.
                Down(Gap,Sign>0 ? Knee : R*.8,Thin);
                if (Sign>0) Down(Knee-G,End,Post);
                for (int32 I=1;I<=4;++I)
                {
                    const double At=Sign*Tick*I,Half=(I==2 || I==4 ? 7. : 4.)*Px+G;
                    Bar(At-Thin,-Half,At+Thin,Half,Color);
                    Bar(-Half,At-Thin,Half,At+Thin,Color);
                }
            }
            const double Dot=2.*Px+G;
            Bar(-Dot,-Dot,Dot,Dot,bEdge ? FLinearColor(.004f,.007f,.012f,.8f) : FLinearColor(1.f,.11f,.05f));
        }
        Canvas.DrawItem(Glass);
    }

    // Hold-to-exit ring: a faint track that fills clockwise from the top.
    void DrawHoldRing(UCanvas& Canvas,float Fraction)
    {
        if (Fraction<=0.f) return;
        const float Pixel=FMath::Min(Canvas.SizeX/1920.f,Canvas.SizeY/1080.f);
        const FVector2D Centre(Canvas.SizeX*.5f,Canvas.SizeY*.5f);
        const float Outer=19.f*Pixel,Inner=14.5f*Pixel;
        FCanvasTriangleItem Item(FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector,GWhiteTexture);
        Item.BlendMode=SE_BLEND_Translucent;
        Item.TriangleList.Reset();
        const auto Add=[&](FVector2D A,FVector2D B,FVector2D C,FLinearColor Tint)
        {
            auto& Tri=Item.TriangleList.AddDefaulted_GetRef();
            Tri.V0_Pos=A; Tri.V1_Pos=B; Tri.V2_Pos=C;
            Tri.V0_UV=Tri.V1_UV=Tri.V2_UV=FVector2D::ZeroVector;
            Tri.V0_Color=Tri.V1_Color=Tri.V2_Color=Tint;
        };
        const auto Dir=[](float Turn){ const float A=UE_TWO_PI*Turn-UE_HALF_PI; return FVector2D(FMath::Cos(A),FMath::Sin(A)); };
        const auto Arc=[&](float From,float To,FLinearColor Tint)
        {
            const int32 Steps=FMath::Max(2,FMath::CeilToInt((To-From)*64.f));
            for (int32 I=0;I<Steps;++I)
            {
                const FVector2D A=Dir(FMath::Lerp(From,To,float(I)/Steps)),B=Dir(FMath::Lerp(From,To,float(I+1)/Steps));
                Add(Centre+A*Inner,Centre+B*Inner,Centre+B*Outer,Tint);
                Add(Centre+A*Inner,Centre+B*Outer,Centre+A*Outer,Tint);
            }
        };
        Arc(0.f,1.f,FLinearColor(0.f,0.f,0.f,.35f));
        Arc(0.f,Fraction,Ivory.CopyWithNewOpacity(.95f));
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

void AShadyportHUD::BeginPlay()
{
    Super::BeginPlay();
    BrumaPoints=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Shadyport/Art/Barro/HUD/BrumaPoints.BrumaPoints"));
    Relief=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Shadyport/Art/Barro/HUD/Barro.Barro"));
    const auto* State=GetWorld()->GetGameState<AShadyportGameState>();
    Chart=LoadObject<UTexture2D>(nullptr,State && State->bCity && !State->Block ?
        ShadyportMaps::Chart(GetWorld()).Texture : TEXT("/Game/Shadyport/Art/Barro/HUD/CartaBruma.CartaBruma"));
    BrumaIcons=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Shadyport/Art/Barro/HUD/BrumaIcons.BrumaIcons"));
}

struct FShadyportSocialCanvas
{
    const ShadyportHUDCanvas::FBruma& B;
    APlayerController& PC;
    const AShadyportGameState& GS;
    float W,H;
};

void UShadyportGuild::DrawSocial(const FShadyportSocialCanvas& View)
{
    using namespace ShadyportHUDCanvas;
    const auto& B=View.B;
    auto& PC=View.PC;
    const float X=View.W-335,Y=View.H*.5f-150;
    if (AlertUntil>FPlatformTime::Seconds() && !Notice.IsEmpty())
    {
        B.Panel(View.W*.5f-235,96,470,40,Night.CopyWithNewOpacity(.95f),9);
        B.Say(Notice,View.W*.5f,116,18,Paper,440,1);
    }
    if (!Registered() || !ShadyportKeys::Down(&PC,EShadyportAction::Scores)) return;
    struct FRow { FString Id,Name; int32 Kind; };
    TArray<FRow> Rows;
    for (const auto& I:State.Incoming) Rows.Add({I.Id,I.Name,1});
    for (const auto& I:State.Invites) Rows.Add({I.Squad,I.From,2});
    for (const APlayerState* Entry:View.GS.PlayerArray)
        if (const auto* Other=Cast<AShadyportPlayerState>(Entry); Other && !Other->IsABot() &&
            !Other->SocialPlayerId.IsEmpty() && Other->SocialPlayerId!=PlayerId)
            Rows.Add({Other->SocialPlayerId,Other->SocialName,0});
    if (Rows.IsEmpty()) return;
    int32 Index=Rows.IndexOfByPredicate([this](const FRow& Row){return Row.Id==Selected;});
    const bool Lost=Index<0 && !Selected.IsEmpty();
    if (Index<0) Index=0;
    if (PC.WasInputKeyJustPressed(EKeys::Down)) Index=(Index+1)%Rows.Num();
    if (PC.WasInputKeyJustPressed(EKeys::Up)) Index=(Index+Rows.Num()-1)%Rows.Num();
    const auto Row=Rows[Index];
    Selected=Row.Id;
    B.Panel(X,Y,312,300,Night.CopyWithNewOpacity(.97f),12);
    B.Say(TEXT("Players and invitations"),X+18,Y+26,20,Sand,276);
    const int32 Start=FMath::Clamp(Index-3,0,FMath::Max(0,Rows.Num()-6));
    for (int32 J=Start;J<FMath::Min(Start+6,Rows.Num());++J)
    {
        const float Top=Y+48+(J-Start)*29;
        if (J==Index) B.Panel(X+10,Top,292,28,Sand.CopyWithNewOpacity(.2f),5);
        B.Say(Rows[J].Name,X+18,Top+14,17,Paper,190);
        if (Rows[J].Kind) B.Say(Rows[J].Kind==1 ? TEXT("Guild") : TEXT("Squad"),X+290,Top+14,15,Mint,86,2);
    }
    const bool Blocked=State.Blocked.ContainsByPredicate([&](const auto& R){return R.Player==Row.Id;});
    const bool CanInvite=State.bGuild && State.Role>0 && !Blocked;
    const bool SquadMate=State.bSquad && State.SquadLeader==PlayerId && State.Find(Row.Id)!=nullptr;
    B.Say(Row.Kind ? TEXT("Enter  Accept     Del  Decline") : Blocked ? TEXT("Del  Unblock") :
        CanInvite ? TEXT("Enter  Invite to guild     Del  Block") : TEXT("Del  Block"),X+18,Y+247,16,Paper,280);
    if (!Row.Kind && SquadMate) B.Say(TEXT("Right  Invite to squad"),X+18,Y+276,16,Mint,280);
    if (Lost || bBusy) return;
    const bool Yes=PC.WasInputKeyJustPressed(EKeys::Enter);
    const bool No=PC.WasInputKeyJustPressed(EKeys::Delete);
    if (!Row.Kind && SquadMate && PC.WasInputKeyJustPressed(EKeys::Right)) Invite(Row.Id);
    else if (Yes || No)
    {
        if (Row.Kind==1) ReplyGuild(Row.Id,Yes);
        else if (Row.Kind==2) { if (Yes) Accept(Row.Id); else Decline(Row.Id); }
        else if (No) Block(Row.Id,!Blocked);
        else if (CanInvite) InviteGuild(Row.Id);
    }
}

void AShadyportHUD::DrawHUD()
{
    Super::DrawHUD();
    UWorld* World=GetWorld();
    auto* PC=GetOwningPlayerController();
    auto* P=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
    const auto* GS=World ? World->GetGameState<AShadyportGameState>() : nullptr;
    if (!Canvas || !P || !GS || Canvas->SizeX<=0 || Canvas->SizeY<=0) return;
    auto* Menu=Cast<AShadyportPlayerController>(PC);
    const bool bMenu=Menu && Menu->SettingsOpen();

    using namespace ShadyportHUDCanvas;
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
        ShadyportStore::Show(*Menu);
        DrawDamageFeedback(*Canvas,Scale,Now-P->HurtAt);
        return;
    }
    if (Menu && Menu->Admin && Menu->Admin->bOpen)
    {
        ShadyportStore::Show(*Menu);
        return;
    }
    if (Menu && Menu->bCashNear && !bMenu)
    {
        const FString Pattern=ShadyportText::Show(TEXT("Table {0}   |   Backpack {1}   |   E Pick up cash"));
        Board.Label(FString::Format(*Pattern,{Menu->CashBalance,Menu->PocketCash()}),CX,Height-168,17,Ivory,590,true);
        Board.Label(TEXT("T  Refill table"),CX,Height-144,15,Ivory,360,true);
    }
    if (auto* Home=World->GetAuthGameMode<AShadyportHomeMode>())
    {
        if (Menu && !bMenu) Home->Bunker.Draw(*this,*Canvas,*Menu);
        return;
    }
    const int32 Time=GS->Elapsed();
    // Keep pause controls accessible above the occlusion layer.
    // A flash hides the HUD. Smoke around the camera, which aiming pulls in, only hides the world behind it.
    bool bFlashed=false,bInSmoke=false;
    if (!P->Out() && Now<P->BlindUntil)
    {
        const float A=FMath::Clamp(float((P->BlindUntil-Now)/.6),0.f,1.f);
        DrawRect(FLinearColor::White.CopyWithNewOpacity(A),0,0,W,H);
        bFlashed=true;
    }
    else if (!P->Out() && PC->PlayerCameraManager)
    {
        const FVector Eye=PC->PlayerCameraManager->GetCameraLocation();
        if (Caldeira::Obscured(World,Eye,Eye))
        {
            const float Fog=.38f+.03f*FMath::Sin(float(Now)*2.1f);
            DrawRect(FLinearColor(Fog,Fog+.06f,Fog+.1f),0,0,W,H);
            bInSmoke=true;
        }
    }
    if (!bFlashed && !bMenu && !P->Out() && (Now<P->BurnUntil || Now<P->GasUntil))
    {
        const bool Hot=Now<P->BurnUntil;
        const FLinearColor Tint=Caldeira::Color(Hot?Caldeira::Fire:Caldeira::Gas);
        DrawRect(Tint.CopyWithNewOpacity(.13f),0,0,W,H);
        FTambor{{Board}}.Band(CX,Height-151,300,35);
        Board.Label(Hot?TEXT("Burning"):TEXT("Gas"),CX,Height-134,17,Tint,120,true);
    }
    DrawDamageFeedback(*Canvas,Scale,Now-P->HurtAt);
    if (bFlashed && !bMenu && Menu && Menu->FieldOpen())
        ShadyportFieldInventoryUI::Draw(Board,Menu->FieldView(),Width,Height);
    if (bMenu || !Menu) return;
    const FBruma Bruma{{{*this,*Canvas,FMath::Min(W/1600.f,H/900.f)},nullptr,BrumaIcons.Get()}};
    const bool bMap=Menu->MapOpen();
    if (!bFlashed && !bMap && P->ScopeView()) DrawScope(*Canvas,ShadyportPerspective::ScopeBlend(P->Aim));
    // Under the rest of the HUD: friend and enemy dots, and the stamped name under the crosshair.
    if (!bFlashed && !bInSmoke && !bMap) ShadyportNametags::Draw(Bruma,*PC,*P);
    // A flash can outlast the entire feed entry. Only the feed sits above the occlusion layer.
    if (!bMap && !Menu->Trading() && !Menu->FieldOpen()) DrawKillFeed(Bruma,GS->Kills,World->GetTimeSeconds());
    if (bFlashed) return;
    ON_SCOPE_EXIT
    {
        if (!bMap && !Menu->Trading() && !Menu->FieldOpen())
            if (auto* Social=GetGameInstance()->GetSubsystem<UShadyportGuild>())
                Social->DrawSocial({Bruma,*PC,*GS,W/FMath::Min(W/1600.f,H/900.f),H/FMath::Min(W/1600.f,H/900.f)});
    };
    const bool bOwn=P->HasCase(),bDriving=P->Ride!=nullptr;
    const bool bTransport=bDriving && GS->Cargo==P->Ride;

    // One bar for every timed action on foot or in a seat: supplies, plates, the repair kit, gear and the bag.
    const bool bUsing=!P->Downed() && P->Consuming && P->ConsumeEnd>P->ConsumeStart;
    const bool bTaking=!P->Downed() && !bUsing && P->UseStart>0;
    const auto Offer=[&](const FString& What)
    {
        if (bUsing || bTaking) return;
        FTambor{{Board}}.Band(CX,CY+46,400,36);
        Board.Label(What,CX,CY+64,17,Ivory,230,true);
    };
    const auto DrawNotice=[&](float Top)
    {
        if (GetNetMode()!=NM_Standalone) return;
        auto* Link=World->GetGameInstance()->GetSubsystem<UShadyportConnection>();
        if (!Link || Link->Notice.IsEmpty()) return;
        if (ShadyportKeys::Pressed(PC,EShadyportAction::Trial4))
        {
            Link->Notice.Reset();
            return;
        }
        FTambor{{Board}}.Band(CX,Top,900,65,.86f);
        Board.Text(Link->Notice,CX,Top+7,Coral,1.17f,565,true);
        Board.Text(TEXT("Quit the game and reconnect with Join."),CX,Top+37,Ivory,.94f,565,true);
    };
    DrawNotice(100);
    if (P->Out() && !bMap)
    {
        FTambor{{Board}}.Band(CX,CY+60,560,86,.82f);
        Board.Title(TEXT("Down"),CX-60,CY+84,30,Coral,120);
        Board.Text(FString::Printf(TEXT("Back in %d s"),FMath::Max(0,FMath::CeilToInt(float(P->ReturnAt-Now)))),
            CX,CY+108,Ivory,1.06f,260,true);
        return;
    }
    if (bDriving && !bMap) DrawHoldRing(*Canvas,P->CarHoldFraction());
    if (!bMap)
    {
        const FString UseKey=ShadyportKeys::Name(EShadyportAction::Use);
        const auto Progress=[&](float Top,const FString& Label,double Start,double End,FLinearColor Tint)
        {
            const float Fraction=End>Start ? FMath::Clamp(float((Now-Start)/(End-Start)),0.f,1.f) : 0.f;
            FTambor{{Board}}.Band(CX,Top,420,58,.82f);
            Board.Label(Label,CX,Top+18,17,Ivory,380,true);
            Board.Bar(CX-170,Top+36,340,6,Fraction,Tint);
        };
        if (P->Downed())
        {
            // Knock health, then how to get up.
            const bool bInjecting=P->Consuming==ShadyportTrade::Seringa;
            FTambor{{Board}}.Band(CX,CY+60,560,96,.82f);
            Board.Title(TEXT("Knocked"),CX,CY+82,30,Coral,240,true);
            Board.Bar(CX-200,CY+104,400,8,FMath::Clamp(P->DownHP*.01f,0.f,1.f),Coral);
            Board.Text(P->Rescuer ? TEXT("A squad mate is reviving you") : bInjecting ? TEXT("Keep clear of fire until the syringe is in") :
                P->CarriesSyringe() ? *FString::Printf(TEXT("Hold %s to use the syringe"),*UseKey) : TEXT("Crawl to cover and wait for your squad"),
                CX,CY+116,Ivory,.94f,520,true);
            if (P->Rescuer) Progress(CY+170,TEXT("Being revived"),P->RescueStart,P->RescueEnd,Ivory);
            else if (bInjecting) Progress(CY+170,TEXT("Injecting"),P->ConsumeStart,P->ConsumeEnd,Ivory);
            else if (P->UseStart) Progress(CY+170,TEXT("Release to cancel"),P->UseStart,P->UseStart+ShadyportDown::GiveUpSeconds,Coral);
            else
            {
                Board.Label(TEXT("Hold Space to give up"),CX,CY+180,17,Ivory,380,true);
                if (!P->Consuming && P->ConsumeStart==0 && P->ConsumeEnd>Now && P->CarriesSyringe())
                    Board.Bar(CX-170,CY+206,340,6,FMath::Clamp(float((P->ConsumeEnd-Now)/ShadyportDown::SyringeSeconds),0.f,1.f),Ivory);
            }
        }
        else if (const auto* Down=P->Patient.Get())
        {
            Progress(CY+60,FString::Printf(TEXT("Reviving %s"),Down->GetPlayerState() ? *Down->GetPlayerState()->GetPlayerName() : TEXT("squad mate")),
                Down->RescueStart,Down->RescueEnd,Ivory);
        }
        else if (bUsing)
        {
            if (!Menu->FieldOpen() && !Menu->Trading())
            {
                const int32 Id=P->Consuming;
                const float Top=CY+60,Left=CX-122,Long=292;
                const double Remaining=FMath::Max(0.,P->ConsumeEnd-Now);
                const FTambor Strip{{Board}};
                Strip.Band(CX,Top,620,58,.82f);
                Strip.Panel(CX-172,Top+8,42,42,Steel,3);
                if (UTexture2D* Icon=SupplyIcon(Id))
                    DrawTexture(Icon,(CX-169)*Scale,(Top+11)*Scale,36*Scale,36*Scale,0,0,1,1,FLinearColor::White,BLEND_Translucent);
                Strip.Say(ShadyportTrade::ItemName(Id),Left,Top+20,17,Ivory,Long-58);
                Strip.Say(FString::Printf(TEXT("%.1f s"),Remaining),Left+Long,Top+20,17,Ivory,54,2);
                // Cyan is left to the armour, gold is the focus.
                Board.Bar(Left,Top+36,Long,6,float((Now-P->ConsumeStart)/(P->ConsumeEnd-P->ConsumeStart)),
                    Id==ShadyportTrade::Plate ? Shield : Sand);
            }
        }
        // The server waits two seconds at the vault and one at a boot (AShadyportGameMode::Interact).
        else if (bTaking) Progress(CY+60,TEXT("Taking the bag"),P->UseStart,P->UseStart+(GS->bLocked ? 2. : 1.),Sand);
        else if (P->OnFootNow() && P->SquadId())
        {
            // Match the server's nearest eligible squad mate.
            const AShadyportCharacter* Nearest=nullptr;
            double Reach=ShadyportDown::ReviveReach;
            for (TActorIterator<AShadyportCharacter> It(GetWorld());It;++It)
            {
                if (!P->SquadMate(**It) || !It->Downed() || It->Rescuer || It->Consuming==ShadyportTrade::Seringa) continue;
                const double Distance=FVector::Dist(It->GetActorLocation(),P->GetActorLocation());
                if (Distance<=Reach) { Nearest=*It; Reach=Distance; }
            }
            if (Nearest)
            {
                FTambor{{Board}}.Band(CX,CY+46,400,36);
                Board.Label(FString::Printf(TEXT("Hold %s to revive"),*UseKey),CX,CY+64,17,Ivory,360,true);
                if (Nearest->RescueEnd>Now)
                    Board.Bar(CX-170,CY+96,340,6,FMath::Clamp(float((Nearest->RescueEnd-Now)/ShadyportDown::ReviveSeconds),0.f,1.f),Ivory);
            }
        }
        if (const auto* Mine=P->GetPlayerState<AShadyportPlayerState>(); Mine && Mine->SquadInviteFrom && !P->Downed())
            for (const APlayerState* Other : GetWorld()->GetGameState()->PlayerArray)
                if (Other && Other->GetPlayerId()==Mine->SquadInviteFrom)
                {
                    Board.Label(FString::Printf(TEXT("%s invites you to their squad   /   Face them and press %s"),*Other->GetPlayerName(),*UseKey),
                        CX,Height-210,16,Ivory,620,true);
                    break;
                }
    }

    if (Caldeira::IsActive(P->Utility-1) && !bDriving && !bOwn && !bMap && !Menu->FieldOpen())
    {
        const int32 Slot=P->Utility-1;
        const float T=Height-193;
        const double Wait=P->UtilityReady.IsValidIndex(Slot)?P->UtilityReady[Slot]-Now:0;
        FTambor{{Board}}.Band(CX,T,640,46,.8f);
        Board.Label(Caldeira::Label(Slot),CX-181,T+23,20,Caldeira::Color(Slot),224);
        Board.Label(Wait>0 ? FString::Printf(TEXT("%.1f s"),Wait):FString(TEXT("Ready")),CX+137,T+24,15,Ivory,88,true);
    }
    const auto* LocalProfile=P->GetPlayerState<AShadyportPlayerState>();
    if (!bMap && !Menu->FieldOpen() && !bOwn && !bDriving && !FShadyportBlockShop::EmptyHands(*P) &&
        !(GS->bCity && LocalProfile && LocalProfile->Profile==ShadyportCity::Civil))
    {
        DrawCrosshair(*Canvas,*PC,*P,P->CrosshairSpread(),P->ShotAge());
        if (!P->Utility && !P->HasCase())
        {
            FVector Lens;
            FRotator Look;
            PC->GetPlayerViewPoint(Lens,Look);
            const FVector Eye=P->ShotOrigin();
            const FVector End=Lens+Look.Vector()*20000.;
            FCollisionQueryParams Query(SCENE_QUERY_STAT(ShadyportCoverHUD),false,P);
            FHitResult Cover;
            uint8 Kind=0;
            uint64 Address=0;
            ShadyportShoulderCover::FPath Path;
            const bool Forward=ShadyportShoulderCover::ResolveView(*GetWorld(),*P,Eye,Lens,
                FRotationMatrix(Look).GetUnitAxis(EAxis::Y),End,Query,Cover,Kind,Address,Path);
            const bool Blocked=Forward && Cover.bBlockingHit && Kind!=ShadyportContact::Glass &&
                !Cast<AShadyportCharacter>(Cover.GetActor()) &&
                FVector::Distance(Path.Origin,Cover.ImpactPoint)+.1<FVector::Distance(Path.Origin,Path.Goal);
            if (Blocked || P->bTucked || !Forward)
            {
                const float R=FMath::Max(4.f,Canvas->SizeY/135.f);
                const FVector Screen=Canvas->Project(Blocked ? FVector(Cover.ImpactPoint) : Path.Goal);
                float BlockX=Screen.X,BlockY=Screen.Y;
                const float CentreOfSightX=Canvas->SizeX*.5f,CentreOfSightY=Canvas->SizeY*.5f;
                const bool SideWall=Blocked && FMath::Abs(Cover.ImpactNormal.Z)<=.35 && Screen.Z>0 &&
                    BlockX>=R && BlockX<=Canvas->SizeX-R;
                if (SideWall)
                {
                    BlockY=CentreOfSightY;
                    if (FMath::Abs(BlockX-CentreOfSightX)<2.5f*R)
                        BlockX=CentreOfSightX+(BlockX<CentreOfSightX ? -2.5f : 2.5f)*R;
                }
                // Keep the selected sight readable when the barrel is tucked at a wall.
                if (!SideWall && (Screen.Z<=0 || BlockX<R || BlockY<R || BlockX>Canvas->SizeX-R || BlockY>Canvas->SizeY-R ||
                    FMath::Square(BlockX-CentreOfSightX)+FMath::Square(BlockY-CentreOfSightY)<FMath::Square(2.5f*R)))
                {
                    BlockX=CentreOfSightX;
                    BlockY=CentreOfSightY+3.f*R;
                }
                const auto Cross=[&](FLinearColor Color,float Width)
                {
                    DrawLine(BlockX-R,BlockY-R,BlockX+R,BlockY+R,Color,Width);
                    DrawLine(BlockX-R,BlockY+R,BlockX+R,BlockY-R,Color,Width);
                };
                const float Stroke=FMath::Max(2.f,R*.34f);
                Cross(FLinearColor(0.012f,.004f,.003f,.85f),Stroke+2.f);
                Cross(FLinearColor(1.f,.045f,.025f),Stroke);
            }
        }
        if (P->MarkerSeconds>0)
        {
            const float Duration=P->bLastCleared ? .25f : .14f;
            const float Life=FMath::Clamp(P->MarkerSeconds/Duration,0.f,1.f);
            // Minimalist X hitmarker around the crosshair: compact, clean diagonals only.
            const float Gap=(2.6f+1.4f*Life*Life)*Scale;
            const float End=Gap+2.1f*Scale;
            const float Stroke=1.3f*Scale;
            const float Outline=Stroke+1.2f*Scale;
            const FLinearColor MarkerColor=P->Feedback.Marker(P->bLastCleared,P->bHeadMarker,ReticleLight);
            const FLinearColor Signal=MarkerColor.CopyWithNewOpacity(FMath::Min(1.f,Life*3.5f));
            const FLinearColor Shadow=ReticleShadow.CopyWithNewOpacity(Signal.A*.82f);
            for (int32 DX : {-1,1})
            for (int32 DY : {-1,1})
            {
                DrawLine(X+DX*Gap,Y+DY*Gap,X+DX*End,Y+DY*End,Shadow,Outline);
                DrawLine(X+DX*Gap,Y+DY*Gap,X+DX*End,Y+DY*End,Signal,Stroke);
            }
        }
    }

    if (!bMap && !Menu->FieldOpen())
    {
        const float Unit=FMath::Min(W/960.f,H/540.f);
        P->Feedback.Badge(Now,[&](UTexture2D* Sheet,int32 Frame)
        {
            DrawTexture(Sheet,X-66*Unit,Y+36*Unit,132*Unit,132*Unit,
                (Frame%8)*.125f,(Frame/8)*.125f,.125f,.125f,
                FLinearColor::White);
        });
        static TStrongObjectPtr<UTexture2D> PlateSheet(LoadObject<UTexture2D>(
            nullptr,TEXT("/Game/Shadyport/Art/Barro/HUD/EscudoPerfuracao.EscudoPerfuracao")));
        // Follow the breaking hit's trajectory on its own clock, even during a burst.
        const float BreakAge=float(Now-P->Feedback.ArmorBreakAt);
        constexpr float BreakDuration=.820f;
        if (PlateSheet.IsValid() && P->Feedback.ArmorBreakAt>=0. && BreakAge>=0.f && BreakAge<BreakDuration)
        {
            const int32 Cell=FMath::Min(49,FMath::FloorToInt(60.f*BreakAge));
            const float Right=-69.f-14.f*FMath::Min(1.f,BreakAge/.39f);
            const float Top=-20.f-47.f*(1.f-FMath::Exp(-5.f*BreakAge));
            const float Size=100.f*Unit;
            const float CenterX=X+(Right+29.f)*Unit;
            // The animated atlas already contains the fade.
            const float Opacity=1.f;
            DrawTexture(PlateSheet.Get(),CenterX-Size*.5f,Y+Top*Unit-Size*.5f,Size,Size,
                (Cell%8)*.125f,(Cell/8)*.125f,.125f,.125f,FLinearColor(1,1,1,Opacity));
        }
        P->Feedback.Draw(Now,[&](bool BlueDigit,int32 Tile,float DX,float DY,float Side,float Alpha)
        {
            if (Tile==FShadyportHitFeedback::Separator)
            {
                const float PX=X+DX*Unit, PY=Y+DY*Unit, Radius=Side*Unit*.077f;
                for (int32 Pass=0;Pass<2;++Pass)
                {
                    const FLinearColor PlusColor=Pass ? FLinearColor(1,1,1,Alpha) : FLinearColor(0,0,0,Alpha);
                    const float Width=Radius*(Pass ? .47f : .89f);
                    DrawLine(PX-Radius,PY,PX+Radius,PY,PlusColor,Width);
                    DrawLine(PX,PY-Radius,PX,PY+Radius,PlusColor,Width);
                }
                return;
            }
            UTexture2D* Sheet=BrumaPoints.Get();
            if (!Sheet) return;
            const FLinearColor Tint=BlueDigit ? FLinearColor(.018f,.64f,1.f,Alpha) : FLinearColor(1,1,1,Alpha);
            DrawTexture(Sheet,X+(DX-Side*.5f)*Unit,Y+(DY-Side*.5f)*Unit,Side*Unit,Side*Unit,
                (Tile%8)*.125f,(Tile/8)*.125f,.125f,.125f,Tint);
#if !UE_BUILD_SHIPPING
            if (FShadyportDamageNet::Enabled()) FShadyportDamageNet::ObserveTile(BlueDigit,Tile,P->Feedback.HitAt);
#endif
        });
    }
    if (GS->Block && GS->Block->Shop.bLab)
    {
        const FObjective Target{P->GetActorLocation(),TEXT("ADMIN"),TEXT("Rivermouth Yard"),TEXT("Free practice"),EBrumaIcon::None};
        if (!bMap)
        {
            DrawBruma(Bruma,nullptr,*P,*Menu,*GS,Target);
            if (Menu->FieldReady()) ShadyportFieldInventoryUI::Draw(Board,Menu->FieldView(),Width,Height);
            if (Menu->FieldOpen()) return;
            if (Menu->FieldNearbyBoot(*P)) Offer(TEXT("Open trunk"));
        }
        GS->Block->Draw(Board,*Menu,*P,*GS,Width,Height);
        return;
    }
    if (GS->Block)
    {
        if (const auto* User=Cast<AShadyportPlayerController>(PC)) GS->Block->Draw(Board,*User,*P,*GS,Width,Height);
        return;
    }
    if (GS->bCity)
    {
        using namespace ShadyportCity;
        const auto* User=Cast<AShadyportPlayerController>(PC);
        const auto* PS=P->GetPlayerState<AShadyportPlayerState>();
        if (!User || !PS) return;
        if (User->Trading())
        {
            ShadyportStore::Show(*Menu);
            return;
        }
        const uint8 Job=PS->Profile;
        const FLinearColor Tint=Job==Thief ? Yellow : Job==Police ? Blue : Mint;
        const bool Alert=User->ReportUntil>0;
        FVector Goal=ShadyportMaps::Vault(GetWorld());
        FString Task,Detail;
        EBrumaIcon GoalIcon=EBrumaIcon::None;
        if (Job==Police)
        {
            if (Alert) Goal=User->Report;
            Task=Alert ? TEXT("Investigate the report") : TEXT("Patrol the bank");
            Detail=Alert ? TEXT("Last known position") : TEXT("Arrest suspects up close");
        }
        else if (Job==Civil)
        {
            Goal=User->bParcel ? ShadyportMaps::Depot(GetWorld(),P->GetActorLocation()) : ShadyportMaps::Dispatch(GetWorld());
            Task=User->bParcel ? TEXT("Deliver the package") : TEXT("Pick up a package");
            Detail=User->bParcel ? TEXT("Unloading Dock") : TEXT("Green counter at the bank");
        }
        else if (bOwn || bTransport)
        {
            Goal=ShadyportPort::Destination(GetWorld(),P->GetActorLocation());
            GoalIcon=EBrumaIcon::Luggage;
            Task=bTransport ? TEXT("Park at the dock") : TEXT("Deliver to the dock");
            Detail=bTransport ? TEXT("Take the bag and continue on foot") : TEXT("Unloading Dock");
        }
        else if (User->Goods().Value()+User->FieldLootValue()>0 && !User->bCard)
        {
            Goal=ShadyportPort::Destination(GetWorld(),P->GetActorLocation());
            GoalIcon=EBrumaIcon::Luggage;
            Task=TEXT("Sell the loot at the dock");
            Detail=TEXT("Loading Dock");
        }
        else
        {
            const auto& Entry=ShadyportMaps::Entries(GetWorld()).NearestLoot(P->GetActorLocation());
            Goal=Entry.Loot();
            Task=ShadyportMaps::Explore(GetWorld());
            Detail=Entry.Name;
        }
        const FVector Delta=Goal-P->GetActorLocation();
        const FObjective Target{Goal,ShadyportType::Upper(ShadyportCity::Name(Job)),Task,Detail,GoalIcon};
        if (bMap) { DrawChart(Bruma,Chart.Get(),*P,*Menu,*GS,Target,FTeamOverlay(*P,*GS),false); return; }
        DrawBruma(Bruma,Chart.Get(),*P,*Menu,*GS,Target);
        if (!User->FieldOpen()) ShadyportTrade::Draw(Board,*User,P,Width,Height);
        if (User->FieldReady())
        {
            ShadyportFieldInventoryUI::Draw(Board,User->FieldView(),Width,Height);
            if (User->FieldOpen()) return;
            if (const auto* Cache=AShadyportFieldCache::Nearby(*P))
            {
                if (Cache->FurnitureIndex==INDEX_NONE)
                    Offer(FString::Printf(TEXT("Open %s"),AShadyportFieldCache::Label(
                        static_cast<AShadyportFieldCache::EKind>(Cache->Kind))));
                else if (ShadyportRoles::CanRob(*P))
                {
                    const auto Spec=BahiaHeists::ContainerAt(Cache->HeistSite,Cache->FurnitureIndex);
                    const FString Label=ShadyportText::Show(Cache->Title);
                    if (Cache->FurnitureState) Offer(FString::Printf(TEXT("Open %s"),*Label));
                    else if (Cache->OpeningUntil>0)
                        Offer(FString::Printf(TEXT("%s / %d s"),*Label,FMath::Max(0,FMath::CeilToInt32(Cache->OpeningUntil-GS->GetServerWorldTimeSeconds()))));
                    else if (Cache->HeistSite==36 && (Cache->FurnitureIndex==13 || Cache->FurnitureIndex==14 || Cache->FurnitureIndex>=17))
                        Offer(ShadyportKeys::Name(EShadyportAction::Use)+TEXT(" / ")+Label);
                    else Offer(FString::Printf(TEXT("Hold %s / %s / %d s"),
                        *ShadyportKeys::Name(EShadyportAction::Use),*Label,Spec.OpenSeconds));
                }
            }
            else if (User->FieldNearbyBoot(*P))
                Offer(TEXT("Open trunk"));
        }
        if (Job!=Thief)
        {
            for (TActorIterator<AShadyportCharacter> It(World);It;++It)
            {
                const auto* Suspect=It->GetPlayerState<AShadyportPlayerState>();
                if (!Suspect || !Suspect->bWanted || !It->OnFootNow()) continue;
                const double Range=FVector::Dist(It->GetActorLocation(),P->GetActorLocation());
                if (Range>2500 || !PC->LineOfSightTo(*It,P->GetPawnViewLocation()) || !Caldeira::CanSee(*P,It->GetActorLocation())) continue;
                FVector2D Pixel;
                if (!PC->ProjectWorldLocationToScreen(It->GetActorLocation()+FVector(0,0,124),Pixel)) continue;
                const float PX=Pixel.X/Scale,PY=Pixel.Y/Scale;
                FTambor{{Board}}.Band(PX,PY-15,190,30,.8f);
                Board.Label(Job==Civil ? TEXT("Report") : Range<=210 ? TEXT("Arrest") : TEXT("Suspect"),PX,PY,16,Coral,118,true);
            }
        }
        if (Job==Thief && User->Cipher && GS->bLocked && Delta.Size()<=Reach && !bDriving)
        {
            FTambor{{Board}}.Band(CX,CY+64,640,121,.82f);
            Board.Note(TEXT("Decode from right to left"),CX,CY+90,17,Ivory,366,true);
            const TCHAR* Symbols[]={TEXT(""),TEXT("LEFT"),TEXT("UP"),TEXT("RIGHT")};
            for (int32 I=0;I<3;++I)
            {
                const int32 Digit=User->Cipher/(I==0 ? 1 : I==1 ? 10 : 100)%10;
                Board.Panel(CX+53-I*105,CY+114,104,47,I<User->Decoded ? Mint : Night,3);
                Board.Label(Symbols[Digit],CX+105-I*105,CY+138,20,I<User->Decoded ? Ink : Yellow,94,true);
            }
        }
        else if (bOwn && GS->HoldStart>=0)
        {
            FTambor{{Board}}.Band(CX,CY+110,520,64);
            Board.Label(TEXT("Boarding"),CX,CY+133,18,Ivory,270,true);
            Board.Bar(CX-127,CY+153,254,6,float(Time-GS->HoldStart)/ShadyportRules::CaseState::Hold,Sand);
        }
        if (World->GetTimeSeconds()<User->MessageUntil)
        {
            FTambor{{Board}}.Band(CX,Height-150,700,56);
            Board.Note(User->CityMessage,CX,Height-122,17,Ivory,408,true);
        }
        if (User->AdminMode())
        {
            const FTambor Strip{{Board}};
            Strip.Fade(0,Height-118,300,36,.72f,0,true);
            Strip.Round(24,Height-106,27,12);
            Strip.Say(TEXT("ADMIN"),59,Height-100,15,Paper);
            Strip.Key(69+Strip.Wide(TEXT("ADMIN"),15),Height-100,ShadyportKeys::Name(EShadyportAction::Admin),TEXT("Inventory"),14);
        }
        return;
    }
}
