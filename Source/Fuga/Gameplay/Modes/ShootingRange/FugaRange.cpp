#include "FugaRange.h"
#include "FugaKeys.h"
#include "FugaAccessories.h"
#include "FugaEstaleiro.h"
#include "FugaPracticeScene.h"
#include "FugaContact.h"
#include "FugaGallery.h"
#include "FugaRangeRig.h"
#include "FugaViewHandling.h"
#include "FugaSfx.h"
#include "FugaWeaponAudio.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/GameViewportClient.h"
#include "Misc/Paths.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "TimerManager.h"

namespace FugaRangeScene
{
    AActor* Group(UWorld* World)
    {
        auto* Owner=World->SpawnActor<AActor>();
        auto* Root=NewObject<USceneComponent>(Owner);
        Owner->SetRootComponent(Root);
        Root->RegisterComponent();
        return Owner;
    }

    UStaticMeshComponent* Shape(AActor* Parent,FVector Centre,FVector Size,const TCHAR* Color,bool Soft)
    {
        auto* Mesh=NewObject<UStaticMeshComponent>(Parent);
        Mesh->SetupAttachment(Parent->GetRootComponent());
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Soft?TEXT("/Game/Fuga/Art/Barro/SM_Bevel"):TEXT("/Engine/BasicShapes/Cube")));
        Mesh->SetRelativeLocation(Centre);
        Mesh->SetRelativeScale3D(Size/100.);
        const auto Path=FString(TEXT("/Game/Fuga/Art/Palette/M_"))+Color;
        Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,*Path));
        Mesh->RegisterComponent();
        return Mesh;
    }

    void Label(AActor* Parent,FVector Pos,float Height,const FString& Title)
    {
        auto* Tag=NewObject<UTextRenderComponent>(Parent);
        Tag->SetupAttachment(Parent->GetRootComponent());
        Tag->SetRelativeLocation(Pos);
        Tag->SetRelativeRotation(FRotator(0,180,0));
        Tag->SetHorizontalAlignment(EHTA_Center);
        Tag->SetWorldSize(Height);
        Tag->SetText(FText::FromString(Title));
        Tag->RegisterComponent();
    }

    UAudioComponent* SoundAt(const UObject* Owner,const TCHAR* Key,float Gain,bool bDistant,FVector Point)
    {
        if (!FugaSfx::CanPlay(Owner->GetWorld())) return nullptr;
        auto* Wave=FugaSfx::Load(Key);
        if (!Wave) return nullptr;
        if (bDistant) return UGameplayStatics::SpawnSoundAtLocation(Owner,Wave,Point,FRotator::ZeroRotator,Gain*.53f);
        return UGameplayStatics::SpawnSound2D(Owner,Wave,Gain);
    }
}

struct FFugaRangeHands
{
    FugaRangeRig::FRig Rig;
};

struct FFugaRangeWorldView
{
    TWeakObjectPtr<AActor> Actor;
    TWeakObjectPtr<UStaticMeshComponent> Tag;
    FugaRangeRig::FRig Rig;
    int32 Design=INDEX_NONE, Pendant=INDEX_NONE, Kit=INDEX_NONE;

    void Hide()
    {
        if (Actor.IsValid()) Actor->SetActorHiddenInGame(true);
    }

    void Pose(UWorld& World,const FFugaRange& R,const FVector& Walk,const FRotator& Look,
        float Reload,float Swap,bool bReduced)
    {
        if (!Actor.IsValid())
        {
            auto* Body=FugaRangeScene::Group(&World);
            Actor=Body;
            auto* Skin=NewObject<USkeletalMeshComponent>(Body);
            Skin->SetupAttachment(Body->GetRootComponent());
            Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Skin->SetSkeletalMesh(R.Hands->Rig.Arms->GetSkeletalMeshAsset());
            Skin->RegisterComponent();
            Skin->SetComponentTickEnabled(false);
            FugaRunnerAppearance::Apply(*Skin,false,false,false,0);
            Rig.Arms=Skin;

            auto* Piece=NewObject<UStaticMeshComponent>(Body);
            Piece->SetupAttachment(Skin,TEXT("HandGrip_R"));
            Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Piece->RegisterComponent();
            Rig.Model=Piece;
            auto* Keyring=NewObject<UStaticMeshComponent>(Body);
            Keyring->SetupAttachment(Piece);
            Keyring->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Keyring->RegisterComponent();
            Tag=Keyring;
        }
        Actor->SetActorHiddenInGame(false);
        Actor->SetActorLocationAndRotation(FVector(Walk.X,Walk.Y,0),FRotator(0,Look.Yaw-90,0));
        Rig.Arms->SetRelativeScale3D(FVector(1,1,1.-.23*R.Duck));
        if (Design!=R.Index)
        {
            Design=R.Index;
            Pendant=Kit=INDEX_NONE;
            Rig.Compact=Design==1;
            Rig.LastPose=INDEX_NONE;
            const auto* ViewModel=R.Hands->Rig.Model.Get();
            Rig.Model->SetStaticMesh(ViewModel->GetStaticMesh());
            Rig.Model->EmptyOverrideMaterials();
            for (int32 Slot=0;Slot<ViewModel->GetNumOverrideMaterials();++Slot)
                Rig.Model->SetMaterial(Slot,ViewModel->GetMaterial(Slot));
            Estaleiro::AttachModel(Rig.Model.Get(),Design);
        }
        if (Pendant!=R.Pendant)
        {
            Pendant=R.Pendant;
            Estaleiro::SetTag(Tag.Get(),Design,Pendant);
        }
        if (Kit!=R.ActiveKit())
        {
            Kit=R.ActiveKit();
            FugaAccessories::Apply(Rig.Model.Get(),Design,uint8(Kit),false,false);
        }
        Rig.Animate(R.Aim,R.Settle*(1-R.Slide),Reload,Swap,bReduced,R.Stride);
        Rig.ReloadView.Update(*Rig.Model.Get(),Design,Reload,false,bReduced);
    }
};

namespace
{
    USoundWave* StudyWave(const FFugaRange& R,const TCHAR* Cue);
    UAudioComponent* RangeCue(AFugaGallery* Player,FFugaRange& R,const TCHAR* Cue,const TCHAR* Reference,
        float Gain,const FVector& Walk,const FRotator& Look,bool bRemote);
}

void AFugaGallery::EnterRange(int32 Choice)
{
    const FString Options=FString::Printf(TEXT("Model=%d%s"),Choice,bReduced?TEXT("?Comfort"):TEXT(""));
    UGameplayStatics::OpenLevel(this,TEXT("/Game/Fuga/Maps/Treino"),true,Options);
}

void AFugaGallery::SetupRange()
{
    using namespace FugaRangeScene;
    FugaSfx::ApplyStoredMaster(GetWorld());
    MareSheet=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Fuga/Art/Barro/HUD/Mare12.Mare12"));
    BrumaPoints=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Fuga/Art/Barro/HUD/BrumaPoints.BrumaPoints"));
    Range=MakeShared<FFugaRange>();
    Range->Feedback.Prepare();
    auto& R=*Range;
    R.PerspectiveOptions.Load();
    R.Perspective.Restore(R.PerspectiveOptions.WantsFirstPerson(false));
    R.AccessorySet=FugaAccessories::Load();
    for (int32 I=0;I<Items.Num();++I) if (Items[I].Group==1)
    {
        if (Items[I].Path.StartsWith(TEXT("/Game/Fuga/Facetas/"))) R.FacetItems.Add(I);
        else R.Models.Add(I);
    }
    for (TActorIterator<ADirectionalLight> It(GetWorld());It;++It)
        if (auto* L=It->FindComponentByClass<UDirectionalLightComponent>())
            L->SetForwardShadingPriority(L->IsUsedAsAtmosphereSunLight()?1:0);
    auto* Hall=Group(GetWorld());
    FugaContact::Prepare(GetWorld());
    auto Add=[Hall](FVector Centre,FVector Size,const TCHAR* Color)
    {
        auto* PanelMesh=Shape(Hall,Centre,Size,Color);
        PanelMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
        PanelMesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        PanelMesh->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
        PanelMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    };
    // A separate light-filled warehouse, with painted lanes and a suspended scoreboard.
    Add({780,0,-13},{2800,2700,26},TEXT("floor"));
    Add({1790,0,510},{56,2640,1040},TEXT("slate"));
    Add({1740,0,348},{56,2620,525},TEXT("glass"));
    Add({1710,0,111},{22,2600,205},TEXT("road"));
    Add({1692,0,222},{20,2600,10},TEXT("mint"));
    Add({1700,0,630},{25,2600,12},TEXT("light"));
    Label(Hall,{1668,0,458},98,TEXT("D O C A    /    0 7"));
    for(double Side:{-1.,1.})
    {
        Add({740,Side*1270,443},{2750,52,890},TEXT("slate"));
        Add({740,Side*1230,242},{2750,30,398},TEXT("blue"));
        Add({740,Side*1208,118},{2750,10,14},TEXT("foam"));
        for(int32 I=-1;I<6;++I)
        {
            Add({I*310.,Side*1190,435},{32,52,870},TEXT("road"));
            Add({I*310.-18,Side*1188,480},{6,20,600},TEXT("cyan"));
        }
        // Matching finish samples from the Baía garages, clear of the five scoring lanes.
        const TCHAR* Samples[]={TEXT("paving"),TEXT("steel"),TEXT("pane"),TEXT("timber")};
        for (int32 I=0;I<UE_ARRAY_COUNT(Samples);++I)
        {
            const double X=590.+I*226.;
            Add({X,Side*954,126},{216,24,252},TEXT("slate"));
            Add({X,Side*937,144},{200,12,190},Samples[I]);
            Add({X,Side*937,28},{200,12,6},Side<0 ? TEXT("mint") : TEXT("coral"));
        }
        Add({520,Side*737,2},{2220,16,2},TEXT("foam"));
        Add({400,Side*744,22},{1900,45,40},TEXT("slate"));
        Add({400,Side*744,46},{1900,45,6},TEXT("mint"));
        Add({-20,Side*540,95},{680,62,190},TEXT("road"));
        Add({-20,Side*540,194},{680,66,8},TEXT("ochre"));
        // Repeat the four warehouse finishes on the reachable side of the barriers.
        for (int32 I=0;I<4;++I)
            Add({-164.+I*122.,Side*506,120},{112,6,137},Samples[I]);
    }
    for(int32 I=0;I<5;++I)
    {
        const double X=400.+I*300;
        Add({X,0,801},{35,2500,62},TEXT("road"));
        Add({X,0,762},{23,1850,12},TEXT("light"));
        Add({X,0,2},{8,1460,2},TEXT("paving"));
    }
    for(int32 I=0;I<FFugaRange::TileCount;++I)
    {
        const double Y=(I-2)*324.;
        const bool Accent=I%2==0;
        Add({1050,Y,1.5},{1450,4,2},TEXT("paving"));
        Add({1560,Y,162},{60,220,324},TEXT("slate"));
        Add({1524,Y,300},{16,205,12},Accent?TEXT("mint"):TEXT("coral"));
        Label(Hall,{1520,Y,341},55,FString::Printf(TEXT("0%d"),I+1));
        Add({1080,Y,35},{155,182,70},TEXT("slate"));
        Add({1080,Y,72},{156,184,6},TEXT("steel"));
        Add({994,Y,44},{18,114,10},Accent?TEXT("mint"):TEXT("coral"));
        auto* Tile=Group(GetWorld());
        R.Tiles[I]=Tile;
        Shape(Tile,{9,0,-100},{10,13,210},TEXT("rubber"));
        Shape(Tile,{0,0,0},{22,147,147},TEXT("rubber"),true);
        Shape(Tile,{-10,0,0},{10,134,134},TEXT("foam"),true);
        Shape(Tile,{-16,0,0},{6,116,116},Accent?TEXT("sea"):TEXT("brick"),true);
        Shape(Tile,{-20,0,0},{5,72,72},TEXT("foam"),true)->SetRelativeRotation(FRotator(0,0,45));
        Shape(Tile,{-24,0,0},{5,49,49},Accent?TEXT("mint"):TEXT("coral"),true)->SetRelativeRotation(FRotator(0,0,45));
        Shape(Tile,{-27,0,0},{4,17,17},TEXT("slate"),true);
    }
    // A two-colour training prop. Only the painted volumes answer the Visibility trace.
    auto* Figure=Group(GetWorld());
    R.Dummy=Figure;
    Figure->SetActorLocation({490,0,0});
    auto ZonePart=[Figure](FVector Centre,FVector Size,const TCHAR* Color,bool Head=false)
    {
        Shape(Figure,Centre,Size,Color,true);
        // The bevelled art has no simple collision. Use an invisible query box.
        auto* Part=Shape(Figure,Centre,Size,Color,false);
        Part->SetHiddenInGame(true);
        Part->SetCollisionResponseToAllChannels(ECR_Ignore);
        Part->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        if (Head) Part->ComponentTags.Add(TEXT("Crown"));
    };
    ZonePart({0,0,176},{30,35,38},TEXT("ochre"),true);
    ZonePart({-15,0,178},{4,32,12},TEXT("rubber"),true);
    ZonePart({-17,0,178},{2,23,3},TEXT("light"),true);
    ZonePart({0,0,152},{15,17,11},TEXT("steel"));
    ZonePart({0,0,118},{32,54,63},TEXT("sea"));
    ZonePart({-16,0,125},{5,44,32},TEXT("mint"));
    ZonePart({-19,0,125},{3,21,21},TEXT("foam"));
    ZonePart({-21,0,125},{2,11,11},TEXT("sea"));
    ZonePart({0,0,86},{27,48,13},TEXT("rubber"));
    for (double Side:{-1.,1.})
    {
        ZonePart({0,Side*35,128},{23,15,37},TEXT("slate"));
        ZonePart({0,Side*35,96},{19,14,24},TEXT("steel"));
        ZonePart({0,Side*14,43},{22,21,75},TEXT("slate"));
        ZonePart({-4,Side*14,9},{31,22,14},TEXT("rubber"));
    }
    Figure->SetActorHiddenInGame(true);
    Figure->SetActorEnableCollision(false);
    for (auto& Trail:R.Trails)
    {
        auto* Mesh=Shape(Hall,{},{1,1,1},TEXT("light"));
        Mesh->SetCastShadow(false);
        Mesh->SetVisibility(false);
        Trail.Mesh=Mesh;
    }
    static_assert(Estaleiro::Count==UE_ARRAY_COUNT(FugaRangePlay::Profiles));
    for (int32 I=0;I<Estaleiro::Count;++I)
    {
        const int32 Capacity=R.Capacity(I);
        R.Stock[I]={Capacity,Capacity*3,0};
    }
    Walk={0,0,176};
    Look=FRotator::ZeroRotator;
    Lens->GetCameraComponent()->SetFieldOfView(84);
    Lens->GetCameraComponent()->bEnableFirstPersonScale=true;
    Lens->GetCameraComponent()->FirstPersonScale=.58f;
    bReduced=R.PerspectiveOptions.bReducedMotion || GetWorld()->URL.HasOption(TEXT("Comfort"));
    SwitchView(EGalleryView::Range);
    const int32 First=FCString::Atoi(GetWorld()->URL.GetOption(TEXT("Model="),TEXT("0")));
    RangeChoice(R.Models.IsValidIndex(First)?First:0);
    if (R.FacetItems.IsValidIndex(First-R.Models.Num())) RangeChoice(First);
    RangeTick(0);
    UE_LOG(LogTemp,Display,TEXT("FUGA_RANGE ready models=%d tiles=%d world=%s fps_rules=2"),R.Models.Num(),
        FFugaRange::TileCount,*GetWorld()->GetMapName());
}

void AFugaGallery::RangeChoice(int32 Index)
{
    using namespace FugaRangeScene;
    auto& R=*Range;
    if (R.Current()==Index) return;
    const int32 FacetIndex=Index-R.Models.Num();
    if (R.FacetItems.IsValidIndex(FacetIndex))
    {
        RangeInterrupt();
        R.ReplayStep=INDEX_NONE;
        R.TriggerDown=R.AimDown=false;
        R.Pulse=R.Flash=R.ReloadPose=R.Aim=0;
        R.EquippedAt=R.NoticeUntil=0;
        for (auto& Trail:R.Trails) Trail.Left=0;
        for (AActor* A:Display) A->SetActorHiddenInGame(true);
        Selected=R.FacetItems[FacetIndex];
        R.Facet.Equip(Lens->GetCameraComponent(),FacetIndex,R.Time,false,0,-1,false,R.Muted);
        R.Facet.Sound.Pause(R.Paused);
        RangePose();
        UE_LOG(LogTemp,Display,TEXT("FUGA_FACETAS range=%d ready=%d"),FacetIndex,int32(R.Facet.Ready()));
        return;
    }
    if (!R.Models.IsValidIndex(Index)) return;
    R.Facet.Hide();
    const bool bSwap=!Display.IsEmpty();
    R.ReplayStep=INDEX_NONE;
    RangeInterrupt();
    R.TriggerDown=R.AimDown=false;
    ClearStage();
    Selected=R.Models[Index];
    R.Index=Index;
    auto* Item=Model(Items[Selected],FVector::ZeroVector,true);
    Display.Add(Item);
    auto* Piece=Item->FindComponentByClass<UStaticMeshComponent>();
    if (!Piece || !Piece->GetNumMaterials())
    {
        UE_LOG(LogTemp,Error,TEXT("FUGA_RANGE missing %s"),*Items[Selected].Path);
        return;
    }
    Piece->SetCastShadow(false);
    Piece->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    auto* Tag=NewObject<UStaticMeshComponent>(Item);
    Tag->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Tag->SetCastShadow(false);
    Tag->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    Tag->SetupAttachment(Piece);
    Tag->RegisterComponent();
    R.Tag=Tag;
    Estaleiro::SetTag(Tag,Index,R.Pendant);
    FugaAccessories::Apply(Piece,Index,R.ActiveKit(),true,false);
    const auto& Design=Estaleiro::Designs[Index];
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Fuga/Art/Palette/M_%s"),Design.Trail));
    for (auto& Trail:R.Trails)
    {
        Trail.Mesh->SetMaterial(0,Paint);
        Trail.Left=0;
    }
    const auto Box=Piece->GetStaticMesh()->GetBoundingBox();
    R.SightHeight=FugaAccessories::Top(Index,R.ActiveKit(),Box.Max.Z);
    R.MuzzleLength=Box.Max.X;
    UE_LOG(LogTemp,Verbose,TEXT("FUGA_RANGE bounds model=%d %s"),Index+1,*Box.ToString());
    auto* Hands=Group(GetWorld());
    R.Hand=Hands;
    R.Hands=MakeShared<FFugaRangeHands>();
    Display.Add(Hands);
    R.Hands->Rig.Setup(Hands,Piece,Index);
    R.Follow=R.Pulse=R.ReloadPose=R.Aim=0;
    R.EquippedAt=bSwap ? R.Time+.28 : R.Time;
    R.StudyAvailable=StudyWave(R,TEXT("Shot1"))!=nullptr;
    RangePose();
    if (bSwap && !R.Paused)
        R.HandlingSound=RangeCue(this,R,TEXT("Equip"),TEXT("Equip"),.68f,Walk,Look,true);
    UE_LOG(LogTemp,Display,TEXT("FUGA_RANGE model=%d %s"),Index+1,*Items[Selected].Name);
}

namespace
{
    constexpr float TrailSeconds=.122f;
    using FugaFps::BurstInterval;
    static_assert(UE_ARRAY_COUNT(FugaFps::Patterns)==Estaleiro::Count);
    constexpr int32 StudyCount=3;
    constexpr const TCHAR* LambdaNames[]={TEXT("Estalo"),TEXT("Trovão"),TEXT("Duplo"),TEXT("Bolha"),TEXT("Faísca")};
    FString LambdaCue(const FFugaRange& R,const TCHAR* Cue,int32 Take,int32 Model=INDEX_NONE)
    {
        const FString Suffix=Model==INDEX_NONE ? FString() : FString::FromInt(Model);
        return FString::Printf(TEXT("Lambda%d_%s%s_%d"),R.SoundSet,Cue,*Suffix,Take%2);
    }
    constexpr float RangeFovs[]={74.f,84.f,94.f,104.f};

    const TCHAR* StudyModel(const FFugaRange& R)
    {
        return R.Index==0 ? TEXT("Vaga") : R.Index==2 ? TEXT("Salina") : nullptr;
    }

    USoundWave* StudyWave(const FFugaRange& R,const TCHAR* Cue)
    {
        const TCHAR* Model=StudyModel(R);
        if (!R.Study || !Model) return nullptr;
        return FugaSfx::Load(*FString::Printf(TEXT("Estaleiro_%s_%s_%s_%s"),
            R.Study==1 ? TEXT("A") : TEXT("B"),Model,R.Exterior ? TEXT("Out") : TEXT("In"),Cue));
    }

    UAudioComponent* RangeCue(AFugaGallery* Player,FFugaRange& R,const TCHAR* Cue,const TCHAR* Reference,
        float Gain,const FVector& Walk,const FRotator& Look,bool bRemote)
    {
        if (R.Muted || !FugaSfx::CanPlay(Player->GetWorld())) return nullptr;
        if (FCString::Strncmp(Cue,TEXT("Shot"),4)==0) Gain*=FugaAccessories::Gain(R.ActiveKit());
        const FVector Point=Walk+FRotator(0,Look.Yaw,0).RotateVector(FVector(560,230,0));
        if (auto* Wave=StudyWave(R,Cue))
        {
            // Match the stereo studies to the centre-panned mono reference in
            // the game mix. Keep the two variations at exactly the same gain.
            if (FCString::Strncmp(Cue,TEXT("Shot"),4)==0) Gain*=.707107f;
            if (R.Distant && bRemote)
                return UGameplayStatics::SpawnSoundAtLocation(Player,Wave,Point,FRotator::ZeroRotator,Gain*.53f);
            return UGameplayStatics::SpawnSound2D(Player,Wave,Gain);
        }
        if (!R.Study && FCString::Strncmp(Cue,TEXT("Shot"),4)==0)
        {
            const auto Name=LambdaCue(R,TEXT("shot"),FMath::Max(0,R.Variation-1),R.Index);
            return FugaRangeScene::SoundAt(Player,*Name,Gain,R.Distant && bRemote,Point);
        }
        return FugaRangeScene::SoundAt(Player,Reference,Gain,R.Distant && bRemote,Point);
    }
}

FString AFugaGallery::RangeStudyLabel() const
{
    const auto& R=*Range;
    if (!R.Study) return FString::Printf(TEXT("Som · %s%s  /  V"),LambdaNames[R.SoundSet],R.Distant ? TEXT(" · distante") : TEXT(""));
    if (!StudyModel(R))
        return R.Distant ? TEXT("Referência · distante") : TEXT("Referência sintetizada");
    const TCHAR* Variant=R.Study==1 ? TEXT("A") : TEXT("B");
    if (!R.StudyAvailable) return FString::Printf(TEXT("%s indisponível · referência"),Variant);
    return FString::Printf(TEXT("%s · %s · %s"),Variant,R.Exterior ? TEXT("Exterior") : TEXT("Interior"),
        R.Distant ? TEXT("Distante") : TEXT("Perto"));
}

void AFugaGallery::RangeInterrupt()
{
    auto& R=*Range;
    R.ReloadStart=R.ReloadStop=0;
    R.NextAction=R.HoldUntil=0;
    R.ReloadCue=false;
    R.Burst=0;
    if (R.HandlingSound.IsValid()) R.HandlingSound->FadeOut(.06f,0.f);
    R.HandlingSound.Reset();
}

void AFugaGallery::RangeReload()
{
    auto& R=*Range;
    auto& Stock=R.Supply();
    const auto& Profile=R.Profile();
    if (R.Paused || R.ReloadStop>0 || R.EquippedAt>R.Time ||
        !FugaFps::ReloadAmount(Stock.Loaded,R.Capacity(R.Index),Stock.Reserve)) return;
    RangeInterrupt();
    R.TriggerDown=false;
    R.ReloadStart=R.Time;
    R.ReloadStop=R.Time+Profile.ReloadSeconds+(Stock.Loaded==0 ? Profile.EmptyDelay : 0);
}

void AFugaGallery::RangeFixture()
{
    FugaContact::Clear(GetWorld());
    auto& R=*Range;
    RangeInterrupt();
    R.ResetScore();
    R.TriggerDown=R.AimDown=false;
    R.Fixture=(R.Fixture+1)%4;
    R.ReplayStep=INDEX_NONE;
    const TCHAR* Scenarios[]={TEXT("Cheio"),TEXT("Parcial"),TEXT("Vazio"),TEXT("Sem reserva")};
    R.Show(Scenarios[R.Fixture]);
    for (int32 I=0;I<UE_ARRAY_COUNT(R.Stock);++I)
    {
        const int32 Capacity=R.Capacity(I);
        const int32 Loaded=R.Fixture==2 ? 0 : R.Fixture ? Capacity/2 : Capacity;
        R.Stock[I]={Loaded,R.Fixture==3 ? 0 : Capacity*3,0};
    }
    R.EquippedAt=R.Time;
    R.Run=R.Settle=R.Duck=R.Slide=R.Lean=R.Sway=R.MoveSpread=0;
    R.SlideEnd=-1;
    R.DuckHeld=false;
    Walk={0,0,176};
    Look=FRotator::ZeroRotator;
}

void AFugaGallery::RangeReset()
{
    FugaContact::Clear(GetWorld());
    Range->ResetScore();
}

void AFugaGallery::RangeAction(FKey Key)
{
    using namespace FugaRangePlay;
    auto& R=*Range;
    const bool bFireKey=Key==FugaKeys::Get(EFugaAction::Fire);
    const bool bAimKey=Key==FugaKeys::Get(EFugaAction::Aim);
    if (R.EditingKit)
    {
        if (Key==EKeys::K || Key==EKeys::Escape || Key==EKeys::Tab)
        {
            R.EditingKit=false;
            RangeAction(EKeys::Escape);
            return;
        }
        if (Key==EKeys::Up || Key==EKeys::Down)
        {
            R.KitRow=(R.KitRow+(Key==EKeys::Up ? 2 : 1))%3;
            R.KitColumn=FugaAccessories::Pick(R.ActiveKit(),R.KitRow);
        }
        if (Key==EKeys::Left || Key==EKeys::Right)
            R.KitColumn=(R.KitColumn+(Key==EKeys::Left ? 3 : 1))%4;
        if (Key!=EKeys::Enter && Key!=EKeys::BackSpace) return;
        const uint64 Before=R.AccessorySet;
        auto* Piece=R.Tag.IsValid() ? Cast<UStaticMeshComponent>(R.Tag->GetAttachParent()) : nullptr;
        if (!Piece || !Piece->GetStaticMesh()) return;
        if (Key==EKeys::BackSpace)
        {
            for (int32 GroupId=0;GroupId<3;++GroupId) R.AccessorySet=FugaAccessories::Choose(R.AccessorySet,R.Index,GroupId,0);
            R.KitColumn=0;
        }
        else R.AccessorySet=FugaAccessories::Choose(Before,R.Index,R.KitRow,R.KitColumn);
        if (!FugaAccessories::Apply(Piece,R.Index,R.ActiveKit(),true,false))
        {
            R.AccessorySet=Before;
            FugaAccessories::Apply(Piece,R.Index,R.ActiveKit(),true,false);
            return;
        }
        R.SightHeight=FugaAccessories::Top(R.Index,R.ActiveKit(),Piece->GetStaticMesh()->GetBoundingBox().Max.Z);
        auto& Stock=R.Supply();
        const int32 Excess=FMath::Max(0,Stock.Loaded-R.Capacity(R.Index));
        Stock.Loaded-=Excess;
        Stock.Reserve+=Excess;
        FugaAccessories::Save(R.AccessorySet);
        if (!R.Muted) FugaSfx::MenuCue(this,true);
        return;
    }
    if (Key==EKeys::K && !R.Facet.Showing() && R.Hand.IsValid() && R.Tag.IsValid())
    {
        if (!R.Paused) RangeAction(EKeys::Tab);
        R.KitRow=0;
        R.KitColumn=FugaAccessories::Pick(R.ActiveKit(),0);
        R.EditingKit=true;
        return;
    }
    if (Key==EKeys::Escape || Key==EKeys::Tab)
    {
        R.Paused=!R.Paused;
        R.Facet.Sound.Pause(R.Paused);
        if (R.Paused)
        {
            R.ReplayStep=INDEX_NONE;
            RangeInterrupt();
            R.TriggerDown=R.AimDown=false;
            R.NoticeUntil=0;
        }
        SetCursorMode(R.Paused);
        return;
    }
    if (!R.Paused && !R.Facet.Showing() && Key==FugaKeys::Get(EFugaAction::Perspective))
    {
        R.bTogglePerspective=!R.bTogglePerspective;
        return;
    }
    for (int32 I=0;I<SlotCount;++I)
    {
        const FKey& Shortcut=I<Estaleiro::Count ? Estaleiro::Keys[I] : Facetas::Keys[I-Estaleiro::Count];
        if (Key==Shortcut) { RangeChoice(I); return; }
    }
#if WITH_EDITOR
    if (Key==EKeys::F5)
    {
        EnterRange(R.Current());
        return;
    }
#endif
    if (Key==EKeys::F1) { bReduced=!bReduced; return; }
    if (Key==EKeys::F4)
    {
        int32 Index=0;
        while (Index<UE_ARRAY_COUNT(RangeFovs) && RangeFovs[Index]!=R.BaseFov) ++Index;
        R.BaseFov=RangeFovs[(Index+1)%UE_ARRAY_COUNT(RangeFovs)];
        R.Show(FString::Printf(TEXT("Campo de visão %.0f°"),R.BaseFov));
        return;
    }
    if (Key==EKeys::MouseScrollDown || Key==EKeys::MouseScrollUp)
    {
        const bool bFacet=R.Facet.Showing();
        const int32 Count=bFacet ? R.FacetItems.Num() : R.Models.Num();
        const int32 Index=bFacet ? R.Facet.Index : R.Index;
        if (Count>0)
            RangeChoice((bFacet?R.Models.Num():0)+(Index+Count+(Key==EKeys::MouseScrollDown?1:-1))%Count);
        return;
    }
    if (Key==EKeys::N && R.Dummy.IsValid())
    {
        RangeInterrupt();
        R.ReplayStep=INDEX_NONE;
        R.Zones=!R.Zones;
        R.Dummy->SetActorHiddenInGame(!R.Zones);
        R.Dummy->SetActorEnableCollision(R.Zones);
        for (auto T:R.Tiles) if (T.IsValid()) T->SetActorHiddenInGame(R.Zones);
        RangeReset();
        R.Show(R.Zones ? TEXT("Duas zonas · cabeça e corpo") : TEXT("Placas"));
        return;
    }
    if (Key==EKeys::M) { if (R.Zones) RangeAction(EKeys::N); R.Moving=!R.Moving; RangeReset(); return; }
    if (R.Paused && Key==EKeys::BackSpace)
    {
        UGameplayStatics::OpenLevel(this,TEXT("/Game/Fuga/Maps/Menu"));
        return;
    }
    if (Key==EKeys::H) { R.Blind=!R.Blind; return; }
    if (Key==EKeys::B)
    {
        R.Muted=!R.Muted;
        if (R.Muted) R.Facet.Sound.Stop();
        R.Show(R.Muted ? TEXT("Som desligado") : R.Facet.Showing() ? FString(TEXT("Som ligado")) : RangeStudyLabel());
        if (R.Muted && R.HandlingSound.IsValid()) R.HandlingSound->FadeOut(.06f,0.f);
        return;
    }
    if (R.Current()==INDEX_NONE) return;
    if (R.Facet.Showing())
    {
        if (Key==EKeys::Q && R.Hand.IsValid()) RangeChoice(R.Index);
        if (!R.Paused && (Key==FugaKeys::Get(EFugaAction::Car) || Key==EKeys::I || bAimKey || bFireKey))
        {
            R.Facet.Play(bFireKey ? Facetas::EClip::Left :
                bAimKey ? Facetas::EClip::Right : Facetas::EClip::Inspect,R.Time,R.Muted);
            return;
        }
        return;
    }
    if (Key==EKeys::F6) { RangeFixture(); return; }
    if (Key==EKeys::F7)
    {
        if (R.Paused) RangeAction(EKeys::Escape);
        if (R.Zones) RangeAction(EKeys::N);
        R.Fixture=3;
        RangeFixture();
        R.Moving=false;
        R.ReplayStep=0;
        R.ReplayAt=R.Time+.65;
        R.EquippedAt=R.Time+.28;
        R.Show(R.Muted ? TEXT("Demonstração · silêncio") : RangeStudyLabel());
        R.HandlingSound=RangeCue(this,R,TEXT("Equip"),TEXT("Equip"),.68f,Walk,Look,true);
        return;
    }
    if (Key==EKeys::V)
    {
        R.Study=0;
        R.SoundSet=(R.SoundSet+1)%UE_ARRAY_COUNT(LambdaNames);
        R.Show(R.Muted ? TEXT("Som desligado") : RangeStudyLabel());
        return;
    }
    if (Key==EKeys::L)
    {
        const FString Cue=FString::Printf(TEXT("Shot%d"),1+R.Variation++%3);
        RangeCue(this,R,*Cue,Estaleiro::Designs[R.Index].Asset,.76f,Walk,Look,true);
        R.Show(R.Muted ? TEXT("Som desligado") : RangeStudyLabel());
        return;
    }
    if (Key==EKeys::F8 || Key==EKeys::F9 || Key==EKeys::F10)
    {
        if (Key==EKeys::F8) R.Study=(R.Study+1)%StudyCount;
        if (Key==EKeys::F9) R.Exterior=!R.Exterior;
        if (Key==EKeys::F10) R.Distant=!R.Distant;
        R.StudyAvailable=StudyWave(R,TEXT("Shot1"))!=nullptr;
        R.Show(R.Muted ? TEXT("Som desligado") : RangeStudyLabel());
        return;
    }
    if (Key==FugaKeys::Get(EFugaAction::Reload)) { RangeReload(); return; }
    if (Key==EKeys::J && R.Tag.IsValid())
    {
        R.Pendant=(R.Pendant+1)%UE_ARRAY_COUNT(Estaleiro::Tags);
        Estaleiro::SetTag(R.Tag.Get(),R.Index,R.Pendant);
        return;
    }
    if (R.Paused) return;
    if (bAimKey)
    {
        if (R.ReloadStop>0)
        {
            RangeInterrupt();
            R.Show(TEXT("Recarga interrompida"));
        }
        R.AimDown=!R.PerspectiveOptions.bAimToggle || !R.AimDown;
        return;
    }
    if (!bFireKey || R.TriggerDown) return;
    if (R.Facet.Showing() || R.EquippedAt>R.Time || R.Supply().ReadyAt>R.Time) return;
    if (R.ReloadStop>0)
    {
        if (R.Profile().Reload!=EReload::Step || !R.Supply().Loaded) return;
        RangeInterrupt();
    }
    R.TriggerDown=true;
    R.Sequence=0;
    if (!R.Supply().Loaded)
    {
        if (!R.Muted) FugaRangeScene::SoundAt(this,TEXT("SFX_MenuMove"),.22f,false,Walk);
        return;
    }
    switch (FugaFps::Patterns[R.Index].Trigger)
    {
    case ETrigger::Burst:
        RangeFire(R.Time);
        R.Burst=FMath::Min(2,R.Supply().Loaded);
        R.NextAction=R.Time+BurstInterval;
        break;
    default:
        RangeFire(R.Time);
        R.NextAction=R.Supply().ReadyAt;
        break;
    }
}

void AFugaGallery::RangeFire(double At)
{
    auto& R=*Range;
    auto& Stock=R.Supply();
    if (!R.Hand.IsValid() || R.Facet.Showing() || !Stock.Loaded) return;
    --Stock.Loaded;
    const auto& Pattern=FugaFps::Patterns[R.Index];
    Stock.ReadyAt=At+Pattern.Interval;
    ++R.Attempts;
    const auto& Design=Estaleiro::Designs[R.Index];
    const bool Precise=R.AimDown || IsInputKeyDown(FugaKeys::Get(EFugaAction::Slow)) || IsInputKeyDown(FugaKeys::Get(EFugaAction::Crouch));
    const float MoveSpread=Precise && R.Time>=R.SlideEnd ? 0.f : R.MoveSpread;
    R.KickScale=FugaFps::VisualKick(MoveSpread);
    R.Follow=MoveSpread==0 ? 0.f : FMath::Min(1.f,R.Follow+.36f);
    R.Pulse=Design.Recovery;
    const int32 Variation=1+R.Variation++%3;
    RangeCue(this,R,*FString::Printf(TEXT("Shot%d"),Variation),Design.Asset,.76f,Walk,Look,true);

    const auto* Model=R.bThirdPersonVisible ? R.WorldView->Rig.Model.Get() : R.Hands->Rig.Model.Get();
    const FVector Muzzle=Model->GetComponentTransform().TransformPosition(
        FVector(R.MuzzleLength,0,(R.SightHeight-FugaAccessories::Top(R.Index,R.ActiveKit(),0))*.41));
    auto Trail=[&](const FVector& End)
    {
        if (bReduced) return;
        auto& S=R.Trails[R.TrailCursor++%UE_ARRAY_COUNT(R.Trails)];
        S.Start=Muzzle;
        S.End=End;
        S.Left=TrailSeconds;
    };
    bool Scored=false;
    int32 Zone=0;
    const int32 Sequence=R.Sequence++;
    FRotator CameraLook;
    const FVector Camera=FugaPerspective::Place(*GetWorld(),Lens,Walk,Look,R.Perspective.ThirdWeight(),R.Aim,bReduced,CameraLook);
    for (int32 N=0; N<Pattern.Samples; ++N)
    {
        const FVector Sample=FugaFps::SampleDirection(Look,R.Index,N,Sequence,MoveSpread);
        const FVector Target=FugaPerspective::Focus(*GetWorld(),this,Camera,Sample.Rotation());
        FVector Direction=(Target-Walk).GetSafeNormal();
        if (FVector::DotProduct(Direction,Sample)<=0) continue;
        FHitResult Backdrop;
        const FVector Far=Walk+Direction*20000.;
        const bool Blocked=GetWorld()->LineTraceSingleByChannel(Backdrop,Walk,Far,ECC_Visibility,
            FCollisionQueryParams(SCENE_QUERY_STAT(RangeBackdrop),false,this));
        int32 Hit=INDEX_NONE;
        FVector Contact=Blocked ? FVector(Backdrop.ImpactPoint) : Far;
        if (R.Zones && Blocked && Backdrop.GetActor()==R.Dummy.Get())
        {
            Trail(Contact);
            if (!Zone) Zone=Backdrop.GetComponent()->ComponentHasTag(TEXT("Crown")) ? 1 : 2;
            Scored=true;
            continue;
        }
        for (int32 I=0;!R.Zones && I<FFugaRange::TileCount;++I)
        {
            if (R.Down[I]>0 || !R.Tiles[I].IsValid() || Sample.X<=UE_SMALL_NUMBER) continue;
            const FVector Face=R.Tiles[I]->GetActorLocation()-FVector(24,0,0);
            const double Distance=(Face.X-Camera.X)/Sample.X;
            if (Distance<0 || Face.X<=Walk.X) continue;
            const FVector Offset=Camera+Sample*Distance-Face;
            if (FMath::Abs(Offset.Y)<=72 && FMath::Abs(Offset.Z)<=72) {
                if (GetWorld()->LineTraceTestByChannel(Walk,Face+Offset,ECC_Visibility,
                    FCollisionQueryParams(SCENE_QUERY_STAT(RangeCover),false,this))) continue;
                Hit=I; Contact=Face+Offset; break;
            }
        }
        Trail(Contact);
        if (Hit!=INDEX_NONE)
        {
            FugaContact::Show(GetWorld(),Contact,-FVector::ForwardVector,FugaContact::Metal,bReduced,false);
            R.Down[Hit]=R.FallLength[Hit]=R.Profile().PlateSeconds;
            ++R.Plates;
            Scored=true;
        }
        else if (Blocked)
        {
            const uint8 Kind=FugaContact::Surface(Backdrop);
            if (!bReduced || !N) FugaContact::Show(GetWorld(),Contact,Backdrop.ImpactNormal,Kind,bReduced,true);
            if (!N && !R.Muted && !R.Blind && R.ReplayStep==INDEX_NONE)
            {
                const TCHAR* Sounds[]={TEXT("Stone"),TEXT("Metal"),TEXT("Glass"),TEXT("Wood")};
                const TCHAR* Materials[]={TEXT("wall"),TEXT("metal"),TEXT("glass"),TEXT("wood")};
                const FString HitName=R.Study ? FString(Sounds[Kind]) : LambdaCue(R,Materials[Kind],R.Variation);
                FugaRangeScene::SoundAt(this,*HitName,R.Study?.34f:.55f,false,Contact);
            }
        }
    }
    if (!Scored) { R.Chain=0; return; }
    ++R.Hits;
    R.LastZone=Zone;
    R.Flash=.19f;
    R.Best=FMath::Max(R.Best,++R.Chain);
    if (Zone)
    {
        if (Zone==1) ++R.HeadHits; else ++R.BodyHits;
        // The practice dummy has zones and no health. Use the approved demonstration values.
        R.Feedback.Show(R.Time,Zone==1 ? 48 : 24,Zone==1,Zone==1);
    }
    if (!R.Muted && !R.Blind && R.ReplayStep==INDEX_NONE)
    {
        if (Zone && FugaSfx::CanPlay(GetWorld()))
        {
            // Reserve the first transient for the shot, just as in the listening gallery.
            const FString Key=R.SoundSet==0 && !R.Study ?
                FString(FugaWeaponAudio::PolpaImpacts[Zone==1][(R.Hits-1)%2]) :
                LambdaCue(R,Zone==1 ? TEXT("head") : TEXT("body"),R.Hits-1);
            if (Zone==1 && !R.Study)
            {
                const double AtHit=R.Feedback.EliminationAt;
                const int32 Number=R.HeadHits;
                const TWeakPtr<FFugaRange> Session=Range;
                FTimerHandle PendingVoice;
                GetWorldTimerManager().SetTimer(PendingVoice,FTimerDelegate::CreateWeakLambda(this,[this,Session,AtHit,Number]()
                {
                    if (Range && Session.Pin()==Range && !Range->Muted && !Range->Blind && !Range->Study &&
                        Range->Zones && !Range->Paused && !Range->Facet.Showing() &&
                        Range->Feedback.EliminationAt==AtHit && Range->HeadHits==Number)
                        Range->Feedback.Announce(this,Number==1);
                }),.134f,false);
            }
            FTimerHandle PendingImpact;
            GetWorldTimerManager().SetTimer(PendingImpact,FTimerDelegate::CreateWeakLambda(this,[this,Key]()
            {
                if (Range && !Range->Muted && !Range->Blind && Range->Zones && !Range->Paused)
                    FugaRangeScene::SoundAt(this,*Key,.83f,false,Walk);
            }),.056f,false);
        }
        else if (!Zone) FugaRangeScene::SoundAt(this,TEXT("Chime"),.25f,false,Walk);
    }
}

void AFugaGallery::RangeTick(float Dt)
{
    using namespace FugaRangePlay;
    auto& R=*Range;
    if (!R.Paused)
    {
        R.Time+=Dt;
        if (R.ReplayStep!=INDEX_NONE && R.Time>=R.ReplayAt)
        {
            switch (R.ReplayStep++)
            {
            case 0: RangeAction(EKeys::RightMouseButton); R.ReplayAt+=.7; break;
            case 1: R.AimDown=false; R.ReplayAt+=.5; break;
            case 2:
                RangeAction(EKeys::LeftMouseButton);
                R.HoldUntil=R.Time+1.;
                R.ReplayAt=R.HoldUntil;
                break;
            case 3: R.ReplayAt+=.4; break;
            case 4: RangeReload(); R.ReplayStep=INDEX_NONE; break;
            }
        }
        R.FrameSeconds+=Dt;
        if (Dt>0) ++R.Frames; // SetupRange also calls RangeTick(0) to position the camera.
        float DX=0,DY=0;
        GetInputMouseDelta(DX,DY);
        const bool bDemo=R.ReplayStep!=INDEX_NONE;
        if (!bDemo)
        {
            Look.Yaw=FMath::Clamp(Look.Yaw+DX*.135,-66.,66.);
            Look.Pitch=FMath::Clamp(Look.Pitch+DY*.135,-27.,29.);
        }
        auto Axis=[this](FKey A,FKey B){return int(IsInputKeyDown(A))-int(IsInputKeyDown(B));};
        const FVector Move=bDemo ? FVector::ZeroVector : FVector(Axis(FugaKeys::Get(EFugaAction::Forward),FugaKeys::Get(EFugaAction::Backward)),Axis(FugaKeys::Get(EFugaAction::Right),FugaKeys::Get(EFugaAction::Left)),0);
        const FVector Heading=FRotator(0,Look.Yaw,0).RotateVector(Move.GetSafeNormal());
        const bool Held=!bDemo && IsInputKeyDown(FugaKeys::Get(EFugaAction::Crouch));
        if (Held && !R.DuckHeld && R.Run>.62f && !Move.IsNearlyZero() && R.Time>R.SlideEnd+.65)
        {
            R.SlideEnd=R.Time+.56;
            R.SlideDirection=Heading;
            if (!R.Muted) FugaRangeScene::SoundAt(this,TEXT("Slide"),.57f,false,Walk);
        }
        R.DuckHeld=Held;
        const bool Sliding=R.Time<R.SlideEnd;
        const bool Ducking=Held || Sliding;
        const bool Shift=IsInputKeyDown(FugaKeys::Get(EFugaAction::Run));
        const bool Slow=IsInputKeyDown(FugaKeys::Get(EFugaAction::Slow)) || (Shift && R.AimDown);
        const bool bRunning=!Move.IsNearlyZero() && Shift && !Slow && !Ducking &&
            !R.AimDown && !R.ReloadStop && !R.TriggerDown && !R.Burst && R.Pulse<=0;
        auto Blend=[Dt](float& Value,float Target,float Rate)
        {
            Value=FMath::Lerp(Value,Target,1.f-FMath::Exp(-Rate*Dt));
        };
        Blend(R.Run,bRunning?1.f:0.f,11);
        Blend(R.Duck,Ducking?1.f:0.f,16);
        Blend(R.Slide,Sliding?1.f:0.f,14);
        Blend(R.Lean,float(Move.Y),11);
        Blend(R.Sway,bDemo ? 0.f : FMath::Clamp(DX*.15f,-2.f,2.f),14);
        Blend(R.Settle,Move.IsNearlyZero() || Sliding ? 0.f:1.f,9);
        Blend(R.Follow,0,5);
        Walk.Z=176.-48.*R.Duck;
        const FVector Before=Walk;
        const double Pace=Slow ? 108. : R.AimDown ? 175. : FMath::Lerp(FMath::Lerp(340.,565.,R.Run),175.,R.Duck);
        Walk+=Sliding ? R.SlideDirection*Dt*(295.+(R.SlideEnd-R.Time)*620.) : Heading*Dt*Pace;
        Walk.X=FMath::Clamp(Walk.X,-210.,280.);
        Walk.Y=FMath::Clamp(Walk.Y,-460.,460.);
        const double Speed=Dt>0 ? FVector::Dist2D(Walk,Before)/Dt : 0.;
        if (!Sliding) R.Stride=FMath::Fmod(R.Stride+Dt*FMath::Min(1.,Speed/230.)*(14.f+7.f*R.Run),4.*PI);
        const auto* Legs=R.bThirdPersonVisible && R.WorldView && R.WorldView->Rig.LastPose==1
            ? R.WorldView->Rig.Arms.Get() : nullptr;
        if (!R.Muted && !bDemo) R.FootAudio.Update(this,Dt,Speed,0,true,Slow || Ducking,Sliding,true,Legs);
        else R.FootAudio={};
        R.MoveSpread=FugaFps::Movement(Speed,340.,Slow || R.AimDown || Ducking,Sliding);
        R.Motion+=Dt*R.Settle*(10.f+6.f*R.Run);
        R.Flash=FMath::Max(0.f,R.Flash-Dt);
        R.Pulse=FMath::Max(0.f,R.Pulse-Dt);

        for (int32 I=0;I<FFugaRange::TileCount;++I)
        {
            R.Down[I]=FMath::Max(0.f,R.Down[I]-Dt);
            if (!R.Tiles[I].IsValid()) continue;
            const double Wave=R.Moving?FMath::Sin(R.Time*1.6+I*1.4)*97.:0.;
            const double Dip=FMath::Clamp(FMath::Min(R.FallLength[I]-R.Down[I],R.Down[I])*9.f,0.f,1.f);
            R.Tiles[I]->SetActorLocation({1080.,(I-2)*324.+Wave,176.+(I%2)*69.-Dip*227.});
        }

        auto& Stock=R.Supply();
        const auto& Profile=R.Profile();
        if (R.ReloadStop>0)
        {
            const bool Direct=!R.Study;
            const bool bPolpa=Direct && R.SoundSet==0;
            const double CueAt=bPolpa ? R.ReloadStart+(Stock.Loaded==0 ? Profile.EmptyDelay*FugaWeaponAudio::ReloadAccent(R.Index) : 0.f) :
                Direct ? R.ReloadStart : FMath::Lerp(R.ReloadStart,R.ReloadStop,.24);
            if (!R.ReloadCue && R.Time>=CueAt)
            {
                R.ReloadCue=true;
                if (!Direct)
                    R.HandlingSound=RangeCue(this,R,TEXT("Reload"),TEXT("Snap"),.46f,Walk,Look,true);
                else if (!R.Muted)
                {
                    const FString CueName=bPolpa ? FString(FugaWeaponAudio::PolpaReloads[FugaWeaponAudio::ReloadSlot(R.Index,Stock.Loaded==0)]) :
                        LambdaCue(R,TEXT("reload"),R.ReloadTake++,R.Index);
                    R.HandlingSound=FugaRangeScene::SoundAt(this,*CueName,.75f,false,Walk);
                    if (!bPolpa && R.HandlingSound.IsValid())
                        R.HandlingSound->SetPitchMultiplier(Profile.ReloadSeconds/float(R.ReloadStop-R.ReloadStart));
                }
            }
            if (R.Time>=R.ReloadStop)
            {
                const int32 Available=FugaFps::ReloadAmount(Stock.Loaded,R.Capacity(R.Index),Stock.Reserve);
                const int32 Amount=Profile.Reload==EReload::Step ? FMath::Min(1,Available) : Available;
                Stock.Loaded+=Amount;
                Stock.Reserve-=Amount;
                if (Profile.Reload==EReload::Step && Available>Amount)
                {
                    R.ReloadStart=R.ReloadStop;
                    R.ReloadStop+=Profile.ReloadSeconds;
                    R.ReloadCue=false;
                }
                else R.ReloadStart=R.ReloadStop=0;
            }
        }
        else if (R.Time>=R.NextAction && R.Time>=R.EquippedAt && (!R.HoldUntil || R.NextAction<R.HoldUntil))
        {
            if (R.Burst>0 && Stock.Loaded>0)
            {
                RangeFire(R.NextAction);
                R.NextAction+=BurstInterval;
                --R.Burst;
            }
            else if (FugaFps::Patterns[R.Index].Trigger==ETrigger::Repeat && R.TriggerDown && Stock.Loaded>0 && R.Time>=Stock.ReadyAt)
            {
                RangeFire(FMath::Max(R.NextAction,R.Time-Dt));
                R.NextAction=Stock.ReadyAt;
            }
        }
        if (R.HoldUntil && R.Time>=R.HoldUntil)
        {
            R.TriggerDown=false;
            R.HoldUntil=0;
        }
    }
    const float TargetAim=R.AimDown &&
        R.Time>=R.SlideEnd && !R.Paused && !R.ReloadStop && R.Time>=R.EquippedAt ? 1.f : 0.f;
    R.Aim=FMath::Lerp(R.Aim,TargetAim,1.f-FMath::Exp(-17.f*Dt));
    const bool bSightActive=!R.Paused && R.AimDown;
    if (!R.Paused && R.bTogglePerspective) R.PerspectiveOptions.ToggleView(bSightActive);
    if (R.Facet.Showing()) R.Perspective.Restore(R.PerspectiveOptions.WantsFirstPerson(false));
    else R.Perspective.Update(Dt,bReduced,R.PerspectiveOptions.WantsFirstPerson(bSightActive));
    R.bTogglePerspective=false;
    const float Reload=R.ReloadStop>0 ?
        FMath::Sin(PI*FMath::Clamp(float((R.Time-R.ReloadStart)/(R.ReloadStop-R.ReloadStart)),0.f,1.f)) : 0.f;
    R.ReloadPose=FMath::Lerp(R.ReloadPose,Reload,1.f-FMath::Exp(-23.f*Dt));
    for (auto& S:R.Trails)
    {
        if (!S.Mesh.IsValid()) continue;
        if (bReduced || R.Paused) S.Left=0;
        S.Mesh->SetVisibility(S.Left>0);
        if (S.Left<=0) continue;
        const double T=1.-S.Left/TrailSeconds;
        const double A=T*T, B=FMath::Min(1.,.26+1.6*T);
        const FVector Delta=S.End-S.Start;
        S.Mesh->SetWorldTransform(FTransform(Delta.Rotation(),S.Start+Delta*((A+B)*.5),
            FVector(Delta.Size()*(B-A),.72-.51*T,.72-.51*T)*.01));
        S.Left=FMath::Max(0.f,S.Left-Dt);
    }
    RangePose();
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("FugaRangeTest")) ||
        FParse::Param(FCommandLine::Get(),TEXT("FugaFacetTest"))) RangeTest(Dt);
#endif
}

void AFugaGallery::RangePose()
{
    auto& R=*Range;
    const auto& Style=Estaleiro::Designs[R.Index];
    const auto& Feel=FugaViewHandling::Profiles[R.Index];
    const double Bob=bReduced ? 0. : (1.-.55*R.Duck)*(1.-R.Slide)*R.Settle*FMath::Sin(R.Motion)*(1-R.Aim)*(.43+.49*R.Run)*Style.Motion;
    const double Phase=1.-R.Pulse/Style.Recovery;
    const double Tap=bReduced ? 0. : Style.Motion*FMath::Sin(PI*Phase)*(1.9-1.6*Phase);
    const double Swap=FMath::Clamp((R.EquippedAt-R.Time)/.28,0.,1.);
    const double Handling=bReduced ? .66 : 1.;
    const float Third=R.Facet.Showing() ? 0.f : R.Perspective.ThirdWeight();
    FRotator ViewRotation=Look;
    const FVector ViewLocation=Third>0.f ? FugaPerspective::Place(*GetWorld(),Lens,Walk,Look,Third,R.Aim,bReduced,ViewRotation) : Walk;
    R.bThirdPersonVisible=FVector::DistSquared(ViewLocation,Walk)>=FMath::Square(85.);
    Lens->SetActorLocationAndRotation(ViewLocation,ViewRotation);
    const float ViewZoom=FMath::Lerp(Style.Zoom+FugaAccessories::Zoom(R.ActiveKit()),10.f,Third);
    Lens->GetCameraComponent()->SetFieldOfView(R.BaseFov-ViewZoom*R.Aim);
    if (!R.bThirdPersonVisible && R.WorldView) R.WorldView->Hide();
    if (R.Facet.Showing())
    {
        if (!R.Paused && R.Facet.Gesture.Due(R.Time))
        {
            FVector Point;
            const auto Kind=Facetas::Trace(this,Walk,Look.Vector(),Point);
            if (!R.Muted) Facetas::ImpactSound(this,Kind,R.Facet.Gesture.Take,Point,true);
        }
        R.Facet.Pose(R.Time,R.Motion,R.Settle,R.Run,0.,0.,bReduced,R.BaseFov);
        return;
    }
    if (!R.Hand.IsValid() || !R.Hands) return;
    for (AActor* Item:Display) Item->SetActorHiddenInGame(R.bThirdPersonVisible);
    const float Progress=R.ReloadStop>0 ? FMath::Clamp(float((R.Time-R.ReloadStart)/(R.ReloadStop-R.ReloadStart)),0.f,1.f) : -1.f;
    if (R.bThirdPersonVisible)
    {
        if (!R.WorldView) R.WorldView=MakeShared<FFugaRangeWorldView>();
        R.WorldView->Pose(*GetWorld(),R,Walk,Look,Progress,float(Swap),bReduced);
        return;
    }
    const float Aim=R.Aim;
    const double Kick=(Tap+(bReduced?0.:R.Follow*.45))*(1.-Aim*.77)*R.KickScale;
    const double Run=R.Run*Handling;
    const double Reload=R.ReloadPose*Handling;
    const double Free=1.-Aim;
    const double Drift=bReduced ? 0. : Free;
    const double Skid=R.Slide*Drift;
    const double Low=R.Duck*(1.-R.Slide)*Drift;
    const double Bank=(R.Lean*.9+R.Sway*.45)*Drift;
    const double NorteFrame=R.Index==5 ? Reload : 0.;
    const FRotator Rotation(Free*.5+Kick*Feel.RecoilPitch+Reload*11.-Run*Feel.RunPitch-Swap*17.-Skid*4.,
        -9.*Free-Reload*20.-Run*12.-Bank,-Reload*31.+NorteFrame*12.+Run*9.+Swap*13.+Skid*Feel.SlideRoll+
        Low*2.7+Feel.ReadyRoll*Drift-Bank*1.7);
    const double SightGap=R.Profile().SightGap*.42;
    const double Height=FMath::Lerp(-16.2+Style.Centre.Z,-R.SightHeight-SightGap,Aim);
    const FVector Centre(41.+Style.Centre.X-Kick*3.+Reload*5.+NorteFrame*4.,
        (18.-Style.Centre.X*.14)*Free+Bob+Run*3.-Reload*4.-NorteFrame*3.+Skid*2.8-Bank,
        Height+NorteFrame*7.+Kick*.7-Run*Feel.RunDrop-11.*Swap*Handling+Reload*(10.3-Feel.ReloadDip)-
            Skid*3.2-Low*1.2-Feel.ReadyDrop*Drift+FMath::Abs(Bob)*.42);
    const FTransform ModelPose=FTransform(Rotation,Centre)*Lens->GetActorTransform();
    auto& Rig=R.Hands->Rig;
    Rig.Animate(Aim,R.Run*(1-R.Duck),Progress,float(Swap),bReduced,R.Motion);
    // Solve the arms from the animated socket, keeping the model and hands in the same frame.
    R.Hand->SetActorTransform(Rig.ModelInRig.Inverse()*ModelPose);
    Rig.ReloadView.Update(*Rig.Model.Get(),R.Index,Progress,true,bReduced);
    Rig.FrameSleeves(Lens->GetActorTransform(),R.ReloadPose,R.Index);
}

