#include "ShadyportStreet.h"
#include "ShadyportRavenPaint.h"
#include "ShadyportRavenScars.h"
#include "ShadyportFitting.h"
#include "ShadyportSavedFile.h"

#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/Pawn.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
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
            const FString RavenRoot=FPaths::Combine(FPaths::ProjectDir(),
                TEXT("Private/Raven/FitLab"));
            if (!FPaths::FileExists(RavenRoot/TEXT("Tactical.ready"))) return false;
            FString Content=RavenRoot/TEXT("Content");
            FPaths::NormalizeDirectoryName(Content);
            if (!FPaths::FileExists(Content/TEXT("SK_Raven.uasset"))) return false;
            FPackageName::RegisterMountPoint(Mount,Content+TEXT("/"));
        }
        for (const TCHAR* Name : {RavenMeshName,TEXT("Groom_Raven_Wolfcut"),TEXT("M_Raven_Cloth20"),TEXT("M_RR12_Skin"),TEXT("M_RR12_Hair"),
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

bool RavenCutAvailable(int32 Index)
{
    return Index>=0 && Index<int32(UE_ARRAY_COUNT(RavenCuts)) && RavenAvailable() &&
        FPackageName::DoesPackageExist(FString(TEXT("/FitLab/"))+RavenCuts[Index].Id);
}

bool RavenFacesAvailable()
{
    static const bool Installed=RavenAvailable() && RavenArmAvailable() &&
        FPackageName::DoesPackageExist(TEXT("/FitLab/M_RavenFaceLayers")) &&
        FPackageName::DoesPackageExist(TEXT("/FitLab/T_RavenFold"));
    return Installed;
}

FLinearColor RavenSkinGain(int32 FaceIndex,int32 Tone)
{
    // Zero retains the approved R3 complexion. Manual tones are absolute across faces.
    static constexpr float Strength[RavenFaceCount]={0,.07f,.065f,.16f,.12f,.32f,.18f,.79f};
    if (Tone>0)
    {
        const FLinearColor Color=Swatch(Skin,Tone-1), Base=Swatch(Skin,2);
        return FLinearColor(Color.R/Base.R,Color.G/Base.G,Color.B/Base.B);
    }
    const float T=Strength[FMath::Clamp(FaceIndex,0,RavenFaceCount-1)];
    return FLinearColor(1-.89f*T,1-.941f*T,1-.946f*T);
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

static bool InmateAvailable()
{
    static const bool bFound=FPackageName::DoesPackageExist(FString(Root)+TEXT("SK_Street_M"));
    return bFound;
}

bool Available()
{
    return InmateAvailable() || RavenAvailable();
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
    if (ForSex==1 && Field==Mark) return RavenScars::Choices;
    if (ForSex==1 && Field==Makeup) return RavenPaint::StyleCount;
    if (ForSex==1 && (Field==Shadow || Field==Lips)) return Tones+1;
    if (ForSex==1 && Field==Face) return RavenFaceCount;
    if (ForSex==1 && Field==Skin) return Tones+1;
    if (ForSex==1 && Field==Cut) return UE_ARRAY_COUNT(RavenCuts);
    if (ForSex==1) return 1;
    // Hush has more skin tones than the older palette, which repeats its last one.
    if (Field==Skin) return FMath::Max(Tones,HushSkinTones);
    if (Field==Eyes || Field==Shadow || Field==Lips) return Tones;
    if (Field==Brows || Field==Hair || Field==Tips || Field==BeardColor) return HairTones;
    // One packet field serves the beards of Hush and the older list.
    if (Field==Beard) return FMath::Max(Options(Field).Num(),1+int32(UE_ARRAY_COUNT(HushBeards)));
    return Options(Field).Num();
}

bool HushAvailable()
{
#if WITH_EDITOR
    static const bool Enabled=FApp::CanEverRender() && !IsRunningCommandlet() && !IsRunningDedicatedServer() &&
        FPackageName::DoesPackageExist(FString(Root)+TEXT("SK_Hush"));
    return Enabled;
#else
    return false;
#endif
}

bool HushCutAvailable(int32 Index)
{
    return Index>=0 && Index<int32(UE_ARRAY_COUNT(HushCuts)) && HushAvailable() &&
        FPackageName::DoesPackageExist(FString(Root)+TEXT("Hair/")+HushCuts[Index].Id);
}

bool HushFaceAvailable()
{
    static const bool Installed=[]
    {
        if (!HushAvailable()) return false;
        const auto Has=[](const FString& Name){ return FPackageName::DoesPackageExist(FString(Root)+Name); };
        for (const FOption& Item : HushBeards)
            if (!Has(FString(TEXT("Hair/HushBeard"))+Item.Id) || !Has(FString(TEXT("Textures/T_Hush_Beard_"))+Item.Id)) return false;
        return true;
    }();
    return Installed;
}

bool HushScarsAvailable()
{
    static const bool Installed=[]
    {
        if (!HushAvailable()) return false;
        for (const FOption& Item : HushScars)
            if (!FPackageName::DoesPackageExist(FString(Root)+TEXT("Textures/T_Hush_Scar_")+Item.Id)) return false;
        return true;
    }();
    return Installed;
}

bool HushColoursAvailable()
{
    // Imported together with the skin material that takes the colours.
    static const bool Installed=HushAvailable() && FPackageName::DoesPackageExist(FString(Root)+TEXT("Textures/T_Hush_Tone"));
    return Installed;
}

FLinearColor HushTone(int32 Field,int32 Choice)
{
    static const FLinearColor Skins[HushSkinTones]={
        {.56f,.36f,.27f},{.68f,.49f,.39f},{.47f,.285f,.185f},{.36f,.205f,.125f},
        {.26f,.14f,.082f},{.165f,.084f,.048f},{.105f,.053f,.030f},{.062f,.032f,.020f}};
    // Dark brown, black, brown, light brown, dark blonde, blonde, platinum, ginger, auburn, grey, white, red, blue, green.
    static const FLinearColor Hairs[HushHairColours]={
        {.016f,.0095f,.006f},{.0042f,.0040f,.0044f},{.040f,.021f,.0115f},{.092f,.052f,.027f},{.165f,.096f,.046f},
        {.30f,.185f,.088f},{.40f,.30f,.185f},{.115f,.034f,.0125f},{.062f,.0135f,.0085f},{.125f,.122f,.12f},
        {.52f,.52f,.52f},{.20f,.007f,.009f},{.012f,.045f,.16f},{.018f,.085f,.042f}};
    return Field==Skin ? Skins[FMath::Clamp(Choice,0,HushSkinTones-1)] : Hairs[FMath::Clamp(Choice,0,HushHairColours-1)];
}

bool IsHush(const FLook& Look)
{
    if (!HushAvailable()) return false;
    FLook Plain=Look;
    const FLook Preset=Hero(Heroes);
    for (const int32 Field : {int32(Cut),int32(Beard),int32(Mark),int32(Skin),int32(Hair)}) Plain[Field]=Preset[Field];
    return Plain==Preset;
}

const TCHAR* HeroName(int32 Index)
{
    if (Index==Heroes && HushAvailable()) return HushName;
    static const TCHAR* Names[Heroes]={TEXT("Inmate"),RavenName,TEXT("Locksmith")};
    return Names[FMath::Clamp(Index,0,Heroes-1)];
}

FLook Hero(int32 Index)
{
    // Keep the local Hush preset outside the legacy bot rotation and packet layout.
    if (Index==Heroes && HushAvailable())
    {
        FLook Trial;
        for (int32& Field : Trial) Field=0;
        // He starts with the Crop.
        Trial[Cut]=1;
        return Trial;
    }
    // Sex, body, face, skin, eyes, brows, cut, hair, tips, beard, beard colour, makeup, shadow, lips, mark, ink by area.
    static constexpr int32 Values[Heroes][Count]={
        {0,0,0,3,1,5, 4,5,5, 0,5, 0,0,3, 2, 1,1,1,1,3,4},
        {1},
        {0,3,4,2,3,11, 9,13,18, 7,13, 0,0,3, 1, 2,3,2,2,2,1}};
    FLook Look;
    for (int32 I=0;I<Count;++I) Look[I]=Values[FMath::Clamp(Index,0,Heroes-1)][I];
    // Start Raven with a clean face and body. Saved looks and legacy packets retain their own flags.
    if (Look[Sex]==1)
        for (int32 I=HideHair;I<=HideArm;++I) Look[I]=1;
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
    if (Look[Sex]==1) Look=RavenScars::Select(Look,RavenScars::Selected(Look));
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

#if WITH_EDITOR
// Keep older FitLab installations usable when the optional portrait materials are absent.
static UMaterialInterface* PortraitMaterial(const TCHAR* Path)
{
    if (!FPackageName::DoesPackageExist(Path)) return nullptr;
    return LoadObject<UMaterialInterface>(nullptr,Path,nullptr,LOAD_NoWarn);
}
#endif

#if WITH_EDITOR
static const FName HairTag=TEXT("RavenHair"), HushBeardTag=TEXT("HushBeard");

// One removable hair component, rigid on the head bone.
static void MountHair(USkeletalMeshComponent& Mount,UPrimitiveComponent& Part,FName Style,const FTransform& Pivot,FName Kind=HairTag)
{
    Part.ComponentTags.Add(Kind);
    Part.ComponentTags.Add(Style);
    Part.ComponentTags.Add(WornTag);
    Part.SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part.SetGenerateOverlapEvents(false);
    Part.SetCanEverAffectNavigation(false);
    Part.SetOwnerNoSee(Mount.bOwnerNoSee);
    Part.SetupAttachment(&Mount,TEXT("head"));
    const auto& Ref=Mount.GetSkeletalMeshAsset()->GetRefSkeleton();
    const auto Rest=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Ref.FindBoneIndex(TEXT("head")));
    Part.SetRelativeTransform(Pivot*FTransform(Rest.GetRotation().Inverse()));
    Part.RegisterComponent();
}

// Hair or beard of Hush. The grooms are authored around his own rest pose. An empty name removes the part.
static void HushGroom(USkeletalMeshComponent& Rig,USkeletalMeshComponent& Mount,UPrimitiveComponent* Part,FName Kind,const FString& Name,int32 Colour)
{
    const auto Dye=[Colour](UPrimitiveComponent& Strands)
    {
        auto* Mat=Cast<UMaterialInstanceDynamic>(Strands.GetMaterial(0));
        // The groom already has the first colour.
        if (!Mat && Colour) Mat=Strands.CreateDynamicMaterialInstance(0);
        if (Mat) Mat->SetVectorParameterValue(TEXT("Color"),HushTone(Hair,Colour));
    };
    if (Part && !Name.IsEmpty() && Part->ComponentHasTag(FName(Name)))
    {
        Dye(*Part);
        return;
    }
    if (Part) Part->DestroyComponent();
    if (Name.IsEmpty()) return;
    auto* Groom=Load<UObject>(TEXT("Hair/")+Name);
    auto* Type=LoadClass<UPrimitiveComponent>(nullptr,TEXT("/Script/HairStrandsCore.GroomComponent"));
    const auto& Own=Rig.GetSkeletalMeshAsset()->GetRefSkeleton();
    const int32 Head=Own.FindBoneIndex(TEXT("head"));
    if (!Groom || !Type || Head==INDEX_NONE || Mount.GetBoneIndex(TEXT("head"))==INDEX_NONE) return;
    const FVector Joint=FAnimationRuntime::GetComponentSpaceTransformRefPose(Own,Head).GetLocation();
    Part=NewObject<UPrimitiveComponent>(Rig.GetOwner(),Type);
    MountHair(Mount,*Part,FName(Name),FTransform(FRotator(0,90,0),-Joint),Kind);
    Part->ProcessEvent(Part->FindFunctionChecked(TEXT("SetGroomAsset")),&Groom);
    Dye(*Part);
    UE_LOG(LogTemp,Display,TEXT("HUSH hair=%s joint=%s match=%d"),*Groom->GetName(),*Joint.ToCompactString(),&Mount!=&Rig);
}

// Skin tone, and the colour of the hair on the shades of the scalp, brows and beard.
static void HushColours(USkeletalMeshComponent& Rig,const FLook& Look)
{
    auto* Mat=HushColoursAvailable() ? Instance(Rig,TEXT("Hush_Skin")) : nullptr;
    if (!Mat) return;
    const FLinearColor C=HushTone(Hair,Look[Hair]);
    // Platinum and the three strong colours are dyes, so the brows stay dark.
    const bool bDyed=Look[Hair]==6 || Look[Hair]>=11;
    const FLinearColor Dark(.017f,.0125f,.010f);
    Mat->SetVectorParameterValue(TEXT("Color"),HushTone(Skin,Look[Skin]));
    Mat->SetVectorParameterValue(TEXT("ScalpTint"),Look[Hair] ? C*1.05f : Dark);
    Mat->SetVectorParameterValue(TEXT("BrowTint"),Look[Hair] && !bDyed ? FLinearColor(C.R*.50f,C.G*.44f,C.B*.42f) : Dark);
    Mat->SetVectorParameterValue(TEXT("BeardTint"),Look[Hair] ? C*1.6f+FLinearColor(.006f,.006f,.006f) : FLinearColor(.030f,.021f,.016f));
}

// The beard with the shade under it, and the mark.
static void HushFace(USkeletalMeshComponent& Rig,USkeletalMeshComponent& Mount,UPrimitiveComponent* Part,const FLook& Look)
{
    const auto Pick=[](bool bReady,TConstArrayView<FOption> List,int32 Choice)
    {
        return bReady && List.IsValidIndex(Choice-1) ? FString(List[Choice-1].Id) : FString();
    };
    const FString Whiskers=Pick(HushFaceAvailable(),HushBeards,Look[Beard]),Scar=Pick(HushScarsAvailable(),HushScars,Look[Mark]);
    if (auto* Mat=Instance(Rig,TEXT("Hush_Skin")))
    {
        const auto Layer=[Mat](FName Map,FName Strength,const TCHAR* Prefix,const FString& Name)
        {
            auto* Mask=Name.IsEmpty() ? nullptr : Texture(Prefix+Name);
            if (Mask) Mat->SetTextureParameterValue(Map,Mask);
            Mat->SetScalarParameterValue(Strength,Mask ? 1.f : 0.f);
        };
        Layer(TEXT("Beard"),TEXT("HasBeard"),TEXT("T_Hush_Beard_"),Whiskers);
        Layer(TEXT("Scar"),TEXT("HasScar"),TEXT("T_Hush_Scar_"),Scar);
    }
    // The Wardrobe looks closely at a scar right after it is chosen.
    if (!Scar.IsEmpty() && &Mount==&Rig) Rig.PrestreamTextures(5.f,true);
    HushGroom(Rig,Mount,Part,HushBeardTag,Whiskers.IsEmpty() ? FString() : TEXT("HushBeard")+Whiskers,HushColoursAvailable() ? Look[Hair] : 0);
}

// The hair and the shade under it.
static void HushHair(USkeletalMeshComponent& Rig,USkeletalMeshComponent& Mount,UPrimitiveComponent* Part,const FLook& Look)
{
    const int32 Index=Look[Cut]-1;
    const bool bHair=HushCutAvailable(Index);
    if (auto* Mat=Instance(Rig,TEXT("Hush_Skin")))
    {
        auto* Mask=bHair ? Texture(FString(TEXT("T_Hush_Scalp_"))+(HushCuts[Index].Id+4)) : nullptr;
        if (Mask) Mat->SetTextureParameterValue(TEXT("Scalp"),Mask);
        Mat->SetScalarParameterValue(TEXT("HasScalp"),Mask ? 1.f : 0.f);
    }
    HushGroom(Rig,Mount,Part,HairTag,bHair ? FString(HushCuts[Index].Id) : FString(),HushColoursAvailable() ? Look[Hair] : 0);
}
#endif

void Apply(USkeletalMeshComponent& Rig,const FLook& Wanted)
{
    FLook Look=Wanted;
    Check(Look);
    const bool bRaven=Look[Sex]==1 && RavenAvailable();
    // Without the private base the Inmate stands in for her.
    if (Look[Sex]==1 && !bRaven) Look=Hero(0);
    // Keep the same GPU morph buffers when switching between the original and a sculpt.
    const bool bFaceMesh=bRaven && RavenFacesAvailable();
    const bool bFace=bFaceMesh && Look[Face];
    const bool bTint=bFaceMesh && (Look[Face] || Look[Skin]);
    auto* Mesh=bRaven ? LoadObject<USkeletalMesh>(nullptr,TEXT("/FitLab/SK_Raven.SK_Raven")) :
        InmateAvailable() ? Load<USkeletalMesh>(TEXT("SK_Street_M")) :
        LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"));
#if WITH_EDITOR
    // Local fitting session only. Never substitute a remote player's appearance.
    USkeletalMesh* Trial=nullptr;
    if (IsHush(Look))
    {
        const APawn* OwnerPawn=Cast<APawn>(Rig.GetOwner());
        if (!Rig.LeaderPoseComponent.IsValid() || !OwnerPawn || (OwnerPawn->IsPlayerControlled() && OwnerPawn->IsLocallyControlled()))
            Trial=Load<USkeletalMesh>(TEXT("SK_Hush"));
        if (Trial) Mesh=Trial;
    }
#endif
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
    UPrimitiveComponent* BeardPart=nullptr;
    for (USceneComponent* Child : Mount.GetAttachChildren())
        if (Child->ComponentHasTag(HairTag)) GroomPart=Cast<UPrimitiveComponent>(Child);
        else if (Child->ComponentHasTag(HushBeardTag)) BeardPart=Cast<UPrimitiveComponent>(Child);
    if (BeardPart && !Trial) BeardPart->DestroyComponent();
    if (bRaven)
    {
        Rig.ComponentTags.AddUnique(TEXT("Fit12Body"));
        Rig.SetRelativeScale3D(FVector::OneVector);
        Rig.ClearMorphTargets();
        if (bFace) Rig.SetMorphTarget(FName(*FString::Printf(TEXT("RavenFace%02d"),Look[Face])),1.f);
        if (bFaceMesh && !Leader) Rig.ClearMotionVector();
        // Warm both optional materials before the first wardrobe toggle on a cold cache.
        if (!Leader && RavenLayersAvailable())
        {
            static TSharedPtr<FStreamableHandle> LayerLoad;
            if (!LayerLoad)
            {
                TArray<FSoftObjectPath> Paths;
                Paths.Emplace(TEXT("/FitLab/M_RavenLayers.M_RavenLayers"));
                if (RavenArmAvailable()) Paths.Emplace(TEXT("/FitLab/M_RavenArmLayers.M_RavenArmLayers"));
                if (RavenScars::Installed()) Paths.Emplace(TEXT("/FitLab/M_RavenScars.M_RavenScars"));
                if (RavenPaint::Installed()) Paths.Emplace(TEXT("/FitLab/M_RavenFacePaint.M_RavenFacePaint"));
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
        const int32 Scar=RavenScars::Selected(Look);
        if (LeftEye!=INDEX_NONE && RightEye!=INDEX_NONE)
        {
            auto* Iris=bFace ? PortraitMaterial(TEXT("/FitLab/M_R3_Eye")) : nullptr;
            if (Iris && !Leader && Iris->IsCompiling()) Iris->EnsureIsComplete();
            Rig.SetMaterial(RightEye,Iris);
            Rig.SetMaterial(LeftEye,Scar==RavenScars::WhiteEye ? nullptr :
                (Iris ? Iris : Mesh->GetMaterials()[RightEye].MaterialInterface.Get()));
        }
        const int32 BrowSlot=FindRavenSlot(TEXT("M_RR12_Brows"));
        if (BrowSlot!=INDEX_NONE)
        {
            auto* Brow=bFace ? PortraitMaterial(TEXT("/FitLab/M_R3_Brows")) : nullptr;
            if (Brow && !Leader && Brow->IsCompiling()) Brow->EnsureIsComplete();
            Rig.SetMaterial(BrowSlot,Brow);
        }
        // Keep the approved skin material while all skin layers are on.
        const int32 SkinSlot=FindRavenSlot(TEXT("M_RR12_Skin"));
        if (SkinSlot!=INDEX_NONE)
        {
            UMaterialInstanceDynamic* Layers=nullptr;
            const bool bArm=Look[HideArm] && RavenArmAvailable();
            auto* PaintMask=Look[Makeup] && RavenPaint::Installed() ?
                LoadObject<UTexture2D>(nullptr,*RavenPaint::MaskPath(Look[Makeup])) : nullptr;
            auto* ScarMask=Scar && RavenScars::Installed() ?
                LoadObject<UTexture2D>(nullptr,*RavenScars::MaskPath(Scar)) : nullptr;
            if (ScarMask || PaintMask || bTint || bArm || ((Look[HideHeart] || Look[HideScar] || Look[HideMakeup]) && RavenLayersAvailable()))
            {
                const FString LayerName=bTint ? FString(TEXT("M_RavenFaceLayers")) : FString(bArm ? TEXT("M_RavenArmLayers") : TEXT("M_RavenLayers"));
                // Both the playable rig and the wardrobe use the same skin, including overlays.
                auto* Portrait=bFace ? PortraitMaterial(ScarMask ? TEXT("/FitLab/M_R4_Scars") :
                    PaintMask ? TEXT("/FitLab/M_R4_Paint") : TEXT("/FitLab/M_R4_Layers")) : nullptr;
                if (bFace && !Portrait) Portrait=PortraitMaterial(ScarMask ? TEXT("/FitLab/M_R3_Scars") :
                    PaintMask ? TEXT("/FitLab/M_R3_Paint") : TEXT("/FitLab/M_R3_Layers"));
                auto* Parent=Portrait ? Portrait : (ScarMask ? LoadObject<UMaterialInterface>(nullptr,RavenScars::Material) : nullptr);
                if (!Parent)
                {
                    ScarMask=nullptr;
                    if (PaintMask) Parent=LoadObject<UMaterialInterface>(nullptr,RavenPaint::Material);
                }
                if (!Parent)
                {
                    PaintMask=nullptr;
                    Parent=LoadObject<UMaterialInterface>(nullptr,*(TEXT("/FitLab/")+LayerName));
                }
                if (Parent)
                {
                    if (!Leader) Parent->EnsureIsComplete();
                    Layers=Cast<UMaterialInstanceDynamic>(Rig.GetMaterial(SkinSlot));
                    if (!Layers || Layers->Parent!=Parent) Layers=UMaterialInstanceDynamic::Create(Parent,&Rig);
                    if (ScarMask)
                    {
                        Layers->SetTextureParameterValue(TEXT("RavenScarMap"),ScarMask);
                        Layers->SetScalarParameterValue(TEXT("RavenScarActive"),1.f);
                        Layers->SetScalarParameterValue(TEXT("RavenPaintActive"),PaintMask ? 1.f : 0.f);
                        UE_LOG(LogTemp,Display,TEXT("RAVEN_SCAR id=%d mask=%s match=%d"),Scar,*ScarMask->GetName(),Leader!=nullptr);
                    }
                    if (PaintMask)
                    {
                        RavenPaint::SetParameters(*Layers,Look,PaintMask);
                        UE_LOG(LogTemp,Display,TEXT("RAVEN_PAINT mask=%s shadow=%d lips=%d match=%d"),
                            *PaintMask->GetName(),Look[Shadow],Look[Lips],Leader!=nullptr);
                    }
                    const bool bGraphite=Portrait && !PaintMask && !Look[HideMakeup];
                    if (Portrait)
                    {
                        // Roughness values from the approved Blender finishes, in selection order.
                        static constexpr float Finish[RavenFaceCount]={.5f,.40f,.52f,.49f,.28f,.34f,.43f,.27f};
                        Layers->SetScalarParameterValue(TEXT("RavenLipFinish"),Finish[Look[Face]]);
                        Layers->SetScalarParameterValue(TEXT("RavenGraphite"),bGraphite ? 1.f : 0.f);
                    }
                    if (bTint || PaintMask || ScarMask)
                    {
                        Layers->SetVectorParameterValue(TEXT("RavenSkinGain"),RavenSkinGain(Look[Face],Look[Skin]));
                        Layers->SetScalarParameterValue(TEXT("RavenFaceActive"),bFace ? .68f : 0.f);
                    }
                    if (bArm || bTint || PaintMask || ScarMask) Layers->SetScalarParameterValue(TEXT("HideArm"),bArm ? 1.f : 0.f);
                    Layers->SetScalarParameterValue(TEXT("HideHeart"),Look[HideHeart]);
                    Layers->SetScalarParameterValue(TEXT("HideScar"),ScarMask ? 1.f : float(Look[HideScar]));
                    Layers->SetScalarParameterValue(TEXT("HideMakeup"),(PaintMask || bGraphite) ? 1.f : float(Look[HideMakeup]));
                }
            }
            Rig.SetMaterial(SkinSlot,Layers);
            if (Layers && !Leader) Rig.PrestreamTextures(5.f,true);
        }
        UE_LOG(LogTemp,Display,TEXT("RAVEN layers hair=%d heart=%d scar=%d makeup=%d arm=%d skin=%s match=%d"),
            !Look[HideHair],!Look[HideHeart],Scar,!Look[HideMakeup],!Look[HideArm],*GetNameSafe(Rig.GetMaterial(SkinSlot)),Leader!=nullptr);
        static TAutoConsoleVariable<int32> CardsMode(TEXT("Shadyport.RavenCards"),0,TEXT("Use the private Raven hair cards when available."));
        if (Look[HideHair])
        {
            if (GroomPart) GroomPart->DestroyComponent();
            return;
        }
        const int32 Style=RavenCutAvailable(Look[Cut]) ? Look[Cut] : 0;
        const TCHAR* AssetId=RavenCuts[Style].Id;
        const FName StyleTag(AssetId);
        if (GroomPart && !GroomPart->ComponentHasTag(StyleTag))
        {
            GroomPart->DestroyComponent();
            GroomPart=nullptr;
        }
        if (!GroomPart)
        {
            const auto& Ref=Mount.GetSkeletalMeshAsset()->GetRefSkeleton();
            const int32 Head=Ref.FindBoneIndex(TEXT("head"));
            auto* Groom=LoadObject<UObject>(nullptr,*FString::Printf(TEXT("/FitLab/%s.%s"),AssetId,AssetId));
            if (Head==INDEX_NONE || !Groom) return;
            auto* Type=LoadClass<UPrimitiveComponent>(nullptr,TEXT("/Script/HairStrandsCore.GroomComponent"));
            UStaticMesh* Cards=nullptr;
            if (Style==0 && (CardsMode.GetValueOnGameThread() || FParse::Param(FCommandLine::Get(),TEXT("RavenCards"))) &&
                FPackageName::DoesPackageExist(TEXT("/FitLab/RavenCards")))
                Cards=LoadObject<UStaticMesh>(nullptr,TEXT("/FitLab/RavenCards.RavenCards"));
            if (Cards)
            {
                auto* Part=NewObject<UStaticMeshComponent>(Rig.GetOwner());
                Part->SetStaticMesh(Cards);
                GroomPart=Part;
            }
            else GroomPart=NewObject<UPrimitiveComponent>(Rig.GetOwner(),Type);
            // Groom_Raven_Wolfcut is authored in centimetres around the original head, not the scalp centre.
            // Fit its crown and nape to the narrower Tactical skull without moving the head socket.
            const bool bTactical=FindRavenSlot(TEXT("M_Raven_Cloth20"))!=INDEX_NONE;
            const FVector GroomScale=bTactical ? FVector(.98,.98,1.015) : FVector::OneVector;
            const FVector GroomOffset=bTactical ? FVector(0,.45,.06) : FVector::ZeroVector;
            const FTransform Pivot(FRotator(0,90,0),FVector(0,-.16,-153.13)*GroomScale+GroomOffset,GroomScale);
            MountHair(Mount,*GroomPart,StyleTag,Pivot);
            if (!Cards) GroomPart->ProcessEvent(GroomPart->FindFunctionChecked(TEXT("SetGroomAsset")),&Groom);
            UE_LOG(LogTemp,Display,TEXT("RAVEN body=%s hair=%s match=%d"),*Mesh->GetName(),*(Cards ? Cards->GetName() : Groom->GetName()),Leader!=nullptr);
        }
        return;
    }
    Rig.ComponentTags.Remove(TEXT("Fit12Body"));
    if (GroomPart && !Trial) GroomPart->DestroyComponent();
    if (!Trial && !InmateAvailable()) return;
    if (Trial)
    {
        Rig.ClearMorphTargets();
        Rig.SetRelativeScale3D(FVector::OneVector);
        for (USceneComponent* Child : Mount.GetAttachChildren())
            if (Child->ComponentHasTag(TEXT("StreetCut")) || Child->ComponentHasTag(TEXT("StreetBeard")))
                if (auto* Part=Cast<USkeletalMeshComponent>(Child)) Part->SetSkeletalMesh(nullptr);
        // The studio lamps wash out the skin. A match keeps the plain colour.
        if (auto* Mat=Instance(Rig,TEXT("Hush_Skin"))) Mat->SetScalarParameterValue(TEXT("Stage"),Leader ? 0.f : 1.f);
        // The Wardrobe looks closely, so it always shows the full mesh.
        Rig.SetForcedLOD(Leader ? 0 : 1);
        HushColours(Rig,Look);
        HushHair(Rig,Mount,GroomPart,Look);
        HushFace(Rig,Mount,BeardPart,Look);
        UE_LOG(LogTemp,Display,TEXT("HUSH mesh=%s match=%d slots=%d"),*Trial->GetName(),Leader!=nullptr,Rig.GetNumMaterials());
        return;
    }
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
#if WITH_EDITOR
    // A small, diffuse fill for the local face in backlight. Channel 1 excludes the environment.
    for (USceneComponent* Child : TArray<USceneComponent*>(Leader.GetAttachChildren()))
        if (Child && Child->ComponentHasTag(TEXT("RavenFaceFill"))) Child->DestroyComponent();
    const auto* Pawn=Cast<APawn>(Leader.GetOwner());
    const bool bFill=Pawn && Pawn->IsLocallyControlled() && Look[Sex]==1 && Look[Face]>0 &&
        Rig->ComponentHasTag(TEXT("Fit12Body")) && Leader.GetBoneIndex(TEXT("head"))!=INDEX_NONE;
    Rig->SetLightingChannels(true,bFill,false);
    for (USceneComponent* Child : Leader.GetAttachChildren())
        if (Child->ComponentHasTag(TEXT("RavenHair")))
            if (auto* Hair=Cast<UPrimitiveComponent>(Child)) Hair->SetLightingChannels(true,bFill,false);
    if (bFill)
    {
        const auto& Ref=Leader.GetSkeletalMeshAsset()->GetRefSkeleton();
        const auto Rest=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Leader.GetBoneIndex(TEXT("head")));
        auto* Fill=NewObject<UPointLightComponent>(Leader.GetOwner());
        Fill->ComponentTags.Add(TEXT("RavenFaceFill"));
        Fill->SetupAttachment(&Leader,TEXT("head"));
        Fill->SetRelativeLocation(Rest.GetRotation().UnrotateVector(FVector(4,51,11)));
        Fill->SetMobility(EComponentMobility::Movable);
        Fill->SetLightingChannels(false,true,false);
        Fill->SetCastShadows(false);
        Fill->SetIntensityUnits(ELightUnits::Candelas);
        Fill->SetIntensity(.43f);
        Fill->SetSourceRadius(21.f);
        Fill->SetAttenuationRadius(78.f);
        Fill->SetSpecularScale(.15f);
        Fill->SetLightColor(FLinearColor(.91f,.95f,1.f));
        Fill->RegisterComponent();
    }
#endif
}

TArray<uint8> Pack(const FLook& Look)
{
    TArray<uint8> Data;
    const bool bExtended=Look[HideHair] || Look[HideHeart] || Look[HideScar] || Look[HideMakeup] || Look[HideArm];
    for (int32 I=0;I<(bExtended ? Count : HideHair);++I) Data.Add(uint8(I==Body && Look[Sex]==1 ? 0 : Look[I]));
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
    FLook Look=Hero(HushAvailable() ? Heroes : (!InmateAvailable() && RavenAvailable() ? 1 : 0));
#if !UE_BUILD_SHIPPING
    // Lets a network test start two different characters, and the body tests pick a sex and a body.
    const auto Pick=[](FLook Chosen)
    {
        int32 Value=0;
        if (FParse::Value(FCommandLine::Get(),TEXT("StreetSex="),Value)) SetSex(Chosen,Value);
        if (FParse::Value(FCommandLine::Get(),TEXT("StreetBody="),Value)) Chosen[Body]=Value;
        if (FParse::Value(FCommandLine::Get(),TEXT("StreetCut="),Value)) Chosen[Cut]=Value;
        if (FParse::Value(FCommandLine::Get(),TEXT("StreetFace="),Value)) Chosen[Face]=Value;
        if (FParse::Value(FCommandLine::Get(),TEXT("StreetSkin="),Value)) Chosen[Skin]=Value;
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
    for (int32 I=0;I<HideHair;++I) ReadLook(Profile,I,Look[I]);
    // Pre-layer profiles have no choices for these fields. Preserve every explicit selection.
    const FLook Defaults=Hero(Look[Sex]==1 ? 1 : 0);
    for (int32 I=HideHair;I<Count;++I)
    {
        Look[I]=Defaults[I];
        ReadLook(Profile,I,Look[I]);
    }
    if (Look[Sex]==1)
    {
        // Old female indices described a retired mesh and resolve to the single Raven mesh.
        Look[Body]=0;
        int32 SavedCut=0;
        Look[Cut]=Profile.GetInt(TEXT("Wardrobe"),TEXT("RavenCut"),SavedCut) &&
            SavedCut>=0 && SavedCut<Limit(Cut,1) ? SavedCut : 0;
        // Ignore marks from retired female models unless the new Raven selection was saved.
        int32 Scar=0;
        Look[Mark]=0;
        if (Profile.GetInt(TEXT("Wardrobe"),TEXT("RavenScar"),Scar) && Scar>=0 && Scar<RavenScars::Choices)
            Look=RavenScars::Select(Look,Scar);
        // Retired female profiles used the male palette indices. Only opt in after a Raven save.
        int32 PaintVersion=0;
        if (!Profile.GetInt(TEXT("Wardrobe"),TEXT("RavenPaintVersion"),PaintVersion) || PaintVersion!=1)
            Look[Makeup]=Look[Shadow]=Look[Lips]=0;
        Look[Face]=Look[Skin]=0;
        if (RavenFacesAvailable())
        {
            Profile.GetInt(TEXT("Wardrobe"),TEXT("RavenFace"),Look[Face]);
            Profile.GetInt(TEXT("Wardrobe"),TEXT("RavenSkin"),Look[Skin]);
        }
    }
    Check(Look);
    if (HushAvailable() && (!Look[Sex] || !RavenAvailable()))
    {
        Look=Hero(Heroes);
        const auto Restore=[&](const TCHAR* Key,int32 Field,int32 Last)
        {
            int32 Value=0;
            if (Profile.GetInt(TEXT("Wardrobe"),Key,Value) && Value>=0 && Value<=Last) Look[Field]=Value;
        };
        Restore(TEXT("HushCut"),Cut,UE_ARRAY_COUNT(HushCuts));
        Restore(TEXT("HushBeard"),Beard,UE_ARRAY_COUNT(HushBeards));
        // HushScar held the list that was replaced on 22 December 2026.
        Restore(TEXT("HushMark"),Mark,UE_ARRAY_COUNT(HushScars));
        Restore(TEXT("HushSkin"),Skin,HushSkinTones-1);
        Restore(TEXT("HushHair"),Hair,HushHairColours-1);
        return Look;
    }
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
    if (HushAvailable()) return 0;
    if (!Profile.GetInt(TEXT("Wardrobe"),TEXT("Pieces"),Pieces) &&
        FParse::Param(FCommandLine::Get(),TEXT("ShadyportWardrobe")) && Installed()) Pieces=Both;
    return Normalize(HasWave() ? Pieces : (Pieces&Both));
}

bool Save(const FLook& Input,int32 Pieces)
{
    FLook Look=Input;
    if (Look[Sex]==1) Look[Body]=0;
    FConfigFile Profile;
    Profile.Read(File());
    const bool bRaven=Look[Sex]==1 && RavenAvailable();
    if (bRaven && RavenFacesAvailable())
    {
        Profile.SetString(TEXT("Wardrobe"),TEXT("RavenFace"),*FString::FromInt(Look[Face]));
        Profile.SetString(TEXT("Wardrobe"),TEXT("RavenSkin"),*FString::FromInt(Look[Skin]));
    }
    if (bRaven) Profile.SetString(TEXT("Wardrobe"),TEXT("RavenScar"),*FString::FromInt(RavenScars::Selected(Look)));
    if (bRaven) Profile.SetString(TEXT("Wardrobe"),TEXT("RavenPaintVersion"),TEXT("1"));
    if (bRaven) Profile.SetString(TEXT("Wardrobe"),TEXT("RavenCut"),*FString::FromInt(Look[Cut]));
    if (bRaven) Profile.SetString(TEXT("Wardrobe"),TEXT("RavenBody"),TEXT("0"));
    if (IsHush(Look))
    {
        Profile.SetString(TEXT("Wardrobe"),TEXT("HushCut"),*FString::FromInt(Look[Cut]));
        Profile.SetString(TEXT("Wardrobe"),TEXT("HushBeard"),*FString::FromInt(Look[Beard]));
        Profile.SetString(TEXT("Wardrobe"),TEXT("HushMark"),*FString::FromInt(Look[Mark]));
        Profile.SetString(TEXT("Wardrobe"),TEXT("HushSkin"),*FString::FromInt(Look[Skin]));
        Profile.SetString(TEXT("Wardrobe"),TEXT("HushHair"),*FString::FromInt(Look[Hair]));
    }
    if (!bRaven || RavenInstalled())
        Profile.SetString(TEXT("Wardrobe"),bRaven ? TEXT("RavenPieces") : TEXT("Pieces"),*FString::FromInt(Normalize(Pieces)));
    for (int32 I=0;I<Count;++I) Profile.SetString(TEXT("Street"),*FString::FromInt(I),*FString::FromInt(Look[I]));
    Profile.Remove(PreviousSection);
    FString Data;
    Profile.WriteToString(Data,File());
    return !Data.IsEmpty() && FFileHelper::SaveStringToFile(Data,*File(),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
}
