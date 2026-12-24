#include "ShadyportMenuScene.h"
#include "ShadyportFitting.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LightComponent.h"
#include "Components/LocalLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetMathLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"

namespace MenuScene
{
    const TCHAR* const Names[AShadyportMenuScene::Scenes]={TEXT("Pistol"),TEXT("Grenade"),TEXT("Rifle"),TEXT("Cash"),TEXT("Shoulder")};
    // Far from the studio, the wardrobe and the opening, which share the Menu map.
    const FVector Origin(0,60000,0);
    constexpr const TCHAR* Section=TEXT("MenuScene");
    // The shot to the map: where it ends, over the wall bench, and what it looks at. Approved on 2026-12-22.
    const FVector Over(261,-170,196),Chart(346.2,-180,78);
    constexpr double OverAngle=55.8;
    // World map tags of the level, in the order of ShadyportWorldMap::EPlace.
    const TCHAR* const PlaceTags[]={TEXT("MapTwin"),TEXT("MapMarina"),TEXT("MapHome"),TEXT("MapTestZone")};
    static_assert(UE_ARRAY_COUNT(PlaceTags)==ShadyportWorldMap::PlaceCount);

    // The phone: over the desk, then over the notepad. Approved on 2026-12-22.
    const FVector Desk(240,-7,142),DeskAim(343,-5,80),Pad(278,33,150),PadAim(338.5,33.5,79);
    constexpr double DeskAngle=38,PadAngle=36;
    const TCHAR* const PointTags[]={TEXT("PhoneAt_first_line"),TEXT("PhoneAt_last_line"),TEXT("PhoneAt_caption")};
    static_assert(UE_ARRAY_COUNT(PointTags)==ShadyportPhone::PointCount);
    // From Assets/Interface/Menu/Basement/Phone/pose.json: where the cord enters the handset, how far that point travels
    // and how the handset turns. The cord mesh carries the same movement. Tests/phone_page.py compares them.
    const FVector Hook(-10.507,-2.042,-1.65),HookWay(-53.074,-29.228,23.195),Press(.071,.014,-.312);
    const FQuat Turned(.38381,-.25148,-.10169,.88267);

    // The key cabinet, on the wall left of the bench: in front of it open, shut, and close to its door. Approved on 2026-12-23.
    // Tests/guild_page.py compares its measures with Assets/Interface/Menu/Basement/Guild/pose.json.
    const FVector Cabinet(410,-400,120),Hinge(-9.65,0,0);
    constexpr double DoorShut=180,DoorOpen=13,Reach=44;
    struct FGuildShot { FVector Eye,Aim; double Angle; };
    const FGuildShot GuildOpen{{205,-397,156},{404,-398.8,151.2},43},GuildShut{{205,-370,155},{400,-367.5,153},30},
        GuildNear{{205,-415,160},{404,-418,158.5},33};
    struct FGuildPart { const TCHAR* Tag; ShadyportGuildCabinet::EFrame Frame; uint8 On; };
    using EGuildFrame=ShadyportGuildCabinet::EFrame;
    constexpr uint8 Always=255;
    // On: any of these parts of the view shows the piece. What is in the hand has its own rule.
    const FGuildPart GuildParts[]={
        {TEXT("GuildDoor"),EGuildFrame::Door,Always},
        {TEXT("GuildDoorHub"),EGuildFrame::Door,ShadyportGuildCabinet::PartHub},
        {TEXT("GuildDoorNone"),EGuildFrame::Door,ShadyportGuildCabinet::PartFree},
        {TEXT("GuildCardTape"),EGuildFrame::Door,ShadyportGuildCabinet::PartCard},
        {TEXT("GuildPrintPaint"),EGuildFrame::Door,ShadyportGuildCabinet::PartHub | ShadyportGuildCabinet::PartCard},
        {TEXT("GuildPrintCard"),EGuildFrame::Door,ShadyportGuildCabinet::PartCard},
        {TEXT("GuildPrintHub"),EGuildFrame::Door,ShadyportGuildCabinet::PartHub},
        {TEXT("GuildPrintNone"),EGuildFrame::Door,ShadyportGuildCabinet::PartFree},
        {TEXT("GuildPrintEdit"),EGuildFrame::Door,ShadyportGuildCabinet::PartEdit},
        {TEXT("GuildPrintPanel"),EGuildFrame::Cabinet,ShadyportGuildCabinet::PartPanel},
        {TEXT("GuildPrintFobs"),EGuildFrame::Cabinet,ShadyportGuildCabinet::PartFree},
        {TEXT("GuildPrintShut"),EGuildFrame::Cabinet,ShadyportGuildCabinet::PartShut},
        {TEXT("GuildPrintHand"),EGuildFrame::Hand,0},
        {TEXT("GuildString"),EGuildFrame::Hand,0}};
    // In the order of ShadyportGuildCabinet::EKey.
    const TCHAR* const GuildKeys[]={TEXT("GuildKey0"),TEXT("GuildKey1"),TEXT("GuildKey2"),TEXT("GuildKey3"),
        TEXT("GuildOfficer"),TEXT("GuildLeader"),TEXT("GuildBlank"),TEXT("GuildFob")};
    static_assert(UE_ARRAY_COUNT(GuildKeys)==int32(ShadyportGuildCabinet::EKey::Count));
    // The meshes come from Blender: their X is right and their Y is away.
    const FQuat Mesh(FVector::ZAxisVector,UE_DOUBLE_HALF_PI);

    // Soft start and long arrival: cubic-bezier(.44, 0, .30, 1).
    double Ease(double T)
    {
        if (T<=0 || T>=1) return FMath::Clamp(T,0.,1.);
        double Low=0,High=1;
        for (int32 I=0;I<24;++I)
        {
            const double Q=(Low+High)*.5;
            const double X=3*.44*Q*FMath::Square(1-Q)+3*.30*Q*Q*(1-Q)+Q*Q*Q;
            (X<T ? Low : High)=Q;
        }
        return 3*Low*Low*(1-Low)+Low*Low*Low;
    }

    bool Read(FMemoryReader& R,FName& Name)
    {
        uint16 Length=0;
        ANSICHAR Raw[96]={};
        R<<Length;
        if (!Length || Length>=sizeof(Raw)) return false;
        R.Serialize(Raw,Length);
        Name=FName(ANSI_TO_TCHAR(Raw));
        return !R.IsError();
    }
    FTransform Read(FMemoryReader& R)
    {
        float V[7]={};
        R.Serialize(V,sizeof(V));
        return FTransform(FQuat(V[3],V[4],V[5],V[6]).GetNormalized(),FVector(V[0],V[1],V[2]));
    }
    template<class T> void Read(FMemoryReader& R,TArray<T>& Out,int32 Count)
    {
        if (R.TotalSize()-R.Tell()<int64(Count)*int64(sizeof(T))) { R.SetError(); return; }
        Out.SetNumUninitialized(Count);
        R.Serialize(Out.GetData(),int64(Count)*sizeof(T));
    }
}

void FShadyportMenuPoseProxy::PreUpdate(UAnimInstance* Instance,float Dt)
{
    FAnimInstanceProxy::PreUpdate(Instance,Dt);
    Pose=CastChecked<UShadyportMenuPose>(Instance)->Pose;
}

bool FShadyportMenuPoseProxy::Evaluate(FPoseContext& Output)
{
    Output.ResetToRefPose();
    const FBoneContainer& Bones=Output.Pose.GetBoneContainer();
    for (const auto& Bone : Pose)
    {
        const FCompactPoseBoneIndex At=Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Bone.Key));
        if (At.IsValid()) Output.Pose[At]=Bone.Value;
    }
    return true;
}

bool AShadyportMenuScene::FBody::Load(const FString& Name)
{
    if (File==Name) return !Clips.IsEmpty();
    File=Name;
    Bones.Reset();
    Clips.Reset();
    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Shadyport/Motion/Menu")+Name+TEXT(".bin")))) return false;
    FMemoryReader R(Bytes);
    ANSICHAR Magic[4]={};
    uint32 Version=0,Count=0,Total=0;
    float Size=1;
    R.Serialize(Magic,4);
    R<<Version<<Count<<Total;
    if (R.IsError() || FMemory::Memcmp(Magic,"MENU",4) || Version!=1 || !Count || Count>512 || Total!=Scenes) return false;
    Place=MenuScene::Read(R);
    R<<Size;
    for (uint32 I=0;I<Count;++I) if (!MenuScene::Read(R,Bones.AddDefaulted_GetRef())) return false;
    TArray<FClip> Read;
    for (uint32 I=0;I<Total;++I)
    {
        FClip& Clip=Read.AddDefaulted_GetRef();
        uint32 Frames=0,Objects=0,Moving=0;
        if (!MenuScene::Read(R,Clip.Name) || Clip.Name!=MenuScene::Names[I]) return false;
        R<<Frames<<Clip.Hz<<Objects<<Moving;
        if (R.IsError() || Frames<2 || Frames>4096 || !Objects || Objects>2 || Moving>Count || Clip.Hz<=0) return false;
        Clip.Frames=Frames;
        Clip.Objects=Objects;
        MenuScene::Read(R,Clip.Moving,Moving);
        for (const uint16 Bone : Clip.Moving) if (Bone>=Count) return false;
        for (uint32 B=0;B<Count;++B) Clip.Rest.Add(MenuScene::Read(R));
        MenuScene::Read(R,Clip.Pelvis,Frames);
        MenuScene::Read(R,Clip.Turns,Frames*Moving*4);
        for (uint32 T=0;T<Frames*Objects;++T) Clip.Things.Add(MenuScene::Read(R));
        MenuScene::Read(R,Clip.Hand,Frames);
        if (R.IsError()) return false;
    }
    Clips=MoveTemp(Read);
    return true;
}

AShadyportMenuScene::AShadyportMenuScene()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickGroup=TG_PrePhysics;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Set"));
    RootComponent->SetMobility(EComponentMobility::Movable);
}

void AShadyportMenuScene::BeginPlay()
{
    Super::BeginPlay();
    SetActorLocation(MenuScene::Origin);
    bool bOk=false;
    // It joins the world in Tick, once its meshes are ready.
    ULevelStreamingDynamic::FLoadLevelInstanceParams Basement(GetWorld(),TEXT("/Game/Shadyport/Maps/MenuBasement"),FTransform(MenuScene::Origin));
    Basement.bInitiallyVisible=false;
    Level=ULevelStreamingDynamic::LoadLevelInstance(Basement,bOk);
    if (!bOk) UE_LOG(LogTemp,Warning,TEXT("SHADYPORT_MENU basement missing"));
}

void AShadyportMenuScene::EndPlay(const EEndPlayReason::Type Reason)
{
    Show(false);
    Super::EndPlay(Reason);
}

int32 AShadyportMenuScene::NextScene() const
{
    // All five pass before any repeats, and the same one never comes twice in a row.
    FString Saved;
    int32 Last=INDEX_NONE;
    GConfig->GetString(MenuScene::Section,TEXT("Bag"),Saved,GGameUserSettingsIni);
    GConfig->GetInt(MenuScene::Section,TEXT("Last"),Last,GGameUserSettingsIni);
    TArray<int32> Bag;
    for (const TCHAR C : Saved) if (C>='0' && C<'0'+Scenes) Bag.AddUnique(C-'0');
    if (Bag.IsEmpty())
    {
        for (int32 I=0;I<Scenes;++I) Bag.Insert(I,FMath::RandRange(0,I));
        if (Bag[0]==Last) Bag.Swap(0,FMath::RandRange(1,Scenes-1));
    }
    const int32 Next=Bag[0];
    Bag.RemoveAt(0);
    Saved.Reset();
    for (const int32 I : Bag) Saved.AppendInt(I);
    GConfig->SetString(MenuScene::Section,TEXT("Bag"),*Saved,GGameUserSettingsIni);
    GConfig->SetInt(MenuScene::Section,TEXT("Last"),Next,GGameUserSettingsIni);
    return Next;
}

bool AShadyportMenuScene::Missing() const
{
    return HasActorBegunPlay() && (!IsValid(Level) || Level->GetLevelStreamingState()==ELevelStreamingState::FailedToLoad);
}

UCameraComponent* AShadyportMenuScene::View() const { return Camera ? Camera->GetCameraComponent() : nullptr; }

// The body and the hair are nearly all of it. What is not here still loads in Enter.
TArray<FSoftObjectPath> AShadyportMenuScene::Needs()
{
    using namespace ShadyportStreet;
    TArray<FSoftObjectPath> Out;
    if (!Available()) return Out;
    const FLook Now=Read();
    const FString Folder=TEXT("/Game/Shadyport/People/Street/");
    const auto Add=[&Out](const FString& Path)
    {
        if (FPackageName::DoesPackageExist(Path)) Out.Add(FSoftObjectPath(Path+TEXT(".")+FPackageName::GetShortName(Path)));
    };
    const bool bRaven=Now[Sex]==1 && RavenAvailable(),bHush=!bRaven && IsHush(Now);
    Add(Folder+(bRaven ? RavenMeshName : bHush ? HushMeshName : TEXT("SK_Street_M")));
    // The body starts in this pose. The hair stays last: the opening looks at it.
    Add(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle"));
    if (bRaven && !Now[HideHair]) Add(RavenCutPath(RavenCutAvailable(Now[Cut]) ? Now[Cut] : 0));
    if (bHush && HushCutAvailable(Now[Cut]-1)) 
    {
        const FString Locks=Folder+TEXT("Hair/SM_")+HushCuts[Now[Cut]-1].Id;
        Add(FPackageName::DoesPackageExist(Locks) ? Locks : Folder+TEXT("Hair/")+HushCuts[Now[Cut]-1].Id);
    }
    return Out;
}

void AShadyportMenuScene::Enter(int32 Fixed)
{
    Scene=Fixed>=0 && Fixed<Scenes ? Fixed : NextScene();
    Clock=0;
    Dress();
    Furnish();
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_MENU scene=%s body=%s"),MenuScene::Names[Scene],*Body.File);
}

void AShadyportMenuScene::Dress()
{
    bDressed=false;
    if (!ShadyportStreet::Available()) return;
    Look=ShadyportStreet::Read();
    Pieces=StreetFitting::Read();
    if (!Rig)
    {
        Rig=ShadyportStreet::Spawn(*this);
        Rig->bForceMipStreaming=true;
        Rig->SetForcedLOD(1);
        Rig->AddTickPrerequisiteActor(this);
        Rig->RegisterOnBoneTransformsFinalizedDelegate(FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateUObject(this,&AShadyportMenuScene::Follow));
    }
    ShadyportStreet::Apply(*Rig,Look);
    StreetFitting::Dress(*Rig,Look,Pieces);
    const USkeletalMesh* Mesh=Rig->GetSkeletalMeshAsset();
    if (!Mesh) return;
    // Each body has its own solved motion. The other men share one, and the object follows their hand.
    const FString Name=Mesh->GetName();
    if (!Body.Load(Name==ShadyportStreet::RavenMeshName ? TEXT("Raven") : Name==ShadyportStreet::HushMeshName ? TEXT("Hush") : TEXT("Street")) && !Body.Load(TEXT("Street")))
    {
        UE_LOG(LogTemp,Warning,TEXT("SHADYPORT_MENU motion missing for %s"),*Name);
        return;
    }
    if (!Cast<UShadyportMenuPose>(Rig->GetAnimInstance()))
    {
        Rig->SetAnimationMode(EAnimationMode::AnimationBlueprint);
        Rig->SetAnimInstanceClass(UShadyportMenuPose::StaticClass());
    }
    MeshBones.Reset();
    for (const FName Bone : Body.Bones) MeshBones.Add(Mesh->GetRefSkeleton().FindBoneIndex(Bone));
    Rig->SetRelativeLocationAndRotation(Body.Place.GetLocation(),Body.Place.GetRotation());
    Rig->PrestreamTextures(30.f,true);
    Rig->SetVisibility(bShown,true);
    bDressed=true;
}

UStaticMeshComponent* AShadyportMenuScene::Thing(const FString& Path,bool bShadow)
{
    auto* Item=NewObject<UStaticMeshComponent>(this);
    Item->SetMobility(EComponentMobility::Movable);
    Item->SetupAttachment(RootComponent);
    Item->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*(TEXT("/Game/Shadyport/")+Path)));
    Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Item->SetCastShadow(bShadow);
    Item->SetVisibility(bShown);
    Item->bForceMipStreaming=true;
    Item->RegisterComponent();
    return Item;
}

void AShadyportMenuScene::Furnish()
{
    for (UStaticMeshComponent* Item : Held) if (Item) Item->DestroyComponent();
    Held.Reset();
    if (bDressed) switch (Scene)
    {
    case Pistol: for (const TCHAR* Part : {TEXT("Fixed"),TEXT("Piece")}) Held.Add(Thing(FString(TEXT("Equipment/Weapons/DesertHawk/SM_DesertHawk_"))+Part,true)); break;
    // A long gun beside the head would black out half the face under the hard side light.
    case Rifle: for (const TCHAR* Part : {TEXT("Fixed"),TEXT("Piece")}) Held.Add(Thing(FString(TEXT("Equipment/Weapons/KA47/SM_KA47_"))+Part,false)); break;
    case Shoulder: for (const TCHAR* Part : {TEXT("Fixed"),TEXT("Piece")}) Held.Add(Thing(FString(TEXT("Equipment/Weapons/R880/SM_R880_"))+Part,false)); break;
    case Grenade: Held.Add(Thing(TEXT("Caldera/Tremor_HD"),true)); break;
    default: Held.Add(Thing(TEXT("Equipment/Cash/SM_CashBrick"),true)); break;
    }
    if (!bReady || !Level->GetLoadedLevel()) return;
    // The chair and the bags of the other scenes stay hidden.
    for (AActor* Item : Level->GetLoadedLevel()->Actors)
        if (Item && !Item->Tags.IsEmpty() && !Item->Tags[0].ToString().StartsWith(TEXT("Map")) &&
            !Item->Tags[0].ToString().StartsWith(TEXT("Phone")) && !Item->Tags[0].ToString().StartsWith(TEXT("Guild")) && !Item->Tags[0].ToString().StartsWith(TEXT("Store")) &&
            !Item->Tags[0].ToString().StartsWith(TEXT("Settings")) && !Item->Tags[0].ToString().StartsWith(TEXT("File")) && !Item->Tags[0].ToString().StartsWith(TEXT("Shelf")))
            Item->SetActorHiddenInGame(!Item->ActorHasTag(MenuScene::Names[Scene]));
}

void AShadyportMenuScene::Show(bool bShow)
{
    if (bShow==bShown || (bShow && !bReady)) return;
    bShown=bShow;
    auto* Player=GetWorld()->GetFirstPlayerController();
    if (Rig) Rig->SetVisibility(bShow,true);
    for (UStaticMeshComponent* Item : Held) if (Item) Item->SetVisibility(bShow);
    if (bShow)
    {
        if (bDressed)
        {
            // The first picture already has the pose.
            Seat();
            Rig->TickAnimation(0,false);
            Rig->RefreshBoneTransforms();
        }
        // Sun, sky and fog of the studio reach everywhere: they are off while the basement is on screen.
        for (TActorIterator<AActor> It(GetWorld());It;++It)
        {
            if (*It==this || It->GetLevel()==Level->GetLoadedLevel()) continue;
            It->ForEachComponent<USceneComponent>(false,[this](USceneComponent* Part)
            {
                if (Part->IsVisible() && (Part->IsA<ULightComponentBase>() || Part->IsA<UExponentialHeightFogComponent>() ||
                    Part->IsA<USkyAtmosphereComponent>() || Part->IsA<UVolumetricCloudComponent>()))
                {
                    Part->SetVisibility(false);
                    Dimmed.Add(Part);
                }
            });
        }
        if (Player)
        {
            Before=Player->GetViewTarget();
            Player->SetViewTarget(Camera);
            if (Player->PlayerCameraManager) Player->PlayerCameraManager->SetGameCameraCutThisFrame();
        }
    }
    else
    {
        for (const auto& Part : Dimmed) if (Part.IsValid()) Part->SetVisibility(true);
        Dimmed.Reset();
        if (Player && Before.IsValid())
        {
            Player->SetViewTarget(Before.Get());
            if (Player->PlayerCameraManager) Player->PlayerCameraManager->SetGameCameraCutThisFrame();
        }
    }
    // The lights of the set rest while nobody sees it.
    if (IsValid(Level) && Level->GetLoadedLevel())
        for (AActor* Item : Level->GetLoadedLevel()->Actors)
            if (Item) Item->ForEachComponent<USceneComponent>(false,[bShow](USceneComponent* Part)
            {
                if (Part->IsA<ULightComponentBase>() || Part->IsA<UExponentialHeightFogComponent>()) Part->SetVisibility(bShow);
            });
    if (bShow) Lamps();
}

// The room goes down while the lamp over the bench strikes; the second lamp follows the chosen destination.
void AShadyportMenuScene::Lamps()
{
    using namespace ShadyportWorldMap;
    // The same two lamps serve the map, the phone, the key cabinet, the store, the panel, the police file and the shelf: only one of them can be open.
    const bool bShelf=Shelf.Fly>Dossier.Fly,bFile=!bShelf && Dossier.Fly>0;
    const bool bSettings=Settings.Fly>FMath::Max(FMath::Max3(Map.Fly,Phone.Fly,Guild.Fly),Store.Fly);
    const bool bStore=!bSettings && Store.Fly>FMath::Max3(Map.Fly,Phone.Fly,Guild.Fly);
    const bool bGuild=!bSettings && !bStore && Guild.Fly>FMath::Max(Map.Fly,Phone.Fly),bPhone=!bSettings && !bStore && !bGuild && Phone.Fly>Map.Fly;
    const float Fly=bShelf ? Shelf.Fly : bFile ? Dossier.Fly : bSettings ? Settings.Fly : bStore ? Store.Fly : bGuild ? Guild.Fly : bPhone ? Phone.Fly : Map.Fly;
    // Entering: only the destination stays lit.
    const float Dark=Map.Entering==INDEX_NONE ? 1.f : 1.f-.92f*(1.f-FMath::Exp(-4.f*Map.Enter));
    const float Down=(1.f-.85f*FMath::SmoothStep(.62f,1.1f,Fly))*Dark;
    for (const FLamp& Lamp : Room) if (Lamp.Light.IsValid()) Lamp.Light->SetIntensity(Lamp.Power*Down);
    const auto Set=[](const FLamp& Lamp,float Part)
    {
        if (!Lamp.Light.IsValid()) return;
        Lamp.Light->SetIntensity(Lamp.Power*Part);
        Lamp.Light->SetVisibility(Part>0);
    };
    const auto Seat=[](const FLamp& Lamp,const FVector& Eye,const FVector& At,float Outer,float Inner,float Candela)
    {
        auto* Light=Cast<USpotLightComponent>(Lamp.Light.Get());
        if (!Light) return 0.f;
        Light->SetWorldLocationAndRotation(MenuScene::Origin+Eye,UKismetMathLibrary::FindLookAtRotation(Eye,At));
        Light->SetInnerConeAngle(Inner);
        Light->SetOuterConeAngle(Outer);
        // Part of the lamp's own power that gives this strength. In lumens a narrower cone is brighter by itself.
        const auto Spread=[](float Angle) { return 1-FMath::Cos(FMath::DegreesToRadians(Angle)); };
        const float Cone=Light->IntensityUnits==ELightUnits::Lumens ? Spread(Outer)/Spread(Lamp.Outer) : 1.f;
        return Candela/FMath::Max(1.e-6f,Lamp.Candela)*Cone;
    };
    if (bShelf)
    {
        // One hard lamp from the upper left and a small one on the chosen object, which goes to the hand with it.
        FBeam Hard,Small;
        LightShelf(Hard,Small);
        const float Lit=Strike(Fly-LampAt)*Shelf.Lit;
        const auto Far=[this,&Seat](const FLamp& Lamp,const FBeam& Beam)
        {
            return Seat(Lamp,Beam.Eye,Beam.At,Beam.Outer,Beam.Inner,Beam.Strength*FVector::DistSquared(Beam.Eye,Beam.At)*1.e-4*Key.Candela);
        };
        Set(Key,Lit*Far(Key,Hard));
        Set(Spot,Lit*Far(Spot,Small));
        return;
    }
    if (bFile)
    {
        // One hard lamp from the right, over the far edge of the folder.
        Set(Key,Strike(Fly-LampAt)*Seat(Key,{-138,436,194},{-60,410,78},22,8,1.05f*Key.Candela));
        Set(Spot,0);
        return;
    }
    if (bSettings)
    {
        // One hard lamp from the left shows the shut door on the way and strikes when the panel gets its power. Its face has its own light.
        const float Lit=FMath::Max(.45f*FMath::SmoothStep(.15f,.42f,Settings.At),Strike(Settings.Power));
        Set(Key,Lit*Seat(Key,{262,-236,263},{400.5,-121,163},19,6,3.2f*Key.Candela));
        Set(Spot,0);
        return;
    }
    if (bStore)
    {
        // One hard lamp over the case and a softer one from the other side, which goes to the weapon in the hand.
        const float Lit=Strike(Fly-LampAt),Hand=FMath::SmoothStep(0.f,1.f,Store.Hold);
        const FVector At=Camera->GetActorTransform().TransformPosition(FVector(StoreReach(),0,0))-MenuScene::Origin;
        Set(Key,Lit*(1-.75f*Hand)*Seat(Key,StoreAt({-115,62,156}),StoreAt({-21,2,13}),21,6,2.13f*Key.Candela));
        Set(Spot,Lit*Seat(Spot,StoreAt(FMath::Lerp(FVector(-132,-45,106),FVector(-150,-60,150),double(Hand))),FMath::Lerp(StoreAt({1,0,32}),At,double(Hand)),
            FMath::Lerp(19.f,26.f,Hand),FMath::Lerp(6.f,10.f,Hand),FMath::Lerp(.78f,1.2f,Hand)*Key.Candela));
        return;
    }
    if (bGuild)
    {
        // One hard lamp from the left. With something in the hand it goes down and the other one lights the hand.
        const float Lit=Strike(Fly-LampAt),Hand=FMath::SmoothStep(0.f,1.f,Guild.Hand);
        const FVector At=Camera->GetActorTransform().TransformPosition(FVector(MenuScene::Reach,0,0))-MenuScene::Origin;
        Set(Key,Lit*(1-.58f*Hand)*Seat(Key,{175,-462,250},{405,-400,152.5},19.5f,6,5.3f*Key.Candela));
        Set(Spot,Lit*Hand*Seat(Spot,{200,-435,215},At,20,8,.34f*Key.Candela));
        return;
    }
    if (bPhone)
    {
        // One hard lamp on the phone and a weaker one on the notepad, as in the approved picture.
        const float Lit=Strike(Fly-LampAt);
        Set(Key,Lit*Seat(Key,{375,88,195},{335,-1,78},17,6,1.3f*Key.Candela));
        Set(Spot,Lit*Seat(Spot,{375,108,175},{338.5,47.5,79},13,4.5f,.44f*Key.Candela));
        return;
    }
    for (const FLamp* Lamp : {&Key,&Spot})
        if (auto* Light=Cast<USpotLightComponent>(Lamp->Light.Get());Light && Light->OuterConeAngle!=Lamp->Outer)
        {
            Light->SetWorldTransform(Lamp->Place);
            Light->SetInnerConeAngle(Lamp->Inner);
            Light->SetOuterConeAngle(Lamp->Outer);
        }
    Set(Key,Strike(Fly-LampAt)*Dark);
    Set(Spot,Strike(FMath::Min(Fly-SpotAt,Map.Since)));
    if (Spot.Light.IsValid() && Map.Focus>=0 && Map.Focus<PlaceCount)
    {
        const FVector At=Places[Map.Focus],Eye=At+FVector(-34,52,68);
        Spot.Light->SetWorldLocationAndRotation(MenuScene::Origin+Eye,UKismetMathLibrary::FindLookAtRotation(Eye,At));
    }
}

const FPostProcessSettings* AShadyportMenuScene::Studio(ELightUnits& Units) const
{
    if (!bReady) return nullptr;
    for (const FLamp& Lamp : Room)
        if (const auto* Light=Cast<ULocalLightComponent>(Lamp.Light.Get()))
        {
            Units=Light->IntensityUnits;
            return &Camera->GetCameraComponent()->PostProcessSettings;
        }
    return nullptr;
}

void AShadyportMenuScene::Paper(UTexture* Picture)
{
    if (!Sheet || Written==Picture) return;
    Written=Picture;
    if (Picture) Sheet->SetTextureParameterValue(TEXT("Page"),Picture);
    else Sheet->ClearParameterValues();
}

// Key, handset, cord and the small lamp. Nothing is touched while nothing changes.
void AShadyportMenuScene::MovePhone()
{
    if (Bulb) Bulb->SetScalarParameterValue(TEXT("Glow"),.9f*Key.Candela*Phone.Glow);
    const float Call=Phone.Call;
    if (Call==Lifted || !Handset.IsValid() || !Button.IsValid()) return;
    Lifted=Call;
    const float Down=FMath::SmoothStep(.05f,.12f,Call)*(1-FMath::SmoothStep(.28f,.4f,Call)),Up=FMath::SmoothStep(.18f,1.03f,Call);
    Button->SetWorldLocation(ButtonRest+MenuScene::Press*Down);
    const FQuat Turn=FQuat::Slerp(FQuat::Identity,MenuScene::Turned,Up);
    Handset->SetWorldLocationAndRotation(HandsetRest.GetLocation()+MenuScene::Hook+MenuScene::HookWay*Up-Turn.RotateVector(MenuScene::Hook),
        Turn*HandsetRest.GetRotation());
    if (Cord) Cord->SetScalarParameterValue(TEXT("Lift"),Up);
}

void AShadyportMenuScene::GuildPaper(UTexture* Picture)
{
    if (Print.IsEmpty() || Printed==Picture) return;
    Printed=Picture;
    for (UMaterialInstanceDynamic* Ink : Print)
        if (Picture) Ink->SetTextureParameterValue(TEXT("Page"),Picture);
        else Ink->ClearParameterValues();
}

FTransform AShadyportMenuScene::GuildFrame(ShadyportGuildCabinet::EFrame Frame) const
{
    using namespace MenuScene;
    if (Frame==EGuildFrame::Hand)
    {
        // It comes up from below.
        const double Rise=1-Ease(Guild.Hand);
        return FTransform(FRotator(0,0,0),FVector(Reach,0,-21*Rise))*Camera->GetActorTransform();
    }
    const FTransform Wall(Origin+Cabinet);
    if (Frame==EGuildFrame::Cabinet) return Wall;
    const double Angle=FMath::Lerp(DoorShut,DoorOpen,FMath::SmoothStep(0.,1.,double(Guild.Door)));
    return FTransform(FRotator(0,-Angle,0),Hinge)*Wall;
}

// Door, papers and keys. Nothing is touched while the camera is with the character.
void AShadyportMenuScene::MoveGuild()
{
    using namespace ShadyportGuildCabinet;
    const bool bRests=Guild.Fly<=0;
    if ((bRests && bGuildRests) || GuildPart.Num()!=UE_ARRAY_COUNT(MenuScene::GuildParts)) return;
    bGuildRests=bRests;
    const FTransform Frames[]={GuildFrame(EFrame::Cabinet),GuildFrame(EFrame::Door),GuildFrame(EFrame::Hand)};
    const FTransform Mesh(MenuScene::Mesh);
    for (int32 I=0;I<GuildPart.Num();++I)
    {
        auto* Part=GuildPart[I].Get();
        if (!Part) continue;
        const auto& Kind=MenuScene::GuildParts[I];
        const bool bHand=Kind.Frame==EFrame::Hand,bString=bHand && !FCString::Strcmp(Kind.Tag,TEXT("GuildString"));
        const bool bOn=Kind.On==MenuScene::Always || (!bRests && (bHand ? Guild.Hand>0 && (!bString || Guild.bString) : (Guild.Parts&Kind.On)!=0));
        if (Part->IsVisible()!=bOn) Part->SetVisibility(bOn);
        if (!bOn || Kind.Frame==EFrame::Cabinet) continue;
        FTransform Place=Mesh;
        // The cardboard slides down the door and tips over.
        if (Guild.Fall>0 && Kind.On==PartCard)
            Place=Mesh*FTransform(FRotator(-34*Guild.Fall,0,7*Guild.Fall),FVector(-3-14*Guild.Fall,0,-135*FMath::Square(Guild.Fall)));
        Part->SetWorldTransform(Place*Frames[int32(Kind.Frame)]);
    }
    const auto Hang=[&](int32 Hook,float Turn)
    {
        const FHook& On=Hooks[Hook];
        return FTransform(FQuat(FVector::XAxisVector,-FMath::DegreesToRadians(Turn)),On.Place)*Frames[int32(On.Frame)];
    };
    for (int32 I=0;I<FMath::Max(Hung.Num(),Guild.Keys.Num());++I)
    {
        const bool bOn=!bRests && Guild.Keys.IsValidIndex(I);
        if (!Hung.IsValidIndex(I))
        {
            auto* Item=NewObject<UStaticMeshComponent>(this);
            Item->SetMobility(EComponentMobility::Movable);
            Item->SetupAttachment(RootComponent);
            Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Item->bForceMipStreaming=true;
            Item->RegisterComponent();
            Hung.Add(Item);
        }
        UStaticMeshComponent* Item=Hung[I];
        if (Item->IsVisible()!=bOn) Item->SetVisibility(bOn);
        if (!bOn) continue;
        const FHang& One=Guild.Keys[I];
        if (UStaticMesh* Shape=GuildKey[int32(One.Key)];Item->GetStaticMesh()!=Shape) Item->SetStaticMesh(Shape);
        FTransform Place=Hang(One.Hook,One.Turn);
        if (One.From!=INDEX_NONE && One.Way<1)
        {
            // From one hook to the other, over the edge of the door.
            FTransform Way;
            const float Along=FMath::SmoothStep(0.f,1.f,One.Way);
            Way.Blend(Hang(One.From,One.Turn),Place,Along);
            Way.AddToTranslation(FVector(-9,0,7)*FMath::Sin(UE_PI*Along));
            Place=Way;
        }
        Place=Mesh*Place;
        Place.SetScale3D(FVector(One.Size));
        Item->SetWorldTransform(Place);
    }
    // Leaving lets the keys go with the page.
    if (bRests)
    {
        for (UStaticMeshComponent* Item : Hung) Item->DestroyComponent();
        Hung.Reset();
    }
}

bool AShadyportMenuScene::Where(ShadyportGuildCabinet::ESpot Which,FBox2D& Box) const
{
    if (!bShown || !Camera || GuildPart.IsEmpty()) return false;
    const auto& Piece=ShadyportGuildCabinet::Spots[Which];
    const FTransform Frame=GuildFrame(Piece.Frame);
    Box=FBox2D(ForceInit);
    for (int32 I=0;I<4;++I)
    {
        FVector2D At;
        const FVector Corner=Piece.Place+FVector(0,Piece.Size.X*(I&1 ? .5 : -.5),Piece.Size.Y*(I&2 ? .5 : -.5));
        if (!Project(Frame.TransformPosition(Corner)-MenuScene::Origin,At)) return false;
        Box+=At;
    }
    return true;
}

bool AShadyportMenuScene::Project(const FVector& Place,FVector2D& At) const
{
    if (!bShown || !Camera) return false;
    const FVector Way=Camera->GetActorTransform().InverseTransformPositionNoScale(MenuScene::Origin+Place);
    if (Way.X<1) return false;
    At=FVector2D(640+640*Way.Y/Way.X/Slope,360-640*Way.Z/Way.X/Slope);
    return true;
}

// Adding the room with meshes still being built stops the picture until the last one is done.
void AShadyportMenuScene::Join()
{
    if (!IsValid(Level) || Level->GetShouldBeVisibleFlag() || !Level->GetLoadedLevel()) return;
#if WITH_EDITOR
    for (const AActor* Item : Level->GetLoadedLevel()->Actors)
    {
        const auto* Part=Item ? Item->FindComponentByClass<UStaticMeshComponent>() : nullptr;
        if (Part && Part->GetStaticMesh() && Part->GetStaticMesh()->IsCompiling()) return;
    }
#endif
    Level->SetShouldBeVisible(true);
}

void AShadyportMenuScene::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!bReady) Join();
    if (!bReady && IsValid(Level) && Level->IsLevelVisible() && Level->GetLoadedLevel())
    {
        GuildPart.SetNum(UE_ARRAY_COUNT(MenuScene::GuildParts));
        GuildKey.SetNum(UE_ARRAY_COUNT(MenuScene::GuildKeys));
        UMaterialInstanceDynamic* Ink=nullptr;
        for (AActor* Item : Level->GetLoadedLevel()->Actors)
        {
            if (auto* Lens=Cast<ACameraActor>(Item)) Camera=Lens;
            if (!Item) continue;
            for (int32 I=0;I<ShadyportWorldMap::PlaceCount;++I)
                if (Item->ActorHasTag(MenuScene::PlaceTags[I])) Places[I]=Item->GetActorLocation()-MenuScene::Origin;
            for (int32 I=0;I<ShadyportPhone::PointCount;++I)
                if (Item->ActorHasTag(MenuScene::PointTags[I])) Points[I]=Item->GetActorLocation()-MenuScene::Origin;
            if (auto* Part=Item->FindComponentByClass<UStaticMeshComponent>())
            {
                if (Item->ActorHasTag(TEXT("PhoneHandset"))) { Handset=Part; HandsetRest=Part->GetComponentTransform(); }
                else if (Item->ActorHasTag(TEXT("PhoneKey"))) { Button=Part; ButtonRest=Part->GetComponentLocation(); }
                else if (Item->ActorHasTag(TEXT("PhoneCord"))) Cord=Part->CreateDynamicMaterialInstance(0);
                else if (Item->ActorHasTag(TEXT("PhoneLamp"))) Bulb=Part->CreateDynamicMaterialInstance(0);
                else if (Item->ActorHasTag(TEXT("PhonePage"))) Sheet=Part->CreateDynamicMaterialInstance(0);
                FindStore(*Item,*Part);
                FindSettings(*Item,*Part);
                FindFile(*Item,*Part);
                FindShelf(*Item,*Part);
                for (int32 I=0;I<GuildPart.Num();++I)
                {
                    if (!Item->ActorHasTag(MenuScene::GuildParts[I].Tag)) continue;
                    GuildPart[I]=Part;
                    // All the papers share one material. The paint also shows the door under it.
                    const FString Name(MenuScene::GuildParts[I].Tag);
                    if (Name==TEXT("GuildPrintPaint")) Print.Add(Part->CreateDynamicMaterialInstance(0));
                    else if (Name.StartsWith(TEXT("GuildPrint")))
                    {
                        if (Ink) Part->SetMaterial(0,Ink);
                        else Print.Add(Ink=Part->CreateDynamicMaterialInstance(0));
                    }
                }
                for (int32 I=0;I<GuildKey.Num();++I)
                    if (Item->ActorHasTag(MenuScene::GuildKeys[I])) { GuildKey[I]=Part->GetStaticMesh(); Part->SetVisibility(false); }
            }
            auto* Light=Item->FindComponentByClass<ULightComponent>();
            if (!Light) continue;
            const auto Lamp=[Light]
            {
                const auto* Cone=Cast<USpotLightComponent>(Light);
                return FLamp{Light,Light->Intensity,Cone ? Cone->OuterConeAngle : 0,Cone ? Cone->InnerConeAngle : 0,
                    Light->ComputeLightBrightness()/10000,Light->GetComponentTransform()};
            };
            if (Item->ActorHasTag(TEXT("MapKey"))) Key=Lamp();
            else if (Item->ActorHasTag(TEXT("MapSpot"))) Spot=Lamp();
            // The point lights are only the faint fill of the room and stay.
            else if (Light->GetLightType()==LightType_Spot || Light->GetLightType()==LightType_Rect) Room.Add(Lamp());
        }
        bReady=Camera!=nullptr;
        // Not on screen yet: the set must not light the opening.
        bShown=true;
        Show(false);
        Furnish();
    }
    if (!Camera || !bShown) return;
    // Over the bench the character is behind the camera: it rests and costs nothing.
    const bool bThere=Map.There(),bAway=bThere || Phone.There() || Guild.There() || Store.There() || Settings.There() || Dossier.There() || Shelf.There();
    if (bDressed && Rig->IsVisible()==bAway)
    {
        Rig->SetVisibility(!bAway,true);
        for (UStaticMeshComponent* Item : Held) if (Item) Item->SetVisibility(!bAway);
    }
    // Without the characters installed the room is empty and only the camera moves.
    const double Length=bDressed ? Body.Clips[Scene].Frames/Body.Clips[Scene].Hz : 12.;
    if (!bAway) Clock=FMath::Fmod(Clock+FMath::Min(Dt,.1f),Length);
    if (bDressed && !bAway) Seat();
    Lamps();
    MovePhone();
    const double X=UE_DOUBLE_TWO_PI*Clock/Length;
    const FVector Rest(Scene==Cash ? -440 : -480,20,116), Aim(110,38,Scene==Cash ? 90 : 82);
    const FVector Start=Rest+FVector(5*FMath::Sin(X),4*FMath::Sin(X+1.2),1.5*FMath::Sin(2*X));
    // From the character to the chart in one curve through the room. At zero it is the picture of the menu.
    const double Way=MenuScene::Ease(Map.Fly/ShadyportWorldMap::Length),Left=1-Way;
    FVector Eye=Start*(Left*Left*Left)+FVector(-250,6,118)*(3*Left*Left*Way)+FVector(20,-205,205)*(3*Left*Way*Way)+MenuScene::Over*(Way*Way*Way);
    FVector Target=FMath::Lerp(Aim,MenuScene::Chart,FMath::SmoothStep(0.,1.,Way*1.12));
    // To the phone the camera also goes round the character, on the side of the map. From there one move leads to the notepad.
    const double Walk=MenuScene::Ease(Phone.Fly/ShadyportWorldMap::Length),Stay=1-Walk;
    const double Turned=MenuScene::Ease((Phone.Call-.28)/1.25);
    const FVector Desk=FMath::Lerp(MenuScene::Desk,MenuScene::Pad,Turned),DeskAim=FMath::Lerp(MenuScene::DeskAim,MenuScene::PadAim,Turned);
    if (Walk>0)
    {
        Eye=Eye*(Stay*Stay*Stay)+FVector(-250,6,118)*(3*Stay*Stay*Walk)+FVector(30,-280,215)*(3*Stay*Walk*Walk)+Desk*(Walk*Walk*Walk);
        Target=FMath::Lerp(Target,DeskAim,FMath::SmoothStep(0.,1.,Walk*1.12));
    }
    // The cabinet hangs on the same wall, left of the bench. The camera waits in front of the shut door and backs off as it opens.
    const double Go=MenuScene::Ease(Guild.Fly/ShadyportWorldMap::Length),Still=1-Go;
    const double Ajar=FMath::SmoothStep(0.,1.,double(Guild.Door)),Close=MenuScene::Ease(Guild.Near);
    const auto GuildShot=[&](auto Part) { return FMath::Lerp(FMath::Lerp(Part(MenuScene::GuildShut),Part(MenuScene::GuildOpen),Ajar),Part(MenuScene::GuildNear),Close); };
    const FVector GuildAim=GuildShot([](const auto& S) { return S.Aim; });
    if (Go>0)
    {
        Eye=Eye*(Still*Still*Still)+FVector(-250,6,118)*(3*Still*Still*Go)+FVector(20,-330,172)*(3*Still*Go*Go)+
            GuildShot([](const auto& S) { return S.Eye; })*(Go*Go*Go);
        Target=FMath::Lerp(Target,GuildAim,FMath::SmoothStep(0.,1.,Go*1.12));
    }
    // The case lies on its own bench, on the other side of the room.
    const double Deal=MenuScene::Ease(Store.Fly/ShadyportWorldMap::Length),Off=1-Deal;
    const FShot StoreNow=StoreShot(MenuScene::Ease(Store.Close));
    if (Deal>0)
    {
        Eye=Eye*(Off*Off*Off)+FVector(-250,6,118)*(3*Off*Off*Deal)+FVector(20,330,190)*(3*Off*Deal*Deal)+StoreNow.Eye*(Deal*Deal*Deal);
        Target=FMath::Lerp(Target,StoreNow.Aim,FMath::SmoothStep(0.,1.,Deal*1.12));
    }
    double Angle=FMath::Lerp(FMath::Lerp(FMath::Lerp(FMath::Lerp(36.,MenuScene::OverAngle,Way),FMath::Lerp(MenuScene::DeskAngle,MenuScene::PadAngle,Turned),Walk),
        GuildShot([](const auto& S) { return S.Angle; }),Go),StoreNow.Angle,Deal),Roll=0;
    // The police file lies on its own bench, nearer to the start than the store.
    const double Read=MenuScene::Ease(Dossier.Fly/ShadyportWorldMap::Length);
    FilmFile(Eye,Target,Angle,Read);
    const double Reach=MenuScene::Ease(Shelf.Fly/ShadyportWorldMap::Length);
    FilmShelf(Eye,Target,Angle,Reach);
    FilmSettings(Eye,Target,Roll,Angle);
    FRotator Turn=UKismetMathLibrary::FindLookAtRotation(Eye,Target);
    Turn.Roll+=Roll;
    // Over the chart the camera leans to the destination, and falls towards it on entering.
    const bool bEntering=Map.Entering!=INDEX_NONE;
    const FVector Lean=bThere ? (Places[Map.Focus]-MenuScene::Over)*(1-1/(bEntering ? 1.75 : 1.035)) : FVector::ZeroVector;
    Push=FMath::Lerp(Push,Lean,1-FMath::Exp(-(bEntering ? 1.9 : bThere ? 1.3 : 16.)*FMath::Min(Dt,.1f)));
    Eye+=Push;
    Camera->SetActorLocationAndRotation(MenuScene::Origin+Eye,Turn);
    auto* Lens=Camera->GetCameraComponent();
    // The layout keeps 16:9. A wider window shows more of the room instead of cropping the character.
    int32 W=0,H=0;
    if (const auto* Player=GetWorld()->GetFirstPlayerController()) Player->GetViewportSize(W,H);
    const double Wide=W>0 && H>0 ? FMath::Max(1.,double(W)/H/(16./9.)) : 1.;
    Slope=FMath::Tan(FMath::DegreesToRadians(Angle*.5));
    Lens->bOverrideAspectRatioAxisConstraint=true;
    Lens->SetAspectRatioAxisConstraint(EAspectRatioAxisConstraint::AspectRatio_MaintainXFOV);
    Lens->SetFieldOfView(FMath::RadiansToDegrees(2*FMath::Atan(Slope*Wide)));
    // The focus passes from the head to the paper and the lens closes until the whole chart is sharp.
    const FVector Head=bDressed ? Rig->GetSocketLocation(TEXT("head"))-MenuScene::Origin : FVector(55,20,116);
    const double Near=FVector::Dist(Rest,Head)+FVector::Dist(Eye,Head)-FVector::Dist(Start,Head);
    const double Focus=FMath::Lerp(Near,FVector::Dist(Eye,MenuScene::Chart),FMath::Min(1.,Way*1.5));
    Lens->PostProcessSettings.DepthOfFieldFocalDistance=FMath::Lerp(Focus,FVector::Dist(Eye,DeskAim),FMath::Min(1.,Walk*1.5));
    Lens->PostProcessSettings.DepthOfFieldFstop=1.6*FMath::Pow(7.,FMath::Max(FMath::Max3(Way,Walk,Go),Deal));
    if (Go>0)
    {
        // What is in the hand is sharp and the cabinet behind it is not.
        const double Hand=FMath::SmoothStep(0.,1.,double(Guild.Hand));
        const double Sharp=FMath::Lerp(double(Lens->PostProcessSettings.DepthOfFieldFocalDistance),FVector::Dist(Eye,GuildAim),FMath::Min(1.,Go*1.5));
        Lens->PostProcessSettings.DepthOfFieldFocalDistance=FMath::Lerp(Sharp,MenuScene::Reach,Hand);
        Lens->PostProcessSettings.DepthOfFieldFstop=FMath::Lerp(double(Lens->PostProcessSettings.DepthOfFieldFstop),5.,Hand);
    }
    if (Deal>0)
    {
        // The same rule for the weapon in the hand: the case behind it goes soft.
        auto& Picture=Lens->PostProcessSettings;
        const double Hand=FMath::SmoothStep(0.,1.,double(Store.Hold));
        const double Sharp=FMath::Lerp(double(Picture.DepthOfFieldFocalDistance),FVector::Dist(Eye,StoreNow.Aim),FMath::Min(1.,Deal*1.5));
        Picture.DepthOfFieldFocalDistance=FMath::Lerp(Sharp,StoreReach(),Hand);
        Picture.DepthOfFieldFstop=FMath::Lerp(double(Picture.DepthOfFieldFstop),4.5,Hand);
    }
    FocusSettings(Eye,Lens->PostProcessSettings);
    FocusFile(Eye,Lens->PostProcessSettings,Read);
    FocusShelf(Eye,Lens->PostProcessSettings,Reach);
    Sharpness=FMath::FInterpConstantTo(Sharpness,bSharp ? 1.f : 0.f,Dt,2.5f);
    if (Sharpness>0) Lens->PostProcessSettings.DepthOfFieldFstop*=FMath::Pow(24.f,FMath::SmoothStep(0.f,1.f,Sharpness));
    MoveGuild();
    MoveStore();
    MoveSettings();
    MoveFile();
    MoveShelf();
}

void AShadyportMenuScene::Seat()
{
    const FClip& Clip=Body.Clips[Scene];
    auto* Animation=Cast<UShadyportMenuPose>(Rig->GetAnimInstance());
    if (!Animation) return;
    const float At=Clock*Clip.Hz;
    const int32 From=FMath::Clamp(FMath::FloorToInt32(At),0,Clip.Frames-1),To=(From+1)%Clip.Frames;
    const float Mix=At-From;
    TArray<FTransform> Local=Clip.Rest;
    const auto Turn=[&Clip](int32 Frame,int32 Index)
    {
        const int16* Q=&Clip.Turns[(Frame*Clip.Moving.Num()+Index)*4];
        return FQuat(Q[0],Q[1],Q[2],Q[3]).GetNormalized();
    };
    for (int32 I=0;I<Clip.Moving.Num();++I)
        Local[Clip.Moving[I]].SetRotation(FQuat::FastLerp(Turn(From,I),Turn(To,I),Mix).GetNormalized());
    static const FName Pelvis(TEXT("pelvis"));
    if (const int32 Hips=Body.Bones.IndexOfByKey(Pelvis);Hips!=INDEX_NONE)
        Local[Hips].SetLocation(FVector(FMath::Lerp(Clip.Pelvis[From],Clip.Pelvis[To],Mix)));
    Animation->Pose.Reset();
    for (int32 I=0;I<Local.Num();++I)
        if (MeshBones[I]!=INDEX_NONE && !Body.Bones[I].ToString().StartsWith(TEXT("ik_"))) Animation->Pose.Emplace(MeshBones[I],Local[I]);
    if (Pieces&StreetFitting::Jacket) StreetFitting::Update(*Rig);
}

FTransform AShadyportMenuScene::ThingAt(const FClip& Clip,int32 Index) const
{
    const float At=Clock*Clip.Hz;
    const int32 From=FMath::Clamp(FMath::FloorToInt32(At),0,Clip.Frames-1),To=(From+1)%Clip.Frames;
    const FTransform &A=Clip.Things[From*Clip.Objects+Index],&B=Clip.Things[To*Clip.Objects+Index];
    return FTransform(FQuat::FastLerp(A.GetRotation(),B.GetRotation(),At-From).GetNormalized(),FMath::Lerp(A.GetLocation(),B.GetLocation(),double(At-From)));
}

// The body has moved: the objects go to the hand that is on screen.
void AShadyportMenuScene::Follow()
{
    if (!bDressed || Held.IsEmpty() || !Body.Clips.IsValidIndex(Scene)) return;
    const FClip& Clip=Body.Clips[Scene];
    const float At=Clock*Clip.Hz;
    const int32 From=FMath::Clamp(FMath::FloorToInt32(At),0,Clip.Frames-1),To=(From+1)%Clip.Frames;
    const FVector Solved(FMath::Lerp(Clip.Hand[From],Clip.Hand[To],At-From));
    const FVector Shift=Rig->GetSocketLocation(TEXT("hand_r"))-MenuScene::Origin-Solved;
    for (int32 I=0;I<Held.Num();++I)
    {
        FTransform Place=ThingAt(Clip,FMath::Min(I,Clip.Objects-1));
        Place.AddToTranslation(Shift);
        Held[I]->SetRelativeTransform(Place);
    }
}
