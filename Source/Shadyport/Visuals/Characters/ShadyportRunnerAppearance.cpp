#include "ShadyportRunnerAppearance.h"

#include "AnimationRuntime.h"
#include "Camera/CameraComponent.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RotationMatrix.h"

namespace
{
    // Only the opt-in editor atelier polls this file. The packaged game keeps C2.
    struct FStudy
    {
        bool Active=false;
        int32 Revision=0;
        double NextRead=0;
        FDateTime Last;
        float HeadScale=.87f, Saturation=.78f, Contrast=1.09f, Gain=.91f;
        FString West=TEXT("168779"), East=TEXT("C75537"), Jacket=TEXT("263339"), Denim=TEXT("293339");
        bool Allowed() const
        {
#if WITH_EDITOR
            static const bool bRequested=FParse::Param(FCommandLine::Get(),TEXT("ShadyportAtelier"));
            return bRequested;
#else
            return false;
#endif
        }
        void Read()
        {
            if (!Allowed() || FPlatformTime::Seconds()<NextRead) return;
            NextRead=FPlatformTime::Seconds()+.55;
            const FString Path=FPaths::ProjectDir()/TEXT("Assets/Personagens/Atelier.ini");
            const auto Timestamp=IFileManager::Get().GetTimeStamp(*Path);
            if (Last==Timestamp) return;
            FConfigFile Data;
            Data.Read(Path);
            constexpr auto Key=TEXT("Shadyport.Atelier");
            if (!Data.GetBool(Key,TEXT("Active"),Active)) return;
            auto Channel=[&](const TCHAR* Name,FString& Colour){
                FString Value;
                if (Data.GetString(Key,Name,Value) && Value.Len()==6)
                {
                    for (TCHAR Letter: Value) if (!FChar::IsHexDigit(Letter)) return;
                    Colour=Value;
                }
            };
            Channel(TEXT("Poente"),West); Channel(TEXT("Nascente"),East);
            Channel(TEXT("Jacket"),Jacket); Channel(TEXT("Denim"),Denim);
            auto Numeric=[&](const TCHAR* Name,float& Value,float Min,float Max){
                float Input;
                if (Data.GetFloat(Key,Name,Input) && FMath::IsFinite(Input)) Value=FMath::Clamp(Input,Min,Max);
            };
            Numeric(TEXT("HeadScale"),HeadScale,.77f,1.08f);
            Numeric(TEXT("Saturation"),Saturation,.4f,1.2f);
            Numeric(TEXT("Contrast"),Contrast,.8f,1.2f);
            Numeric(TEXT("Gain"),Gain,.7f,1.2f);
            Last=Timestamp;
            Revision=(Revision+1)%100000;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_ATELIER revision=%d active=%d head=%.2f"),Revision,int32(Active),HeadScale);
        }
    };
    FStudy Study;
    const FName AppearanceTag(TEXT("ShadyportRunnerAppearance"));

    enum class EClay : uint8 { Sleeve, Cuff, Pad, Glove, Count };
    enum class EForm : uint8 { Oval, Rounded, Bevel };
    const TCHAR* const Tints[]={TEXT("33475A"),TEXT("263339"),TEXT("343750"),TEXT("365566")};
    static_assert(UE_ARRAY_COUNT(Tints)==int32(EClay::Count));

    // Clay pieces placed in the bind pose of the first-person mesh.
    class FArmFit
    {
    public:
        explicit FArmFit(USkeletalMeshComponent& InRig)
            : Rig(InRig), Skeleton(InRig.GetSkeletalMeshAsset()->GetRefSkeleton())
        {
            Scale=FMath::Clamp(InRig.GetSkeletalMeshAsset()->GetImportedBounds().BoxExtent.Z/91.,.86,1.15);
            Shapes[0]=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
            Shapes[1]=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Art/Barro/SM_Soap.SM_Soap"),nullptr,LOAD_NoWarn);
            Shapes[2]=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Art/Barro/SM_Bevel.SM_Bevel"),nullptr,LOAD_NoWarn);
            if (auto* Clay=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Palette/M_Clay.M_Clay"),nullptr,LOAD_NoWarn))
                for (int32 I=0;I<int32(EClay::Count);++I)
                {
                    auto* Tint=UMaterialInstanceDynamic::Create(Clay,&Rig);
                    Tint->SetVectorParameterValue(TEXT("Tint"),FLinearColor(FColor::FromHex(Tints[I])));
                    Materials[I]=Tint;
                }
        }
        bool IsReady() const
        {
            return Shapes[0] && Skeleton.FindBoneIndex(TEXT("hand_l"))!=INDEX_NONE && Skeleton.FindBoneIndex(TEXT("hand_r"))!=INDEX_NONE;
        }
        FVector Bone(FName Joint) const
        {
            const int32 Index=Skeleton.FindBoneIndex(Joint);
            return Index==INDEX_NONE ? FVector::ZeroVector : FAnimationRuntime::GetComponentSpaceTransformRefPose(Skeleton,Index).GetLocation();
        }
        void Piece(FName Joint,FVector Center,FVector Size,EClay Colour,FRotator Rotation={},EForm Form=EForm::Oval)
        {
            const int32 Index=Skeleton.FindBoneIndex(Joint);
            if (Index==INDEX_NONE) return;
            UStaticMesh* Shape=Shapes[int32(Form)] ? Shapes[int32(Form)] : Shapes[0];
            const auto Bounds=Shape->GetBounds();
            const FVector MeshScale=Size/(Bounds.BoxExtent*2.);
            const FTransform Bind=FAnimationRuntime::GetComponentSpaceTransformRefPose(Skeleton,Index);
            const FQuat Orientation=Rotation.Quaternion();
            const FVector Origin=Center-Orientation.RotateVector(Bounds.Origin*MeshScale);

            auto* Part=NewObject<UStaticMeshComponent>(Rig.GetOwner());
            Part->ComponentTags.Add(AppearanceTag);
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetStaticMesh(Shape);
            if (Materials[int32(Colour)]) Part->SetMaterial(0,Materials[int32(Colour)]);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetGenerateOverlapEvents(false);
            Part->SetCanEverAffectNavigation(false);
            Part->SetOwnerNoSee(Rig.bOwnerNoSee);
            Part->SetOnlyOwnerSee(true);
            Part->SetCastShadow(false);
            Part->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
            Part->SetVisibility(Rig.IsVisible());
            Part->SetupAttachment(&Rig,Joint);
            Part->SetRelativeTransform(FTransform(Bind.GetRotation().Inverse()*Orientation,
                Bind.InverseTransformPosition(Origin),MeshScale/Bind.GetScale3D()));
            Part->RegisterComponent();
        }
        void Span(FName Joint,FVector A,FVector B,double Wide,double Thick,double Overlap,EClay Colour,EForm Form=EForm::Oval)
        {
            const FVector Axis=B-A;
            if (Axis.IsNearlyZero()) return;
            Piece(Joint,(A+B)*.5,{Wide*Scale,Thick*Scale,Axis.Size()+Overlap*Scale},Colour,
                FRotationMatrix::MakeFromZY(Axis,FVector::YAxisVector).Rotator(),Form);
        }
        double Scale;
    private:
        USkeletalMeshComponent& Rig;
        const FReferenceSkeleton& Skeleton;
        UStaticMesh* Shapes[3]{};
        UMaterialInterface* Materials[int32(EClay::Count)]{};
    };

    void BuildArm(FArmFit& Fit,TCHAR Side)
    {
        const auto Name=[Side](const TCHAR* Base) { return FName(*FString::Printf(TEXT("%s_%c"),Base,Side)); };
        const FName Upper=Name(TEXT("upperarm")), Lower=Name(TEXT("lowerarm")), Hand=Name(TEXT("hand")), Thumb=Name(TEXT("thumb_01"));
        const FVector Shoulder=Fit.Bone(Upper), Elbow=Fit.Bone(Lower), Wrist=Fit.Bone(Hand), Knuckles=Fit.Bone(Name(TEXT("middle_01")));
        Fit.Span(Upper,Shoulder,Elbow,15.4,16.3,9,EClay::Sleeve,EForm::Rounded);
        Fit.Span(Lower,Elbow,FMath::Lerp(Elbow,Wrist,.78),12.8,13.3,8,EClay::Cuff,EForm::Rounded);
        Fit.Span(Lower,FMath::Lerp(Elbow,Wrist,.71),Wrist,10,10,1.8,EClay::Glove,EForm::Bevel);
        Fit.Span(Hand,Wrist,FMath::Lerp(Wrist,Knuckles,.42),9.2,7.8,4,EClay::Glove,EForm::Rounded);
        Fit.Span(Hand,Wrist,Knuckles,9.5,6.8,6.1,EClay::Glove,EForm::Rounded);
        Fit.Span(Thumb,Fit.Bone(Thumb),Fit.Bone(Name(TEXT("thumb_03"))),3.6,3.6,2.6,EClay::Glove);
        // Articulated fingers read clearly near the camera.
        for (const TCHAR* Finger : {TEXT("index"),TEXT("middle"),TEXT("ring"),TEXT("pinky")})
        {
            const auto Joint=[&](int32 I) { return FName(*FString::Printf(TEXT("%s_%02d_%c"),Finger,I,Side)); };
            const FVector First=Fit.Bone(Joint(1)), Second=Fit.Bone(Joint(2)), Third=Fit.Bone(Joint(3));
            const double Width=FCString::Strcmp(Finger,TEXT("pinky")) ? 2.44 : 2.02;
            Fit.Span(Joint(1),First,Second,Width,Width,1.75,EClay::Glove,EForm::Rounded);
            Fit.Piece(Joint(1),First,FVector(Width*1.14,Width*1.14,Width*1.18)*Fit.Scale,EClay::Pad);
            Fit.Span(Joint(2),Second,Third+(Third-Second).GetSafeNormal()*1.7*Fit.Scale,Width*.91,Width*.91,1.65,EClay::Glove,EForm::Rounded);
        }
    }
}

bool ShadyportRunnerAppearance::PlainArms(USkeletalMeshComponent& Rig)
{
    if (!Rig.GetSkeletalMeshAsset()) return false;
    FArmFit Fit(Rig);
    if (!Fit.IsReady()) return false;
    for (const TCHAR Side : {TEXT('l'),TEXT('r')}) BuildArm(Fit,Side);
    // The skeletal mesh keeps driving the animation and the sockets.
    Rig.SetRenderInMainPass(false);
    Rig.SetRenderInDepthPass(false);
    Rig.SetCastShadow(false);
    Rig.VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    return true;
}

void ShadyportRunnerAppearance::UpdateOwnerVisibility(USkeletalMeshComponent& Rig)
{
    for (USceneComponent* Child : Rig.GetAttachChildren())
        if (auto* Part=Cast<UPrimitiveComponent>(Child); Part &&
            (Part->ComponentHasTag(TEXT("ShadyportWearPack")) || Part->ComponentHasTag(TEXT("ShadyportStreetWorn"))))
            Part->SetOwnerNoSee(Rig.bOwnerNoSee);
}

int32 ShadyportRunnerAppearance::Atelier(UCameraComponent* Camera)
{
    if (!Study.Allowed()) return 0;
    Study.Read();
    if (Camera)
    {
        auto& Post=Camera->PostProcessSettings;
        Post.bOverride_ColorSaturation=Study.Active;
        Post.bOverride_ColorContrast=Study.Active;
        Post.bOverride_ColorGain=Study.Active;
        Post.ColorSaturation=FVector4(1,1,1,Study.Saturation);
        Post.ColorContrast=FVector4(1,1,1,Study.Contrast);
        Post.ColorGain=FVector4(1,1,1,Study.Gain);
    }
    return Study.Revision;
}
