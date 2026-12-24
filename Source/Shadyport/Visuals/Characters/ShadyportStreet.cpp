#include "ShadyportStreet.h"
#include "ShadyportRavenPaint.h"
#include "ShadyportRavenScars.h"
#include "ShadyportFitting.h"
#include "ShadyportSavedFile.h"

#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
#include "Components/StaticMeshComponent.h"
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
    constexpr uint32 SkinTones[]={0xf2dcc0,0xe8c59f,0xcca47c,0xb18663,0x9d7558,0x6b4631};
    constexpr uint32 ShadowTones[]={0x7c5243,0x64402e,0x7e364b,0x613458,0x482243,0x1e1c22};
    constexpr uint32 LipTones[]={0xaf8376,0x9d6068,0x6b2e48,0x763b34,0x4f181d,0x302e2e};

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
}

bool RavenAvailable()
{
    // -NoRaven shows what a copy without her files sees.
    static const bool Installed=FApp::CanEverRender() && !IsRunningCommandlet() && !IsRunningDedicatedServer() &&
        !FParse::Param(FCommandLine::Get(),TEXT("NoRaven")) && FPackageName::DoesPackageExist(FString(Root)+RavenMeshName);
    return Installed;
}

// Every cut is a static mesh of ribbons made from its strands.
FString RavenCutPath(int32 Index)
{
    return FString(Root)+TEXT("Hair/SM_")+RavenCuts[Index].Id;
}

bool RavenCutAvailable(int32 Index)
{
    return Index>=0 && Index<int32(UE_ARRAY_COUNT(RavenCuts)) && RavenAvailable() &&
        FPackageName::DoesPackageExist(RavenCutPath(Index));
}

// The shapes are inside the mesh.
bool RavenFacesAvailable() { return RavenAvailable(); }

bool RavenColoursAvailable()
{
    static const bool Own=RavenAvailable() && FPackageName::DoesPackageExist(FString(Root)+TEXT("Textures/T_Raven_Detail_Tint"));
    return Own;
}

FLinearColor RavenTone(int32 Field,int32 Choice)
{
    // Black, hazel, amber, green, blue, ice, violet. The first entry of eyes and brows is only for the palette.
    static const FLinearColor EyeColours[RavenEyeColours]={
        {.008f,.0057f,.0047f},{.095f,.042f,.016f},{.215f,.098f,.022f},{.055f,.105f,.048f},{.050f,.105f,.190f},{.190f,.225f,.250f},{.095f,.056f,.160f}};
    // Black, brown, light brown, blonde, auburn, silver, white.
    static const FLinearColor BrowColours[RavenBrowColours]={
        {.0114f,.0093f,.0079f},{.034f,.0165f,.0085f},{.092f,.052f,.026f},{.235f,.138f,.060f},{.095f,.028f,.012f},{.23f,.245f,.265f},{.52f,.52f,.51f}};
    // Silver, black, dark brown, brown, caramel, dark blonde, blonde, platinum, ginger, auburn, red, pink, violet, blue.
    static const FLinearColor HairColours[RavenHairColours]={
        {.27f,.293f,.32f},{.0042f,.0040f,.0044f},{.030f,.0145f,.0080f},{.080f,.038f,.0175f},{.150f,.077f,.033f},{.235f,.140f,.062f},{.390f,.255f,.115f},
        {.560f,.490f,.390f},{.250f,.068f,.018f},{.105f,.018f,.0105f},{.240f,.008f,.010f},{.420f,.105f,.170f},{.115f,.040f,.200f},{.012f,.055f,.180f},
        // White, burgundy, orange, yellow, lime, green, teal, ice blue, midnight, lilac.
        {.62f,.61f,.59f},{.0634f,.003f,.0099f},{.4621f,.0893f,.0043f},{.5003f,.3345f,.0081f},{.1703f,.3422f,.0085f},{.0085f,.1207f,.028f},
        {.0056f,.2396f,.2003f},{.1703f,.3541f,.4906f},{.0043f,.0085f,.0425f},{.2936f,.2003f,.4169f}};
    if (Field==Eyes) return EyeColours[FMath::Clamp(Choice,0,RavenEyeColours-1)];
    if (Field==Tips) return HairColours[FMath::Clamp(Choice-1,0,RavenHairColours-1)];
    return Field==Brows ? BrowColours[FMath::Clamp(Choice,0,RavenBrowColours-1)] : HairColours[FMath::Clamp(Choice,0,RavenHairColours-1)];
}

bool RavenTipsAvailable(const FLook& Look)
{
    static const bool Own=RavenAvailable() && FPackageName::DoesPackageExist(FString(Root)+TEXT("Hair/M_Raven_LocksTwo"));
    const FString Id=RavenCuts[FMath::Clamp(Look[Cut],0,int32(UE_ARRAY_COUNT(RavenCuts))-1)].Id;
    return Own && !Look[HideHair] && Id!=TEXT("RavenBuzz") && Id!=TEXT("RavenStubble");
}

bool RavenTattoosAvailable()
{
    static const bool Own=RavenLayersAvailable() && FPackageName::DoesPackageExist(FString(Root)+TEXT("Textures/T_Raven_Ink"));
    return Own;
}

int32 FaceTattooCount(const FLook& Look)
{
    int32 N=Look[Sex]!=1 || Look[HideHeart] ? 0 : 1;
    for (int32 I=FaceTattoo;I<Count;++I) N+=Look[I]>0;
    return N;
}

FLinearColor RavenSkinGain(int32 Tone)
{
    // Zero is the approved complexion. The face changes only the shape, never a colour.
    if (Tone<=0) return FLinearColor::White;
    const FLinearColor Color=Swatch(Skin,Tone-1), Base=Swatch(Skin,2);
    return FLinearColor(Color.R/Base.R,Color.G/Base.G,Color.B/Base.B);
}

bool RavenLayersAvailable()
{
    static const bool Own=RavenAvailable() && FPackageName::DoesPackageExist(FString(Root)+TEXT("Materials/M_Raven_SkinLayers")) &&
        FPackageName::DoesPackageExist(FString(Root)+TEXT("Textures/T_Raven_Heart"));
    return Own;
}

bool RavenArmAvailable()
{
    static const bool Own=RavenLayersAvailable() && FPackageName::DoesPackageExist(FString(Root)+TEXT("Textures/T_Raven_Arm"));
    return Own;
}

bool Available()
{
    return RavenAvailable() || HushAvailable();
}

// Loads the bodies and hair of the practice targets. Let the editor
// finish compiling them before spawning the distant range targets.
bool PracticeLooksReady()
{
    if (!FApp::CanEverRender() || !Available()) return true;
    static TSharedPtr<FStreamableHandle> Handle;
    static bool bReady=false;
    if (bReady) return true;
    if (!Handle)
    {
        TArray<FSoftObjectPath> Paths;
        const auto Add=[&Paths](const FString& Package)
        {
            if (FPackageName::DoesPackageExist(Package)) Paths.Add(FSoftObjectPath(Package+TEXT(".")+FPackageName::GetShortName(Package)));
        };
        if (RavenAvailable()) { Add(FString(Root)+RavenMeshName); Add(RavenCutPath(Hero(1)[Cut])); }
        if (HushAvailable()) { Add(FString(Root)+HushMeshName); Add(HushCutPath(Hero(0)[Cut]-1)); }
        if (Paths.IsEmpty()) return bReady=true;
        Handle=UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
        if (!Handle) return bReady=true;
    }
    if (!Handle->HasLoadCompleted()) return false;
#if WITH_EDITOR
    TArray<UObject*> Assets;
    Handle->GetLoadedAssets(Assets);
    for (UObject* Asset:Assets)
    {
        if (auto* Mesh=Cast<USkeletalMesh>(Asset); Mesh && Mesh->IsCompiling()) return false;
        if (auto* Mesh=Cast<UStaticMesh>(Asset); Mesh && Mesh->IsCompiling()) return false;
    }
#endif
    bReady=true;
    return true;
}

int32 Limit(int32 Field,int32 ForSex)
{
    if (Field==Sex) return 2;
    // Dedicated servers validate choices without loading private editor packages.
    if (Field>=HideHair && Field<Count) 
    {
        if (Field<BodyInk) return ForSex==1 ? 2 : 1;
        if (Field>=FaceTattoo) return FaceTattoos+1;
        return ForSex!=1 && (Field==BodyInk+EZone::Torso || Field==BodyInk+EZone::Back) ? 1 : ZoneTattoos+1;
    }
    if (ForSex==1 && Field==Tips) return RavenHairColours+1;
    if (ForSex==1 && Field==Mark) return RavenScars::Choices;
    if (ForSex==1 && Field==Makeup) return RavenPaint::StyleCount;
    if (ForSex==1 && (Field==Shadow || Field==Lips)) return Tones+1;
    if (ForSex==1 && Field==Face) return RavenFaceCount;
    if (ForSex==1 && Field==Skin) return Tones+1;
    if (ForSex==1 && Field==Cut) return UE_ARRAY_COUNT(RavenCuts);
    if (ForSex==1 && Field==Eyes) return RavenEyeColours;
    if (ForSex==1 && Field==Brows) return RavenBrowColours;
    if (ForSex==1 && Field==Hair) return RavenHairColours;
    if (ForSex==1) return 1;
    if (Field==Face) return HushFaceCount;
    if (Field==Skin) return HushSkinTones;
    if (Field==Eyes) return HushEyeColours;
    if (Field==Brows) return HushBrowColours;
    if (Field==Cut) return 1+UE_ARRAY_COUNT(HushCuts);
    if (Field==Hair) return HushHairColours;
    if (Field==Tips || Field==BeardColor) return HushHairColours+1;
    if (Field==Beard) return 1+UE_ARRAY_COUNT(HushBeards);
    if (Field==Mark) return 1+UE_ARRAY_COUNT(HushScars);
    // Body, make-up and the older tattoos have no choices. Their fields keep their place in the packet.
    return 1;
}

bool HushAvailable()
{
    static const bool Enabled=FApp::CanEverRender() && !IsRunningCommandlet() && !IsRunningDedicatedServer() &&
        FPackageName::DoesPackageExist(FString(Root)+HushMeshName);
    return Enabled;
}

FString HushCutPath(int32 Index)
{
    return FString(Root)+TEXT("Hair/SM_")+HushCuts[Index].Id;
}

bool HushCutAvailable(int32 Index)
{
    return Index>=0 && Index<int32(UE_ARRAY_COUNT(HushCuts)) && HushAvailable() &&
        FPackageName::DoesPackageExist(HushCutPath(Index));
}

bool HushFaceAvailable()
{
    static const bool Installed=[]
    {
        if (!HushAvailable()) return false;
        const auto Has=[](const FString& Name){ return FPackageName::DoesPackageExist(FString(Root)+Name); };
        for (const FOption& Item : HushBeards)
            if (!Has(FString(TEXT("Hair/SM_HushBeard"))+Item.Id) || !Has(FString(TEXT("Textures/T_Hush_Beard_"))+Item.Id)) return false;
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

bool HushTypesAvailable()
{
    static const bool Installed=HushColoursAvailable() && FPackageName::DoesPackageExist(FString(Root)+TEXT("Hair/SM_HushBeardFull7"));
    return Installed;
}

bool HushTattoosAvailable()
{
    static const bool Installed=HushColoursAvailable() && FPackageName::DoesPackageExist(FString(Root)+TEXT("Textures/T_Hush_Ink")) &&
        FPackageName::DoesPackageExist(FString(Root)+TEXT("Materials/M_Hush_SkinInk")) && FPackageName::DoesPackageExist(FString(Root)+TEXT("Hair/M_Raven_LocksCalm"));
    return Installed;
}

bool HushTipsAvailable(const FLook& Look)
{
    // The shaved cut has no locks for a second colour.
    return HushTattoosAvailable() && HushCutAvailable(Look[Cut]-1) && FString(HushCuts[Look[Cut]-1].Id)!=TEXT("HushBuzz");
}

FLinearColor HushTone(int32 Field,int32 Choice)
{
    static const FLinearColor Skins[HushSkinTones]={
        {.56f,.36f,.27f},{.68f,.49f,.39f},{.47f,.285f,.185f},{.36f,.205f,.125f},
        {.26f,.14f,.082f},{.165f,.084f,.048f},{.105f,.053f,.030f},{.062f,.032f,.020f}};
    if (Field==Skin) return Skins[FMath::Clamp(Choice,0,HushSkinTones-1)];
    // His own brown eyes come first and black takes the place of hazel. The rest is the list of Raven.
    if (Field==Eyes) return Choice<=0 ? FLinearColor(.10f,.055f,.03f) : RavenTone(Eyes,Choice==1 ? 0 : Choice);
    if (Field==Brows) return RavenTone(Brows,Choice-1);
    if (Field==Tips) return HushTone(Hair,Choice-1);
    // His own dark brown comes first and silver takes the place of the dark brown of Raven.
    return Choice<=0 ? FLinearColor(.016f,.0095f,.006f) : RavenTone(Hair,Choice==2 ? 0 : Choice);
}

static int32 HushBeardColour(const FLook& Look) { return Look[BeardColor] ? Look[BeardColor]-1 : Look[Hair]; }

bool IsHush(const FLook& Look) { return Look[Sex]!=1; }

const TCHAR* HeroName(int32 Index) { return Index==1 ? RavenName : HushName; }

FLook Hero(int32 Index)
{
    FLook Look;
    for (int32& Field : Look) Field=0;
    if (Index==1)
    {
        // Raven starts with the Wolf cut and a clean face and body.
        Look[Sex]=1;
        for (int32 I=HideHeart;I<=HideArm;++I) Look[I]=1;
    }
    // Hush starts with the Crop.
    else Look[Cut]=1;
    return Look;
}

FLinearColor Swatch(int32 Field,int32 Choice)
{
    const uint32* List=Field==Skin ? SkinTones : Field==Shadow ? ShadowTones : LipTones;
    const uint32 C=List[FMath::Clamp(Choice,0,Tones-1)];
    return FLinearColor::FromSRGBColor(FColor(C>>16,(C>>8)&255,C&255));
}

void Check(FLook& Look)
{
    Look[Sex]=FMath::Clamp(Look[Sex],0,1);
    for (int32 I=1;I<Count;++I) Look[I]=FMath::Clamp(Look[I],0,FMath::Max(0,Limit(I,Look[Sex])-1));
    const bool bRaven=Look[Sex]==1;
    if (bRaven) Look=RavenScars::Select(Look,RavenScars::Selected(Look));
    // One tattoo on the right arm, no face tattoo twice, and never more than three with the heart.
    if (bRaven && Look[BodyInk+EZone::ArmR]) Look[HideArm]=1;
    int32 Places=!bRaven || Look[HideHeart] ? FacePlaces : FacePlaces-1;
    for (int32 I=FaceTattoo;I<Count;++I)
    {
        for (int32 J=FaceTattoo;J<I;++J) if (Look[J]==Look[I]) Look[I]=0;
        if (Look[I] && --Places<0) Look[I]=0;
    }
}

void SetSex(FLook& Look,int32 Value)
{
    if (Look[Sex]==Value) return;
    Look=Hero(Value);
}

double Height(const FLook& Look) { return Look[Sex]==1 ? 169.3 : 183; }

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

// Hair or beard of Hush, authored around his own rest pose. An empty name removes the part.
static void HushLocks(USkeletalMeshComponent& Rig,USkeletalMeshComponent& Mount,UPrimitiveComponent* Part,FName Kind,const FString& Name,int32 Colour,int32 Second=0)
{
    const auto Dye=[Colour,Kind,Second](UPrimitiveComponent& Strands)
    {
        auto* Mat=Cast<UMaterialInstanceDynamic>(Strands.GetMaterial(0));
        // The fine threads need their own material. Without them the hair keeps the cheaper one.
        if (const auto* Cards=Cast<UStaticMeshComponent>(&Strands); Cards && Cards->GetStaticMesh() && Kind==HairTag)
        {
            auto* Parent=Second ? Load<UMaterialInterface>(TEXT("Hair/M_Raven_LocksCalm")) : nullptr;
            if (!Parent) Parent=Cards->GetStaticMesh()->GetMaterial(0);
            if (Parent && (!Mat || Mat->Parent!=Parent))
            {
                Mat=UMaterialInstanceDynamic::Create(Parent,&Strands);
                Strands.SetMaterial(0,Mat);
            }
            if (Mat && Second)
            {
                Mat->SetScalarParameterValue(TEXT("HasTips"),1.f);
                Mat->SetVectorParameterValue(TEXT("Tips"),HushTone(Tips,Second));
            }
        }
        // The locks are silver until they are dyed.
        if (!Mat) Mat=Strands.CreateDynamicMaterialInstance(0);
        FLinearColor Tone=HushTone(Hair,Colour);
        // The beard sheet is darker than the one of the hair. Three times the colour looks the same on both.
        if (Kind==HushBeardTag) Tone=Tone*3.f;
        if (Mat) Mat->SetVectorParameterValue(TEXT("Color"),Tone);
    };
    if (Part && !Name.IsEmpty() && Part->ComponentHasTag(FName(Name)))
    {
        Dye(*Part);
        return;
    }
    if (Part) Part->DestroyComponent();
    if (Name.IsEmpty()) return;
    auto* Locks=Load<UStaticMesh>(TEXT("Hair/SM_")+Name);
    const auto& Own=Rig.GetSkeletalMeshAsset()->GetRefSkeleton();
    const int32 Head=Own.FindBoneIndex(TEXT("head"));
    if (!Locks || Head==INDEX_NONE || Mount.GetBoneIndex(TEXT("head"))==INDEX_NONE) return;
    const FVector Joint=FAnimationRuntime::GetComponentSpaceTransformRefPose(Own,Head).GetLocation();
    auto* Hairs=NewObject<UStaticMeshComponent>(Rig.GetOwner());
    Hairs->SetMobility(EComponentMobility::Movable);
    Hairs->SetStaticMesh(Locks);
    Hairs->bReceivesDecals=false;
    Part=Hairs;
    const FTransform Pivot(FRotator::ZeroRotator,-Joint);
    MountHair(Mount,*Part,FName(Name),Pivot,Kind);
    // The same small loss of angle at the head bone that is put right for Raven.
    const FVector Crown(0,0,178);
    const auto& Ref=Mount.GetSkeletalMeshAsset()->GetRefSkeleton();
    const auto Rest=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Ref.FindBoneIndex(TEXT("head")));
    const FVector Off=(Pivot*FTransform(Rest.GetRotation().Inverse())).TransformPosition(Crown)-Part->GetRelativeTransform().TransformPosition(Crown);
    Part->SetRelativeLocation(Part->GetRelativeLocation()+Off);
    UE_LOG(LogTemp,Display,TEXT("HUSH hair moved %s cm"),*Off.ToCompactString());
    Dye(*Part);
    UE_LOG(LogTemp,Display,TEXT("HUSH hair=%s joint=%s match=%d"),*Locks->GetName(),*Joint.ToCompactString(),&Mount!=&Rig);
}

// Without a tattoo he keeps the plain, cheaper skin. The other parameters are set again after this.
static void HushInk(USkeletalMeshComponent& Rig,const FLook& Look,bool bMatch)
{
    const int32 Slot=Rig.GetMaterialIndex(TEXT("Hush_Skin"));
    if (Slot==INDEX_NONE) return;
    bool bInk=false;
    if (HushTattoosAvailable()) for (int32 I=BodyInk;I<Count;++I) bInk|=Look[I]>0;
    auto* Parent=bInk ? Load<UMaterialInterface>(TEXT("Materials/M_Hush_SkinInk")) : nullptr;
    if (!Parent) Parent=Rig.GetSkeletalMeshAsset()->GetMaterials()[Slot].MaterialInterface.Get();
    if (!Parent) return;
    auto* Mat=Cast<UMaterialInstanceDynamic>(Rig.GetMaterial(Slot));
    if (!Mat || Mat->Parent!=Parent)
    {
        if (!bMatch) Parent->EnsureIsComplete();
        Mat=UMaterialInstanceDynamic::Create(Parent,&Rig);
        Rig.SetMaterial(Slot,Mat);
    }
    // The studio lamps wash out the skin. A match keeps the plain colour.
    Mat->SetScalarParameterValue(TEXT("Stage"),bMatch ? 0.f : 1.f);
    if (!bInk) return;
    // The same numbers as Raven, on his own sheet.
    const auto Draw=[Mat](FName Name,int32 A,int32 B,int32 C,int32 D) { Mat->SetVectorParameterValue(Name,FLinearColor(A,B,C,D)); };
    const auto Zone=[&Look](int32 Index) { return Look[BodyInk+Index]; };
    Draw(TEXT("InkLimbs"),Zone(EZone::ArmL),Zone(EZone::ArmR),Zone(EZone::LegL),Zone(EZone::LegR));
    Draw(TEXT("InkTrunk"),0,0,Zone(EZone::Neck),Zone(EZone::Head));
    Draw(TEXT("InkFace"),Zone(EZone::HandL)+8*Zone(EZone::HandR),Look[FaceTattoo],Look[FaceTattoo+1],Look[FaceTattoo+2]);
}

// Skin tone, eyes, and the colour of the hair on the shades of the scalp, brows and beard.
static void HushColours(USkeletalMeshComponent& Rig,const FLook& Look)
{
    auto* Mat=HushColoursAvailable() ? Instance(Rig,TEXT("Hush_Skin")) : nullptr;
    if (!Mat) return;
    const FLinearColor C=HushTone(Hair,Look[Hair]);
    // Silver, platinum and the strong colours are dyes, so the brows stay dark.
    const bool bDyed=Look[Hair]==2 || Look[Hair]==7 || Look[Hair]>=10;
    const FLinearColor Dark(.017f,.0125f,.010f);
    Mat->SetVectorParameterValue(TEXT("Color"),HushTone(Skin,Look[Skin]));
    Mat->SetVectorParameterValue(TEXT("ScalpTint"),Look[Hair] ? C*1.05f : Dark);
    Mat->SetVectorParameterValue(TEXT("BrowTint"),Look[Brows] ? HushTone(Brows,Look[Brows]) : Look[Hair] && !bDyed ? FLinearColor(C.R*.50f,C.G*.44f,C.B*.42f) : Dark);
    Mat->SetVectorParameterValue(TEXT("BeardTint"),HushTone(Hair,HushBeardColour(Look))*1.05f);
    if (auto* Iris=HushTattoosAvailable() ? Instance(Rig,TEXT("Hush_Detail")) : nullptr)
        Iris->SetVectorParameterValue(TEXT("Iris"),HushTone(Eyes,Look[ShadyportStreet::Eyes]));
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
        // Two marks cross a brow, and no hair grows on them.
        const bool bGap=HushTattoosAvailable() && (Scar==TEXT("Slash") || Scar==TEXT("Boxer"));
        if (auto* Hairs=Texture(bGap ? TEXT("T_Hush_Brows_")+Scar : FString(TEXT("T_Hush_Brows")))) Mat->SetTextureParameterValue(TEXT("Brows"),Hairs);
    }
    // The Wardrobe looks closely at a scar right after it is chosen.
    if (!Scar.IsEmpty() && &Mount==&Rig) Rig.PrestreamTextures(5.f,true);
    // Each face type has the same beards, moved with its skin.
    FString BeardId=Whiskers.IsEmpty() ? FString() : TEXT("HushBeard")+Whiskers;
    if (!BeardId.IsEmpty() && Look[Face] && HushTypesAvailable()) BeardId.AppendInt(Look[Face]);
    HushLocks(Rig,Mount,Part,HushBeardTag,BeardId,HushColoursAvailable() ? HushBeardColour(Look) : 0);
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
    HushLocks(Rig,Mount,Part,HairTag,bHair ? FString(HushCuts[Index].Id) : FString(),HushColoursAvailable() ? Look[Hair] : 0,
        HushTipsAvailable(Look) ? Look[Tips] : 0);
}

// Marks, make-up and tattoos on her own body. Without any of them she keeps the plain, cheaper skin.
static void RavenSkin(USkeletalMeshComponent& Rig,const FLook& Look,bool bMatch)
{
    const int32 Slot=Rig.GetMaterialIndex(TEXT("Raven_Skin"));
    if (Slot==INDEX_NONE) return;
    const bool bReady=RavenLayersAvailable();
    const int32 Scar=bReady && RavenScars::Installed() ? RavenScars::Selected(Look) : 0;
    auto* Paint=bReady && Look[Makeup] && RavenPaint::Installed() ? LoadObject<UTexture2D>(nullptr,*RavenPaint::MaskPath(Look[Makeup])) : nullptr;
    auto* Mark=Scar ? LoadObject<UTexture2D>(nullptr,*RavenScars::MaskPath(Scar)) : nullptr;
    auto* Heart=bReady && !Look[HideHeart] ? Texture(TEXT("T_Raven_Heart")) : nullptr;
    auto* Arm=RavenArmAvailable() && !Look[HideArm] ? Texture(TEXT("T_Raven_Arm")) : nullptr;
    bool bInk=false;
    if (RavenTattoosAvailable()) for (int32 I=BodyInk;I<Count;++I) bInk|=Look[I]>0;
    const bool bLayers=Paint || Mark || Heart || Arm || bInk;
    auto* Parent=bLayers ? Load<UMaterialInterface>(TEXT("Materials/M_Raven_SkinLayers")) : Rig.GetSkeletalMeshAsset()->GetMaterials()[Slot].MaterialInterface.Get();
    if (!Parent) return;
    auto* Mat=Cast<UMaterialInstanceDynamic>(Rig.GetMaterial(Slot));
    if (!Mat || Mat->Parent!=Parent)
    {
        if (!bMatch) Parent->EnsureIsComplete();
        Mat=UMaterialInstanceDynamic::Create(Parent,&Rig);
        Rig.SetMaterial(Slot,Mat);
    }
    // The lamps of the Wardrobe wash out the skin.
    Mat->SetScalarParameterValue(TEXT("Stage"),bMatch ? 0.f : 1.f);
    const bool bFaces=RavenFacesAvailable();
    if (bFaces) Mat->SetVectorParameterValue(TEXT("Gain"),RavenSkinGain(Look[Skin]));
    if (bLayers)
    {
        // An empty layer goes back to the small neutral map, so the last choice does not stay in memory.
        auto* None=Texture(TEXT("T_Raven_Layer_None"));
        const auto Layer=[Mat,None](FName Map,FName Strength,UTexture2D* Mask)
        {
            Mat->SetTextureParameterValue(Map,Mask ? Mask : None);
            Mat->SetScalarParameterValue(Strength,Mask ? 1.f : 0.f);
        };
        if (Paint) RavenPaint::SetParameters(*Mat,Look,Paint);
        Layer(TEXT("PaintMask"),TEXT("HasPaint"),Paint);
        if (Paint && RavenPaint::FullColour(Look)) Mat->SetScalarParameterValue(TEXT("HasPaint"),2.f);
        // One sheet holds every tattoo. The numbers choose the designs.
        const auto Draw=[Mat,&Look](FName Name,int32 A,int32 B,int32 C,int32 D)
        { Mat->SetVectorParameterValue(Name,FLinearColor(Look[A],Look[B],Look[C],Look[D])); };
        Draw(TEXT("InkLimbs"),BodyInk+EZone::ArmL,BodyInk+EZone::ArmR,BodyInk+EZone::LegL,BodyInk+EZone::LegR);
        Draw(TEXT("InkTrunk"),BodyInk+EZone::Torso,BodyInk+EZone::Back,BodyInk+EZone::Neck,BodyInk+EZone::Head);
        // One number carries both hands: the left one, and eight times the right one.
        Mat->SetVectorParameterValue(TEXT("InkFace"),FLinearColor(Look[BodyInk+EZone::HandL]+8*Look[BodyInk+EZone::HandR],
            Look[FaceTattoo],Look[FaceTattoo+1],Look[FaceTattoo+2]));
        Layer(TEXT("ScarMap"),TEXT("HasScar"),Mark);
        Layer(TEXT("HeartMask"),TEXT("HasHeart"),Heart);
        Layer(TEXT("ArmMask"),TEXT("HasArm"),Arm);
    }
    // The clouded left eye is part of its scar.
    if (auto* Eyes=Instance(Rig,TEXT("Raven_Detail")))
    {
        Eyes->SetScalarParameterValue(TEXT("WhiteEye"),Mark && Scar==RavenScars::WhiteEye ? 1.f : 0.f);
        // Two scars cross a brow, and no hair grows on them.
        Eyes->SetScalarParameterValue(TEXT("BrowCut"),Mark && (Scar==RavenScars::BrowCut || Scar==RavenScars::WhiteEye) ? float(Scar) : 0.f);
        if (RavenColoursAvailable())
        {
            // At zero the painted colours stay as they are.
            Eyes->SetScalarParameterValue(TEXT("HasEye"),Look[ShadyportStreet::Eyes] ? 1.f : 0.f);
            Eyes->SetScalarParameterValue(TEXT("HasBrow"),Look[Brows] ? 1.f : 0.f);
            Eyes->SetVectorParameterValue(TEXT("EyeTint"),RavenTone(ShadyportStreet::Eyes,Look[ShadyportStreet::Eyes]));
            Eyes->SetVectorParameterValue(TEXT("BrowTint"),RavenTone(Brows,Look[Brows]));
        }
    }
}

void Apply(USkeletalMeshComponent& Rig,const FLook& Wanted)
{
    FLook Look=Wanted;
    Check(Look);
    // A character without files on this PC is drawn as the other one.
    const bool bRaven=RavenAvailable() && (Look[Sex]==1 || !HushAvailable()), bHush=!bRaven && HushAvailable();
    if (bRaven!=(Look[Sex]==1)) Look=Hero(bRaven);
    const bool bFace=bRaven && Look[Face];
    // Everybody sees the character that the player chose.
    auto* Mesh=bRaven ? Load<USkeletalMesh>(RavenMeshName) : bHush ? Load<USkeletalMesh>(HushMeshName) :
        LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"));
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
    auto* Leader=Cast<USkeletalMeshComponent>(Rig.LeaderPoseComponent.Get());
    auto& Mount=Leader ? *Leader : Rig;
    UPrimitiveComponent* GroomPart=nullptr;
    UPrimitiveComponent* BeardPart=nullptr;
    for (USceneComponent* Child : Mount.GetAttachChildren())
        if (Child->ComponentHasTag(HairTag)) GroomPart=Cast<UPrimitiveComponent>(Child);
        else if (Child->ComponentHasTag(HushBeardTag)) BeardPart=Cast<UPrimitiveComponent>(Child);
    if (BeardPart && !bHush) BeardPart->DestroyComponent();
    if (bRaven)
    {
        Rig.ComponentTags.AddUnique(TEXT("RavenBody"));
        Rig.SetRelativeScale3D(FVector::OneVector);
        Rig.ClearMorphTargets();
        if (bFace) Rig.SetMorphTarget(FName(*FString::Printf(TEXT("RavenFace%02d"),Look[Face])),1.f);
        // The same rules as Hush: the Wardrobe always shows the full mesh.
        RavenSkin(Rig,Look,Leader!=nullptr);
        Rig.SetForcedLOD(Leader ? 0 : 1);
        if (!Leader)
        {
            Rig.PrestreamTextures(5.f,true);
            Rig.ClearMotionVector();
        }
#if WITH_EDITOR
        // Wait only on the portrait materials on a cold editor cache.
        if (!Leader)
            for (const FSkeletalMaterial& Slot : Mesh->GetMaterials())
                if (Slot.MaterialInterface && Slot.MaterialInterface->IsCompiling())
                    if (auto* Resource=Slot.MaterialInterface->GetMaterialResource(GMaxRHIShaderPlatform))
                        Resource->FinishCompilation();
#endif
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
            const FString CutPath=RavenCutPath(Style);
            auto* Cards=LoadObject<UStaticMesh>(nullptr,*(CutPath+TEXT(".")+FPackageName::GetShortName(CutPath)));
            if (Head==INDEX_NONE || !Cards) return;
            auto* Part=NewObject<UStaticMeshComponent>(Rig.GetOwner());
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetStaticMesh(Cards);
            Part->bReceivesDecals=false;
            GroomPart=Part;
            // The cuts are in her own rest pose and already face the way her mesh does.
            const auto& Own=Mesh->GetRefSkeleton();
            const FTransform Pivot(FRotator::ZeroRotator,-FAnimationRuntime::GetComponentSpaceTransformRefPose(Own,Own.FindBoneIndex(TEXT("head"))).GetLocation());
            MountHair(Mount,*GroomPart,StyleTag,Pivot);
            // Her head bone stands at almost 90 degrees, where a rotator loses a little of the angle. Turned about the feet
            // that moved the hair 2 mm back and her forehead covered the roots, so the crown is put back where it belongs.
            const FVector Crown(0,0,167);
            const auto HeadRest=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Head);
            const FVector Wanted=(Pivot*FTransform(HeadRest.GetRotation().Inverse())).TransformPosition(Crown);
            const FVector Off=Wanted-GroomPart->GetRelativeTransform().TransformPosition(Crown);
            GroomPart->SetRelativeLocation(GroomPart->GetRelativeLocation()+Off);
            UE_LOG(LogTemp,Display,TEXT("RAVEN body=%s hair=%s match=%d"),*Mesh->GetName(),*Cards->GetName(),Leader!=nullptr);
        }
        // Locks, cap and shaved scalp share the colour. The materials already have the first one.
        for (int32 Slot=0;Slot<GroomPart->GetNumMaterials();++Slot)
        {
            auto* Dye=Cast<UMaterialInstanceDynamic>(GroomPart->GetMaterial(Slot));
            if (!Dye && (Look[Hair] || Look[Tips]) && GroomPart->GetMaterial(Slot)) Dye=GroomPart->CreateDynamicMaterialInstance(Slot);
            if (!Dye) continue;
            Dye->SetVectorParameterValue(TEXT("Color"),RavenTone(Hair,Look[Hair]));
            Dye->SetScalarParameterValue(TEXT("HasTips"),Look[Tips] ? 1.f : 0.f);
            if (Look[Tips]) Dye->SetVectorParameterValue(TEXT("Tips"),RavenTone(Tips,Look[Tips]));
        }
        return;
    }
    Rig.ComponentTags.Remove(TEXT("RavenBody"));
    if (GroomPart && !bHush) GroomPart->DestroyComponent();
    if (!bHush) return;
    Rig.ClearMorphTargets();
    if (Look[Face] && HushTypesAvailable()) Rig.SetMorphTarget(FName(*FString::Printf(TEXT("HushFace%02d"),Look[Face])),1.f);
    Rig.SetRelativeScale3D(FVector::OneVector);
    HushInk(Rig,Look,Leader!=nullptr);
    // The Wardrobe looks closely, so it always shows the full mesh.
    Rig.SetForcedLOD(Leader ? 0 : 1);
    HushColours(Rig,Look);
    HushHair(Rig,Mount,GroomPart,Look);
    HushFace(Rig,Mount,BeardPart,Look);
    UE_LOG(LogTemp,Display,TEXT("HUSH mesh=%s match=%d slots=%d"),*Mesh->GetName(),Leader!=nullptr,Rig.GetNumMaterials());
}

void Hide(USkeletalMeshComponent& Leader)
{
    Leader.SetRenderInMainPass(false);
    Leader.SetRenderInDepthPass(false);
    Leader.SetCastShadow(false);
    // Poses, sockets and falls still come from this skeleton. Every level of detail keeps its fingers.
    Leader.SetForcedLOD(1);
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
    // The end of the look is left out when it is all zero.
    const auto Any=[&Look](int32 From,int32 To) { for (int32 I=From;I<To;++I) if (Look[I]) return true; return false; };
    const int32 Sent=Any(BodyInk,Count) ? Count : Any(HideHair,BodyInk) ? BodyInk : HideHair;
    for (int32 I=0;I<Sent;++I) Data.Add(uint8(I==Body ? 0 : Look[I]));
    return Data;
}

bool Unpack(const TArray<uint8>& Data,FLook& Look)
{
    if (Data.Num()!=HideHair && Data.Num()!=HideArm && Data.Num()!=BodyInk && Data.Num()!=Count) return false;
    for (int32 I=0;I<Count;++I) Look[I]=Data.IsValidIndex(I) ? Data[I] : 0;
    Check(Look);
    return true;
}

static FLook HushLook(const FConfigFile& Profile)
{
    FLook Look=Hero(0);
    const auto Restore=[&](const TCHAR* Key,int32 Field,int32 Last)
    {
        int32 Value=0;
        if (Profile.GetInt(TEXT("Wardrobe"),Key,Value) && Value>=0 && Value<=Last) Look[Field]=Value;
    };
    Restore(TEXT("HushFace"),Face,HushFaceCount-1);
    Restore(TEXT("HushCut"),Cut,UE_ARRAY_COUNT(HushCuts));
    Restore(TEXT("HushBeard"),Beard,UE_ARRAY_COUNT(HushBeards));
    // HushScar held the list that was replaced on 22 December 2026.
    Restore(TEXT("HushMark"),Mark,UE_ARRAY_COUNT(HushScars));
    Restore(TEXT("HushSkin"),Skin,HushSkinTones-1);
    Restore(TEXT("HushHair"),Hair,HushHairColours-1);
    // Before version 2 there were fourteen hair colours in another order. Each one goes to the nearest of today.
    int32 Version=0;
    if (!Profile.GetInt(TEXT("Wardrobe"),TEXT("HushLookVersion"),Version) || Version<2)
    {
        static constexpr int32 Nearest[]={0,1,3,3,4,5,7,8,9,2,14,10,13,19};
        Look[Hair]=Look[Hair]<int32(UE_ARRAY_COUNT(Nearest)) ? Nearest[Look[Hair]] : 0;
    }
    Restore(TEXT("HushTips"),Tips,HushHairColours);
    Restore(TEXT("HushBeardColour"),BeardColor,HushHairColours);
    Restore(TEXT("HushEyes"),Eyes,HushEyeColours-1);
    Restore(TEXT("HushBrows"),Brows,HushBrowColours-1);
    FString Kept;
    TArray<FString> Designs;
    if (Profile.GetString(TEXT("Wardrobe"),TEXT("HushInk"),Kept)) Kept.ParseIntoArray(Designs,TEXT(" "));
    for (int32 I=0;I<FMath::Min(Designs.Num(),int32(Count-BodyInk));++I) Look[BodyInk+I]=FCString::Atoi(*Designs[I]);
    Check(Look);
    return Look;
}

FLook Read()
{
    // Model F is the default until the player chooses.
    FLook Look=Hero(RavenAvailable());
#if !UE_BUILD_SHIPPING
    // Lets a network test start two different characters, and the body tests pick a character.
    const auto Pick=[](FLook Chosen)
    {
        int32 Value=0;
        if (FParse::Value(FCommandLine::Get(),TEXT("StreetSex="),Value)) SetSex(Chosen,Value);
        if (FParse::Value(FCommandLine::Get(),TEXT("StreetCut="),Value)) Chosen[Cut]=Value;
        if (FParse::Value(FCommandLine::Get(),TEXT("StreetFace="),Value)) Chosen[Face]=Value;
        if (FParse::Value(FCommandLine::Get(),TEXT("StreetSkin="),Value)) Chosen[Skin]=Value;
        Check(Chosen);
        return Chosen;
    };
    int32 Fixed=0;
    if (FParse::Value(FCommandLine::Get(),TEXT("StreetHero="),Fixed)) return Pick(Hero(Fixed));
    if (FParse::Param(FCommandLine::Get(),TEXT("StreetPick"))) return Pick(Look);
#endif
    FConfigFile Profile;
    Profile.Read(File());
    for (int32 I=0;I<HideHair;++I) ReadLook(Profile,I,Look[I]);
    // Pre-layer profiles have no choices for these fields. Preserve every explicit selection.
    const FLook Defaults=Hero(Look[Sex]);
    for (int32 I=HideHair;I<Count;++I)
    {
        Look[I]=Defaults[I];
        ReadLook(Profile,I,Look[I]);
    }
    if (Look[Sex]==1)
    {
        // Before version 2 one choice served both hands, and the face came right after it.
        int32 InkVersion=0;
        if (!Profile.GetInt(TEXT("Wardrobe"),TEXT("RavenInkVersion"),InkVersion) || InkVersion<2)
        {
            for (int32 I=Count-1;I>=FaceTattoo;--I) Look[I]=Look[I-1];
            Look[BodyInk+EZone::HandR]=Look[BodyInk+EZone::HandL];
        }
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
        if (!Profile.GetInt(TEXT("Wardrobe"),TEXT("RavenPaintVersion"),PaintVersion) || PaintVersion<1 || PaintVersion>2)
            Look[Makeup]=Look[Shadow]=Look[Lips]=0;
        // Version 2 put full-colour paints in the places of four retired styles. A saved one comes back clean.
        else if (PaintVersion==1 && Look[Makeup]>0 && Look[Makeup]<RavenPaint::StyleCount && RavenPaint::FullColour(Look)) Look[Makeup]=0;
        Look[Face]=Look[Skin]=Look[Eyes]=Look[Brows]=Look[Hair]=Look[Tips]=0;
        Profile.GetInt(TEXT("Wardrobe"),TEXT("RavenEyes"),Look[Eyes]);
        Profile.GetInt(TEXT("Wardrobe"),TEXT("RavenBrows"),Look[Brows]);
        Profile.GetInt(TEXT("Wardrobe"),TEXT("RavenHair"),Look[Hair]);
        Profile.GetInt(TEXT("Wardrobe"),TEXT("RavenTips"),Look[Tips]);
        if (RavenFacesAvailable())
        {
            Profile.GetInt(TEXT("Wardrobe"),TEXT("RavenFace"),Look[Face]);
            Profile.GetInt(TEXT("Wardrobe"),TEXT("RavenSkin"),Look[Skin]);
        }
    }
    Check(Look);
    // A character without files on this PC gives its place to the other one.
    const int32 Who=RavenAvailable()==HushAvailable() ? Look[Sex] : RavenAvailable();
    return !Who ? HushLook(Profile) : Look[Sex] ? Look : Hero(1);
}

FLook LastLook(int32 Index)
{
    FConfigFile Profile;
    Profile.Read(File());
    if (Index!=1) return HushLook(Profile);
    FLook Look=Hero(1);
    FString Kept;
    if (!Profile.GetString(TEXT("Wardrobe"),TEXT("RavenLook"),Kept))
    {
        const FLook Current=Read();
        return Current[Sex]==1 ? Current : Look;
    }
    TArray<FString> Values;
    Kept.ParseIntoArray(Values,TEXT(" "));
    // Fields added after the look was kept stay at the preset.
    for (int32 I=0;I<FMath::Min(Values.Num(),int32(Count));++I) Look[I]=FCString::Atoi(*Values[I]);
    Look[Sex]=1;
    Check(Look);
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
    // The pieces were cut for the men.
    if (SavedSex==1 && RavenAvailable()) return 0;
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
    // The rows of [Street] are shared, so her look is also kept whole while someone else is worn.
    if (const FLook Hers=bRaven ? Look : LastLook(1); Hers[Sex]==1)
        Profile.SetString(TEXT("Wardrobe"),TEXT("RavenLook"),*FString::JoinBy(Hers,TEXT(" "),[](int32 Value){ return FString::FromInt(Value); }));
    if (bRaven && RavenFacesAvailable())
    {
        Profile.SetString(TEXT("Wardrobe"),TEXT("RavenFace"),*FString::FromInt(Look[Face]));
        Profile.SetString(TEXT("Wardrobe"),TEXT("RavenSkin"),*FString::FromInt(Look[Skin]));
    }
    if (bRaven) Profile.SetString(TEXT("Wardrobe"),TEXT("RavenScar"),*FString::FromInt(RavenScars::Selected(Look)));
    if (bRaven) Profile.SetString(TEXT("Wardrobe"),TEXT("RavenPaintVersion"),TEXT("2"));
    if (bRaven) Profile.SetString(TEXT("Wardrobe"),TEXT("RavenInkVersion"),TEXT("2"));
    if (bRaven) Profile.SetString(TEXT("Wardrobe"),TEXT("RavenCut"),*FString::FromInt(Look[Cut]));
    if (bRaven) Profile.SetString(TEXT("Wardrobe"),TEXT("RavenBody"),TEXT("0"));
    if (bRaven)
    {
        Profile.SetString(TEXT("Wardrobe"),TEXT("RavenEyes"),*FString::FromInt(Look[Eyes]));
        Profile.SetString(TEXT("Wardrobe"),TEXT("RavenBrows"),*FString::FromInt(Look[Brows]));
        Profile.SetString(TEXT("Wardrobe"),TEXT("RavenHair"),*FString::FromInt(Look[Hair]));
        Profile.SetString(TEXT("Wardrobe"),TEXT("RavenTips"),*FString::FromInt(Look[Tips]));
    }
    if (IsHush(Look))
    {
        Profile.SetString(TEXT("Wardrobe"),TEXT("HushFace"),*FString::FromInt(Look[Face]));
        Profile.SetString(TEXT("Wardrobe"),TEXT("HushCut"),*FString::FromInt(Look[Cut]));
        Profile.SetString(TEXT("Wardrobe"),TEXT("HushBeard"),*FString::FromInt(Look[Beard]));
        Profile.SetString(TEXT("Wardrobe"),TEXT("HushMark"),*FString::FromInt(Look[Mark]));
        Profile.SetString(TEXT("Wardrobe"),TEXT("HushSkin"),*FString::FromInt(Look[Skin]));
        Profile.SetString(TEXT("Wardrobe"),TEXT("HushHair"),*FString::FromInt(Look[Hair]));
        Profile.SetString(TEXT("Wardrobe"),TEXT("HushTips"),*FString::FromInt(Look[Tips]));
        Profile.SetString(TEXT("Wardrobe"),TEXT("HushBeardColour"),*FString::FromInt(Look[BeardColor]));
        Profile.SetString(TEXT("Wardrobe"),TEXT("HushEyes"),*FString::FromInt(Look[Eyes]));
        Profile.SetString(TEXT("Wardrobe"),TEXT("HushBrows"),*FString::FromInt(Look[Brows]));
        FString Designs;
        for (int32 I=BodyInk;I<Count;++I) Designs+=FString::FromInt(Look[I])+TEXT(" ");
        Profile.SetString(TEXT("Wardrobe"),TEXT("HushInk"),*Designs.TrimEnd());
        Profile.SetString(TEXT("Wardrobe"),TEXT("HushLookVersion"),TEXT("2"));
    }
    if (!bRaven)
        Profile.SetString(TEXT("Wardrobe"),TEXT("Pieces"),*FString::FromInt(Normalize(Pieces)));
    for (int32 I=0;I<Count;++I) Profile.SetString(TEXT("Street"),*FString::FromInt(I),*FString::FromInt(Look[I]));
    Profile.Remove(PreviousSection);
    FString Data;
    Profile.WriteToString(Data,File());
    return !Data.IsEmpty() && FFileHelper::SaveStringToFile(Data,*File(),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
}
