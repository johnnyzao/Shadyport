#include "ShadyportMenuScene.h"
#include "ShadyportFitting.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LightComponentBase.h"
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
        if (Item && !Item->Tags.IsEmpty()) Item->SetActorHiddenInGame(!Item->ActorHasTag(MenuScene::Names[Scene]));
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
}

void AShadyportMenuScene::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!bReady && IsValid(Level) && Level->IsLevelVisible() && Level->GetLoadedLevel())
    {
        for (AActor* Item : Level->GetLoadedLevel()->Actors) if (auto* Lens=Cast<ACameraActor>(Item)) Camera=Lens;
        bReady=Camera!=nullptr;
        // Not on screen yet: the set must not light the opening.
        bShown=true;
        Show(false);
        Furnish();
    }
    if (!Camera || !bShown) return;
    // Without the characters installed the room is empty and only the camera moves.
    const double Length=bDressed ? Body.Clips[Scene].Frames/Body.Clips[Scene].Hz : 12.;
    Clock=FMath::Fmod(Clock+FMath::Min(Dt,.1f),Length);
    if (bDressed) Seat();
    const double X=UE_DOUBLE_TWO_PI*Clock/Length;
    const FVector Rest(Scene==Cash ? -440 : -480,20,116), Aim(110,38,Scene==Cash ? 90 : 82);
    const FVector Eye=Rest+FVector(5*FMath::Sin(X),4*FMath::Sin(X+1.2),1.5*FMath::Sin(2*X));
    Camera->SetActorLocationAndRotation(MenuScene::Origin+Eye,UKismetMathLibrary::FindLookAtRotation(Eye,Aim));
    auto* Lens=Camera->GetCameraComponent();
    // The layout keeps 16:9. A wider window shows more of the room instead of cropping the character.
    int32 W=0,H=0;
    if (const auto* Player=GetWorld()->GetFirstPlayerController()) Player->GetViewportSize(W,H);
    const double Wide=W>0 && H>0 ? FMath::Max(1.,double(W)/H/(16./9.)) : 1.;
    Lens->bOverrideAspectRatioAxisConstraint=true;
    Lens->SetAspectRatioAxisConstraint(EAspectRatioAxisConstraint::AspectRatio_MaintainXFOV);
    Lens->SetFieldOfView(FMath::RadiansToDegrees(2*FMath::Atan(FMath::Tan(FMath::DegreesToRadians(18.))*Wide)));
    if (bDressed) Lens->PostProcessSettings.DepthOfFieldFocalDistance=FVector::Dist(Rest+MenuScene::Origin,Rig->GetSocketLocation(TEXT("head")));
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
