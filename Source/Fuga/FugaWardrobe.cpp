#include "FugaWardrobe.h"

#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Math/RotationMatrix.h"

namespace
{
    const TCHAR* const Slots[] = {TEXT("Roupa"), TEXT("Cabeça"), TEXT("Acessório"), TEXT("Mochila"), TEXT("Luvas")};
    constexpr int32 ChoiceCounts[] = {6, 7, 7, 6, 6};
    constexpr int32 MaxChoices = 7;
    const TCHAR* const Choices[][MaxChoices] = {
        {TEXT("Original"), TEXT("Maré Alta"), TEXT("Farol"), TEXT("Oficina"), TEXT("Mercado"), TEXT("Travessia")},
        {TEXT("Sem adereço"), TEXT("Boné da Docamar"), TEXT("Capacete do Farol"), TEXT("Capuz da Doca"), TEXT("Gorro da lota"), TEXT("Viseira do ferry"), TEXT("Integral da Baía")},
        {TEXT("Sem adereço"), TEXT("Rádio do cais"), TEXT("Auscultadores"), TEXT("Bolsa de ferramentas"), TEXT("Óculos de proteção"), TEXT("Carteira da lota"), TEXT("Cruz do cais")},
        {TEXT("Sem mochila"), TEXT("Saco estanque"), TEXT("Mala de ferramentas"), TEXT("Mochila de estafeta"), TEXT("Saco a tiracolo"), TEXT("Mochila de lona")},
        {TEXT("Petróleo"), TEXT("Menta"), TEXT("Couro"), TEXT("Coral"), TEXT("Marfim"), TEXT("Ardósia")}
    };
    static_assert(FugaWardrobe::SlotCount == UE_ARRAY_COUNT(Slots));
    static_assert(FugaWardrobe::SlotCount == UE_ARRAY_COUNT(Choices));
    static_assert(FugaWardrobe::SlotCount == UE_ARRAY_COUNT(ChoiceCounts));
    const TCHAR* const Clothing[][3] = {
        {TEXT("52666A"), TEXT("354448"), TEXT("282F36")},
        {TEXT("387686"), TEXT("213F4E"), TEXT("253744")},
        {TEXT("B35842"), TEXT("683F36"), TEXT("3C4246")},
        {TEXT("45646A"), TEXT("253438"), TEXT("373B42")},
        {TEXT("7E8262"), TEXT("4B5847"), TEXT("393B36")},
        {TEXT("858097"), TEXT("49465D"), TEXT("303543")}
    };
    const TCHAR* const Swatches[][MaxChoices] = {
        {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr},
        {TEXT("52666A"), TEXT("3B6887"), TEXT("C58E46"), TEXT("346478"), TEXT("A46D53"), TEXT("D1AD72"), TEXT("126689")},
        {TEXT("52666A"), TEXT("344447"), TEXT("5B686F"), TEXT("9B7552"), TEXT("54717C"), TEXT("A46D53"), TEXT("F7EAD4")},
        {TEXT("52666A"), TEXT("B96D60"), TEXT("4C5F6C"), TEXT("3B6887"), TEXT("AB7A52"), TEXT("747C59")},
        {TEXT("365566"), TEXT("55998B"), TEXT("A16548"), TEXT("CB6959"), TEXT("EADDC6"), TEXT("596479")}
    };
    static_assert(FugaWardrobe::SlotCount == UE_ARRAY_COUNT(Swatches));

    struct FQuickLook
    {
        const TCHAR* Name;
        int32 Styles[FugaWardrobe::SlotCount];
    };
    const FQuickLook QuickLooks[] = {
        {TEXT("Maré Alta"), {1, 1, 1, 1, 0}},
        {TEXT("Vigia do Farol"), {2, 2, 4, 5, 3}},
        {TEXT("Turno da Oficina"), {3, 4, 3, 2, 2}}
    };

    const FName WardrobeTag(TEXT("FugaWardrobe"));
    const FName SlotTags[] = {NAME_None, TEXT("FugaWardrobeHead"), TEXT("FugaWardrobeAccessory"), TEXT("FugaWardrobePack")};
    const FName Spine(TEXT("spine_05"));
    const FName Head(TEXT("head"));
    const FName Hips(TEXT("pelvis"));
    const FName ArmBones[] = {FName(TEXT("upperarm_l")), FName(TEXT("upperarm_r"))};

    enum class EShape : uint8 { Box, Oval, Tube, Rounded };

    struct FWardrobeFit
    {
        bool Sculpted=false;
        explicit FWardrobeFit(USkeletalMeshComponent& InSkin)
            : Skin(InSkin), Skeleton(InSkin.GetSkeletalMeshAsset()->GetRefSkeleton())
        {
            const auto Body=InSkin.GetSkeletalMeshAsset()->GetFName();
            Sculpted=Body==TEXT("SK_Duarte") || Body==TEXT("SK_Leonor");
            const auto Bounds = InSkin.GetSkeletalMeshAsset()->GetImportedBounds();
            Scale = FMath::Clamp(Bounds.BoxExtent.Z / 91., .86, 1.15);
            const FVector Left = Bone(ArmBones[0]).GetLocation();
            const FVector Right = Bone(ArmBones[1]).GetLocation();
            Chest = (Left + Right) * .5 + FVector(0, 0, -13 * Scale);
            Chest.Y = Bone(Spine).GetLocation().Y;
            Width = FMath::Clamp(FMath::Abs(Left.X - Right.X) / (39 * Scale), .8, 1.15);
            Crown = Bone(Head).GetLocation();
            Crown.Z = Bounds.Origin.Z + Bounds.BoxExtent.Z;
            Waist = Bone(Hips).GetLocation() + FVector(0, 0, 9 * Scale);
        }

        FTransform Bone(FName Joint) const
        {
            const int32 Index = Skeleton.FindBoneIndex(Joint);
            return Index == INDEX_NONE ? FTransform::Identity :
                FAnimationRuntime::GetComponentSpaceTransformRefPose(Skeleton, Index);
        }

        // Measurements are in mannequin space. Convert against the bind pose once so the
        // pieces follow the animated bones without inheriting their different local axes.
        void Piece(FName Joint, EShape Shape, FVector Center, FVector Size, const TCHAR* Color,
            FRotator Rotation = FRotator::ZeroRotator)
        {
            if (Skeleton.FindBoneIndex(Joint) == INDEX_NONE) return;
            const int32 Index = static_cast<int32>(Shape);
            if (!Meshes[Index])
            {
                const TCHAR* Paths[] = {TEXT("/Engine/BasicShapes/Cube.Cube"),
                    TEXT("/Engine/BasicShapes/Sphere.Sphere"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),
                    TEXT("/Game/Fuga/Art/Barro/SM_Soap.SM_Soap")};
                Meshes[Index] = LoadObject<UStaticMesh>(nullptr, Paths[Index]);
            }
            if (!Meshes[Index]) return;

            const FName ColorName(Color);
            UMaterialInterface*& Material = Materials.FindOrAdd(ColorName);
            if (!Material)
            {
                const FString Path = FString::Printf(TEXT("/Game/Fuga/Art/Palette/M_%s.M_%s"), Color, Color);
                Material = LoadObject<UMaterialInterface>(nullptr, *Path);
            }
            const auto MeshBounds = Meshes[Index]->GetBounds();
            const FVector MeshScale = Size / (MeshBounds.BoxExtent * 2.);
            const FTransform Bind = Bone(Joint);
            const FQuat Orientation = Rotation.Quaternion();
            const FVector Origin = Center - Orientation.RotateVector(MeshBounds.Origin * MeshScale);

            auto* Part = NewObject<UStaticMeshComponent>(Skin.GetOwner());
            Part->ComponentTags.Add(WardrobeTag);
            Part->ComponentTags.Add(SlotTags[Slot]);
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetStaticMesh(Meshes[Index]);
            Part->SetMaterial(0, Material);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetGenerateOverlapEvents(false);
            Part->SetCanEverAffectNavigation(false);
            Part->SetOwnerNoSee(Skin.bOwnerNoSee);
            Part->SetOnlyOwnerSee(Skin.bOnlyOwnerSee);
            Part->SetVisibility(Skin.IsVisible());
            Part->SetupAttachment(&Skin, Joint);
            Part->SetRelativeTransform(FTransform(Bind.GetRotation().Inverse() * Orientation,
                Bind.InverseTransformPosition(Origin), MeshScale / Bind.GetScale3D()));
            Part->RegisterComponent();
        }

        void At(FName Joint, EShape Shape, FVector Anchor, FVector Offset, FVector Size, const TCHAR* Color,
            FRotator Rotation = FRotator::ZeroRotator)
        {
            Piece(Joint, Shape, Anchor + Offset * Scale, Size * Scale, Color, Rotation);
        }

        void Band(FName Joint, FVector Anchor, FVector From, FVector To,
            double Wide, double Thick, const TCHAR* Color)
        {
            const FVector Axis = To - From;
            const FRotator Rotation = FRotationMatrix::MakeFromZY(Axis, FVector::YAxisVector).Rotator();
            At(Joint, EShape::Box, Anchor, (From + To) * .5, {Wide, Thick, Axis.Size()}, Color, Rotation);
        }

        USkeletalMeshComponent& Skin;
        const FReferenceSkeleton& Skeleton;
        UStaticMesh* Meshes[4] = {};
        TMap<FName, UMaterialInterface*> Materials;
        FVector Chest;
        FVector Crown;
        FVector Waist;
        double Scale;
        double Width;
        int32 Slot = 0;
    };

    void RemovePrevious(USkeletalMeshComponent& Skin, int32 ChangedSlot)
    {
        const auto Children = Skin.GetAttachChildren();
        for (USceneComponent* Child : Children)
        {
            if (IsValid(Child) && Child->ComponentHasTag(WardrobeTag) &&
                (ChangedSlot == INDEX_NONE || Child->ComponentHasTag(SlotTags[ChangedSlot])))
                Child->DestroyComponent();
        }
    }

    void Headgear(FWardrobeFit& Fit, int32 Style)
    {
        const FVector C = Fit.Crown;
        switch (Style)
        {
        case 1:
            Fit.At(Head, EShape::Oval, C, {0, .4, -2.5}, {19.8, 22.8, 11}, TEXT("blue"));
            Fit.At(Head, EShape::Tube, C, {0, 1.3, -5.7}, {20, 22, 1.25}, TEXT("slate"));
            Fit.At(Head, EShape::Oval, C, {0, 12.7, -5.6}, {18.7, 16, 1.95}, TEXT("slate"),
                FRotator(0, 0, -8));
            Fit.At(Head, EShape::Box, C, {0, 11.6, -2.6}, {5.4, 1.1, 2.1}, TEXT("foam"));
            Fit.At(Head, EShape::Oval, C, {0, 1.1, 3.1}, {2.3, 2.3, 1.4}, TEXT("mint"));
            break;
        case 2:
            Fit.At(Head, EShape::Oval, C, {0, 0, -2.1}, {22.4, 25.2, 15}, TEXT("bag"));
            Fit.At(Head, EShape::Tube, C, {0, 1.7, -6.6}, {23.2, 27.1, 1.6}, TEXT("steel"));
            Fit.At(Head, EShape::Oval, C, {0, 2, 4.1}, {5.5, 23.3, 3.2}, TEXT("amber"));
            Fit.At(Head, EShape::Box, C, {0, 13.5, -2.9}, {8.4, 4.9, 5.1}, TEXT("rubber"));
            Fit.At(Head, EShape::Tube, C, {0, 16.1, -2.8}, {4.7, 4.7, 1.15}, TEXT("light"),
                FRotator(0, 0, 90));
            for (double S : {-1., 1.})
                Fit.Band(Head, C, {S * 10.1, 2.8, -7}, {S * 5, 5.7, -19}, 1.55, .9, TEXT("slate"));
            break;
        case 3:
            Fit.At(Head, EShape::Oval, C, {0, -4.4, -9}, {23.8, 22.3, 28}, TEXT("sea"));
            Fit.At(Head, EShape::Oval, C, {0, -2, .15}, {20.7, 23, 8.6}, TEXT("blue"));
            Fit.At(Head, EShape::Oval, C, {0, 2, -21.4}, {20, 19.5, 7}, TEXT("slate"));
            for (double S : {-1., 1.})
            {
                Fit.At(Head, EShape::Oval, C, {S * 9.5, 3.4, -10.8}, {5.8, 12.7, 20.5}, TEXT("sea"));
                Fit.Band(Head, C, {S * 8.4, 8.4, -5}, {S * 9.7, 8.4, -16}, .85, .55, TEXT("mint"));
            }
            break;
        case 4:
            Fit.At(Head, EShape::Oval, C, {0, -.7, -1.7}, {21, 22.8, 13}, TEXT("roof"));
            Fit.At(Head, EShape::Tube, C, {0, 0, -6.4}, {21.3, 23, 3.75}, TEXT("timber"));
            Fit.At(Head, EShape::Box, C, {0, 11.55, -6.3}, {4.1, .9, 2.45}, TEXT("foam"));
            break;
        case 5:
            Fit.At(Head, EShape::Tube, C, {0, .4, -5.9}, {21.45, 24.3, 2.1}, TEXT("ochre"));
            Fit.At(Head, EShape::Oval, C, {0, 13.2, -6.3}, {21.6, 18.4, 2.3}, TEXT("ochre"));
            Fit.At(Head, EShape::Oval, C, {0, 14.4, -6.9}, {19.8, 15.9, .8}, TEXT("slate"));
            break;
        case FugaWardrobe::FullHelmet:
        {
            Fit.At(Head, EShape::Oval, C, {0, -.8, -9.5}, {27, 29, 32}, TEXT("foam"));
            Fit.At(Head, EShape::Rounded, C, {0, 3.8, -19.2}, {24, 27, 14}, TEXT("sea"));
            Fit.At(Spine, EShape::Tube, C, {0, 0, -26.5}, {18, 19, 9.5}, TEXT("sea"));
            Fit.At(Head, EShape::Rounded, C, {0, 10.1, -10.2}, {25, 14.8, 12.5}, TEXT("slate"));
            Fit.At(Head, EShape::Rounded, C, {0, 16.9, -6.3}, {17.6, 1.8, .8}, TEXT("mint"));
            Fit.At(Head, EShape::Rounded, C, {0, 10.2, -3.1}, {25.2, 13.2, 2.1}, TEXT("blue"));
            for (double Z : {-19.2, -21.2})
                Fit.At(Head, EShape::Rounded, C, {0, 17.25, Z}, {10.5, .8, .85}, TEXT("slate"));
            for (double Side : {-1., 1.})
                Fit.At(Head, EShape::Tube, C, {Side * 13.2, -.5, -11.9}, {6.1, 6.1, 1.6}, TEXT("sea"),
                    FRotator(90, 0, 0));
            break;
        }
        }
    }

    void Accessory(FWardrobeFit& Fit, int32 Style)
    {
        const FVector C = Fit.Chest;
        const double W = Fit.Width;
        if (Style == 1)
        {
            const double X = -13.6 * W;
            Fit.At(Spine, EShape::Box, C, {X, 16.5, 4.4}, {6.8, 4.6, 11.7}, TEXT("rubber"));
            Fit.At(Spine, EShape::Box, C, {X, 19, 7.2}, {4.8, .75, 2.9}, TEXT("mint"));
            Fit.At(Spine, EShape::Tube, C, {X - 1.45, 16.8, 14.25}, {.8, .8, 8.6}, TEXT("rubber"));
            Fit.At(Spine, EShape::Tube, C, {X - 1.45, 16.8, 18.7}, {1.1, 1.1, 1.2}, TEXT("coral"));
            for (double Z : {1., 2.1, 3.2})
                Fit.At(Spine, EShape::Box, C, {X, 19, Z}, {3.8, .45, .35}, TEXT("steel"));
        }
        else if (Style == 2)
        {
            const FVector H = Fit.Crown;
            for (double S : {-1., 1.})
            {
                Fit.At(Head, EShape::Oval, H, {S * 11.6, .9, -11.8}, {6, 9.1, 11.9}, TEXT("rubber"));
                Fit.At(Head, EShape::Oval, H, {S * 13.7, .9, -11.8}, {3.8, 7.4, 9.9}, TEXT("steel"));
                Fit.At(Head, EShape::Tube, H, {S * 15.55, .9, -11.8}, {3.85, 3.85, .62}, TEXT("mint"),
                    FRotator(90, 0, 0));
                Fit.Band(Head, H, {S * 11.8, -1.8, -8.5}, {S * 10.7, -5.4, .2}, 2.1, 1.5, TEXT("rubber"));
                Fit.Band(Head, H, {S * 10.9, -5.4, .1}, {S * 6.4, -5.9, 5.9}, 2.1, 1.5, TEXT("rubber"));
                Fit.Band(Head, H, {S * 6.7, -5.9, 5.8}, {0, -6.1, 6.9}, 2.1, 1.5, TEXT("rubber"));
            }
        }
        else if (Style == 3)
        {
            const FVector H = Fit.Waist;
            const double X = 15.7 * W;
            Fit.At(Hips, EShape::Oval, H, {X, 5.4, 0}, {11.7, 10.6, 16.4}, TEXT("roof"));
            Fit.At(Hips, EShape::Box, H, {X, 7.6, 2.8}, {8.8, 6.8, 6.7}, TEXT("ochre"));
            Fit.At(Hips, EShape::Box, H, {X, 11.3, 1.85}, {2.65, 1.1, 3.5}, TEXT("steel"));
            Fit.At(Hips, EShape::Box, H, {X + 2.6, 6.9, 8.1}, {2.55, 2.4, 7.8}, TEXT("rubber"),
                FRotator(17, 0, 0));
            Fit.At(Hips, EShape::Tube, H, {X - 1.8, 6.1, 9.1}, {2.65, 2.65, 7.4}, TEXT("coral"),
                FRotator(-13, 0, 0));
        }
        else if (Style == 4)
        {
            const FVector H = Fit.Crown;
            Fit.At(Head, EShape::Oval, H, {0, 12.2, -13.1}, {20.1, 4.1, 5.85}, TEXT("rubber"));
            for (double S : {-1., 1.})
            {
                Fit.At(Head, EShape::Oval, H, {S * 4.9, 14.2, -13.1}, {8.35, 1.55, 4.1}, TEXT("pane"));
                Fit.Band(Head, H, {S * 10, 9.1, -13.4}, {S * 10, -5.2, -12.1}, 1.1, 1.4, TEXT("slate"));
            }
        }
        else if (Style == 5)
        {
            const FVector H = Fit.Waist;
            const double X = -13.5 * W;
            Fit.At(Hips, EShape::Oval, H, {X, 9.4, -1.5}, {11, 5, 15}, TEXT("timber"));
            Fit.At(Hips, EShape::Box, H, {X, 11.5, 1.25}, {9.3, 1.1, 5.1}, TEXT("roof"));
            Fit.At(Hips, EShape::Oval, H, {X, 12.25, 0}, {1.55, 1.2, 1.55}, TEXT("steel"));
        }
        else if (Style == 6)
        {
            for (double Side : {-1., 1.})
            {
                Fit.Band(Spine, C, {Side * 5.2 * W, 8.6, 19}, {Side * 4.6 * W, 15.2, 10.5},
                    .72, .68, TEXT("timber"));
                Fit.Band(Spine, C, {Side * 4.6 * W, 15.2, 10.5}, {0, 15.7, 3.1},
                    .72, .68, TEXT("timber"));
            }
            Fit.At(Spine, EShape::Rounded, C, {0, 16, .25}, {1.35, 1.1, 6.4}, TEXT("foam"));
            Fit.At(Spine, EShape::Rounded, C, {0, 16.1, 1.35}, {4.5, 1.1, 1.35}, TEXT("foam"));
        }
    }

    void Pack(FWardrobeFit& Fit, int32 Style)
    {
        const FVector C = Fit.Chest;
        const double W = Fit.Width;
        const TCHAR* const Fabrics[] = {TEXT("coral"), TEXT("slate"), TEXT("blue"), TEXT("ochre"), TEXT("roof")};
        const TCHAR* Fabric = Fabrics[Style - 1];
        if (Style == 4)
        {
            Fit.Band(Spine, C, {-13.2 * W, 13, 15}, {12.6 * W, 15, -16}, 4.4, 1.55, TEXT("rubber"));
            Fit.Band(Spine, C, {-13.2 * W, 13, 15}, {-10.3 * W, -9, 16}, 4.4, 1.55, TEXT("rubber"));
            Fit.Band(Spine, C, {-10.3 * W, -9, 16}, {10.5 * W, -15.5, -12.5}, 4.4, 1.55, TEXT("rubber"));
            Fit.At(Spine, EShape::Oval, C, {9.1 * W, -17.8, -16.3}, {31 * W, 15.7, 23}, Fabric,
                FRotator(0, 0, -17));
            Fit.At(Spine, EShape::Box, C, {8.8 * W, -25.1, -14.1}, {22 * W, 1.2, 1.5}, TEXT("rubber"),
                FRotator(0, 0, -10));
            return;
        }
        for (double S : {-1., 1.})
        {
            const double X = S * 11.7 * W;
            if (Fit.Sculpted)
            {
                const double Front=19.25;
                const FVector Shoulder(X,1,20.5), Top(X*1.07,12,17.4), Upper(X*1.1,Front,9.5), Lower(X*.91,Front-1.6,-12.5);
                Fit.Band(Spine,C,{X*.8,-15,8},Shoulder,3.8,1.8,TEXT("rubber"));
                Fit.Band(Spine,C,Shoulder,Top,3.8,1.8,TEXT("rubber"));
                Fit.Band(Spine,C,Top,Upper,3.8,1.8,TEXT("rubber"));
                Fit.Band(Spine,C,Upper,Lower,3.8,1.8,TEXT("rubber"));
                Fit.Band(Spine,C,Lower,{X,3,-22},3.8,1.8,TEXT("rubber"));
                Fit.At(Spine,EShape::Rounded,C,{X,Front-.1,-2},{4.6,1.8,4.2},TEXT("steel"));
                Fit.At(Spine,EShape::Box,C,{X,Front+.8,-2},{2.5,.7,1.6},TEXT("rubber"));
                continue;
            }
            Fit.Band(Spine, C, {X * .8, -14.2, 8}, {X, 0, 17.4}, 3.75, 1.35, TEXT("rubber"));
            Fit.Band(Spine, C, {X, 0, 17.4}, {X * 1.15, 14.6, 8}, 3.75, 1.35, TEXT("rubber"));
            Fit.Band(Spine, C, {X * 1.15, 14.6, 8}, {X * .87, 15, -12}, 3.85, 1.45, TEXT("rubber"));
            Fit.Band(Spine, C, {X * .87, 15, -12}, {X * .9, 3, -21}, 3.45, 1.3, TEXT("rubber"));
            Fit.At(Spine, EShape::Box, C, {X, 15.9, -3.2}, {4.45, 1.6, 3.8}, TEXT("steel"));
            Fit.At(Spine, EShape::Box, C, {X, 16.85, -3.2}, {2.42, .65, 1.45}, TEXT("rubber"));
        }

        if (Style == 1)
        {
            Fit.At(Spine, EShape::Oval, C, {0, -17.8, -4.3}, {28 * W, 19.2, 39.5}, Fabric);
            Fit.At(Spine, EShape::Tube, C, {0, -17.6, -19.3}, {24.5 * W, 16.9, 7.9}, TEXT("slate"));
            Fit.At(Spine, EShape::Tube, C, {0, -17.5, 12.7}, {6.7, 6.7, 26.6 * W}, TEXT("roof"),
                FRotator(90, 0, 0));
        }
        else if (Style == 5)
        {
            Fit.At(Spine, EShape::Oval, C, {0, -18.1, -3}, {31.7 * W, 20.7, 43}, Fabric);
            Fit.At(Spine, EShape::Tube, C, {0, -18.5, 14.8}, {8.3, 8.3, 31.7 * W}, TEXT("timber"),
                FRotator(90, 0, 0));
            Fit.At(Spine, EShape::Oval, C, {0, -26.6, -8}, {22.8 * W, 8.2, 21.3}, TEXT("roof"));
        }
        else
        {
            Fit.At(Spine, EShape::Oval, C, {0, -18.3, -4.3}, {35.5 * W, 22, 39.5}, Fabric);
            Fit.At(Spine, EShape::Box, C, {0, -18.6, -6.5}, {27.5 * W, 16, 31}, Fabric);
            Fit.At(Spine, EShape::Oval, C, {0, -25.6, -11.1}, {27 * W, 12.4, 18.3}, TEXT("rubber"));
            Fit.At(Spine, EShape::Box, C, {0, -31.2, -8}, {20 * W, .9, 1.25},
                Style == 2 ? TEXT("amber") : TEXT("foam"));
            Fit.Band(Spine, C, {-5.6, -17.8, 16.4}, {5.6, -17.8, 16.4}, 2.1, 1.9, TEXT("rubber"));
            for (double S : {-1., 1.})
                Fit.Band(Spine, C, {S * 5, -17.8, 12}, {S * 5, -17.8, 16.5}, 2.1, 1.9, TEXT("rubber"));
        }

        for (double S : {-1., 1.})
        {
            const double X = S * 9.6 * W;
            Fit.Band(Spine, C, {X, -25, -14}, {X, -27, 8.4}, 2.65, 1.15, TEXT("rubber"));
            Fit.At(Spine, EShape::Box, C, {X, -28, 4.4}, {3.5, 1.15, 4.4}, TEXT("steel"));
            if (Style == 2)
            {
                Fit.At(Spine, EShape::Tube, C, {S * 15 * W, -20.6, -9.6}, {6.2, 7.6, 21.3}, TEXT("slate"));
                Fit.At(Spine, EShape::Tube, C, {S * 15 * W, -20.6, -1.2}, {6.8, 8.2, 2.7}, TEXT("amber"));
            }
        }
        const TCHAR* Decal = Style == 2 ? TEXT("amber") : TEXT("foam");
        const double BadgeY = Style == 1 ? -27.65 : -29.6;
        Fit.At(Spine, EShape::Box, C, {0, BadgeY, .5}, {9.3 * W, 1.1, 4.6}, TEXT("slate"));
        for (double X : {-2.6, 0., 2.6})
            Fit.At(Spine, EShape::Box, C, {X * W, BadgeY - .72, .5}, {1.25, .6, 2}, Decal,
                FRotator(-26, 0, 0));
    }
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
    return FLinearColor(FColor::FromHex(Slot == 0 ? Clothing[Value][0] : Swatches[Slot][Value]));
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
    using FBuild = void (*)(FWardrobeFit&, int32);
    const FBuild Builders[] = {nullptr, Headgear, Accessory, Pack};
    constexpr int32 MeshSlotCount = UE_ARRAY_COUNT(Builders);
    static_assert(MeshSlotCount == UE_ARRAY_COUNT(SlotTags));
    if (ChangedSlot != INDEX_NONE && (ChangedSlot <= 0 || ChangedSlot >= MeshSlotCount)) return;
    // Headwear can cover glasses or headphones. Restore the saved accessory on removal.
    if (ChangedSlot == 1) RemovePrevious(*Skin, 2);
    RemovePrevious(*Skin, ChangedSlot);
    if (!Skin->GetSkeletalMeshAsset()) return;

    FWardrobeFit Fit(*Skin);
    for (int32 Slot = 1; Slot < MeshSlotCount; ++Slot)
    {
        if (ChangedSlot != INDEX_NONE && ChangedSlot != Slot && !(ChangedSlot == 1 && Slot == 2)) continue;
        if (!Values.IsValidIndex(Slot) || Values[Slot] <= 0 || Values[Slot] >= Count(Slot)) continue;
        if (Slot == 2 && HidesAccessory(Values[1], Values[2])) continue;
        Fit.Slot = Slot;
        Builders[Slot](Fit, Values[Slot]);
    }
}
