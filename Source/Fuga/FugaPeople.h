#pragma once
#include "CoreMinimal.h"
#include "FugaLook.h"
#include "Animation/MorphTarget.h"
#include "FugaWardrobe.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace FugaPeople
{
    inline bool Supports(const FString& Name) { return Name==TEXT("Duarte") || Name==TEXT("Leonor"); }
    inline FString Path(const FString& Name) { return TEXT("/Game/Fuga/Pessoas/Retrato/SK_")+Name; }
    inline bool IsHuman(const USkeletalMeshComponent& Rig)
    {
        const auto* Mesh=Rig.GetSkeletalMeshAsset();
        return Mesh && (Mesh->GetFName()==TEXT("SK_Duarte") || Mesh->GetFName()==TEXT("SK_Leonor"));
    }
    inline constexpr int32 FaceRows=4, Shape=5, Neutral=5;
    inline int32 Limit(const FString& Name,int32 Row)
    {
        if (Supports(Name))
        {
            if (Row==Shape) return 8;
            if (Row==2 || Row==3) return 30;
        }
        return FugaLook::FaceChoiceCount;
    }
    // Preserve the first six pigment IDs in existing profiles. Order the visible
    // swatches from light to dark, followed by warm and cool dyes.
    inline constexpr int32 Pigment[]={6,7,5,8,9,0,10,1,4,11,12,13,14,15,2,16,17,18,3,19,20,21,22,23,24,25,26,27,28,29};
    inline FLinearColor Color(int32 Row,int32 J)
    {
        static constexpr uint32 Eyes[]={0x564236,0x966B45,0x697A54,0x507495,0x89969C,0xC6A465};
        static constexpr uint32 Skin[]={0xF0B798,0xF8D5B6,0xE9BD98,0xF1AEA2,0xDFA684,0xFADECF};
        static constexpr uint32 Hair[]={
            0x392920,0xB5A483,0x654032,0xB55B38,0xDAAC60,0xA8A3A1,
            0xECE2D6,0xCBC6BD,0x89817B,0x5D534E,0xD1BA90,0xBC8953,
            0x94613D,0x724F38,0xAB6D42,0x824D2D,0x492E27,0x352522,
            0x241C1F,0x99533A,0x853D32,0x672F34,0x5E3443,0x423045,
            0x598070,0x436765,0x3E596B,0x41476D,0x605073,0x773F62};
        const uint32 C=Row==0 ? Eyes[J] : Row==1 ? Skin[J] : Hair[J];
        return FLinearColor::FromSRGBColor(FColor(C>>16,(C>>8)&255,C&255));
    }
    inline FName Target(const USkeletalMesh& Model,int32 Index)
    {
        const FString Suffix=FString::Printf(TEXT("Rosto%02d"),Index+1);
        for (const auto& Morph : Model.GetMorphTargets())
            if (Morph && Morph->GetName().EndsWith(Suffix)) return Morph->GetFName();
        return NAME_None;
    }

    // Human profiles use their fifth identity field for footwear. Legacy profiles still use it for facial hair.
    inline constexpr int32 Shoes=FugaWardrobe::SlotCount;
    inline constexpr int32 ShoeField=4;
    inline constexpr const TCHAR* ShoeColors[]={TEXT("504337"),TEXT("245764"),TEXT("B97748"),TEXT("B45542"),TEXT("EEE0BC"),TEXT("4F596C")};
    inline constexpr const TCHAR* ShoeNames[]={TEXT("Original"),TEXT("Petróleo"),TEXT("Caramelo"),TEXT("Telha"),TEXT("Marfim"),TEXT("Ardósia")};
    static_assert(UE_ARRAY_COUNT(ShoeColors)==FugaLook::FaceChoiceCount);
    // Compensate for the original pigment while retaining the sculpted shadows.
    inline void Apply(USkeletalMeshComponent& Rig,TConstArrayView<int32> Clothes,TConstArrayView<int32> Face)
    {
        const auto* Model=Rig.GetSkeletalMeshAsset();
        if (!Model || Clothes.Num()!=FugaWardrobe::SlotCount || Face.Num()!=FugaLook::FaceSlotCount) return;
        const int32 Hat=Clothes[1];
        for (int32 J=0;J<8;++J)
        {
            const FName Key=Target(*Model,J);
            if (!Key.IsNone()) Rig.SetMorphTarget(Key,Face[Shape]==J ? 1.f : 0.f);
        }
        auto Tint=[&](int32 Row)
        {
            if (!Face[Row]) return FLinearColor::White;
            FLinearColor C=Color(Row,Face[Row]);
            if (Row==1) return FLinearColor(C.R*1.14f,C.G*1.54f,C.B*2.08f);
            if (Row==0) return C*1.65f+FLinearColor(.22f,.22f,.22f,0);
            return FLinearColor(.04f+C.R*8.6f,.04f+C.G*12.7f,.04f+C.B*15.3f);
        };
        for (int32 I=0;I<Model->GetMaterials().Num();++I)
        {
            const FString Slot=Model->GetMaterials()[I].MaterialSlotName.ToString();
            const bool Hair=Slot.EndsWith(TEXT("_Hair"));
            const bool Hidden=Hair && Hat>0 && Hat!=5;
            Rig.ShowMaterialSection(I,I,!Hidden,0);
            FLinearColor C=FLinearColor::White;
            if (Slot.EndsWith(TEXT("_Skin"))) C=Tint(1);
            if (Slot.EndsWith(TEXT("_Eyes"))) C=Tint(0);
            if (Slot.EndsWith(TEXT("_Brow"))) C=Tint(2);
            if (Hair) C=Tint(3);
            if (Slot.EndsWith(TEXT("_Gloves"))) C=FugaWardrobe::Swatch(FugaWardrobe::GloveSlot,Clothes[4]);
            const bool Woman=Model->GetFName()==TEXT("SK_Leonor");
            auto Dye=[](const TCHAR* From,const TCHAR* To)
            {
                const auto A=FLinearColor(FColor::FromHex(From)), B=FLinearColor(FColor::FromHex(To));
                return FLinearColor(B.R/A.R,B.G/A.G,B.B/A.B);
            };
            if (Clothes[0] && Slot.EndsWith(TEXT("_Coat")))
                C=Dye(Woman ? TEXT("33717D") : TEXT("207A8C"),FugaWardrobe::ClothingColor(Clothes[0],0));
            if (Face[ShoeField] && Slot.EndsWith(TEXT("_Shoes")))
                C=Dye(Woman ? TEXT("4A3D38") : TEXT("504337"),ShoeColors[Face[ShoeField]]);
            auto* Mat=Cast<UMaterialInstanceDynamic>(Rig.GetMaterial(I));
            if (!Mat) Mat=Rig.CreateDynamicMaterialInstance(I);
            if (Mat) Mat->SetVectorParameterValue(TEXT("Tint"),C);
        }
        // The integral helmet is fitted over the head. Never alter the user's saved face.
        Rig.SetRenderInMainPass(true);
        Rig.SetRenderInDepthPass(true);
        Rig.SetCastShadow(true);
        Rig.VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    }
}

