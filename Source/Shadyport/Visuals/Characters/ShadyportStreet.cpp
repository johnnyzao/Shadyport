#include "ShadyportStreet.h"
#include "ShadyportFitting.h"
#include "ShadyportSavedFile.h"

#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MaterialShared.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"

namespace ShadyportStreet
{
namespace
{
    constexpr const TCHAR* Root=TEXT("/Game/Shadyport/People/Street/");
    // The first body and face are the base mesh. The others are morph targets.
    const FOption Bodies[]={
        {TEXT("athletic"),TEXT("Athletic")},{TEXT("slim"),TEXT("Slim")},{TEXT("lean"),TEXT("Lean")},
        {TEXT("bulky"),TEXT("Bulky")},{TEXT("heavy"),TEXT("Heavy")}};
    constexpr double Heights[]={183,178,180,187,184};
    const FOption Faces[]={
        {TEXT("stern"),TEXT("Stern")},{TEXT("brawler"),TEXT("Brawler")},{TEXT("angular"),TEXT("Angular")},
        {TEXT("sharp"),TEXT("Sharp")},{TEXT("veteran"),TEXT("Veteran")},{TEXT("lean"),TEXT("Lean")},
        {TEXT("heavy"),TEXT("Heavy")},{TEXT("hawk"),TEXT("Hawk")}};
    const FOption Cuts[]={
        {TEXT(""),TEXT("None")},
        {TEXT("buzz"),TEXT("Buzz cut")},{TEXT("line_up"),TEXT("Line-up crop")},{TEXT("razor_lines"),TEXT("Razor lines")},
        {TEXT("shadow"),TEXT("Shadow shave")},{TEXT("swept_back"),TEXT("Swept back")},{TEXT("textured"),TEXT("Textured top")},
        {TEXT("bowl"),TEXT("Bowl cut")},{TEXT("flat_top"),TEXT("Shaved sides")},{TEXT("fauxhawk"),TEXT("Fauxhawk")},
        {TEXT("side_part"),TEXT("Side part")},{TEXT("curtain"),TEXT("Centre part")}};
    const FOption Beards[]={
        {TEXT(""),TEXT("None")},{TEXT("short_circle"),TEXT("Short circle")},{TEXT("goatee"),TEXT("Long goatee")},
        {TEXT("chin_strip"),TEXT("Light chin")},{TEXT("walrus"),TEXT("Walrus")},{TEXT("full"),TEXT("Full beard")},
        {TEXT("chevron"),TEXT("Thick moustache")},{TEXT("handlebar"),TEXT("Handlebar")}};
    const FOption Paints[]={
        {TEXT(""),TEXT("None")},{TEXT("soft"),TEXT("Soft shadow")},{TEXT("smoked"),TEXT("Smoked rim")},
        {TEXT("inner_lift"),TEXT("Inner lift")},{TEXT("cat"),TEXT("Cat eye")},{TEXT("round"),TEXT("Round haze")},
        {TEXT("star"),TEXT("Star corners")},{TEXT("feather"),TEXT("Feathered wing")},{TEXT("double_wing"),TEXT("Double wing")},
        {TEXT("flame"),TEXT("Flame")},{TEXT("sweep"),TEXT("Wide sweep")},{TEXT("outer_block"),TEXT("Outer block")},
        {TEXT("block"),TEXT("Colour block")},{TEXT("dots"),TEXT("Wing and dots")},{TEXT("drop"),TEXT("Forehead drop")},
        {TEXT("smear"),TEXT("Smeared")},{TEXT("tears"),TEXT("Running shadow")},{TEXT("jester"),TEXT("Jester")}};
    const FOption Marks[]={
        {TEXT(""),TEXT("None")},{TEXT("brow_cut"),TEXT("Brow cut")},{TEXT("long_cut"),TEXT("Temple to chin")},
        {TEXT("jaw_slashes"),TEXT("Jaw slashes")},{TEXT("under_eye"),TEXT("Under-eye cut")},{TEXT("jaw_sweep"),TEXT("Jaw sweep")},
        {TEXT("claws"),TEXT("Claw marks")},{TEXT("throat"),TEXT("Throat scar")},{TEXT("nose_cut"),TEXT("Nose cut")},
        {TEXT("cheek_sight"),TEXT("Cheek crosshair")},{TEXT("brow_sight"),TEXT("Brow crosshair")},{TEXT("half_paint"),TEXT("Half-face paint")},
        {TEXT("bridge_cut"),TEXT("Cheek to cheek")},{TEXT("straight_grin"),TEXT("Straight grin")},{TEXT("curved_grin"),TEXT("Curved grin")}};
    const TCHAR* const Ink[InkAreas][5]={
        {TEXT("None"),TEXT("Three drops"),TEXT("Brow bolt"),TEXT("Temple thorns"),nullptr},
        {TEXT("None"),TEXT("Loyal lettering"),TEXT("Barbed wire"),TEXT("Throat wings"),nullptr},
        {TEXT("None"),TEXT("Trust no one"),TEXT("Winged lock"),TEXT("Rays and eye"),nullptr},
        {TEXT("None"),TEXT("Skull and keys"),TEXT("Full wings"),TEXT("No regret"),nullptr},
        {TEXT("None"),TEXT("Blade sleeve"),TEXT("Snake"),TEXT("Wire bands"),TEXT("Solid bands")},
        {TEXT("None"),TEXT("Blade sleeve"),TEXT("Snake"),TEXT("Wire bands"),TEXT("Solid bands")}};
    constexpr int32 Sets[InkSets][InkAreas]={{1,1,1,1,3,4},{2,3,2,2,2,1},{3,2,3,3,1,3}};

    constexpr uint32 SkinTones[]={0xf2dcc0,0xe8c59f,0xcca47c,0xb18663,0x9d7558,0x6b4631};
    constexpr uint32 EyeTones[]={0x482d18,0x6f4a27,0x7c6532,0x506949,0x526875,0x878c86};
    constexpr uint32 ShadowTones[]={0x7c5243,0x64402e,0x7e364b,0x613458,0x482243,0x1e1c22};
    constexpr uint32 LipTones[]={0xaf8376,0x9d6068,0x6b2e48,0x763b34,0x4f181d,0x302e2e};
    constexpr uint32 Palette[HairTones]={
        0xe4e3d6,0xc7c3bb,0xa09f93,0x7e796f,0x524f49,0x1f2522,0xaa946e,0xc2a966,0xa88951,0xa3773d,
        0x775634,0x553d26,0x896043,0x704730,0x5a3626,0x3f2a1f,0x2f221a,0x1b1512,0xb16a38,0x9c4f31,
        0x7e3c31,0x693237,0x593544,0x453e4d,0x587a61,0x4a6a65,0x49606e,0x566084,0x685a78,0x6c4a60};

    FString File()
    {
#if !UE_BUILD_SHIPPING
        FString Test;
        if (FParse::Value(FCommandLine::Get(),TEXT("RavenShots="),Test)) return Test/TEXT("Street.ini");
#endif
        return ShadyportSavedFile::Find(FPaths::ProjectSavedDir(),TEXT("Street.ini"),TEXT("Rua.ini"));
    }

    // Profiles saved before the section had an English name still load.
    constexpr const TCHAR* PreviousSection=TEXT("Rua");
    void ReadLook(const FConfigFile& Profile,int32 Row,int32& Value)
    {
        const FString Key=FString::FromInt(Row);
        if (!Profile.GetInt(TEXT("Street"),*Key,Value)) Profile.GetInt(PreviousSection,*Key,Value);
    }

    template<class T> T* Load(const FString& Path) { return LoadObject<T>(nullptr,*(Root+Path),nullptr,LOAD_NoWarn); }
    UTexture2D* Texture(const FString& Name) { return Load<UTexture2D>(FString(TEXT("Textures/"))+Name); }
    UMaterialInstanceDynamic* Instance(USkeletalMeshComponent& Rig,FName Slot)
    {
        const int32 I=Rig.GetMaterialIndex(Slot);
        if (I==INDEX_NONE) return nullptr;
        auto* Mat=Cast<UMaterialInstanceDynamic>(Rig.GetMaterial(I));
        return Mat ? Mat : Rig.CreateDynamicMaterialInstance(I);
    }
    void Shape(USkeletalMeshComponent& Rig,const FString& Prefix,const FString& Picked)
    {
        const auto* Mesh=Rig.GetSkeletalMeshAsset();
        if (!Mesh) return;
        for (const auto& Target : Mesh->GetMorphTargets())
        {
            if (!Target) continue;
            // The FBX importer can place the mesh name before the shape name.
            const FString Name=Target->GetName();
            const int32 At=Name.Find(Prefix);
            if (At!=INDEX_NONE) Rig.SetMorphTarget(Target->GetFName(),Name.Mid(At+Prefix.Len())==Picked ? 1.f : 0.f);
        }
    }
    void Join(USkeletalMeshComponent& Part,const USkeletalMeshComponent& Leader)
    {
        Part.ComponentTags.Add(WornTag);
        Part.SetMobility(EComponentMobility::Movable);
        Part.SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part.SetGenerateOverlapEvents(false);
        Part.SetCanEverAffectNavigation(false);
        Part.SetOwnerNoSee(Leader.bOwnerNoSee);
        Part.SetVisibility(Leader.IsVisible());
    }
    TArray<FTransform> Spaces(const FReferenceSkeleton& Ref)
    {
        TArray<FTransform> Space=Ref.GetRawRefBonePose();
        for (int32 I=0;I<Space.Num();++I)
            if (const int32 Parent=Ref.GetRawParentIndex(I); Parent!=INDEX_NONE) Space[I]*=Space[Parent];
        return Space;
    }
    // Rest every bone of the worn body or garment at its own joint with the rotation of the matching
    // leader bone so each part moves from the rest it was modelled in while staying locked to the leader.
    void Align(USkeletalMeshComponent& Rig,const USkeletalMeshComponent& Leader)
    {
        const auto* Mesh=Rig.GetSkeletalMeshAsset();
        const auto* Lead=Leader.GetSkeletalMeshAsset();
        if (!Mesh || !Lead) return;
        const auto& Ref=Mesh->GetRefSkeleton();
        const auto& LeadRef=Lead->GetRefSkeleton();
        const TArray<FTransform> Own=Spaces(Ref), Copied=Spaces(LeadRef);
        TArray<FTransform> Rest=Own;
        for (int32 I=0;I<Rest.Num();++I)
            if (const int32 Match=LeadRef.FindRawBoneIndex(Ref.GetBoneName(I)); Copied.IsValidIndex(Match))
                Rest[I].SetRotation(Copied[Match].GetRotation());
        TArray<FTransform> Local=Rest;
        for (int32 I=0;I<Local.Num();++I)
            if (const int32 Parent=Ref.GetRawParentIndex(I); Parent!=INDEX_NONE) Local[I]=Rest[I].GetRelativeTransform(Rest[Parent]);
        Rig.SetRefPoseOverride(Local);
    }
    // Hair rides on the head bone and keeps its own morph targets.
    void Strands(USkeletalMeshComponent& Body,FName Tag,const FString& Mesh,const FString& FaceId,FLinearColor A,FLinearColor B,bool bFine,float Rough)
    {
        // A worn body copies another skeleton. The hair has to ride on that same one.
        auto* Leader=Cast<USkeletalMeshComponent>(Body.LeaderPoseComponent.Get());
        auto& Mount=Leader ? *Leader : Body;
        USkeletalMeshComponent* Part=nullptr;
        for (USceneComponent* Child : Mount.GetAttachChildren())
            if (Child->ComponentHasTag(Tag)) Part=Cast<USkeletalMeshComponent>(Child);
        auto* Asset=Mesh.IsEmpty() ? nullptr : Load<USkeletalMesh>(Mesh);
        if (!Asset)
        {
            if (Part) Part->SetSkeletalMesh(nullptr);
            return;
        }
        if (!Part)
        {
            Part=NewObject<USkeletalMeshComponent>(Body.GetOwner());
            Part->ComponentTags.Add(Tag);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetupAttachment(&Mount,TEXT("head"));
            if (Leader) Join(*Part,*Leader);
            Part->RegisterComponent();
        }
        if (Part->GetSkeletalMeshAsset()!=Asset)
        {
            Part->EmptyOverrideMaterials();
            Part->SetSkeletalMesh(Asset);
            const auto& Ref=Asset->GetRefSkeleton();
            const int32 Head=Ref.FindBoneIndex(TEXT("head"));
            if (Head!=INDEX_NONE)
                Part->SetRelativeTransform(FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Head).Inverse());
        }
        Shape(*Part,TEXT("Cara_"),FaceId);
        if (auto* Mat=Instance(*Part,TEXT("Cabelo")))
        {
            Mat->SetVectorParameterValue(TEXT("CorA"),A);
            Mat->SetVectorParameterValue(TEXT("CorB"),B);
            Mat->SetScalarParameterValue(TEXT("Fino"),bFine ? 1.f : 0.f);
            Mat->SetScalarParameterValue(TEXT("Rugosidade"),Rough);
        }
    }
    TConstArrayView<FOption> Table(int32 Field)
    {
        switch (Field)
        {
            case Body: return Bodies;
            case Face: return Faces;
            case Cut: return Cuts;
            case Beard: return Beards;
            case Makeup: return Paints;
            case Mark: return Marks;
            default: return {};
        }
    }
    FString Id(const FLook& Look,int32 Field)
    {
        const auto List=Options(Field);
        return List.IsValidIndex(Look[Field]) ? FString(List[Look[Field]].Id) : FString();
    }
}

// Evelyn “Raven” Mercer. Local editor content only, never cooked into the public build.
bool RavenAvailable()
{
#if WITH_EDITOR
    static const bool Installed=[]()
    {
        if (!FApp::CanEverRender() || IsRunningCommandlet() || IsRunningDedicatedServer()) return false;
        // -NoRaven shows what a PC without the private base sees.
        if (FParse::Param(FCommandLine::Get(),TEXT("NoRaven"))) return false;
        const FString Mount=TEXT("/FitLab/");
        if (!FPackageName::MountPointExists(Mount))
        {
            FString Content=FPaths::Combine(FPlatformProcess::UserHomeDir(),
                TEXT("Humanoit/PrivateAssets/Raven-Fit10-Blender/Fit12/Unreal/FitLab/Content/"));
            FPaths::NormalizeDirectoryName(Content);
            if (!FPaths::FileExists(Content/TEXT("SK_Fit12.uasset"))) return false;
            FPackageName::RegisterMountPoint(Mount,Content+TEXT("/"));
        }
        for (const TCHAR* Name : {TEXT("SK_Fit12"),TEXT("Rigid12"),TEXT("M_RR12_Skin"),TEXT("M_RR12_Hair"),
                                   TEXT("M_RR12_Eye_L"),TEXT("M_RR12_Eye_R")})
            if (!FPackageName::DoesPackageExist(Mount+Name)) return false;
        UClass* Type=LoadClass<UPrimitiveComponent>(nullptr,TEXT("/Script/HairStrandsCore.GroomComponent"));
        return Type && Type->FindFunctionByName(TEXT("SetGroomAsset"));
    }();
    return Installed;
#else
    return false;
#endif
}

bool RavenFormsAvailable()
{
    static const bool Ready=RavenAvailable() && FPackageName::DoesPackageExist(TEXT("/FitLab/SK_Fit12_Forms")) &&
        FPackageName::DoesPackageExist(TEXT("/FitLab/M_RR12_Skin_Forms")) &&
        FPackageName::DoesPackageExist(TEXT("/FitLab/M_RavenLayers_Forms")) &&
        FPackageName::DoesPackageExist(TEXT("/FitLab/M_RavenArmLayers_Forms")) &&
        FPackageName::DoesPackageExist(TEXT("/FitLab/SK_Jacket_Raven_Forms")) &&
        FPackageName::DoesPackageExist(TEXT("/FitLab/SK_Fit12Strap_Forms"));
    return Ready;
}

void ApplyRavenForm(USkeletalMeshComponent& Rig,int32 Choice)
{
    // Body, jacket and strap share the same displacement field.
    static constexpr float Weights[]={0.f,1.85f,1.18f,1.30f};
    static_assert(UE_ARRAY_COUNT(Weights)==UE_ARRAY_COUNT(RavenForms));
    if (Choice>0 && Choice<UE_ARRAY_COUNT(RavenForms) && RavenFormsAvailable())
        Rig.SetMorphTarget(FName(*(FString(TEXT("Raven"))+RavenForms[Choice])),Weights[Choice]);
}

bool RavenLayersAvailable()
{
    static const bool Installed=RavenAvailable() && FPackageName::DoesPackageExist(TEXT("/FitLab/M_RavenLayers")) &&
        FPackageName::DoesPackageExist(TEXT("/FitLab/T_RavenControl")) &&
        FPackageName::DoesPackageExist(TEXT("/FitLab/T_RavenColor")) &&
        FPackageName::DoesPackageExist(TEXT("/FitLab/T_RavenNormal"));
    return Installed;
}

bool RavenArmAvailable()
{
    static const bool Installed=RavenLayersAvailable() && FPackageName::DoesPackageExist(TEXT("/FitLab/M_RavenArmLayers")) &&
        FPackageName::DoesPackageExist(TEXT("/FitLab/T_RavenArmControl")) &&
        FPackageName::DoesPackageExist(TEXT("/FitLab/T_RavenArmColor")) &&
        FPackageName::DoesPackageExist(TEXT("/FitLab/T_RavenArmNormal"));
    return Installed;
}

bool Available()
{
    static const bool bFound=FPackageName::DoesPackageExist(FString(Root)+TEXT("SK_Street_M"));
    return bFound;
}

// The practice looks reuse the same hair and beard meshes. Let the
// editor finish compiling them before spawning the distant range targets.
bool PracticeLooksReady()
{
    if (!FApp::CanEverRender() || !Available()) return true;
    static TSharedPtr<FStreamableHandle> Handle;
    static bool bReady=false;
    if (bReady) return true;
    if (!Handle)
    {
        TArray<FSoftObjectPath> Paths;
        for (int32 I=0;I<Heroes;++I)
        {
            const FLook Look=Hero(I);
            for (int32 Field:{int32(Cut),int32(Beard)})
            {
                const FString Label=Id(Look,Field);
                if (Label.IsEmpty()) continue;
                const FString Name=(Field==Cut ? TEXT("SK_Cut_") : TEXT("SK_Beard_"))+Label;
                const FString Package=Root+Name;
                if (FPackageName::DoesPackageExist(Package)) Paths.AddUnique(FSoftObjectPath(Package+TEXT(".")+Name));
            }
        }
        if (Paths.IsEmpty()) return bReady=true;
        Handle=UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
        if (!Handle) return bReady=true;
    }
    if (!Handle->HasLoadCompleted()) return false;
#if WITH_EDITOR
    TArray<UObject*> Assets;
    Handle->GetLoadedAssets(Assets);
    for (UObject* Asset:Assets)
        if (auto* Mesh=Cast<USkeletalMesh>(Asset); Mesh && Mesh->IsCompiling()) return false;
#endif
    bReady=true;
    return true;
}

TArray<FOption> Options(int32 Field)
{
    TArray<FOption> List;
    if (Field>=InkFace && Field<=InkLeft)
    {
        for (const TCHAR* Name : Ink[Field-InkFace]) if (Name) List.Add({TEXT(""),Name});
        return List;
    }
    List.Append(Table(Field));
    return List;
}

int32 Limit(int32 Field,int32 ForSex)
{
    if (Field==Sex) return 2;
    // Dedicated servers validate choices without loading private editor packages.
    if (Field>=HideHair && Field<Count) return ForSex==1 ? 2 : 1;
    if (ForSex==1) return Field==Body ? UE_ARRAY_COUNT(RavenForms) : 1;
    if (Field==Skin || Field==Eyes || Field==Shadow || Field==Lips) return Tones;
    if (Field==Brows || Field==Hair || Field==Tips || Field==BeardColor) return HairTones;
    return Options(Field).Num();
}

const TCHAR* HeroName(int32 Index)
{
    static const TCHAR* Names[Heroes]={TEXT("Inmate"),RavenName,TEXT("Locksmith")};
    return Names[FMath::Clamp(Index,0,Heroes-1)];
}

FLook Hero(int32 Index)
{
    // Sex, body, face, skin, eyes, brows, cut, hair, tips, beard, beard colour, makeup, shadow, lips, mark, ink by area.
    static constexpr int32 Values[Heroes][Count]={
        {0,0,0,3,1,5, 4,5,5, 0,5, 0,0,3, 2, 1,1,1,1,3,4},
        {1},
        {0,3,4,2,3,11, 9,13,18, 7,13, 0,0,3, 1, 2,3,2,2,2,1}};
    FLook Look;
    for (int32 I=0;I<Count;++I) Look[I]=Values[FMath::Clamp(Index,0,Heroes-1)][I];
    return Look;
}

const TCHAR* InkSetName(int32 Index)
{
    static const TCHAR* Names[InkSets]={TEXT("Inmate"),TEXT("Locksmith"),TEXT("Razor")};
    return Names[FMath::Clamp(Index,0,InkSets-1)];
}

void InkSet(FLook& Look,int32 Index)
{
    for (int32 I=0;I<InkAreas;++I) Look[InkFace+I]=Index<0 || Index>=InkSets ? 0 : Sets[Index][I];
}

const TCHAR* InkAreaName(int32 Area)
{
    static const TCHAR* Names[InkAreas]={TEXT("Face"),TEXT("Neck"),TEXT("Chest"),TEXT("Upper back"),TEXT("Right arm"),TEXT("Left arm")};
    return Names[FMath::Clamp(Area,0,InkAreas-1)];
}

FLinearColor Swatch(int32 Field,int32 Choice)
{
    const uint32* List=Field==Skin ? SkinTones : Field==Eyes ? EyeTones : Field==Shadow ? ShadowTones : Field==Lips ? LipTones : Palette;
    const uint32 C=List[FMath::Clamp(Choice,0,(List==Palette ? HairTones : Tones)-1)];
    return FLinearColor::FromSRGBColor(FColor(C>>16,(C>>8)&255,C&255));
}

void Check(FLook& Look)
{
    Look[Sex]=FMath::Clamp(Look[Sex],0,1);
    for (int32 I=1;I<Count;++I) Look[I]=FMath::Clamp(Look[I],0,FMath::Max(0,Limit(I,Look[Sex])-1));
}

void SetSex(FLook& Look,int32 Value)
{
    if (Look[Sex]==Value) return;
    Look=Hero(Value ? 1 : 0);
}

FLook Shuffle()
{
    FLook Look;
    for (int32 I=0;I<Count;++I) Look[I]=0;
    for (int32 I=1;I<HideHair;++I) Look[I]=FMath::RandRange(0,Limit(I,0)-1);
    if (FMath::RandBool()) Look[Beard]=0;
    if (FMath::RandRange(0,2)) Look[Makeup]=0;
    if (FMath::RandBool()) Look[Tips]=Look[Hair];
    if (FMath::RandBool()) InkSet(Look,FMath::RandRange(-1,InkSets-1));
    Look[Brows]=Look[BeardColor]=Look[Hair];
    Check(Look);
    return Look;
}

double Height(const FLook& Look) { return Look[Sex]==1 ? 172.53 : Heights[Look[Body]]; }

USkeletalMeshComponent* Spawn(AActor& Owner)
{
    auto* Rig=NewObject<USkeletalMeshComponent>(&Owner);
    Rig->ComponentTags.Add(TEXT("ShadyportStreet"));
    Rig->SetupAttachment(Owner.GetRootComponent());
    Rig->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Rig->SetRelativeRotation(FRotator(0,90,0));
    Rig->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    Rig->RegisterComponent();
    return Rig;
}

void Apply(USkeletalMeshComponent& Rig,const FLook& Wanted)
{
    FLook Look=Wanted;
    Check(Look);
    const bool bRaven=Look[Sex]==1 && RavenAvailable();
    // Without the private base the Inmate stands in for her.
    if (Look[Sex]==1 && !bRaven) Look=Hero(0);
    const bool bForm=bRaven && Look[Body] && RavenFormsAvailable();
    auto* Mesh=bRaven ? LoadObject<USkeletalMesh>(nullptr,bForm ? TEXT("/FitLab/SK_Fit12_Forms.SK_Fit12_Forms") : TEXT("/FitLab/SK_Fit12.SK_Fit12"))
                      : Load<USkeletalMesh>(TEXT("SK_Street_M"));
    if (!Mesh) return;
    if (Rig.GetSkeletalMeshAsset()!=Mesh)
    {
        Rig.EmptyOverrideMaterials();
        Rig.SetSkeletalMesh(Mesh);
        auto* Idle=Rig.LeaderPoseComponent.IsValid() ? nullptr :
            LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle"));
        if (Idle)
        {
            Rig.PlayAnimation(Idle,false);
            Rig.Stop();
        }
    }
#if WITH_EDITOR
    auto* Leader=Cast<USkeletalMeshComponent>(Rig.LeaderPoseComponent.Get());
    auto& Mount=Leader ? *Leader : Rig;
    UPrimitiveComponent* GroomPart=nullptr;
    for (USceneComponent* Child : Mount.GetAttachChildren())
        if (Child->ComponentHasTag(TEXT("RavenHair"))) GroomPart=Cast<UPrimitiveComponent>(Child);
    if (bRaven)
    {
        Rig.ComponentTags.AddUnique(TEXT("Fit12Body"));
        Rig.SetRelativeScale3D(FVector::OneVector);
        Rig.ClearMorphTargets();
        ApplyRavenForm(Rig,Look[Body]);
        // Warm both optional materials before the first wardrobe toggle on a cold cache.
        if (!Leader && RavenLayersAvailable())
        {
            static TSharedPtr<FStreamableHandle> LayerLoad;
            if (!LayerLoad)
            {
                TArray<FSoftObjectPath> Paths;
                Paths.Emplace(TEXT("/FitLab/M_RavenLayers.M_RavenLayers"));
                if (RavenArmAvailable()) Paths.Emplace(TEXT("/FitLab/M_RavenArmLayers.M_RavenArmLayers"));
                LayerLoad=UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
            }
        }
        // Wait only on the portrait materials on a cold editor cache.
        if (!Leader)
            for (const FSkeletalMaterial& Slot : Mesh->GetMaterials())
                if (Slot.MaterialInterface && Slot.MaterialInterface->IsCompiling())
                    if (auto* Resource=Slot.MaterialInterface->GetMaterialResource(GMaxRHIShaderPlatform))
                        Resource->FinishCompilation();
        for (USceneComponent* Child : Mount.GetAttachChildren())
            if (Child->ComponentHasTag(TEXT("StreetCut")) || Child->ComponentHasTag(TEXT("StreetBeard")))
                if (auto* Part=Cast<USkeletalMeshComponent>(Child)) Part->SetSkeletalMesh(nullptr);
        // The cloudy left eye is part of the scar. Use the healthy iris on both sides when healed.
        const auto FindRavenSlot=[Mesh](const TCHAR* Name)
        {
            return Mesh->GetMaterials().IndexOfByPredicate([Name](const FSkeletalMaterial& Slot)
            {
                return Slot.MaterialInterface && Slot.MaterialInterface->GetName()==Name;
            });
        };
        const int32 LeftEye=FindRavenSlot(TEXT("M_RR12_Eye_L")), RightEye=FindRavenSlot(TEXT("M_RR12_Eye_R"));
        if (LeftEye!=INDEX_NONE && RightEye!=INDEX_NONE)
            Rig.SetMaterial(LeftEye,Look[HideScar] && RavenLayersAvailable() ?
                Mesh->GetMaterials()[RightEye].MaterialInterface.Get() : nullptr);
        // Keep the approved skin material while all skin layers are on.
        const int32 SkinSlot=FindRavenSlot(TEXT("M_RR12_Skin"));
        if (SkinSlot!=INDEX_NONE)
        {
            UMaterialInstanceDynamic* Layers=nullptr;
            const bool bArm=Look[HideArm] && RavenArmAvailable();
            if (bArm || ((Look[HideHeart] || Look[HideScar] || Look[HideMakeup]) && RavenLayersAvailable()))
            {
                const FString LayerName=FString(bArm ? TEXT("M_RavenArmLayers") : TEXT("M_RavenLayers")) +
                    (bForm ? TEXT("_Forms") : TEXT(""));
                if (auto* Parent=LoadObject<UMaterialInterface>(nullptr,*(TEXT("/FitLab/")+LayerName)))
                {
                    if (!Leader) Parent->EnsureIsComplete();
                    Layers=Cast<UMaterialInstanceDynamic>(Rig.GetMaterial(SkinSlot));
                    if (!Layers || Layers->Parent!=Parent) Layers=UMaterialInstanceDynamic::Create(Parent,&Rig);
                    if (bArm) Layers->SetScalarParameterValue(TEXT("HideArm"),1.f);
                    Layers->SetScalarParameterValue(TEXT("HideHeart"),Look[HideHeart]);
                    Layers->SetScalarParameterValue(TEXT("HideScar"),Look[HideScar]);
                    Layers->SetScalarParameterValue(TEXT("HideMakeup"),Look[HideMakeup]);
                }
            }
            UMaterialInterface* SkinMaterial=Layers;
            if (!Layers && bForm)
            {
                SkinMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/FitLab/M_RR12_Skin_Forms.M_RR12_Skin_Forms"));
                if (SkinMaterial && !Leader) SkinMaterial->EnsureIsComplete();
            }
            Rig.SetMaterial(SkinSlot,SkinMaterial);
            if (Layers && !Leader) Rig.PrestreamTextures(5.f,true);
        }
        UE_LOG(LogTemp,Display,TEXT("RAVEN layers hair=%d heart=%d scar=%d makeup=%d arm=%d skin=%s match=%d"),
            !Look[HideHair],!Look[HideHeart],!Look[HideScar],!Look[HideMakeup],!Look[HideArm],*GetNameSafe(Rig.GetMaterial(SkinSlot)),Leader!=nullptr);
        if (Look[HideHair])
        {
            if (GroomPart) GroomPart->DestroyComponent();
            return;
        }
        if (!GroomPart)
        {
            const auto& Ref=Mount.GetSkeletalMeshAsset()->GetRefSkeleton();
            const int32 Head=Ref.FindBoneIndex(TEXT("head"));
            auto* Groom=LoadObject<UObject>(nullptr,TEXT("/FitLab/Rigid12.Rigid12"));
            if (Head==INDEX_NONE || !Groom) return;
            auto* Type=LoadClass<UPrimitiveComponent>(nullptr,TEXT("/Script/HairStrandsCore.GroomComponent"));
            GroomPart=NewObject<UPrimitiveComponent>(Rig.GetOwner(),Type);
            GroomPart->ComponentTags.Add(TEXT("RavenHair"));
            GroomPart->ComponentTags.Add(WornTag);
            GroomPart->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            GroomPart->SetGenerateOverlapEvents(false);
            GroomPart->SetCanEverAffectNavigation(false);
            GroomPart->SetOwnerNoSee(Mount.bOwnerNoSee);
            GroomPart->SetupAttachment(&Mount,TEXT("head"));
            const auto Rest=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Head);
            const FTransform Pivot(FRotator(0,90,0),FVector(0,-.16,-153.13));
            GroomPart->SetRelativeTransform(Pivot*FTransform(Rest.GetRotation().Inverse()));
            GroomPart->RegisterComponent();
            GroomPart->ProcessEvent(GroomPart->FindFunctionChecked(TEXT("SetGroomAsset")),&Groom);
            UE_LOG(LogTemp,Display,TEXT("RAVEN body=%s hair=%s match=%d"),*Mesh->GetName(),*Groom->GetName(),Leader!=nullptr);
        }
        return;
    }
    Rig.ComponentTags.Remove(TEXT("Fit12Body"));
    if (GroomPart) GroomPart->DestroyComponent();
#endif
    const FString FaceId=Id(Look,Face);
    Shape(Rig,TEXT("Corpo_"),Id(Look,Body));
    Shape(Rig,TEXT("Cara_"),FaceId);
    // The base mesh is 183 cm tall. In a match everybody shares one skeleton and one height.
    if (!Rig.LeaderPoseComponent.IsValid()) Rig.SetRelativeScale3D(FVector(Heights[Look[Body]]/Heights[0]));

    const FString CutId=Id(Look,Cut), BeardId=Id(Look,Beard), PaintId=Id(Look,Makeup), MarkId=Id(Look,Mark);
    if (auto* Mat=Instance(Rig,TEXT("Pele")))
    {
        const auto Put=[Mat](FName Parameter,const FString& Name)
        {
            if (auto* Map=Texture(Name)) Mat->SetTextureParameterValue(Parameter,Map);
        };
        const auto Layer=[&](FName Parameter,FName Strength,const TCHAR* Prefix,const FString& Name)
        {
            Mat->SetScalarParameterValue(Strength,Name.IsEmpty() ? 0.f : 1.f);
            if (!Name.IsEmpty()) Put(Parameter,FString(Prefix)+Name);
        };
        Put(TEXT("Pele"),FString::Printf(TEXT("T_Skin_M%d"),Look[Skin]));
        Put(TEXT("Rugosidade"),TEXT("T_Skin_M_RM"));
        Put(TEXT("Relevo"),TEXT("T_Skin_M_N"));
        Layer(TEXT("Maquilhagem"),TEXT("TemMaquilhagem"),TEXT("T_Makeup_"),PaintId);
        Layer(TEXT("Marca"),TEXT("TemMarca"),TEXT("T_Mark_"),MarkId);
        Layer(TEXT("Corte"),TEXT("TemCorte"),TEXT("T_Cut_"),CutId);
        Layer(TEXT("Barba"),TEXT("TemBarba"),TEXT("T_Beard_"),BeardId);
        // Deepened skin belongs to the wardrobe lamp, not to daylight.
        Mat->SetScalarParameterValue(TEXT("Palco"),Rig.LeaderPoseComponent.IsValid() ? 0.f : 1.f);
        Mat->SetVectorParameterValue(TEXT("CorSombra"),Swatch(Shadow,Look[Shadow]));
        Mat->SetVectorParameterValue(TEXT("CorLabios"),Swatch(Lips,Look[Lips]));
        Mat->SetVectorParameterValue(TEXT("CorCabelo"),Swatch(Hair,Look[Hair]));
        Mat->SetVectorParameterValue(TEXT("CorBarba"),Swatch(BeardColor,Look[BeardColor]));
        Mat->SetVectorParameterValue(TEXT("TintaA"),FLinearColor(Look[InkFace],Look[InkNeck],Look[InkChest]));
        Mat->SetVectorParameterValue(TEXT("TintaB"),FLinearColor(Look[InkBack],Look[InkRight],Look[InkLeft]));
    }
    if (auto* Mat=Instance(Rig,TEXT("Olhos")))
        if (auto* Map=Texture(FString::Printf(TEXT("T_Eye_%d"),Look[Eyes]))) Mat->SetTextureParameterValue(TEXT("Iris"),Map);
    if (auto* Mat=Instance(Rig,TEXT("Sobrancelhas"))) Mat->SetVectorParameterValue(TEXT("Cor"),Swatch(Brows,Look[Brows]));

    static const TSet<FString> Fine={TEXT("buzz"),TEXT("line_up"),TEXT("razor_lines"),TEXT("shadow")};
    static const TSet<FString> Matte={TEXT("textured"),TEXT("flat_top")};
    const bool bFine=Fine.Contains(CutId);
    Strands(Rig,TEXT("StreetCut"),CutId.IsEmpty() ? FString() : TEXT("SK_Cut_")+CutId,FaceId,
        Swatch(Hair,Look[Hair]),Swatch(Tips,Look[Tips]),bFine,bFine ? .75f : Matte.Contains(CutId) ? .62f : .42f);
    const FLinearColor Whiskers=Swatch(BeardColor,Look[BeardColor]);
    Strands(Rig,TEXT("StreetBeard"),BeardId.IsEmpty() ? FString() : TEXT("SK_Beard_")+BeardId,FaceId,Whiskers,Whiskers,false,.62f);
}

void Hide(USkeletalMeshComponent& Leader)
{
    Leader.SetRenderInMainPass(false);
    Leader.SetRenderInDepthPass(false);
    Leader.SetCastShadow(false);
    // Poses, sockets and falls still come from this skeleton.
    Leader.VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
}

void Follow(USkeletalMeshComponent& Part,USkeletalMeshComponent& Leader)
{
    Part.SetLeaderPoseComponent(&Leader);
    Align(Part,Leader);
}

void Wear(USkeletalMeshComponent& Leader,const FLook& Look)
{
    if (!Available() || !Leader.GetOwner()) return;
    USkeletalMeshComponent* Rig=nullptr;
    for (USceneComponent* Child : Leader.GetAttachChildren())
        if (Child->ComponentHasTag(TEXT("ShadyportStreet"))) Rig=Cast<USkeletalMeshComponent>(Child);
    if (!Rig)
    {
        Rig=NewObject<USkeletalMeshComponent>(Leader.GetOwner());
        Rig->ComponentTags.Add(TEXT("ShadyportStreet"));
        Join(*Rig,Leader);
        Rig->SetupAttachment(&Leader);
        Rig->bUseBoundsFromLeaderPoseComponent=true;
        Rig->SetLeaderPoseComponent(&Leader);
        Rig->RegisterComponent();
    }
    Hide(Leader);
    // -StreetRawPose keeps the copied rest pose, to compare with the aligned one.
    static const bool bRaw=FParse::Param(FCommandLine::Get(),TEXT("StreetRawPose"));
    Apply(*Rig,Look);
    if (!bRaw) Align(*Rig,Leader);
}

TArray<uint8> Pack(const FLook& Look)
{
    TArray<uint8> Data;
    const bool bExtended=Look[HideHair] || Look[HideHeart] || Look[HideScar] || Look[HideMakeup] || Look[HideArm];
    for (int32 I=0;I<(bExtended ? Count : HideHair);++I) Data.Add(uint8(Look[I]));
    return Data;
}

bool Unpack(const TArray<uint8>& Data,FLook& Look)
{
    if (Data.Num()!=HideHair && Data.Num()!=HideArm && Data.Num()!=Count) return false;
    for (int32 I=0;I<Count;++I) Look[I]=Data.IsValidIndex(I) ? Data[I] : 0;
    Check(Look);
    return true;
}

FLook Read()
{
    FLook Look=Hero(0);
#if !UE_BUILD_SHIPPING
    // Lets a network test start two different characters, and the body tests pick a sex and a body.
    const auto Pick=[](FLook Chosen)
    {
        int32 Value=0;
        if (FParse::Value(FCommandLine::Get(),TEXT("StreetSex="),Value)) SetSex(Chosen,Value);
        if (FParse::Value(FCommandLine::Get(),TEXT("StreetBody="),Value)) Chosen[Body]=Value;
        Check(Chosen);
        return Chosen;
    };
    int32 Fixed=0;
    if (FParse::Value(FCommandLine::Get(),TEXT("StreetHero="),Fixed)) return Pick(Hero(Fixed));
    if (FParse::Param(FCommandLine::Get(),TEXT("StreetPick"))) return Pick(Look);
    if (FParse::Param(FCommandLine::Get(),TEXT("Fit12")) && RavenAvailable()) return Hero(1);
#endif
    FConfigFile Profile;
    Profile.Read(File());
    for (int32 I=0;I<Count;++I) ReadLook(Profile,I,Look[I]);
    if (Look[Sex]==1)
    {
        // Old female indices described a retired mesh and must open as Slim.
        Look[Body]=0;
        Profile.GetInt(TEXT("Wardrobe"),TEXT("RavenBody"),Look[Body]);
        if (!RavenFormsAvailable()) Look[Body]=0;
    }
    Check(Look);
    if (Look[Sex]==1 && !RavenAvailable()) return Hero(0);
    return Look;
}

bool Save(const FLook& Look)
{
    return StreetFitting::Save(Look,StreetFitting::Read());
}
}

namespace StreetFitting
{
using namespace ShadyportStreet;
int32 Read()
{
    FConfigFile Profile;
    Profile.Read(File());
    int32 Pieces=0;
    int32 SavedSex=0;
    ReadLook(Profile,0,SavedSex);
    if (SavedSex==1 && RavenAvailable())
    {
        Profile.GetInt(TEXT("Wardrobe"),TEXT("RavenPieces"),Pieces);
        return RavenInstalled() ? Normalize(Pieces) : 0;
    }
    if (!Profile.GetInt(TEXT("Wardrobe"),TEXT("Pieces"),Pieces) &&
        FParse::Param(FCommandLine::Get(),TEXT("ShadyportWardrobe")) && Installed()) Pieces=Both;
    return Normalize(HasWave() ? Pieces : (Pieces&Both));
}

bool Save(const FLook& Look,int32 Pieces)
{
    FConfigFile Profile;
    Profile.Read(File());
    const bool bRaven=Look[Sex]==1 && RavenAvailable();
    if (bRaven && RavenFormsAvailable())
        Profile.SetString(TEXT("Wardrobe"),TEXT("RavenBody"),*FString::FromInt(Look[Body]));
    if (!bRaven || RavenInstalled())
        Profile.SetString(TEXT("Wardrobe"),bRaven ? TEXT("RavenPieces") : TEXT("Pieces"),*FString::FromInt(Normalize(Pieces)));
    for (int32 I=0;I<Count;++I) Profile.SetString(TEXT("Street"),*FString::FromInt(I),*FString::FromInt(Look[I]));
    Profile.Remove(PreviousSection);
    FString Data;
    Profile.WriteToString(Data,File());
    return !Data.IsEmpty() && FFileHelper::SaveStringToFile(Data,*File(),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
}
