#if !UE_BUILD_SHIPPING
#include "ShadyportPlayerState.h"
#include "ShadyportRules.h"
#include "ShadyportCharacter.h"
#include "ShadyportCar.h"
#include "ShadyportBodyMesh.h"
#include "AnimationRuntime.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"
#include "Components/CapsuleComponent.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Rendering/SkeletalMeshLODRenderData.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkinWeightVertexBuffer.h"
#include "StaticMeshResources.h"
#include "ShadyportSkinSample.h"
#include "ShadyportTradeRules.h"
#include "ShadyportConsume.h"
#include "ShadyportShipyard.h"
#include "ShadyportConnection.h"
#include "ShadyportCaldera.h"

// -PoseSkin: the visible body's deformed skin (with its body morphs), every other frame, and the props it
// carries (weapon, backpack), for the collision check of Tests/skin.py: no body part may enter another,
// the ground or what it carries, beyond 1.2 cm of skin contact.
namespace ShadyportPoseSkin
{
    static void SaveProp(const UStaticMeshComponent& Part,const FString& Path)
    {
        const UStaticMesh* Mesh=Part.GetStaticMesh();
        const FStaticMeshRenderData* Data=Mesh ? Mesh->GetRenderData() : nullptr;
        if (!Data || !Data->LODResources.Num()) return;
        const FStaticMeshLODResources& Lod=Data->LODResources[0];
        if (!Lod.VertexBuffers.PositionVertexBuffer.GetVertexData()) return;
        FString Text;
        for (uint32 V=0;V<Lod.VertexBuffers.PositionVertexBuffer.GetNumVertices();++V)
        {
            const FVector3f P=Lod.VertexBuffers.PositionVertexBuffer.VertexPosition(V);
            Text+=FString::Printf(TEXT("v %f %f %f\n"),P.X,P.Y,P.Z);
        }
        const FIndexArrayView Index=Lod.IndexBuffer.GetArrayView();
        for (int32 I=0;I+2<Index.Num();I+=3) Text+=FString::Printf(TEXT("f %d %d %d\n"),Index[I],Index[I+1],Index[I+2]);
        FFileHelper::SaveStringToFile(Text,*Path);
    }
    void Dump(AShadyportCharacter& R,USkeletalMeshComponent& Body,const FString& Folder,const TCHAR* Case,int32 Design,double Age)
    {
        USkeletalMeshComponent* Worn=R.Ride && R.Ride->IsMotorcycle() ? &Body : nullptr;
        for (USceneComponent* Child : Body.GetAttachChildren())
            if (auto* Part=Cast<USkeletalMeshComponent>(Child); Part && Part->ComponentHasTag(TEXT("ShadyportStreet")) && Part->GetSkeletalMeshAsset()) Worn=Part;
        // Projects without the optional street skins render the driver directly.
        if (!Worn && Body.IsVisible() && Body.GetSkeletalMeshAsset() &&
            FParse::Param(FCommandLine::Get(),TEXT("PoseThrow"))) Worn=&Body;
        const FSkeletalMeshLODRenderData* Lod=Worn ? ShadyportSkinSample::Lod(*Worn) : nullptr;
        if (!Lod) return;
        const FSkinWeightVertexBuffer& Weights=*Worn->GetSkinWeightBuffer(0);
        const auto& Ref=Worn->GetSkeletalMeshAsset()->GetRefSkeleton();
        static const bool FullSkin=FParse::Param(FCommandLine::Get(),TEXT("PoseFullSkin"));
        const uint32 Every=(FullSkin || FCString::Strcmp(Case,TEXT("medkit"))==0 || FCString::Strcmp(Case,TEXT("wrap"))==0 || FCString::Strcmp(Case,TEXT("syringe"))==0 ||
            FCString::Strncmp(Case,TEXT("plate_"),6)==0) ? 1 : 3;
        TArray<FVector3f> Rest;
        ShadyportSkinSample::Bind(*Worn,Rest);
        const FString Base=Folder/TEXT("skin");
        if (!IFileManager::Get().FileExists(*(Base+TEXT("_topology.txt"))))
        {
            FString Text=FString::Printf(TEXT("bones %d\n"),Ref.GetRawBoneNum());
            for (int32 I=0;I<Ref.GetRawBoneNum();++I)
            {
                const FVector P=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,I).GetLocation();
                Text+=FString::Printf(TEXT("%s %d %f %f %f\n"),*Ref.GetBoneName(I).ToString(),Ref.GetRawParentIndex(I),P.X,P.Y,P.Z);
            }
            for (uint32 I=0;I<uint32(Rest.Num());I+=Every)
                Text+=FString::Printf(TEXT("v %d %f %f %f\n"),ShadyportSkinSample::Dominant(*Lod,Weights,I),Rest[I].X,Rest[I].Y,Rest[I].Z);
            FFileHelper::SaveStringToFile(Text,*(Base+TEXT("_topology.txt")));
        }
        TArray<FMatrix44f> Spaces;
        Worn->CacheRefToLocalMatrices(Spaces);
        TArray<FVector3f> Skin;
        // -PoseDrawn records the body exactly as rendered. Without it the skin can be off by up to 1.7 cm, because
        // the default matrices ignore the rest pose that the street body takes from its driver.
        static const bool bDrawn=FParse::Param(FCommandLine::Get(),TEXT("PoseDrawn"));
        ShadyportSkinSample::Skin(*Worn,Rest,Skin,Every,bDrawn);
        const FTransform Frame=Worn->GetComponentTransform();
        // The capsule hovers a little above the walkable floor; the skin is measured against the floor itself.
        const auto* Walk=R.GetCharacterMovement();
        const double Gap=Walk && Walk->CurrentFloor.bBlockingHit ? Walk->CurrentFloor.GetDistanceToFloor() : 0.;
        FVector Support=R.GetActorLocation()-FVector(0,0,R.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+Gap);
        // During flight the bottom of the capsule is not a contact surface.
        // Keep the conservative capsule estimate if the query misses.
        if (R.Ride && R.Ride->IsMotorcycle())
        {
            // A seated capsule follows the chassis (73 + 28 cm), not the road.
            // Sample the surface under the saddle independently of the boot IK.
            const FVector Seat=Frame.TransformPosition(FVector(0.,-22.,100.));
            FHitResult RoadHit;
            FCollisionQueryParams RoadQuery(SCENE_QUERY_STAT(RiderSkinFloor),false,&R);
            RoadQuery.AddIgnoredActor(R.Ride.Get());
            if (R.GetWorld()->LineTraceSingleByChannel(RoadHit,Seat,Seat-FVector(0.,0.,10000.),ECC_WorldStatic,RoadQuery))
            {
                Support=RoadHit.ImpactPoint;
                // The rider banks and pitches relative to the road. Record the plane
                // in mesh coordinates so each skin vertex has its own support height.
                const FVector N=Frame.InverseTransformVectorNoScale(RoadHit.ImpactNormal)*Frame.GetScale3D();
                const FString PlaneRow=FString::Printf(TEXT("%d %.9g %.9g %.9g %.9g %.9g\n"),
                    int32(Design),double(float(Age)),N.X,N.Y,N.Z,N|Frame.InverseTransformPosition(Support));
                FFileHelper::SaveStringToFile(PlaneRow,*(Base+TEXT("_road.txt")),
                    FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
            }
        }
        else if (Walk && Walk->IsFalling())
        {
            FHitResult Hit;
            FCollisionQueryParams Query(SCENE_QUERY_STAT(PoseSkinFloor),false,&R);
            if (R.GetWorld()->LineTraceSingleByChannel(Hit,R.GetActorLocation(),Support-FVector(0,0,10000),ECC_WorldStatic,Query))
                Support=Hit.ImpactPoint;
        }
        const FVector Floor=Frame.InverseTransformPosition(Support);
        // Everything visible the third person body carries: the held model and the backpack.
        TArray<const UStaticMeshComponent*> Carried;
        TArray<USceneComponent*> Parts;
        Body.GetChildrenComponents(true,Parts);
        for (const USceneComponent* Part : Parts)
            if (const auto* Mesh=Cast<UStaticMeshComponent>(Part); Mesh && Mesh->GetStaticMesh() && Mesh->IsVisible() && !Mesh->bOnlyOwnerSee)
                Carried.Add(Mesh);
        TArray<uint8> Bytes;
        const auto Name=[&](const FString& Text,int32 Size)
        {
            TArray<ANSICHAR> Fixed; Fixed.SetNumZeroed(Size);
            FCStringAnsi::Strncpy(Fixed.GetData(),TCHAR_TO_ANSI(*Text),Size);
            Bytes.Append(reinterpret_cast<const uint8*>(Fixed.GetData()),Size);
        };
        const auto Floats=[&](std::initializer_list<float> Values){ for (float V : Values) Bytes.Append(reinterpret_cast<const uint8*>(&V),sizeof(float)); };
        Name(Case,16);
        Floats({float(Design),float(Age),float(Floor.Z),float(Carried.Num())});
        for (const UStaticMeshComponent* Part : Carried)
        {
            const FString Id=Part->GetStaticMesh()->GetName();
            if (!IFileManager::Get().FileExists(*(Folder/(TEXT("prop_")+Id+TEXT(".txt"))))) SaveProp(*Part,Folder/(TEXT("prop_")+Id+TEXT(".txt")));
            Name(Id,32);
            const FTransform Held=Part->GetComponentTransform().GetRelativeTransform(Frame);
            const FVector L=Held.GetLocation(), S=Held.GetScale3D(); const FQuat Q=Held.GetRotation();
            Floats({float(L.X),float(L.Y),float(L.Z),float(Q.X),float(Q.Y),float(Q.Z),float(Q.W),float(S.X),float(S.Y),float(S.Z)});
        }
        Floats({float(Skin.Num())});
        Bytes.Append(reinterpret_cast<const uint8*>(Skin.GetData()),Skin.Num()*sizeof(FVector3f));
        Floats({float(Spaces.Num())});
        for (const FMatrix44f& M : Spaces) for (int32 Row=0;Row<4;++Row) for (int32 Col=0;Col<3;++Col) Floats({M.M[Row][Col]});
        FFileHelper::SaveArrayToFile(Bytes,*(Base+TEXT(".bin")),&IFileManager::Get(),FILEWRITE_Append);
        // A skinned part of the backpack (the duffel strap), as drawn. Read by Tests/duffel.py.
        for (USceneComponent* Part : Parts)
        {
            auto* Band=Cast<USkeletalMeshComponent>(Part);
            if (!Band || !Band->ComponentHasTag(TEXT("ShadyportWearPack")) || !Band->IsVisible() || !ShadyportSkinSample::Lod(*Band)) continue;
            TArray<FVector3f> Bound, Drawn;
            ShadyportSkinSample::Bind(*Band,Bound);
            ShadyportSkinSample::Skin(*Band,Bound,Drawn,1,true);
            const FTransform3f Place(Band->GetComponentTransform().GetRelativeTransform(Frame));
            for (FVector3f& P : Drawn) P=Place.TransformPosition(P);
            TArray<uint8> Strap;
            const float Count=float(Drawn.Num());
            Strap.Append(reinterpret_cast<const uint8*>(&Count),sizeof(float));
            Strap.Append(reinterpret_cast<const uint8*>(Drawn.GetData()),Drawn.Num()*sizeof(FVector3f));
            FFileHelper::SaveArrayToFile(Strap,*(Folder/TEXT("strap.bin")),&IFileManager::Get(),FILEWRITE_Append);
        }
    }
}

// -ShadyportPoseMotionTest [-PoseShots=<folder>]: with a weapon in hand, both shoulders stay inside
// the range of a human collar in every gait, and fast WASD reversals never spin or snap the body.
struct FShadyportPoseMotionTest
{
    enum EInput : int32 { Still=0, W=1, S=2, A=4, D=8, Sprint=16, Aim=32, Slow=64, Low=128 };
    struct FCase { const TCHAR* Name; int32 Input; };

    static void Drive(AShadyportCharacter& R,int32 Input)
    {
        if (Input&W) R.Forward();
        if (Input&S) R.Backward();
        if (Input&A) R.Left();
        if (Input&D) R.Right();
        if (bool(Input&Sprint)!=R.bShiftHeld) { if (Input&Sprint) R.Run(); else R.Walk(); }
        if (bool(Input&Aim)!=R.bAiming) { if (Input&Aim) R.StartAim(); else R.EndAim(); }
        if (bool(Input&Low)!=bool(R.bIsCrouched)) { if (Input&Low) R.Duck(); else R.Stand(); }
    }

    // -PoseLowFire: crouched, three spaced shots with every weapon, on both shoulders, still, walking, strafing and
    // looking up and down. Logs the body every frame for Tests/low_fire.py. -PoseWeapon=<design> limits it to one weapon.
    static void LowFire(AShadyportCharacter& R)
    {
        struct FLowCase { const TCHAR* Name; int32 Input; double Pitch; };
        static const FLowCase Cases[]={{TEXT("still"),Low,0.},{TEXT("walk"),Low|W,0.},{TEXT("strafe"),Low|A,0.},{TEXT("up"),Low,30.},{TEXT("down"),Low,-30.},
            {TEXT("reload"),Low,0.},{TEXT("reload_walk"),Low|W,0.}};
        static constexpr int32 Count=UE_ARRAY_COUNT(Cases);
        static const FVector Start(-14200,-11500,3598);
        static int32 Step=0, Fired=0, Shot=0;
        static double At=-1;
        static bool bReady=false;
        static FString Shots, SkinFolder;
        static int32 Only=INDEX_NONE;
        static TWeakObjectPtr<ACameraActor> Lens;
        auto* PC=Cast<AShadyportPlayerController>(R.GetController());
        const double Now=R.GetWorld()->GetTimeSeconds();
        if (!PC || Now<2.) return;
        if (!bReady)
        {
            bReady=true;
            FParse::Value(FCommandLine::Get(),TEXT("PoseWeapon="),Only);
            FParse::Value(FCommandLine::Get(),TEXT("PoseShots="),Shots);
            FParse::Value(FCommandLine::Get(),TEXT("PoseSkin="),SkinFolder);
            auto* Floor=R.GetWorld()->SpawnActor<AActor>();
            auto* Box=NewObject<UBoxComponent>(Floor);
            Floor->SetRootComponent(Box);
            Box->SetBoxExtent(FVector(9000,9000,20));
            Box->SetCollisionProfileName(TEXT("BlockAll"));
            Box->SetWorldLocation(Start-FVector(0,0,118));
            Box->RegisterComponent();
            Lens=R.GetWorld()->SpawnActor<ACameraActor>();
            Lens->GetCameraComponent()->SetFieldOfView(32);
            Lens->GetCameraComponent()->bConstrainAspectRatio=false;
        }
        const int32 Designs=Only==INDEX_NONE ? Shipyard::Count : 1;
        if (Step>=Designs*2*Count)
        {
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST PASS low_fire_capture"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        const int32 Design=Only==INDEX_NONE ? Step/(2*Count) : Only;
        const bool Left=(Step/Count)%2!=0;
        const FLowCase& Case=Cases[Step%Count];
        if (At<0)
        {
            At=Now; Fired=Shot=0;
            R.SetActorLocationAndRotation(Start,FRotator::ZeroRotator,false,nullptr,ETeleportType::ResetPhysics);
            R.GetCharacterMovement()->StopMovementImmediately();
            PC->SetControlRotation(FRotator(Case.Pitch,0,0));
        }
        if (R.DesignIndex()!=Design || !PC->FieldOwnsDesign(Design) || R.bHolstered) PC->EquipTestZoneItem(R,Design);
        R.PerspectiveOptions.ShoulderMode=Left ? ShadyportSettings::EShoulderMode::Left : ShadyportSettings::EShoulderMode::Right;
        const double Age=Now-At;
        const bool Reloading=FCString::Strncmp(Case.Name,TEXT("reload"),6)==0;
        // Full magazines for the shots, so no reload starts in between.
        if (!Reloading) { R.Charge=R.SpareCharge=R.Capacity(); }
        else if (Age>1.4 && !Fired)
        {
            Fired=1;
            R.Charge=R.SpareCharge=0;
            if (!R.Reserve()) PC->GrantFieldAmmo(ShadyportFieldGrid::AmmoOf(Design)-ShadyportFieldGrid::AmmoBase);
            R.Reload();
        }
        Drive(R,Case.Input);
        // A tap every .85 s, longer than the standing hold and than the slowest weapon's interval.
        if (!Reloading && Fired<3 && Age>1.4+.85*Fired) { PC->SetControlRotation(FRotator(Case.Pitch,0,0)); R.StartFire(); ++Fired; }
        else R.StopFire();
        auto* Body=CastChecked<UShadyportBodyMesh>(R.GetMesh());
        if (Age>1.1 && R.OuterProp)
        {
            const double Feet=R.GetActorLocation().Z-R.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
            const auto Bone=[&](const TCHAR* Name){ return Body->GetSocketLocation(Name); };
            const FTransform Held=R.OuterProp->GetComponentTransform();
            const FVector Barrel=R.OuterProp->GetForwardVector();
            const double Error=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Barrel,PC->GetControlRotation().Vector()),-1.,1.)));
            const FVector L=Held.InverseTransformPosition(Bone(TEXT("hand_l"))), H=Held.InverseTransformPosition(Bone(TEXT("hand_r"))), E=Held.InverseTransformPosition(Bone(TEXT("head")));
            UE_LOG(LogTemp,Display,TEXT("LOW_FIRE %s %d %d %.3f %d %.3f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f"),Case.Name,Design,int32(Left),Age,Fired,
                Body->WorldPoseWeight(),Bone(TEXT("head")).Z-Feet,Bone(TEXT("spine_05")).Z-Feet,Bone(TEXT("pelvis")).Z-Feet,R.MuzzlePoint().Z-Feet,Error,
                L.X,L.Y,L.Z,H.X,H.Y,H.Z,E.X,E.Y,E.Z);
            if (!SkinFolder.IsEmpty() && GFrameCounter%4==0)
                ShadyportPoseSkin::Dump(R,*Body,SkinFolder,*(FString(Case.Name)+(Left ? TEXT("_l") : TEXT(""))),Design,Age);
        }
        if (!Shots.IsEmpty() && Lens.IsValid())
        {
            const double Yaw=Shot%2 ? 35. : 90.;
            const FVector Focus=R.GetActorLocation()+FVector(0,0,12);
            const FVector Eye=R.GetActorLocation()+FRotator(0,Yaw,0).RotateVector(FVector(400,0,35));
            Lens->SetActorLocationAndRotation(Eye,(Focus-Eye).Rotation());
            if (PC->GetViewTarget()!=Lens.Get()) PC->SetViewTarget(Lens.Get());
            // Before the first shot and while the hold is up, from the side and from the front.
            static const double Times[]={1.2,1.3,2.0,2.15};
            if (Shot<4 && Age>Times[Shot])
            {
                FScreenshotRequest::RequestScreenshot(Shots/FString::Printf(TEXT("%s_d%d%s_%d.png"),Case.Name,Design,Left ? TEXT("_l") : TEXT(""),Shot),false,false);
                ++Shot;
            }
        }
        if (Age>5. && !R.ReloadUntil) { ++Step; At=-1; }
    }

    // Angle between a bone and its rest direction, both seen from the chest.
    static double Strain(const USkeletalMeshComponent& Body,const TCHAR* From,const TCHAR* To)
    {
        const auto& Ref=Body.GetSkeletalMeshAsset()->GetRefSkeleton();
        const auto Bind=[&](const TCHAR* Name)
            { return FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Ref.FindBoneIndex(Name)); };
        const auto Live=[&](const TCHAR* Name){ return Body.GetSocketTransform(Name,RTS_Component); };
        const TCHAR* Chest=TEXT("spine_05");
        const FVector Rest=Bind(Chest).GetRotation().UnrotateVector(Bind(To).GetLocation()-Bind(From).GetLocation());
        const FVector Now=Live(Chest).GetRotation().UnrotateVector(Live(To).GetLocation()-Live(From).GetLocation());
        return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Rest.GetSafeNormal(),Now.GetSafeNormal()),-1.,1.)));
    }

    // -PoseRepair: the 6 s car repair (agy's Clay Graph clip), forced on the local runner without a car.
    // Pass 0 films it in profile in third person and records, every frame, the hands relative to the
    // shoulders (POSE_REPAIR) and, with -PoseSkin=<folder>, the skin for Tests/skin.py and Tests/amplitudes.py.
    // Pass 1 shows the same use from the player's shoulder camera. -PoseShots=<folder> takes the key frames of both passes.
    static void RepairTick(AShadyportCharacter& R)
    {
        static const FVector Start(-14200,-11500,3598);
        static TWeakObjectPtr<AShadyportCar> TestCar;
        static const bool WithCar=FParse::Param(FCommandLine::Get(),TEXT("PoseRepairCar"));
        static constexpr double Lead=.4, Use=6.;
        static int32 Pass=0, Shot=0;
        static double At=-1;
        static TWeakObjectPtr<ACameraActor> Lens;
        static FString Folder, SkinFolder;
        auto* PC=Cast<APlayerController>(R.GetController());
        const double Now=R.GetWorld()->GetTimeSeconds();
        if (!PC || Pass>1 || Now<2.) return;
        if (At<0)
        {
            FParse::Value(FCommandLine::Get(),TEXT("PoseShots="),Folder);
            FParse::Value(FCommandLine::Get(),TEXT("PoseSkin="),SkinFolder);
            auto* Floor=R.GetWorld()->SpawnActor<AActor>();
            auto* Box=NewObject<UBoxComponent>(Floor);
            Floor->SetRootComponent(Box);
            Box->SetBoxExtent(FVector(9000,9000,20));
            Box->SetCollisionProfileName(TEXT("BlockAll"));
            Box->SetWorldLocation(Start-FVector(0,0,118));
            Box->SetMobility(EComponentMobility::Static);
            Box->RegisterComponent();
            Lens=R.GetWorld()->SpawnActor<ACameraActor>();
            if (WithCar)
            {
                const FVector Centre=Start+FVector(AShadyportCar::FleetExtent(0).X+R.GetCapsuleComponent()->GetScaledCapsuleRadius()+2.,0.,73.-98.);
                TestCar=R.GetWorld()->SpawnActor<AShadyportCar>(Centre,FRotator(0.,180.,0.));
                if (!TestCar.IsValid()) { UE_LOG(LogTemp,Error,TEXT("Repair fixture failed to spawn")); FPlatformMisc::RequestExit(false); return; }
                TestCar->SetActorTickEnabled(false);
                TestCar->bRepairHood=true;
            }
            Lens->GetCameraComponent()->SetFieldOfView(32);
            Lens->GetCameraComponent()->bConstrainAspectRatio=false;
        }
        const auto Begin=[&]()
        {
            At=Now; Shot=0;
            if (FParse::Param(FCommandLine::Get(),TEXT("PoseRepairLeft")))
                R.PerspectiveOptions.ShoulderMode=ShadyportSettings::EShoulderMode::Left;
            R.SetActorLocationAndRotation(Start,FRotator::ZeroRotator,false,nullptr,ETeleportType::ResetPhysics);
            R.GetCharacterMovement()->StopMovementImmediately();
            PC->SetControlRotation(FRotator::ZeroRotator);
        };
        if (At<0) Begin();
        R.Utility=0;
        // Profile from the runner's right, framed on the hands and the bent back.
        if (Pass==0 && Lens.IsValid())
        {
            static const bool WristView=FParse::Param(FCommandLine::Get(),TEXT("PoseRepairWrist"));
            const FVector Look=R.GetActorLocation()+(WristView ? FVector(44,14,2) : FVector(45,0,10));
            static const bool CaseView=FParse::Param(FCommandLine::Get(),TEXT("PoseRepairCase"));
            if (WristView) Lens->GetCameraComponent()->SetFieldOfView(15);
            const FVector Offset=WristView ? FVector(25,190,20) : FVector(0,-330,25);
            if (CaseView)
            {
                const FVector Eye(-110,165,80);
                Lens->SetActorLocationAndRotation(Start+FVector(0,55,-86)+Eye,(-Eye).Rotation());
            }
            else Lens->SetActorLocationAndRotation(Look+Offset,(-Offset).Rotation());
            if (PC->GetViewTarget()!=Lens.Get()) PC->SetViewTarget(Lens.Get());
        }
        else if (PC->GetViewTarget()!=&R) PC->SetViewTarget(&R);
        // The trade tick ends a use it did not start, so the use is set again every frame.
        // UpdateRig runs before the skeletal mesh tick. The visible bones and
        // attachments still represent the previous request, including the last frame.
        static double RequestedAge=-1.;
        const double Age=RequestedAge;
        RequestedAge=Now-At-Lead;
        if (TestCar.IsValid())
            TestCar->UpdateHood(0.f,false,float(FMath::Clamp(FMath::Min(RequestedAge/.95,(Use+.72-RequestedAge)/.72),0.,1.)));
        R.ConsumeStart=At+Lead;
        R.ConsumeEnd=R.ConsumeStart+Use;
        R.Consuming=RequestedAge>=0. && RequestedAge<Use ? uint8(ShadyportTrade::RepairKit) : 0;
        if (Age>=0. && Age<Use && Pass==0)
        {
            auto* Body=CastChecked<UShadyportBodyMesh>(R.GetMesh());
            const FQuat Frame(FVector::UpVector,FMath::DegreesToRadians(-Body->ShownTurn()));
            const auto Near=[&](const TCHAR* Bone,const TCHAR* From)
            {
                return Frame.RotateVector(Body->GetBoneLocation(Bone,EBoneSpaces::ComponentSpace)-Body->GetBoneLocation(From,EBoneSpaces::ComponentSpace));
            };
            const FVector Hr=Near(TEXT("hand_r"),TEXT("clavicle_r")), Hl=Near(TEXT("hand_l"),TEXT("clavicle_l"));
            const auto Want=ShadyportConsume::Body(ShadyportConsume::EGesture::Repair,ShadyportConsume::HandProgress(ShadyportTrade::RepairKit,0.,Use,Age),Age);
            // The driving skeleton's arm and the right hand in the frame of ShadyportConsume::FBody
            // (component space from the midpoint of the upper arms), to check the targets are within reach.
            const FVector Ua=Body->GetBoneLocation(TEXT("upperarm_r"),EBoneSpaces::ComponentSpace);
            const FVector Mid=(Ua+Body->GetBoneLocation(TEXT("upperarm_l"),EBoneSpaces::ComponentSpace))*.5;
            const FVector Hand=Body->GetBoneLocation(TEXT("hand_r"),EBoneSpaces::ComponentSpace);
            const double Arm=FVector::Dist(Ua,Body->GetBoneLocation(TEXT("lowerarm_r"),EBoneSpaces::ComponentSpace))+
                FVector::Dist(Body->GetBoneLocation(TEXT("lowerarm_r"),EBoneSpaces::ComponentSpace),Hand);
            const FVector Rel=Hand-Mid;
            UE_LOG(LogTemp,Display,TEXT("POSE_REPAIR t=%.4f want_r=%.1f,%.1f,%.1f bow=%.1f hand_r=%.2f,%.2f,%.2f hand_l=%.2f,%.2f,%.2f arm=%.1f reach=%.1f body_r=%.1f,%.1f,%.1f shoulder_r=%.1f,%.1f,%.1f"),
                Age,Want.Right.X,Want.Right.Y,Want.Right.Z,Want.Bow,Hr.X,Hr.Y,Hr.Z,Hl.X,Hl.Y,Hl.Z,Arm,FVector::Dist(Ua,Hand),Rel.X,Rel.Y,Rel.Z,
                (Ua-Mid).X,(Ua-Mid).Y,(Ua-Mid).Z);
            if (!SkinFolder.IsEmpty()) ShadyportPoseSkin::Dump(R,*Body,SkinFolder,TEXT("repair"),0,Age);
        }
        // Key frames: the lean in, the five strokes of the clip (deepest point of the right hand) and the way out.
        static const double Keys[]={.4,.667,1.25,1.75,3.333,4.25,5.167,5.6};
        if (!Folder.IsEmpty() && Shot<int32(UE_ARRAY_COUNT(Keys)) && Age>=Keys[Shot])
        {
            FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("repair_%s_%d_%04d.png"),
                Pass==0 ? TEXT("profile") : TEXT("shoulder"),Shot,int32(Keys[Shot]*1000.)),false,false);
            ++Shot;
        }
        if (Age<Use+.4) return;
        if (++Pass<=1) { RequestedAge=-1.; Begin(); return; }
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST PASS repair_pose"));
        FPlatformMisc::RequestExit(false);
    }

    // Forced visual fixture only. Inventory and interruptions are exercised separately.
    static void PlateTick(AShadyportCharacter& R)
    {
        static int32 Pass=0, Frame=0;
        static double Start=-1.;
        static FVector Origin;
        static FString Shots, Skin;
        static TWeakObjectPtr<ACameraActor> Camera;
        static bool Valid=true;
        // -PoseSupply=<trade id> -PoseSupplySeconds=<s> films another supply the same way.
        static int32 Supply=ShadyportTrade::Plate;
        static double Use=ShadyportRules::PlateSeconds;
        static const TCHAR* Views[]={TEXT("front"),TEXT("side"),TEXT("shoulder")};
        auto* PC=Cast<APlayerController>(R.GetController());
        const double Now=R.GetWorld()->GetTimeSeconds();
        if (!PC || Now<3. || Pass>=6) return;
        if (Start<0.)
        {
            if (!Pass)
            {
                Origin=R.GetActorLocation();
                FParse::Value(FCommandLine::Get(),TEXT("PoseShots="),Shots);
                FParse::Value(FCommandLine::Get(),TEXT("PoseSkin="),Skin);
                FParse::Value(FCommandLine::Get(),TEXT("PoseSupply="),Supply);
                FParse::Value(FCommandLine::Get(),TEXT("PoseSupplySeconds="),Use);
                Camera=R.GetWorld()->SpawnActor<ACameraActor>();
                if (!Camera.IsValid()) { FPlatformMisc::RequestExit(false); return; }
                Camera->GetCameraComponent()->bConstrainAspectRatio=false;
                Camera->GetCameraComponent()->SetFieldOfView(34.f);
            }
            R.SetActorLocationAndRotation(Origin,FRotator::ZeroRotator,false,nullptr,ETeleportType::ResetPhysics);
            R.GetCharacterMovement()->StopMovementImmediately();
            PC->SetControlRotation(FRotator::ZeroRotator);
            Start=Now+.8;
            Frame=0;
        }
        const bool Moving=Pass>=3;
        const int32 View=Pass%3;
        Drive(R,Moving ? W : Still);
        const double Age=Now-Start;
        R.ConsumeStart=Start;
        R.ConsumeEnd=Start+Use;
        R.Consuming=Age>=0. && Now<R.ConsumeEnd ? uint8(Supply) : 0;
        if (View!=2 && Camera.IsValid())
        {
            // -PoseFace films the head and the hand up close.
            static const bool bFace=FParse::Param(FCommandLine::Get(),TEXT("PoseFace"));
            const FVector Offset=(View ? FVector(0,-320,18) : FVector(320,0,18))*(bFace ? .36 : 1.);
            const FVector Aim=bFace ? R.GetMesh()->GetBoneLocation(TEXT("head"))+FVector(5,0,-6) : R.GetActorLocation()+FVector(15,0,24);
            Camera->SetActorLocationAndRotation(Aim+Offset,(-Offset).Rotation());
            if (PC->GetViewTarget()!=Camera.Get()) PC->SetViewTarget(Camera.Get());
        }
        else if (PC->GetViewTarget()!=&R) PC->SetViewTarget(&R);
        if (Age<-.2) return;
        const FString Case=FString::Printf(TEXT("plate_%s_%s"),Moving ? TEXT("run") : TEXT("idle"),Views[View]);
        const double Speed=R.GetVelocity().Size2D();
        if (Age>.2 && Age<1.8 && (Moving ? Speed<10. : Speed>10.)) Valid=false;
        if (!Shots.IsEmpty())
            FScreenshotRequest::RequestScreenshot(Shots/FString::Printf(TEXT("%s_%04d.png"),*Case,Frame),false,false);
        if (!Skin.IsEmpty() && !View)
            if (auto* Body=Cast<UShadyportBodyMesh>(R.GetMesh()))
                ShadyportPoseSkin::Dump(R,*Body,Skin,*Case,R.DesignIndex(),Age);
        UE_LOG(LogTemp,Display,TEXT("POSE_PLATE %s frame=%d t=%.5f speed=%.1f"),*Case,Frame,Age,Speed);
        ++Frame;
        if (Age<Use+.25) return;
        Valid &= Frame>=20;
        Start=-1.;
        if (++Pass==6)
        {
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST %s plate_capture"),Valid ? TEXT("PASS") : TEXT("FAIL"));
            FPlatformMisc::RequestExit(false);
        }
    }

#include "ShadyportShellReloadTest.inl"

    static void Tick(AShadyportCharacter& R)
    {
        static const bool bMedkit=FParse::Param(FCommandLine::Get(),TEXT("PoseMedkit"));
        if (bMedkit)
        {
            static double Start=-1.;
            static FString Skin,Shots;
            static int32 Shot=0,Speed=0,Supply=ShadyportTrade::MedicKit;
            static double Seconds=5.;
            const double Now=R.Clock();
            if (!R.GetController() || R.GetWorld()->GetTimeSeconds()<2.) return;
            if (Start<0.)
            {
                FParse::Value(FCommandLine::Get(),TEXT("PoseSkin="),Skin);
                FParse::Value(FCommandLine::Get(),TEXT("PoseShots="),Shots);
                FParse::Value(FCommandLine::Get(),TEXT("MedkitSpeed="),Speed);
                // -PoseSupply=<trade id> -PoseSupplySeconds=<s> films the same nine phases of another consumable.
                FParse::Value(FCommandLine::Get(),TEXT("PoseSupply="),Supply);
                FParse::Value(FCommandLine::Get(),TEXT("PoseSupplySeconds="),Seconds);
                Start=Now+.6;
            }
            const double Duration=Supply!=ShadyportTrade::MedicKit ? Seconds :
                FParse::Param(FCommandLine::Get(),TEXT("MedkitHeavy")) ? 5.5 : 5.;
            const double Age=Now-Start;
            R.ConsumeStart=Start;
            R.ConsumeEnd=Start+Duration;
            R.Consuming=Age>=0. && Age<Duration ? uint8(Supply) : 0;
            if (Speed>0)
            {
                R.GetCharacterMovement()->MaxWalkSpeed=Speed;
                R.AddMovementInput(R.GetActorForwardVector(),1.,true);
            }
            if (Age>=0. && Age<Duration && !Skin.IsEmpty())
                ShadyportPoseSkin::Dump(R,*R.GetMesh(),Skin,TEXT("medkit"),0,Age);
            static constexpr double Keys[]={.35,.85,1.55,2.1,2.8,3.55,4.27,4.75,5.25};
            if (Shot<UE_ARRAY_COUNT(Keys) && Age>=Keys[Shot]*Duration/5.)
            {
                int32 Visible=0;
                TInlineComponentArray<UStaticMeshComponent*> Parts(&R);
                for (auto* Part:Parts)
                    if (Part->GetName().StartsWith(TEXT("MedicKit")) && Part->IsVisible() && !Part->bHiddenInGame) ++Visible;
                UE_LOG(LogTemp,Display,TEXT("POSE_MEDKIT shot=%d age=%.3f speed=%.1f props=%d"),Shot,Age,R.GetVelocity().Size2D(),Visible);
                if (!Shots.IsEmpty()) FScreenshotRequest::RequestScreenshot(Shots/FString::Printf(TEXT("medkit_%02d.png"),Shot),false,false);
                ++Shot;
            }
            if (Age>Duration+.6) FPlatformMisc::RequestExit(false);
            return;
        }
        static const bool bPlateCapture=FParse::Param(FCommandLine::Get(),TEXT("PosePlate"));
        if (bPlateCapture) { PlateTick(R); return; }
        // Observe actual controller inputs without replacing the locomotion under test.
        static const bool bThrow=FParse::Param(FCommandLine::Get(),TEXT("PoseThrow"));
        if (bThrow)
        {
            static FString Folder;
            if (Folder.IsEmpty() && !FParse::Value(FCommandLine::Get(),TEXT("PoseSkin="),Folder)) return;
            // UpdateRig runs before the skeletal update. The readable buffer
            // still contains the previous tick, including its held prop.
            static TWeakObjectPtr<AShadyportCharacter> Owner;
            static const TCHAR* Phase=nullptr;
            static double SampleTime=0.;
            if (Phase && Owner.Get()==&R && R.GetMesh())
                ShadyportPoseSkin::Dump(R,*R.GetMesh(),Folder,Phase,R.DesignIndex(),SampleTime);
            Owner=&R;
            const double Now=R.Clock();
            Phase=R.WindingUp() ? TEXT("windup") : R.PreparingThrow() ? TEXT("aim") :
                R.Utility ? TEXT("hold") : Now-R.ThrowAt<.45 ? TEXT("release") : nullptr;
            SampleTime=R.WindingUp() ? Now-R.ThrowReleaseAt : Now-R.ThrowAt;
            return;
        }
        static const bool bRepair=FParse::Param(FCommandLine::Get(),TEXT("PoseRepair"));
        if (bRepair) { RepairTick(R); return; }
        static const bool bShells=FParse::Param(FCommandLine::Get(),TEXT("PoseShells"));
        if (bShells) { ShellTick(R); return; }
        // -PosePack=<1..5> wears a backpack for the whole run, as the market does.
        static int32 Pack=-1;
        if (Pack<0 && !FParse::Value(FCommandLine::Get(),TEXT("PosePack="),Pack)) Pack=0;
        if (Pack>0) if (auto* Identity=R.GetPlayerState<AShadyportPlayerState>()) Identity->MarketPack=uint8(Pack);
        static const FCase Cases[]={{TEXT("idle"),Still},{TEXT("run"),W},{TEXT("sprint"),W|Sprint},
            {TEXT("aim"),Aim},{TEXT("aim_fwd"),W|Aim},{TEXT("aim_left"),A|Aim},{TEXT("aim_right"),D|Aim},
            {TEXT("aim_back"),S|Aim},{TEXT("low"),Low},{TEXT("low_walk"),W|Low},{TEXT("reload"),Still}};
        // Alternate keys faster than the body can finish the turn.
        static const FCase Flips[]={{TEXT("flip_ad"),A|(D<<8)},{TEXT("flip_ws"),W|(S<<8)},
            {TEXT("flip_wd"),W|(D<<8)},{TEXT("flip_aim_ad"),A|Aim|((D|Aim)<<8)},{TEXT("flip_aim_ws"),W|Aim|((S|Aim)<<8)},
            {TEXT("flip_sprint_ad"),A|Sprint|((D|Sprint)<<8)}};
        static const bool Catalog=FParse::Param(FCommandLine::Get(),TEXT("PoseCatalog")) && FParse::Param(FCommandLine::Get(),TEXT("PoseLayerAB"));
        // -PoseWeapon=<design>: only that weapon, e.g. while fitting a new model to the hands.
        static int32 Only=INDEX_NONE;
        static const bool bOnly=FParse::Value(FCommandLine::Get(),TEXT("PoseWeapon="),Only) && Only>=0 && Only<Shipyard::Count;
        const int32 Profiles=bOnly ? 1 : Catalog ? Shipyard::Count+int32(UE_ARRAY_COUNT(Caldera::Active)) : 2;
        const int32 Poses=UE_ARRAY_COUNT(Cases)*2*Profiles, Total=Poses+UE_ARRAY_COUNT(Flips);
        static const FVector Start(-14200,-11500,3598);
        static const TCHAR* const Joints[]={TEXT("pelvis"),TEXT("spine_05"),TEXT("clavicle_l"),TEXT("clavicle_r"),
            TEXT("upperarm_l"),TEXT("upperarm_r"),TEXT("thigh_l"),TEXT("thigh_r"),TEXT("calf_l"),TEXT("calf_r")};
        static int32 Step=0, Shot=0, Switches=0, LastClip=-1, YawSign=0, YawTurns=0;
        static double At=-1, Worst[4]={}, LastYaw=0, LastRate=0, MaxRate=0, MaxJerk=0, Travel=0, Snap=0;
        static int32 SnapBone=0;
        static FQuat Last[UE_ARRAY_COUNT(Joints)];
        static bool Passed=true, HasLast=false, Asked=false;
        static TWeakObjectPtr<ACameraActor> Lens;
        static FString Folder;
        auto* PC=Cast<APlayerController>(R.GetController());
        const double Now=R.GetWorld()->GetTimeSeconds();
        if (!PC || Step>Total || Now<2.) return;
        if (At<0)
        {
            FParse::Value(FCommandLine::Get(),TEXT("PoseShots="),Folder);
            auto* Floor=R.GetWorld()->SpawnActor<AActor>();
            auto* Box=NewObject<UBoxComponent>(Floor);
            Floor->SetRootComponent(Box);
            Box->SetBoxExtent(FVector(9000,9000,20));
            Box->SetCollisionProfileName(TEXT("BlockAll"));
            Box->SetWorldLocation(Start-FVector(0,0,118));
            Box->SetMobility(EComponentMobility::Static);
            Box->RegisterComponent();
            auto* Plate=NewObject<UStaticMeshComponent>(Floor);
            Plate->SetupAttachment(Box);
            Plate->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Plate->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
            Plate->SetRelativeScale3D(FVector(180,180,.4));
            Plate->RegisterComponent();
            Lens=R.GetWorld()->SpawnActor<ACameraActor>();
            Lens->GetCameraComponent()->SetFieldOfView(32);
            Lens->GetCameraComponent()->bConstrainAspectRatio=false;
        }
        const auto Begin=[&]()
        {
            At=Now;
            Shot=Switches=YawSign=YawTurns=0; LastClip=-1; HasLast=Asked=false;
            LastRate=MaxRate=MaxJerk=Travel=Snap=0;
            for (double& V:Worst) V=0;
            R.SetActorLocationAndRotation(Start,FRotator::ZeroRotator,false,nullptr,ETeleportType::ResetPhysics);
            R.GetCharacterMovement()->StopMovementImmediately();
            PC->SetControlRotation(FRotator::ZeroRotator);
        };
        if (At<0) Begin();
        if (Step==Total)
        {
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST %s pose_motion"),Passed ? TEXT("PASS") : TEXT("FAIL"));
            ++Step;
            FPlatformMisc::RequestExit(false);
            return;
        }
        auto* Body=CastChecked<UShadyportBodyMesh>(R.GetMesh());
        R.Utility=0;
        static const bool Transitions=FParse::Param(FCommandLine::Get(),TEXT("PoseTransitions"));
        static int32 Kit=INDEX_NONE;
        static const bool OverrideKit=FParse::Value(FCommandLine::Get(),TEXT("PoseKit="),Kit) && Kit>=0 && Kit<=3;
        const bool Flip=Step>=Poses;
        const int32 Profile=bOnly ? Only : Flip ? 0 : (Step/UE_ARRAY_COUNT(Cases))%Profiles;
        const int32 Design=Profile<Shipyard::Count ? Profile : 1;
        if (Catalog || bOnly || FParse::Param(FCommandLine::Get(),TEXT("PoseBenchmark")))
        {
            // Use the TestZone's real equipment slot. Setting PrimaryDesign alone
            // would leave the character empty-handed for a stored weapon.
            auto* TestZone=CastChecked<AShadyportPlayerController>(PC);
            if (R.DesignIndex()!=Design || !TestZone->FieldOwnsDesign(Design) || (R.bHolstered && !(Transitions && Step%UE_ARRAY_COUNT(Cases)==0)))
            {
                if (!TestZone->EquipTestZoneItem(R,Design))
                {
                    UE_LOG(LogTemp,Error,TEXT("SHADYPORT_TEST FAIL pose_motion equip=%d"),Design);
                    FPlatformMisc::RequestExit(false);
                    return;
                }
            }
            if (Catalog)
            {
                R.Utility=Profile<Shipyard::Count ? 0 : Caldera::Active[Profile-Shipyard::Count]+1;
                if (auto* Identity=R.GetPlayerState<AShadyportPlayerState>()) Identity->MarketPack=Pack>0 ? Pack : 1+Profile%5;
                R.Pendant=OverrideKit ? FMath::Max(0,Kit-1) : Profile%3;
                R.AccessorySet=uint64(21*(OverrideKit ? Kit : 1+Profile%3))<<(6*Design);
            }
        }
        const bool Left=!Flip && int32(Step/UE_ARRAY_COUNT(Cases))>=Profiles;
        R.PerspectiveOptions.ShoulderMode=Left ? ShadyportSettings::EShoulderMode::Left : ShadyportSettings::EShoulderMode::Right;
        const int32 Index=Step%UE_ARRAY_COUNT(Cases);
        const FCase Walk={TEXT("walk"),W|Slow};
        const FCase& Case=Flip ? Flips[Step-Poses] : Transitions && Index==5 ? Walk : Cases[Index];
        // -PoseJumps: each case starts still and settles for Lead seconds after the teleport, so a jump
        // logged at t>=0 is a real transition of the game (idle into aim, crouch walk, weapon swap).
        static const bool bLead=FParse::Param(FCommandLine::Get(),TEXT("PoseJumps"));
        const double Lead=bLead ? .6 : 0.;
        const double Age=Now-At-Lead;
        // -PoseDraw: standing still, put the weapon away at 1 s and draw it again at 2 s, and log the body
        // every frame, to catch any jump when the draw hands over to the idle.
        static const bool bDraw=FParse::Param(FCommandLine::Get(),TEXT("PoseDraw"));
        // -PoseDraw: put the weapon away at 1 s and draw it again at 2.6 s, standing and running, with the
        // rifle and the pistol, on the right shoulder.
        const int32 InCase=Step%UE_ARRAY_COUNT(Cases);
        // Exercise the same key as the standalone TestZone comparison, once before the first run.
        static const bool LayerAB=FParse::Param(FCommandLine::Get(),TEXT("PoseLayerAB"));
        static const bool Benchmark=FParse::Param(FCommandLine::Get(),TEXT("PoseBenchmark"));
        static const bool Paired=Benchmark && LayerAB && !Catalog && FParse::Param(FCommandLine::Get(),TEXT("PoseBenchPairs"));
        static int32 Trial=0;
        if (Benchmark)
        {
            static double LastTime=FPlatformTime::Seconds();
            const double Sample=FPlatformTime::Seconds();
            if (Age>=1. && Age<2.2)
                UE_LOG(LogTemp,Display,TEXT("CARRY_FRAME %d %.5f trial=%d"),Step,(Sample-LastTime)*1000.,Trial);
            LastTime=Sample;
        }
        static int32 KeyStage=0;
        // Start on A, switch twice per sequence (ABBA) and leave each state
        // at least 0.7 seconds to settle before timing the same movement.
        if (LayerAB && (Paired ? (Trial==1 || Trial==3) : Step==0) && Age>.25 && KeyStage<2)
        {
            const bool Press=KeyStage++==0;
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Insert,Press ? IE_Pressed : IE_Released,Press ? 1.f : 0.f));
        }
        // The first quarter-second is still the other variant. Warm up
        // before starting the action clock, not during the first draw.
        static bool Warmed=false;
        if (Transitions && LayerAB && !Warmed)
        {
            if (KeyStage==2 && Age>.95) { Warmed=true; Begin(); }
            return;
        }
        const bool bDrawing=!Flip && ((bDraw && Step<2*int32(UE_ARRAY_COUNT(Cases)) && InCase<=2) || (Transitions && InCase==0 && Profile<Shipyard::Count));
        // -PoseJumps: the body every frame, relative to the pelvis, for Tests/pose_jumps.py to find any pose that
        // snaps from one frame to the next, in every case and every transition.
        static const bool bJumps=FParse::Param(FCommandLine::Get(),TEXT("PoseJumps"));
        if ((bJumps || bDrawing) && Now-At>(Lead>0. ? .35 : .05))
        {
            // Undo the turn the shown pose was given, not the facing offset: they differ while the runner turns.
            const FQuat Frame(FVector::UpVector,FMath::DegreesToRadians(-Body->ShownTurn()));
            const FVector Hip=Body->GetBoneLocation(TEXT("pelvis"),EBoneSpaces::ComponentSpace);
            const FVector Root=Frame.RotateVector(Hip-Body->GetComponentTransform().InverseTransformPosition(R.GetActorLocation()));
            FString Line=FString::Printf(TEXT(" pelvis=%.2f,%.2f,%.2f"),Root.X,Root.Y,Root.Z);
            for (const TCHAR* Bone : {TEXT("spine_05"),TEXT("head"),TEXT("clavicle_l"),TEXT("clavicle_r"),TEXT("lowerarm_l"),TEXT("hand_l"),
                TEXT("lowerarm_r"),TEXT("hand_r"),TEXT("calf_l"),TEXT("foot_l"),TEXT("calf_r"),TEXT("foot_r")})
            {
                const FVector P=Frame.RotateVector(Body->GetBoneLocation(Bone,EBoneSpaces::ComponentSpace)-Hip);
                Line+=FString::Printf(TEXT(" %s=%.2f,%.2f,%.2f"),Bone,P.X,P.Y,P.Z);
            }
            UE_LOG(LogTemp,Display,TEXT("POSE_JUMP %s%s d%d%s t=%.3f holstered=%d gesto=%d clip=%d ct=%.3f bl=%.3f%s"),Case.Name,bDrawing ? TEXT("_draw") : TEXT(""),Design,
                Left ? TEXT("_left") : TEXT(""),Age,int32(R.bHolstered),Body->HandGesture.Model,Body->Motion.Clip(),Body->Motion.ClipTime(),Body->Motion.BlendAge(),*Line);
            // -PoseFilm=<case>: one picture a frame of that case (design 0, right shoulder), to look at a jump.
            static FString Film;
            static const bool bFilm=FParse::Value(FCommandLine::Get(),TEXT("PoseFilm="),Film);
            if (bFilm && !Folder.IsEmpty() && !Left && Design==0 && Film==FString(Case.Name)+(bDrawing ? TEXT("_draw") : TEXT("")))
                FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("film_%s_%04d.png"),*Film,int32(Age*1000.)),false,false);
        }
        if (Age<0.)
        {
            Drive(R,0);
            return;
        }
        if (bDrawing && Age>1.)
        {
            static int32 DoneStep=-1, Done=0;
            if (DoneStep!=Step) { DoneStep=Step; Done=0; }
            if (Done==0 && !R.bHolstered) { R.SelectDesign(Design,true); if (R.bHolstered) Done=1; }
            else if (Done==1 && Age>2.6) { R.SelectDesign(Design); if (!R.bHolstered) Done=2; }
        }
        else if (R.DesignIndex()!=Design) R.SelectDesign(Design);
        // Uneven presses catch every phase of the stride. The first second settles the gait.
        const bool Second=Flip && Age>1. && FMath::Frac((Age-1.)/.46)<.5;
        static const bool TurnAtWall=FParse::Param(FCommandLine::Get(),TEXT("PoseTuckTurn")) &&
            FParse::Param(FCommandLine::Get(),TEXT("PoseTuck")) && FParse::Param(FCommandLine::Get(),TEXT("PoseSway"));
        if (TurnAtWall)
        {
            // Fixed view, short sideways steps and reversals beside the counter.
            const double T=FMath::Fmod(FMath::Max(0.,Age-1.6),1.2);
            const int32 Side=T<.16 ? A : T>=.60 && T<.76 ? D : 0;
            Drive(R,Side | ((Index==8 || (Age>2.5 && Age<3.6)) ? Low : 0));
        }
        // Beside a wall the crouched cases aim too: that is where the weapon has the least room.
        else Drive(R,(Flip ? (Second ? Case.Input>>8 : Case.Input&255) : Case.Input) |
            (FCString::Stristr(FCommandLine::Get(),TEXT("-PoseWall=")) && (Case.Input&Low) ? Aim : 0));
        // Feed the obstruction state into UpdateRig, keeping the TestZone clear for a full stride.
        static const bool TuckTest=FParse::Param(FCommandLine::Get(),TEXT("PoseTuck"));
        if (TuckTest)
        {
            static const bool LongHold=FParse::Param(FCommandLine::Get(),TEXT("PoseSway"));
            R.bTucked=Age>=1.05 && Age<(LongHold ? 5.65 : 1.85);
            // Aiming keeps the weapon up beside the obstacle; every other case folds it.
            const bool bFolded=R.TuckBlend>=.95f && R.OuterProp && R.OuterProp->IsVisible() &&
                R.OuterProp->GetForwardVector().Z<=-.45;
            const bool bRaised=R.TuckBlend<=.05f && R.OuterProp && R.OuterProp->IsVisible() &&
                R.OuterProp->GetForwardVector().Z>-.45;
            if (Age>1.3 && Age<1.75 && !(R.bAiming ? bRaised : bFolded))
            {
                UE_LOG(LogTemp,Error,TEXT("POSE_TUCK FAIL %s left=%d t=%.3f blend=%.3f"),Case.Name,Left,Age,R.TuckBlend);
                Passed=false;
            }
        }

        if (Lens.IsValid())
        {
            static const bool bBeside=FCString::Stristr(FCommandLine::Get(),TEXT("-PoseWall="))!=nullptr;
            static const double Orbit[]={bBeside ? 100. : 35.,bBeside ? -100. : 90.,bBeside ? 165. : 180.,bBeside ? 60. : -35.};
            const double Yaw=R.GetActorRotation().Yaw+Orbit[FMath::Min(Shot,3)];
            // -PoseHand frames the right hand on the grip from 45 cm instead of the whole body.
            static const bool bHand=FParse::Param(FCommandLine::Get(),TEXT("PoseHand"));
            const FVector Focus=bHand ? R.GetMesh()->GetSocketLocation(TEXT("hand_r"))+FVector(0,0,-8) : R.GetActorLocation()+FVector(0,0,12);
            const FVector Eye=bHand ? Focus+FRotator(-10,Yaw-90,0).RotateVector(FVector(45,0,0))
                : R.GetActorLocation()+FRotator(0,Yaw,0).RotateVector(FVector(430,0,45));
            Lens->SetActorLocationAndRotation(Eye,(Focus-Eye).Rotation());
            if (!Folder.IsEmpty() && PC->GetViewTarget()!=Lens.Get()) PC->SetViewTarget(Lens.Get());
        }
        // The reload starts late enough for the pictures to catch both hands on the weapon.
        if (FCString::Strcmp(Case.Name,TEXT("reload"))==0 && Age>.8 && !Asked)
        {
            Asked=true;
            R.Charge=R.SpareCharge=0;
            if (auto* Shooter=Cast<AShadyportPlayerController>(R.GetController()); Shooter && !R.Reserve())
                Shooter->GrantFieldAmmo(ShadyportFieldGrid::AmmoOf(R.DesignIndex())-ShadyportFieldGrid::AmmoBase);
            R.Reload();
        }
        // -PoseWall=<cm>: a real wall that far ahead of the body axis. A raised weapon must stay on this side of it.
        static float WallAt=0;
        static const bool bWall=FParse::Value(FCommandLine::Get(),TEXT("PoseWall="),WallAt);
        if (bWall)
        {
            static TWeakObjectPtr<UStaticMeshComponent> Wall;
            if (!Wall.IsValid())
            {
                auto* Screen=R.GetWorld()->SpawnActor<AActor>();
                Wall=NewObject<UStaticMeshComponent>(Screen);
                Wall->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
                Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                Wall->SetCollisionResponseToAllChannels(ECR_Ignore);
                Wall->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
                Screen->SetRootComponent(Wall.Get());
                Wall->SetRelativeScale3D(FVector(.04,1.6,2.2));
                Wall->RegisterComponent();
            }
            Wall->SetWorldLocation(R.GetActorLocation()+FVector(WallAt+2.,0,20));
            if (R.bAiming && Age>1.2 && R.OuterProp && R.OuterProp->GetStaticMesh())
            {
                // The real vertices: a box corner would add the depth of the magazine to the length of the barrel.
                double Tip=-1.e6;
                if (const auto* Data=R.OuterProp->GetStaticMesh()->GetRenderData(); Data && Data->LODResources.Num())
                {
                    const auto& Points=Data->LODResources[0].VertexBuffers.PositionVertexBuffer;
                    const FTransform Held=R.OuterProp->GetComponentTransform();
                    for (uint32 K=0;K<Points.GetNumVertices();K+=3)
                        Tip=FMath::Max(Tip,Held.TransformPosition(FVector(Points.VertexPosition(K))).X-R.GetActorLocation().X);
                }
                if (Tip<-1.e5) Passed=false;
                static int32 Told=-1;
                if (Told!=Step*2+int32(Tip>WallAt+1.))
                {
                    Told=Step*2+int32(Tip>WallAt+1.);
                    const FVector Hand=Body->GetSocketLocation(TEXT("hand_r"))-R.GetActorLocation();
                    UE_LOG(LogTemp,Display,TEXT("POSE_WALL %s %s d%d left=%d at=%.0f tip=%.1f drawn=%.1f hand=%.1f,%.1f,%.1f rise=%.0f tuck=%.2f"),
                        Tip>WallAt+1. ? TEXT("FAIL") : TEXT("OK"),Case.Name,Design,Left,WallAt,Tip,R.DrawIn,Hand.X,Hand.Y,Hand.Z,
                        R.OuterProp->GetForwardVector().Rotation().Pitch,R.TuckBlend);
                }
                if (Tip>WallAt+1.) Passed=false;
            }
        }
        const double Dt=R.GetWorld()->GetDeltaSeconds();
        if (Transitions && Age<=1. && Age>=0.)
        {
            static FString EarlyFolder;
            static const bool Early=FParse::Value(FCommandLine::Get(),TEXT("PoseSkin="),EarlyFolder);
            if (Early) ShadyportPoseSkin::Dump(R,*Body,EarlyFolder,*(FString(Case.Name)+(Left ? TEXT("_l") : TEXT(""))),Profile,Age);
        }
        if (Age>1.)
        {
            const double Now4[]={Strain(*Body,TEXT("clavicle_l"),TEXT("upperarm_l")),Strain(*Body,TEXT("clavicle_r"),TEXT("upperarm_r")),
                Strain(*Body,TEXT("upperarm_l"),TEXT("lowerarm_l")),Strain(*Body,TEXT("upperarm_r"),TEXT("lowerarm_r"))};
            for (int32 I=0;I<4;++I) Worst[I]=FMath::Max(Worst[I],Now4[I]);
            const double Yaw=Body->VisibleYaw();
            const FQuat Frame(FVector::UpVector,FMath::DegreesToRadians(-Body->FacingOffset()));
            for (int32 I=0;I<UE_ARRAY_COUNT(Joints);++I)
            {
                const FQuat Q=Frame*Body->GetSocketTransform(Joints[I],RTS_Component).GetRotation();
                if (HasLast)
                {
                    const double Step1=FMath::RadiansToDegrees(Q.AngularDistance(Last[I]))/Dt;
                    if (Step1>Snap) { Snap=Step1; SnapBone=I; }
                }
                Last[I]=Q;
            }
            if (HasLast)
            {
                const double Rate=FRotator::NormalizeAxis(Yaw-LastYaw)/Dt;
                MaxRate=FMath::Max(MaxRate,FMath::Abs(Rate));
                MaxJerk=FMath::Max(MaxJerk,FMath::Abs(Rate-LastRate)/Dt);
                Travel+=Rate*Dt;
                LastRate=Rate;
                Switches+=Body->Motion.Clip()!=LastClip;
            }
            // -PoseSway: head and shoulders relative to the pelvis, every frame, to measure how much they bob.
            if (!Flip && !Left && FParse::Param(FCommandLine::Get(),TEXT("PoseSway")))
            {
                const FVector Hip=Body->GetBoneLocation(TEXT("pelvis"),EBoneSpaces::ComponentSpace);
                const auto Near=[&](const TCHAR* Bone){ return Frame.RotateVector(Body->GetBoneLocation(Bone,EBoneSpaces::ComponentSpace)-Hip); };
                const FVector H=Near(TEXT("head")), L=Near(TEXT("clavicle_l")), Rc=Near(TEXT("clavicle_r"));
                UE_LOG(LogTemp,Display,TEXT("POSE_SWAY %s %d %.3f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f"),Case.Name,Design,Age,
                    H.X,H.Y,H.Z,L.X,L.Y,L.Z,Rc.X,Rc.Y,Rc.Z);
            }
            // -PoseSkin=<folder>: the skin for Tests/skin.py, without the screenshots of -PoseShots.
            static FString SkinFolder;
            static const bool bSkin=FParse::Value(FCommandLine::Get(),TEXT("PoseSkin="),SkinFolder);
            static const bool EveryFrame=FParse::Param(FCommandLine::Get(),TEXT("PoseEveryFrame"));
            if (bSkin && (EveryFrame || GFrameCounter%2==0))
                ShadyportPoseSkin::Dump(R,*Body,SkinFolder,*(FString(Case.Name)+(Left ? TEXT("_l") : TEXT(""))),Profile,Age);
            LastYaw=Yaw; HasLast=true;
            LastClip=Body->Motion.Clip();
            if (Flip && FParse::Param(FCommandLine::Get(),TEXT("PoseTrace")))
                UE_LOG(LogTemp,Display,TEXT("POSE_TRACE %s t=%.3f key=%d yaw=%.1f rate=%.0f vel=%.0f,%.0f clip=%d"),Case.Name,Age,int32(Second),
                    Yaw,LastRate,R.GetVelocity().X,R.GetVelocity().Y,LastClip);
        }
        if (bDrawing && Age<4.5) return;
        // A pending reload rejects the next draw. Finish it before changing profiles.
        if (Transitions && InCase==10 && Age<5. && (Age<3.5 || R.ReloadUntil)) return;
        if (!Folder.IsEmpty() && !bDrawing && Age>1.2+.17*Shot && Shot<(Flip ? 8 : 4))
        {
            FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("%s_d%d%s_%d.png"),Case.Name,Design,Left ? TEXT("_left") : TEXT(""),Shot),false,false);
            ++Shot;
            return;
        }
        if (Age<(Flip ? 4. : FParse::Param(FCommandLine::Get(),TEXT("PoseSway")) ? 6. : 2.2)) return;
        if (FParse::Param(FCommandLine::Get(),TEXT("PoseDump")) && !Flip && !Left && (Case.Input==Aim || Case.Input==Still))
        {
            const auto& Ref=Body->GetSkeletalMeshAsset()->GetRefSkeleton();
            for (int32 I=0;I<Ref.GetNum();++I)
            {
                const FTransform Bone=Body->GetBoneTransform(Ref.GetBoneName(I),RTS_Component);
                const FTransform Bind=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,I);
                const FVector P=Bone.GetLocation(), B=Bind.GetLocation();
                const FQuat Q=Bone.GetRotation(), C=Bind.GetRotation();
                UE_LOG(LogTemp,Display,TEXT("POSE_BONE %s %d %s %d %f %f %f %f %f %f %f %f %f %f %f %f %f %f"),Case.Name,Design,*Ref.GetBoneName(I).ToString(),
                    Ref.GetParentIndex(I),P.X,P.Y,P.Z,Q.X,Q.Y,Q.Z,Q.W,B.X,B.Y,B.Z,C.X,C.Y,C.Z,C.W);
            }
            // Visible right hand bones in the held model's own space, to check the grip against the weapon mesh.
            if (R.OuterProp && R.OuterProp->GetStaticMesh())
                for (USceneComponent* Child : Body->GetAttachChildren())
                    if (const auto* Worn=Cast<USkeletalMeshComponent>(Child); Worn && Worn->ComponentHasTag(TEXT("ShadyportStreet")) && Worn->GetSkeletalMeshAsset())
                    {
                        const FTransform Held=R.OuterProp->GetComponentTransform();
                        const auto& Own=Worn->GetSkeletalMeshAsset()->GetRefSkeleton();
                        for (int32 I=0;I<Own.GetRawBoneNum();++I)
                        {
                            const FString Name=Own.GetBoneName(I).ToString();
                            if (!Name.EndsWith(TEXT("_r")) || !(Name.StartsWith(TEXT("hand")) || Name.StartsWith(TEXT("index")) ||
                                Name.StartsWith(TEXT("middle")) || Name.StartsWith(TEXT("ring")) || Name.StartsWith(TEXT("pinky")) ||
                                Name.StartsWith(TEXT("thumb")) || Name.StartsWith(TEXT("lowerarm")))) continue;
                            const FVector P=Held.InverseTransformPosition(Worn->GetBoneLocation(Own.GetBoneName(I)));
                            UE_LOG(LogTemp,Display,TEXT("POSE_GRIP %s %d %s %s %f %f %f"),Case.Name,Design,*R.OuterProp->GetStaticMesh()->GetName(),*Name,P.X,P.Y,P.Z);
                        }
                        for (const TCHAR* Part : {TEXT("pelvis"),TEXT("thigh_r"),TEXT("spine_02")})
                        {
                            const FVector P=Held.InverseTransformPosition(Worn->GetBoneLocation(Part));
                            UE_LOG(LogTemp,Display,TEXT("POSE_GRIP %s %d %s %s %f %f %f"),Case.Name,Design,*R.OuterProp->GetStaticMesh()->GetName(),Part,P.X,P.Y,P.Z);
                        }
                    }
            // Rest pose of the worn street body, in its own component space.
            for (USceneComponent* Child : Body->GetAttachChildren())
                if (const auto* Worn=Cast<USkeletalMeshComponent>(Child); Worn && Worn->ComponentHasTag(TEXT("ShadyportStreet")) && Worn->GetSkeletalMeshAsset())
                {
                    const auto& Own=Worn->GetSkeletalMeshAsset()->GetRefSkeleton();
                    for (int32 I=0;I<Own.GetRawBoneNum();++I)
                    {
                        const FTransform Bind=FAnimationRuntime::GetComponentSpaceTransformRefPose(Own,I);
                        const FVector B=Bind.GetLocation();
                        const FQuat C=Bind.GetRotation();
                        UE_LOG(LogTemp,Display,TEXT("POSE_WORN %s %d %s %s %f %f %f %f %f %f %f"),Case.Name,Design,
                            *Worn->GetSkeletalMeshAsset()->GetName(),*Own.GetBoneName(I).ToString(),B.X,B.Y,B.Z,C.X,C.Y,C.Z,C.W);
                    }
                }
            // The held weapon in the body's component space, to rebuild the hand and grip elsewhere.
            if (const auto* Held=Cast<UStaticMeshComponent>(Body->HeldModel.Get()); Held && Held->GetStaticMesh())
            {
                const FTransform T=Held->GetRelativeTransform();
                const FVector P=T.GetLocation(), S=T.GetScale3D();
                const FQuat Q=T.GetRotation();
                UE_LOG(LogTemp,Display,TEXT("POSE_HELD %s %d %s %f %f %f %f %f %f %f %f %f %f"),Case.Name,Design,
                    *Held->GetStaticMesh()->GetPathName(),P.X,P.Y,P.Z,Q.X,Q.Y,Q.Z,Q.W,S.X,S.Y,S.Z);
            }
        }
        if (Paired)
        {
            const UStaticMesh* Actual=R.OuterProp && R.OuterProp->IsVisible() ? R.OuterProp->GetStaticMesh() : nullptr;
            UE_LOG(LogTemp,Display,TEXT("CARRY_MODEL step=%d trial=%d design=%d mesh=%s"),Step,Trial,Design,
                Actual ? *Actual->GetName() : TEXT("missing"));
        }
        const bool Ok=Worst[0]<30. && Worst[1]<30. && MaxRate<1000. && FMath::Abs(Travel)<400. && (!Flip || (Snap<2100. && Switches<16 && MaxJerk<20000.));
        Passed&=Ok;
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_POSE %s design=%d left=%d collar=%.1f/%.1f arm=%.1f/%.1f yaw_rate=%.0f yaw_accel=%.0f travel=%.0f switches=%d snap=%.0f@%s ok=%d"),
            Case.Name,Design,Left,Worst[0],Worst[1],Worst[2],Worst[3],MaxRate,MaxJerk,Travel,Switches,Snap,Joints[SnapBone],Ok);
        if (Paired)
        {
            KeyStage=0;
            Trial=(Trial+1)%4;
            if (Trial!=0) { Begin(); return; }
        }
        ++Step;
        if (TurnAtWall) Step=Step==1 ? 8 : Total;
        else if (TuckTest)
        {
            if (Step%UE_ARRAY_COUNT(Cases)==4) Step+=4;
            if (Step%UE_ARRAY_COUNT(Cases)==10) ++Step;
            if (Step==Poses) Step=Total;
        }
        if (Transitions && Step%UE_ARRAY_COUNT(Cases)==6)
            Step+=UE_ARRAY_COUNT(Cases)-(Profile<Shipyard::Count ? 7 : 6);
        if (Transitions && Step==Poses) Step=Total;
        if (LayerAB && !Transitions && Step%UE_ARRAY_COUNT(Cases)==5)
        {
            Step+=UE_ARRAY_COUNT(Cases)-5;
            if (Step==Poses) Step=Total;
        }
        // -PoseQuick stops after the rifle held low: idle, run and sprint on the right shoulder.
        if (Step==3 && FParse::Param(FCommandLine::Get(),TEXT("PoseQuick"))) Step=Total;
        Begin();
    }
};

namespace ShadyportPoseMotionTest
{
    void Tick(AShadyportCharacter& Runner){ FShadyportPoseMotionTest::Tick(Runner); }
    void LowFire(AShadyportCharacter& Runner){ FShadyportPoseMotionTest::LowFire(Runner); }
    void ShellNetwork(AShadyportCharacter& Runner){ FShadyportPoseMotionTest::ShellNetwork(Runner); }
    void ShellAmmo(AShadyportPlayerController& Control,AShadyportCharacter& Runner)
    {
        for (int32 I=0;I<4 && Runner.Reserve()<24;++I) Control.GrantFieldAmmo(ShadyportFieldGrid::AmmoOf(2)-ShadyportFieldGrid::AmmoBase);
        UE_LOG(LogTemp,Display,TEXT("SHELL_NET server ammo=%d reserve=%d"),Runner.Ammo(),Runner.Reserve());
    }
}
#endif
