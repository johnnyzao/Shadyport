#include "FugaWardrobe.h"

#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"

namespace
{
    const TCHAR* const Slots[] = {TEXT("Roupa"), TEXT("Cabeça"), TEXT("Acessório"), TEXT("Mochila"), TEXT("Luvas")};
    constexpr int32 ChoiceCounts[] = {6, 7, 7, 6, 6};
    constexpr int32 MaxChoices = 7;
    const TCHAR* const Choices[][MaxChoices] = {
        {TEXT("Chuva de verão"),TEXT("Mar profundo"),TEXT("Terracota"),TEXT("Alfândega"),TEXT("Vindima"),TEXT("Salina")},
        {TEXT("Sem chapéu"),TEXT("Boné de vela"),TEXT("Chapéu de chuva"),TEXT("Boina da Sé"),TEXT("Gorro canelado"),TEXT("Panamá"),TEXT("Quepe de piloto")},
        {TEXT("Sem acessório"),TEXT("Rádio"),TEXT("Auscultadores"),TEXT("Estojo"),TEXT("Brincos"),TEXT("Máquina fotográfica"),TEXT("Bússola")},
        {TEXT("Sem mochila"),TEXT("Estanque"),TEXT("Correio"),TEXT("Expedição"),TEXT("Sela"),TEXT("Cabine")},
        {TEXT("Sem luvas"),TEXT("Menta"),TEXT("Couro"),TEXT("Coral"),TEXT("Marfim"),TEXT("Ardósia")}
    };
    static_assert(FugaWardrobe::SlotCount==UE_ARRAY_COUNT(Choices));
    const TCHAR* const Clothing[][3] = {
        {TEXT("E8AD3C"),TEXT("234654"),TEXT("303943")},
        {TEXT("246074"),TEXT("173548"),TEXT("263442")},
        {TEXT("B94F36"),TEXT("663739"),TEXT("41353A")},
        {TEXT("407765"),TEXT("203E41"),TEXT("303C42")},
        {TEXT("704662"),TEXT("432F4C"),TEXT("332D40")},
        {TEXT("DFCEAC"),TEXT("956649"),TEXT("384657")}
    };
    const TCHAR* const Gloves[]={TEXT("365566"),TEXT("55998B"),TEXT("A16548"),TEXT("CB6959"),TEXT("EADDC6"),TEXT("596479")};
    struct FQuickLook
    {
        const TCHAR* Name;
        int32 Styles[FugaWardrobe::SlotCount];
    };
    const FQuickLook QuickLooks[] = {
        {TEXT("Vela"), {1,1,1,1,0}},
        {TEXT("Expedição"), {2,2,6,3,2}},
        {TEXT("Fim de tarde"), {5,5,5,4,0}}
    };

    const FName WardrobeTag(TEXT("FugaWardrobe"));
    const FName SlotTags[]={TEXT("CaisRoupa"),TEXT("CaisCabeca"),TEXT("CaisExtra"),TEXT("CaisMochila")};
    const TCHAR* const Families[]={TEXT("SK_Roupa"),TEXT("SM_Cabeca"),TEXT("SM_Extra"),TEXT("SM_Mochila")};

    void Prepare(UPrimitiveComponent& Part,USkeletalMeshComponent& Body,int32 Slot)
    {
        Part.ComponentTags.Add(WardrobeTag);
        Part.ComponentTags.Add(SlotTags[Slot]);
        Part.SetMobility(EComponentMobility::Movable);
        Part.SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part.SetGenerateOverlapEvents(false);
        Part.SetCanEverAffectNavigation(false);
        Part.SetOwnerNoSee(Body.bOwnerNoSee);
        Part.SetOnlyOwnerSee(Body.bOnlyOwnerSee);
        Part.SetVisibility(Body.IsVisible());
    }
}

FString FugaWardrobe::Asset(int32 Slot,int32 Id)
{
    if (Slot<0 || Slot>=UE_ARRAY_COUNT(Families) || Id<0 || Id>=Count(Slot) || (Slot && !Id)) return {};
    return FString::Printf(TEXT("/Game/Fuga/Pessoas/Ladrao1024/Cais/%s%02d"),Families[Slot],Id+(Slot==0));
}

void FugaWardrobe::Attach(USkeletalMeshComponent& Body,int32 Slot,int32 Id,bool InGame)
{
    const FString Path=Asset(Slot,Id);
    if (Path.IsEmpty() || !Body.GetSkeletalMeshAsset() || !Body.GetOwner()) return;
    if (!Slot)
    {
        auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*Path);
        if (!Mesh) return;
        auto* Cloth=NewObject<USkeletalMeshComponent>(Body.GetOwner());
        Prepare(*Cloth,Body,Slot);
        Cloth->SetSkeletalMesh(Mesh);
        Cloth->SetupAttachment(&Body);
        Cloth->SetLeaderPoseComponent(&Body);
        Cloth->RegisterComponent();
        return;
    }
    const FName Bone=Slot==1 || (Slot==2 && (Id==2 || Id==4)) ? TEXT("head") : TEXT("spine_05");
    const auto& Skeleton=Body.GetSkeletalMeshAsset()->GetRefSkeleton();
    const int32 Index=Skeleton.FindBoneIndex(Bone);
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
    if (!Mesh || Index==INDEX_NONE) return;
    auto* Part=NewObject<UStaticMeshComponent>(Body.GetOwner());
    Prepare(*Part,Body,Slot);
    if (InGame) Part->ComponentTags.Add(TEXT("FugaWearPack"));
    Part->SetStaticMesh(Mesh);
    Part->SetupAttachment(&Body,Bone);
    // All parts share the full bind-space origin with the character.
    Part->SetRelativeTransform(FAnimationRuntime::GetComponentSpaceTransformRefPose(Skeleton,Index).Inverse());
    Part->RegisterComponent();
}

int32 FugaWardrobe::Count(int32 Slot)
{
    return Slot >= 0 && Slot < SlotCount ? ChoiceCounts[Slot] : 0;
}

FString FugaWardrobe::SlotName(int32 Slot)
{
    return Count(Slot) ? FString(Slots[Slot]) : FString();
}

FString FugaWardrobe::Choice(int32 Slot, int32 Value)
{
    return Value >= 0 && Value < Count(Slot) ? FString(Choices[Slot][Value]) : FString();
}

FLinearColor FugaWardrobe::Swatch(int32 Slot, int32 Value)
{
    if (Value < 0 || Value >= Count(Slot)) return FLinearColor::Transparent;
    if (Slot!=0 && Slot!=GloveSlot) return FLinearColor::Transparent;
    return FLinearColor(FColor::FromHex(Slot == 0 ? Clothing[Value][0] : Gloves[Value]));
}

int32 FugaWardrobe::PresetCount()
{
    return UE_ARRAY_COUNT(QuickLooks);
}

FString FugaWardrobe::PresetName(int32 Preset)
{
    return Preset >= 0 && Preset < PresetCount() ? FString(QuickLooks[Preset].Name) : FString();
}

TArray<int32> FugaWardrobe::Preset(int32 Index)
{
    return Index >= 0 && Index < PresetCount() ? TArray<int32>(QuickLooks[Index].Styles, SlotCount) : TArray<int32>();
}

const TCHAR* FugaWardrobe::ClothingColor(int32 Style, int32 Channel)
{
    return Clothing[FMath::Clamp(Style, 0, ChoiceCounts[0] - 1)][FMath::Clamp(Channel, 0, 2)];
}

void FugaWardrobe::Apply(USkeletalMeshComponent* Skin, const TArray<int32>& Values, int32 ChangedSlot)
{
    if (!IsValid(Skin) || !IsValid(Skin->GetOwner())) return;
    if (!Skin->GetSkeletalMeshAsset() || Values.Num()!=SlotCount) return;
    if (ChangedSlot!=INDEX_NONE && (ChangedSlot<0 || ChangedSlot>=UE_ARRAY_COUNT(SlotTags))) return;
    const auto Children=Skin->GetAttachChildren();
    for (USceneComponent* Child : Children)
        if (IsValid(Child) && Child->ComponentHasTag(WardrobeTag) && !Child->ComponentHasTag(TEXT("FugaWearPack")) &&
            (ChangedSlot==INDEX_NONE || Child->ComponentHasTag(SlotTags[ChangedSlot])))
            Child->DestroyComponent();
    for (int32 Slot=0;Slot<UE_ARRAY_COUNT(SlotTags);++Slot)
        if (ChangedSlot==INDEX_NONE || ChangedSlot==Slot) Attach(*Skin,Slot,Values[Slot]);
}
