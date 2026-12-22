#include "ShadyportMenuScene.h"
#include "ShadyportFitting.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LightComponent.h"
#include "Components/LocalLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetMathLibrary.h"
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
    Level=ULevelStreamingDynamic::LoadLevelInstanceBySoftObjectPtr(this,
        TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/Shadyport/Maps/MenuBasement.MenuBasement"))),MenuScene::Origin,FRotator::ZeroRotator,bOk);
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
    if (!Body.Load(Name==TEXT("SK_Raven") ? TEXT("Raven") : Name==TEXT("SK_Hush") ? TEXT("Hush") : TEXT("Street")) && !Body.Load(TEXT("Street")))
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
        if (Item && !Item->Tags.IsEmpty() && !Item->Tags[0].ToString().StartsWith(TEXT("Map")))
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
    const float Fly=Map.Fly;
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

bool AShadyportMenuScene::Where(int32 Place,FVector2D& At) const
{
    if (!bShown || !Camera || Place<0 || Place>=ShadyportWorldMap::PlaceCount) return false;
    const FVector Way=Camera->GetActorTransform().InverseTransformPositionNoScale(MenuScene::Origin+Places[Place]);
    if (Way.X<1) return false;
    At=FVector2D(640+640*Way.Y/Way.X/Slope,360-640*Way.Z/Way.X/Slope);
    return true;
}

void AShadyportMenuScene::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!bReady && IsValid(Level) && Level->IsLevelVisible() && Level->GetLoadedLevel())
    {
        for (AActor* Item : Level->GetLoadedLevel()->Actors)
        {
            if (auto* Lens=Cast<ACameraActor>(Item)) Camera=Lens;
            if (!Item) continue;
            for (int32 I=0;I<ShadyportWorldMap::PlaceCount;++I)
                if (Item->ActorHasTag(MenuScene::PlaceTags[I])) Places[I]=Item->GetActorLocation()-MenuScene::Origin;
            auto* Light=Item->FindComponentByClass<ULightComponent>();
            if (!Light) continue;
            if (Item->ActorHasTag(TEXT("MapKey"))) Key={Light,Light->Intensity};
            else if (Item->ActorHasTag(TEXT("MapSpot"))) Spot={Light,Light->Intensity};
            // The point lights are only the faint fill of the room and stay.
            else if (Light->GetLightType()==LightType_Spot || Light->GetLightType()==LightType_Rect) Room.Add({Light,Light->Intensity});
        }
        bReady=Camera!=nullptr;
        // Not on screen yet: the set must not light the opening.
        bShown=true;
        Show(false);
        Furnish();
    }
    if (!Camera || !bShown) return;
    // Over the bench the character is behind the camera: it rests and costs nothing.
    const bool bThere=Map.There();
    if (bDressed && Rig->IsVisible()==bThere)
    {
        Rig->SetVisibility(!bThere,true);
        for (UStaticMeshComponent* Item : Held) if (Item) Item->SetVisibility(!bThere);
    }
    // Without the characters installed the room is empty and only the camera moves.
    const double Length=bDressed ? Body.Clips[Scene].Frames/Body.Clips[Scene].Hz : 12.;
    if (!bThere) Clock=FMath::Fmod(Clock+FMath::Min(Dt,.1f),Length);
    if (bDressed && !bThere) Seat();
    Lamps();
    const double X=UE_DOUBLE_TWO_PI*Clock/Length;
    const FVector Rest(Scene==Cash ? -440 : -480,20,116), Aim(110,38,Scene==Cash ? 90 : 82);
    const FVector Start=Rest+FVector(5*FMath::Sin(X),4*FMath::Sin(X+1.2),1.5*FMath::Sin(2*X));
    // From the character to the chart in one curve through the room. At zero it is the picture of the menu.
    const double Way=MenuScene::Ease(Map.Fly/ShadyportWorldMap::Length),Left=1-Way;
    FVector Eye=Start*(Left*Left*Left)+FVector(-250,6,118)*(3*Left*Left*Way)+FVector(20,-205,205)*(3*Left*Way*Way)+MenuScene::Over*(Way*Way*Way);
    const FRotator Turn=UKismetMathLibrary::FindLookAtRotation(Eye,FMath::Lerp(Aim,MenuScene::Chart,FMath::SmoothStep(0.,1.,Way*1.12)));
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
    Slope=FMath::Tan(FMath::DegreesToRadians(FMath::Lerp(36.,MenuScene::OverAngle,Way)*.5));
    Lens->bOverrideAspectRatioAxisConstraint=true;
    Lens->SetAspectRatioAxisConstraint(EAspectRatioAxisConstraint::AspectRatio_MaintainXFOV);
    Lens->SetFieldOfView(FMath::RadiansToDegrees(2*FMath::Atan(Slope*Wide)));
    // The focus passes from the head to the paper and the lens closes until the whole chart is sharp.
    const FVector Head=bDressed ? Rig->GetSocketLocation(TEXT("head"))-MenuScene::Origin : FVector(55,20,116);
    const double Near=FVector::Dist(Rest,Head)+FVector::Dist(Eye,Head)-FVector::Dist(Start,Head);
    Lens->PostProcessSettings.DepthOfFieldFocalDistance=FMath::Lerp(Near,FVector::Dist(Eye,MenuScene::Chart),FMath::Min(1.,Way*1.5));
    Lens->PostProcessSettings.DepthOfFieldFstop=1.6*FMath::Pow(7.,Way);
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
    if (Pieces&StreetFitting::Jacket) StreetFitting::Update(*Rig,Look[ShadyportStreet::Sex]);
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
