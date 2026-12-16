#pragma once
#include "CoreMinimal.h"
#include "ShadyportLook.h"
#include "Animation/MorphTarget.h"
#include "ShadyportWardrobe.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/Package.h"

namespace ShadyportPeople
{
    inline constexpr const TCHAR* MainMesh=TEXT("/Game/Shadyport/Pessoas/Ladrao1024/Alfaiataria/SK_Ladrao");
    inline constexpr const TCHAR* Avatar=TEXT("Thief");
    inline bool Supports(const FString& Name) { return Name==Avatar; }
    inline bool IsHuman(const USkeletalMeshComponent& Rig)
    {
        const auto* Mesh=Rig.GetSkeletalMeshAsset();
        return Mesh && Mesh->GetOutermost()->GetName()==MainMesh;
    }
    inline constexpr int32 FaceRows=4, Shape=5, Neutral=5, Style=6;
    inline int32 Limit(const FString& Name,int32 Row)
    {
        if (Supports(Name))
        {
            if (Row==Style) return 4;
            if (Row==Shape) return 8;
            if (Row==2 || Row==3) return 30;
        }
        return ShadyportLook::FaceChoiceCount;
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
    inline FName Target(const USkeletalMesh& Model,int32 Index,bool Hair=false)
    {
        const FString Suffix=FString::Printf(TEXT("%s%02d"),Hair ? TEXT("Cabelo") : TEXT("Rosto"),Index+1);
        for (const auto& Morph : Model.GetMorphTargets())
            if (Morph && Morph->GetName().EndsWith(Suffix)) return Morph->GetFName();
        return NAME_None;
    }

    // Human profiles use their fifth identity field for footwear. Legacy profiles still use it for facial hair.
    inline constexpr int32 Shoes=ShadyportWardrobe::SlotCount;
    inline constexpr int32 ShoeField=4;
    inline constexpr const TCHAR* ShoeColors[]={TEXT("504337"),TEXT("245764"),TEXT("B97748"),TEXT("B45542"),TEXT("EEE0BC"),TEXT("4F596C")};
    inline constexpr const TCHAR* ShoeNames[]={TEXT("Original"),TEXT("Petrol"),TEXT("Caramel"),TEXT("Brick"),TEXT("Ivory"),TEXT("Slate")};
    static_assert(UE_ARRAY_COUNT(ShoeColors)==ShadyportLook::FaceChoiceCount);
    // Compensate for the original pigment while retaining the sculpted shadows.
    inline void Apply(USkeletalMeshComponent& Rig,TConstArrayView<int32> Clothes,TConstArrayView<int32> Face)
    {
        const auto* Model=Rig.GetSkeletalMeshAsset();
        if (!Model || Clothes.Num()!=ShadyportWardrobe::SlotCount || Face.Num()!=ShadyportLook::FaceSlotCount) return;

        for (int32 J=0;J<8;++J)
        {
            const FName Key=Target(*Model,J);
            if (!Key.IsNone()) Rig.SetMorphTarget(Key,Face[Shape]==J ? 1.f : 0.f);
        }
        const int32 HairStyle=Clothes[1] ? 1 : Face[Style];
        for (int32 J=0;J<3;++J)
        {
            const FName Key=Target(*Model,J,true);
            if (!Key.IsNone()) Rig.SetMorphTarget(Key,HairStyle==J+1 ? 1.f : 0.f);
        }
        for (int32 I=0;I<Model->GetMaterials().Num();++I)
        {
            auto* Mat=Cast<UMaterialInstanceDynamic>(Rig.GetMaterial(I));
            if (!Mat) Mat=Rig.CreateDynamicMaterialInstance(I);
            if (!Mat) continue;
            const auto Dye=[Mat](FName Tint,FName Strength,FLinearColor C,int32 Choice)
            {
                Mat->SetVectorParameterValue(Tint,C);
                Mat->SetScalarParameterValue(Strength,Choice ? 1.f : 0.f);
            };
            Dye(TEXT("TintEyes"),TEXT("StrengthEyes"),Color(0,Face[0]),Face[0]);
            Dye(TEXT("TintSkin"),TEXT("StrengthSkin"),Color(1,Face[1]),Face[1]);
            Dye(TEXT("TintBrow"),TEXT("StrengthBrow"),Color(2,Face[2]),Face[2]);
            Dye(TEXT("TintHair"),TEXT("StrengthHair"),Color(3,Face[3]),Face[3]);
            Dye(TEXT("TintGloves"),TEXT("StrengthGloves"),ShadyportWardrobe::Swatch(ShadyportWardrobe::GloveSlot,Clothes[4]),Clothes[4]);
            Dye(TEXT("TintShoes"),TEXT("StrengthShoes"),FLinearColor(FColor::FromHex(ShoeColors[Face[ShoeField]])),Face[ShoeField]);
            const auto Fabric=[&](int32 Channel){ return FLinearColor(FColor::FromHex(ShadyportWardrobe::ClothingColor(Clothes[0],Channel))); };
            Dye(TEXT("TintCoat"),TEXT("StrengthCoat"),Fabric(0),Clothes[0]);
            Dye(TEXT("TintScarf"),TEXT("StrengthScarf"),Fabric(1),Clothes[0]);
            Dye(TEXT("TintTrousers"),TEXT("StrengthTrousers"),Fabric(2),Clothes[0]);
        }
        // The integral helmet is fitted over the head. Never alter the user's saved face.
        Rig.SetRenderInMainPass(true);
        Rig.SetRenderInDepthPass(true);
        Rig.SetCastShadow(true);
        Rig.VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    }
}

