#include "ShadyportFarmStations.h"
#include "ShadyportBunker.h"
#include "ShadyportFarmRules.h"
#include "ShadyportFarmStore.h"
#include "ShadyportAdminMenu.h"
#include "ShadyportBrumaCanvas.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportKeys.h"
#include "ShadyportSfx.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace ShadyportFarm
{
    EPlant PlantStage(const State& Farm,int Index)
    {
        const Pot& P=Farm.Pots[Index];
        if (P.Dry) return EPlant::Dry;
        if (!P.Ready) return EPlant::Empty;
        const Time Left=P.Ready-Farm.Now;
        if (Left<=0) return EPlant::Ready;
        if (Left<=GrowthSeconds(Farm)*2/3) return EPlant::Young;
        return P.Harvests ? EPlant::Harvested : EPlant::Cutting;
    }

    FVector FStations::Hatch() { return FVector(-350,0,0); }

    FVector FStations::Table(int Row) const
    {
        // Long axes run north/south. Leave a full shoulder boom between banks.
        const int Side=Row==0 ? 0 : Row==1 ? -1 : 1;
        const double Step=Look==3 ? 285. : Look==4 ? 320. : 305.;
        const double Shift=Look==2 ? Side*95. : Look==3 ? (Side ? 80. : -80.) :
            Look==4 ? -Side*70. : Look==5 ? (Side ? -90. : 90.) : 0.;
        return FVector(Side*Step,Shift,0);
    }

    FVector FStations::Plant(int Index) const { return Table(Index/4)+FVector(0,60.*(Index%4)-90.,80); }
    FVector FStations::Bench(int Index) const { return FVector((Look==2 || Look==4 ? -1. : 1.)*(Index ? 155. : -155.),550,0); }
    FVector FStations::Guns() const { return FVector(Look==4 ? 320. : Look==2 ? -245. : Look==5 ? 160. : 0.,-550,0); }
    FVector FStations::Shelf() const { return FVector(865,Look==5 ? -205. : 205.,0); }
    FVector FStations::Locker() const { return FVector(865,Look==5 ? 205. : -205.,0); }
    FVector FStations::Panel() const { return FVector(-878,310,0); }

    FFocus FStations::Find(const State& Farm,FVector Position,FVector Direction,bool Inside) const
    {
        if (!Inside)
        {
            if (FVector::Dist2D(Position,Hatch())<=200 && FMath::Abs(Position.Z-Hatch().Z)<185)
                return {EStation::Hatch,0,Hatch()};
            return {};
        }
        Position-=Floor();
        FFocus Result;
        double Best=DBL_MAX;
        auto Offer=[&](EStation Station,int Index,FVector Target,double Reach)
        {
            const FVector Delta=Target-Position;
            const double Distance=Delta.Size2D();
            if (Distance>Reach || FMath::Abs(Delta.Z)>120) return;
            // Keep adjacent pots targetable from the same spot by turning slightly.
            const double Score=Distance-62.*FVector::DotProduct(Direction,Delta.GetSafeNormal2D());
            if (Score<Best)
            {
                Best=Score;
                Result={Station,Index,Floor()+Target};
            }
        };
        Offer(EStation::Stairs,0,Landing()+FVector(-60,0,85),160);
        for (int I=0;I<PotCount(Farm);++I) Offer(EStation::Planter,I,Plant(I)+FVector(0,0,24),155);
        for (int I=0;I<=Farm.Upgrades[4];++I) Offer(EStation::Processing,I,Bench(I)+FVector(0,-37,95),165);
        Offer(EStation::Guns,0,Guns()+FVector(0,37,95),165);
        Offer(EStation::Shelf,0,Shelf()+FVector(-22,0,95),175);
        Offer(EStation::Locker,0,Locker()+FVector(-22,0,95),155);
        Offer(EStation::Panel,0,Panel()+FVector(11,0,95),155);
        return Result;
    }

    static FString Prompt(FFocus Focus,const State& Farm,bool& bAction)
    {
        bAction=true;
        switch (Focus.Station)
        {
        case EStation::Hatch: return TEXT("The Basement");
        case EStation::Stairs: return TEXT("Return to base");
        case EStation::Processing: return TEXT("Processing bench");
        case EStation::Guns: return TEXT("Weapons bench");
        case EStation::Shelf: return TEXT("Storage shelf");
        case EStation::Locker: return TEXT("Attachment locker");
        case EStation::Panel: return TEXT("Basement upgrades");
        case EStation::Planter:
            switch (PlantStage(Farm,Focus.Index))
            {
            case EPlant::Dry: return TEXT("Clear dry plant");
            case EPlant::Empty: return TEXT("Plant coca cutting");
            case EPlant::Ready: return TEXT("Harvest coca leaves");
            default:
                bAction=false;
                const int Seconds=int(Farm.Pots[Focus.Index].Ready-Farm.Now);
                return ShadyportText::Show(TEXT("Ready in"))+FString::Printf(TEXT("  %02d:%02d"),Seconds/60,Seconds%60);
            }
        default: return {};
        }
    }
}

using namespace ShadyportFarm;

bool FShadyportBunker::Contains(FVector Position) const
{
    const FVector P=Position-Layout.Floor();
    return Room.IsValid() && FMath::Abs(P.X)<=900 && FMath::Abs(P.Y)<=600 && P.Z>=0 && P.Z<=350;
}

void FShadyportBunker::Transition(AShadyportPlayerController& PC,float Dt)
{
    Passage=FMath::Max(0.f,Passage-Dt);
    if (Passage>0) return;
    auto* Player=PC.GetCharacter();
    if (Player)
    {
        if (bDescending)
        {
            if (!Room.IsValid()) BuildRoom(*PC.GetWorld());
            Refresh(*PC.GetWorld(),GetStore(LocalWallet()).View());
        }
        const FVector Feet=bDescending ? Layout.Floor()+Layout.Landing() : Layout.Hatch()-FVector(145,0,0);
        const FVector Origin=Feet+FVector(0,0,Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+4);
        const FRotator Rotation(0,bDescending ? 0. : 180.,0);
        Player->GetCharacterMovement()->StopMovementImmediately();
        if ((!bDescending || Room.IsValid()) && Player->TeleportTo(Origin,Rotation))
        {
            PC.SetControlRotation(FRotator(-6,Rotation.Yaw,0));
            if (PC.PlayerCameraManager) PC.PlayerCameraManager->SetGameCameraCutThisFrame();
        }
        else { Notice=TEXT("Passage blocked"); NoticeSeconds=2.f; }
    }
    PC.SetIgnoreMoveInput(false);
    PC.SetIgnoreLookInput(false);
    if (!Player || !Contains(Player->GetActorLocation())) LeaveRoom();
    if (PC.PlayerCameraManager) PC.PlayerCameraManager->StartCameraFade(1,0,.32f,FLinearColor::Black);
}

void FShadyportBunker::Interact(AShadyportPlayerController& PC,Store& Farm,Time Now)
{
    using EPage=FShadyportFarmPanel::EPage;
    const auto& S=Farm.View();
    switch (Focus.Station)
    {
    case EStation::Hatch:
    case EStation::Stairs:
        bDescending=Focus.Station==EStation::Hatch;
        Passage=.24f;
        PC.SetIgnoreMoveInput(true);
        PC.SetIgnoreLookInput(true);
        PC.GetCharacter()->GetCharacterMovement()->StopMovementImmediately();
        if (PC.PlayerCameraManager) PC.PlayerCameraManager->StartCameraFade(0,1,.2f,FLinearColor::Black,false,true);
        ShadyportSfx::Menu(&PC,ShadyportSfx::EMenu::Latch);
        Focus={};
        break;
    case EStation::Planter:
    {
        const auto Stage=PlantStage(S,Focus.Index);
        if (Stage==EPlant::Cutting || Stage==EPlant::Young || Stage==EPlant::Harvested) return;
        const Action Op=Stage==EPlant::Dry ? Action::Clear : Stage==EPlant::Ready ? Action::Harvest : Action::Plant;
        if (Op==Action::Plant && !S.Depot.Cuttings) Notice=TEXT("Bring a coca cutting from Bahia");
        else if (Op==Action::Harvest && S.Leaves>Rules.LeafCapacity-Rules.Crops[0].ManualYield)
            Notice=TEXT("Not enough space for leaves");
        else if (Farm.Execute(Now,{Op,Focus.Index},LocalWallet()))
        {
            Notice=Op==Action::Plant ? TEXT("Cutting planted") : Op==Action::Harvest ? TEXT("Leaves harvested") : TEXT("Pot cleared");
            ShadyportSfx::Menu(&PC,ShadyportSfx::EMenu::Place);
        }
        else Notice=TEXT("Action unavailable");
        NoticeSeconds=1.6f;
        break;
    }
    case EStation::Processing: Panel.Open(PC,EPage::Processing); break;
    case EStation::Guns: Panel.Open(PC,EPage::Weapons); break;
    case EStation::Shelf: Panel.Open(PC,EPage::Shelf); break;
    case EStation::Locker: Panel.Open(PC,EPage::Locker); break;
    case EStation::Panel: Panel.Open(PC,EPage::Upgrades); break;
    default: break;
    }
}

void FShadyportBunker::Tick(AShadyportPlayerController& PC,float Dt)
{
    if (!PC.IsLocalController() || PC.GetNetMode()!=NM_Standalone) return;
    UWorld& World=*PC.GetWorld();
    if (!Entrance.IsValid()) BuildEntrance(World);
    const bool Pressed=bUse;
    bUse=false;
    NoticeSeconds-=Dt;
    if (Passage>0) { Transition(PC,Dt); return; }
    auto* Player=Cast<AShadyportCharacter>(PC.GetPawn());
    auto& Account=LocalWallet();
    auto& Farm=GetStore(Account);
    const Time Now=FDateTime::UtcNow().ToUnixTimestamp();
    const bool Inside=Player && Contains(Player->GetActorLocation());
    if (!Inside && Room.IsValid()) LeaveRoom();
    if (Now!=LastRead && (!bReady || Inside || Pressed))
    {
        LastRead=Now;
        Report Summary{};
        bReady=Farm.Open(Now,Summary);
        if (bReady && !bReported) { Panel.Returned(Summary); bReported=true; }
    }
    const bool Blocked=!Player || !Player->OnFootNow() || PC.SettingsOpen() ||
        PC.FieldOpen() || PC.Trading() || (PC.Admin && PC.Admin->bOpen);
    if (Blocked || (!bReady && !Inside))
    {
        if (Panel.IsOpen()) Panel.Close(PC);
        Focus={};
        return;
    }
    const auto Point=Layout.Find(Farm.View(),Player->GetActorLocation(),PC.GetControlRotation().Vector().GetSafeNormal2D(),Inside);
    if (Panel.IsOpen())
    {
        // A teleport or a failed save also aborts a pending manual hold.
        if (!bReady || Focus.Station!=Point.Station || Focus.Index!=Point.Index) Panel.Close(PC);
        else Panel.Tick(PC,Farm,Account,Now);
    }
    else
    {
        Focus=Point;
        if (Pressed && (bReady || Focus.Station==EStation::Stairs)) Interact(PC,Farm,Now);
    }
    if (Inside)
    {
        if (bReady) Refresh(World,Farm.View());
        for (const auto& Rotor : Rotors)
            if (Rotor.IsValid()) Rotor->AddLocalRotation(FRotator(330.f*Dt,0,0));
    }
}

void FShadyportBunker::Draw(AHUD& HUD,UCanvas& Canvas,AShadyportPlayerController& PC)
{
    if (!Entrance.IsValid() || Passage>0) return;
    const auto& S=GetStore(LocalWallet()).View();
    if (bReady) Panel.Draw(HUD,Canvas,PC,S);
    if (Panel.IsOpen()) return;
    using namespace ShadyportHUDCanvas;
    const float Scale=FMath::Min(Canvas.SizeX/1152.f,Canvas.SizeY/684.f);
    const FBruma Board{{{HUD,Canvas,Scale},nullptr,nullptr}};
    const float X=Canvas.SizeX*.5f/Scale,Y=Canvas.SizeY*.81f/Scale;
    const FString Warning=StoreWarning();
    if (!Warning.IsEmpty() || NoticeSeconds>0)
    {
        Board.Box(X-320,Y-60,640,34,Night.CopyWithNewOpacity(.92f));
        Board.Say(Warning.IsEmpty() ? Notice : Warning,X,Y-43,16,Warning.IsEmpty() ? Paper : Alarm,615,1);
    }
    bool bAction=false;
    const FString Label=Prompt(Focus,S,bAction);
    if (Label.IsEmpty() || (!bReady && Focus.Station!=EStation::Stairs)) return;
    if (Focus.Station==EStation::Planter)
    {
        FVector2D Screen;
        if (PC.ProjectWorldLocationToScreen(Focus.Target+FVector(0,0,3),Screen))
            Board.Ring(Screen.X/Scale,Screen.Y/Scale,7,Sand,2);
    }
    Board.Box(X-161,Y-19,322,38,Night.CopyWithNewOpacity(.92f));
    if (bAction) Board.Say(ShadyportKeys::Name(EShadyportAction::Use),X-132,Y,18,Sand,48,1);
    Board.Say(Label,X+(bAction ? 20.f : 0.f),Y,17,Paper,255,1);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadyportBasementTest,"Shadyport.Farm.Basement",
    EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FShadyportBasementTest::RunTest(const FString& Parameters)
{
    State S{};
    S.Now=10000;
    TestTrue(TEXT("Unused pot"),PlantStage(S,0)==EPlant::Empty);
    for (int Lights : {0,1})
    {
        S.Upgrades[1]=Lights;
        S.Pots[0]={0,S.Now+GrowthSeconds(S),false};
        TestTrue(TEXT("New cutting"),PlantStage(S,0)==EPlant::Cutting);
        S.Pots[0].Harvests=1;
        TestTrue(TEXT("Regrowth"),PlantStage(S,0)==EPlant::Harvested);
        S.Now+=GrowthSeconds(S)/2;
        TestTrue(TEXT("Young plant"),PlantStage(S,0)==EPlant::Young);
        S.Now=S.Pots[0].Ready;
        TestTrue(TEXT("Harvest boundary"),PlantStage(S,0)==EPlant::Ready);
        S.Pots[0]={Rules.Crops[0].HarvestLimit,0,true};
        TestTrue(TEXT("Dry pot is not empty"),PlantStage(S,0)==EPlant::Dry);
    }
    FStations Layout;
    const FVector Forward=FVector::ForwardVector;
    TestTrue(TEXT("Surface hatch"),Layout.Find(S,Layout.Hatch()+FVector(0,0,96),Forward,false).Station==EStation::Hatch);
    TestTrue(TEXT("No interaction across floors"),Layout.Find(S,Layout.Hatch()+FVector(0,0,96),Forward,true).Station==EStation::None);
    for (Layout.Look=1;Layout.Look<=5;++Layout.Look)
    {
        auto At=[&](FVector Point,FVector Facing)
        {
            return Layout.Find(S,Layout.Floor()+Point,Facing,true);
        };
        S.Upgrades[0]=0;
        S.Upgrades[4]=0;
        TestTrue(TEXT("Absent table"),At(Layout.Table(1)+FVector(90,0,96),-Forward).Station==EStation::None);
        TestTrue(TEXT("Absent bench"),At(Layout.Bench(1)+FVector(0,-110,96),Forward).Station==EStation::None);
        S.Upgrades[0]=Rules.UpgradeLevels[0];
        S.Upgrades[4]=1;
        TestTrue(TEXT("Exit on arrival"),At(Layout.Landing()+FVector(0,0,96),Forward).Station==EStation::Stairs);
        for (int I=0;I<PotCount(S);++I)
            for (int Side : {-1,1})
            {
                const FFocus Pick=At(Layout.Plant(I)+FVector(90.*Side,0,16),Forward*(-double(Side)));
                TestTrue(TEXT("Select pot from either aisle"),Pick.Station==EStation::Planter && Pick.Index==I);
            }
        for (int I=0;I<2;++I)
        {
            const FFocus Pick=At(Layout.Bench(I)+FVector(0,-110,96),FVector::RightVector);
            TestTrue(TEXT("Select processing bench"),Pick.Station==EStation::Processing && Pick.Index==I);
        }
        TestTrue(TEXT("Weapons"),At(Layout.Guns()+FVector(0,110,96),-FVector::RightVector).Station==EStation::Guns);
        TestTrue(TEXT("Shelf"),At(Layout.Shelf()+FVector(-100,0,96),Forward).Station==EStation::Shelf);
        TestTrue(TEXT("Locker"),At(Layout.Locker()+FVector(-100,0,96),Forward).Station==EStation::Locker);
        TestTrue(TEXT("Upgrades"),At(Layout.Panel()+FVector(100,0,96),-Forward).Station==EStation::Panel);
    }
    return true;
}
#endif
