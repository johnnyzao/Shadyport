#include "FugaRunnerAppearance.h"
#include "FugaPeople.h"
#include "FugaLook.h"
#include "FugaWardrobe.h"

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
            static const bool bRequested=FParse::Param(FCommandLine::Get(),TEXT("FugaAtelier"));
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
            constexpr auto Key=TEXT("Fuga.Atelier");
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
            UE_LOG(LogTemp,Display,TEXT("FUGA_ATELIER revision=%d active=%d head=%.2f"),Revision,int32(Active),HeadScale);
        }
    };
    FStudy Study;
    const FName AppearanceTag(TEXT("FugaRunnerAppearance"));
    const FName TintParameter(TEXT("Tint"));
    const FName Head(TEXT("head"));
    const FName Chest(TEXT("spine_05"));
    const FName Pelvis(TEXT("pelvis"));

    enum class EClay : uint8 { Jacket, Ribbing, Trousers, Skin, Hair, HairLight, Ink, Cream, Sole, Mouth, Scar, Stubble, Glove, Count };
    enum class EForm : uint8 { Oval, Rounded, Bevel };
    enum class EFace : uint8 { Shape, Skin, Hair, HairColor, Beard, Mark };

    struct FLimb
    {
        FName Shoulder, Elbow, Wrist, HandMiddle, Thumb, ThumbTip;
        FName Hip, Knee, Ankle, Ball;
        TCHAR Side;
    };

    const FLimb Limbs[] = {
        {FName(TEXT("upperarm_l")), FName(TEXT("lowerarm_l")), FName(TEXT("hand_l")), FName(TEXT("middle_01_l")),
            FName(TEXT("thumb_01_l")), FName(TEXT("thumb_03_l")), FName(TEXT("thigh_l")), FName(TEXT("calf_l")),
            FName(TEXT("foot_l")), FName(TEXT("ball_l")), TEXT('l')},
        {FName(TEXT("upperarm_r")), FName(TEXT("lowerarm_r")), FName(TEXT("hand_r")), FName(TEXT("middle_01_r")),
            FName(TEXT("thumb_01_r")), FName(TEXT("thumb_03_r")), FName(TEXT("thigh_r")), FName(TEXT("calf_r")),
            FName(TEXT("foot_r")), FName(TEXT("ball_r")), TEXT('r')}
    };

    struct FClayFit
    {
        FString Hex[static_cast<int32>(EClay::Count)];
        const TCHAR* Fallback[static_cast<int32>(EClay::Count)];
    };

    FClayFit Palette(bool bEast)
    {
        return {
            {bEast ? TEXT("EA7964") : TEXT("65BFAB"), bEast ? TEXT("B64E4E") : TEXT("328A80"),
                bEast ? TEXT("38384F") : TEXT("343750"), {}, {}, {},
                TEXT("4E3940"), TEXT("F8EFE1"), TEXT("B1A69D"), TEXT("844844"), {}, {}, {}},
            {bEast ? TEXT("coral") : TEXT("mint"), bEast ? TEXT("red") : TEXT("sea"), TEXT("slate"),
                TEXT("foam"), TEXT("roof"), TEXT("ochre"), TEXT("slate"), TEXT("foam"),
                TEXT("paving"), TEXT("roof"), TEXT("roof"), TEXT("roof"), TEXT("sea")}
        };
    }

    class FRunnerFit
    {
    public:
        FRunnerFit(USkeletalMeshComponent& InRig, bool bEast, bool bInView, int32 Variant, TConstArrayView<int32> Outfit,
            TConstArrayView<int32> Face)
            : WardrobeStyle(Outfit.IsEmpty() ? INDEX_NONE : Outfit[0]), Rig(InRig),
              Skeleton(InRig.GetSkeletalMeshAsset()->GetRefSkeleton()), bView(bInView)
        {
            const auto Bounds = InRig.GetSkeletalMeshAsset()->GetImportedBounds();
            Ground = Bounds.Origin.Z - Bounds.BoxExtent.Z;
            Crown = Bounds.Origin.Z + Bounds.BoxExtent.Z;
            Scale = FMath::Clamp(Bounds.BoxExtent.Z / 91., .86, 1.15);
            Shapes[0] = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
            Shapes[1] = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Fuga/Art/Barro/SM_Soap.SM_Soap"), nullptr, LOAD_NoWarn);
            Shapes[2] = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Fuga/Art/Barro/SM_Bevel.SM_Bevel"), nullptr, LOAD_NoWarn);
            Clay = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Fuga/Art/Palette/M_Clay.M_Clay"), nullptr, LOAD_NoWarn);
            Colours = Palette(bEast);
            if (Study.Active)
            {
                Colours.Hex[int32(EClay::Jacket)]=bEast ? Study.East : Study.West;
                Colours.Hex[int32(EClay::Ribbing)]=Study.Jacket;
                Colours.Hex[int32(EClay::Trousers)]=Study.Denim;
                Colours.Hex[int32(EClay::Ink)]=TEXT("354758");
                Colours.Hex[int32(EClay::Sole)]=TEXT("807B69");
                Colours.Hex[int32(EClay::Cream)]=TEXT("CCC6AC");
            }
            if (WardrobeStyle != INDEX_NONE)
            {
                Colours.Hex[int32(EClay::Jacket)] = FugaWardrobe::ClothingColor(WardrobeStyle, 0);
                Colours.Hex[int32(EClay::Ribbing)] = FugaWardrobe::ClothingColor(WardrobeStyle, 1);
                Colours.Hex[int32(EClay::Trousers)] = FugaWardrobe::ClothingColor(WardrobeStyle, 2);
            }
            if (Face.Num() == FugaLook::FaceSlotCount)
                for (int32 Slot = 0; Slot < Face.Num(); ++Slot)
                    Identity[Slot] = FMath::Clamp(Face[Slot], 0, FugaLook::FaceChoiceCount - 1);

            // Match the swatches even for choice zero. Only uncustomized runners use team variants.
            constexpr int32 TeamSkin[] = {0, 1, 3};
            constexpr int32 TeamHair[] = {2, 4, 3};
            const bool Custom = Face.Num() == FugaLook::FaceSlotCount;
            const int32 Skin = Custom ? FaceOption(EFace::Skin) : TeamSkin[Variant];
            const int32 Hair = Custom ? FaceOption(EFace::HairColor) : TeamHair[Variant];
            Colours.Hex[int32(EClay::Skin)] = FugaLook::FaceColor(int32(EFace::Skin), Skin).ToFColorSRGB().ToHex();
            const FLinearColor Base = FugaLook::FaceColor(int32(EFace::HairColor), Hair);
            Colours.Hex[int32(EClay::Hair)] = Base.ToFColorSRGB().ToHex();
            Colours.Hex[int32(EClay::HairLight)] = FMath::Lerp(Base, FLinearColor(.93f, .69f, .43f), .12f)
                .ToFColorSRGB().ToHex();
            const int32 Glove = Outfit.IsValidIndex(FugaWardrobe::GloveSlot) ? Outfit[FugaWardrobe::GloveSlot] : 0;
            Colours.Hex[int32(EClay::Glove)] = FugaWardrobe::Swatch(FugaWardrobe::GloveSlot, Glove).ToFColorSRGB().ToHex();
            if (Outfit.IsValidIndex(1) && Outfit[1] >= 1 && Outfit[1] <= 4)
                Identity[int32(EFace::Hair)] = 1;
            const auto Shade = [this](EClay Color)
            {
                return FLinearColor(FColor::FromHex(Colours.Hex[int32(Color)]));
            };
            const FLinearColor SkinColor = Shade(EClay::Skin);
            Colours.Hex[int32(EClay::Scar)] = FMath::Lerp(SkinColor, FLinearColor(.27f, .07f, .047f), .35f)
                .ToFColorSRGB().ToHex();
            Colours.Hex[int32(EClay::Stubble)] = FMath::Lerp(SkinColor, Shade(EClay::Hair), .58)
                .ToFColorSRGB().ToHex();
        }

        bool AdultFit() const { return Study.Active || WardrobeStyle != INDEX_NONE; }
        int32 FaceOption(EFace Slot) const { return Identity[int32(Slot)]; }

        bool IsReady() const
        {
            return Shapes[0] && Skeleton.FindBoneIndex(Head) != INDEX_NONE &&
                Skeleton.FindBoneIndex(Limbs[0].Wrist) != INDEX_NONE &&
                Skeleton.FindBoneIndex(Limbs[1].Wrist) != INDEX_NONE;
        }

        FVector Bone(FName Joint) const
        {
            const int32 Index = Skeleton.FindBoneIndex(Joint);
            return Index == INDEX_NONE ? FVector::ZeroVector :
                FAnimationRuntime::GetComponentSpaceTransformRefPose(Skeleton, Index).GetLocation();
        }

        void Piece(FName Joint, FVector Center, FVector Size, EClay Colour, FRotator Rotation = {},
            EForm Form = EForm::Oval, bool bShadow = true)
        {
            const int32 Index = Skeleton.FindBoneIndex(Joint);
            if (Index == INDEX_NONE) return;
            UStaticMesh* Shape = Shapes[static_cast<int32>(Form)];
            if (!Shape) Shape = Shapes[0];
            const auto Bounds = Shape->GetBounds();
            const FVector MeshScale = Size / (Bounds.BoxExtent * 2.);
            const FTransform Bind = FAnimationRuntime::GetComponentSpaceTransformRefPose(Skeleton, Index);
            const FQuat Orientation = Rotation.Quaternion();
            const FVector Origin = Center - Orientation.RotateVector(Bounds.Origin * MeshScale);

            auto* Part = NewObject<UStaticMeshComponent>(Rig.GetOwner());
            Part->ComponentTags.Add(AppearanceTag);
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetStaticMesh(Shape);
            Part->SetMaterial(0, Material(Colour));
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetGenerateOverlapEvents(false);
            Part->SetCanEverAffectNavigation(false);
            Part->SetOwnerNoSee(Rig.bOwnerNoSee);
            Part->SetOnlyOwnerSee(bView);
            Part->SetCastShadow(!bView && bShadow);
            if (bView) Part->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
            Part->SetVisibility(Rig.IsVisible());
            Part->SetupAttachment(&Rig, Joint);
            Part->SetRelativeTransform(FTransform(Bind.GetRotation().Inverse() * Orientation,
                Bind.InverseTransformPosition(Origin), MeshScale / Bind.GetScale3D()));
            Part->RegisterComponent();
        }

        void Detail(FName Joint, FVector Center, FVector Offset, FVector Size, EClay Colour, FRotator Rotation = {},
            EForm Form = EForm::Oval, bool bShadow = true)
        {
            Piece(Joint, Center + Offset * Scale, Size * Scale, Colour, Rotation, Form, bShadow);
        }

        void Span(FName Joint, FVector A, FVector B, double Wide, double Thick, double Overlap, EClay Colour,
            EForm Form = EForm::Oval)
        {
            const FVector Axis = B - A;
            if (Axis.IsNearlyZero()) return;
            const FRotator Rotation = FRotationMatrix::MakeFromZY(Axis, FVector::YAxisVector).Rotator();
            Piece(Joint, (A + B) * .5, {Wide * Scale, Thick * Scale, Axis.Size() + Overlap * Scale}, Colour,
                Rotation, Form);
        }

        double Scale, Ground, Crown;
        const int32 WardrobeStyle;

    private:
        UMaterialInterface* Material(EClay Colour)
        {
            const int32 Index = static_cast<int32>(Colour);
            UMaterialInterface*& Result = Materials[Index];
            if (!Result && Clay)
            {
                auto* Tint = UMaterialInstanceDynamic::Create(Clay, &Rig);
                Tint->SetVectorParameterValue(TintParameter, FLinearColor(FColor::FromHex(Colours.Hex[Index])));
                Result = Tint;
            }
            if (!Result)
            {
                const TCHAR* Name = Colours.Fallback[Index];
                Result = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(
                    TEXT("/Game/Fuga/Art/Palette/M_%s.M_%s"), Name, Name));
            }
            return Result;
        }

        USkeletalMeshComponent& Rig;
        const FReferenceSkeleton& Skeleton;
        const bool bView;
        FClayFit Colours;
        int32 Identity[FugaLook::FaceSlotCount]{};
        UStaticMesh* Shapes[3]{};
        UMaterialInterface* Clay = nullptr;
        UMaterialInterface* Materials[static_cast<int32>(EClay::Count)]{};
    };

    void BuildHair(FRunnerFit& Fit, const FVector& Face, bool bPonytail, double Width)
    {
        const int32 Hair = Fit.FaceOption(EFace::Hair);
        if (Hair == 1) return;

        Fit.Detail(Head, Face, {0, -3.2, 6.2}, {21*Width, 19, 15}, EClay::Hair,
            FRotator(0, 0, 9), EForm::Rounded);
        Fit.Detail(Head, Face, {0, -9, 1.8}, {19.5*Width, 5.9, 16}, EClay::Hair, {}, EForm::Rounded);
        if (Hair == 3)
        {
            Fit.Detail(Head, Face, {-3.1*Width, 4.2, 9.9}, {15.9*Width, 14.8, 7.1}, EClay::HairLight,
                FRotator(12, -9, -15), EForm::Rounded);
            Fit.Detail(Head, Face, {7.1*Width, 3.2, 8.7}, {6.9*Width, 13.3, 8.6}, EClay::Hair,
                FRotator(-23, 0, 18), EForm::Rounded);
            Fit.Detail(Head, Face, {-8.6*Width, 4, 5.7}, {4.7, 10.1, 8.6}, EClay::Hair,
                FRotator(14, 0, -13), EForm::Rounded);
        }
        else if (Hair == 4 || Hair == 5 || (Hair == 0 && bPonytail))
        {
            Fit.Detail(Head, Face, {-3, 3.8, 9.4}, {16.5*Width, 13, 7.9}, EClay::HairLight,
                FRotator(-19, 0, -8), EForm::Rounded);
            Fit.Detail(Head, Face, {0, -12.4, 6}, {9.3, 7, 9.1}, EClay::Jacket);
            if (Hair == 5)
            {
                Fit.Detail(Head, Face, {0, -17.2, -.4}, {9.2, 13.4, 16.8}, EClay::Hair,
                    FRotator(0, 0, 29), EForm::Rounded);
                Fit.Detail(Head, Face, {-2.6, -21.2, -7.5}, {6.1, 10.1, 11.6}, EClay::HairLight,
                    FRotator(8, 0, 33), EForm::Rounded);
            }
            else
                Fit.Detail(Head, Face, {0, -15.1, 6.4}, {12.7, 11, 12.5}, EClay::HairLight);
        }
        else
        {
            Fit.Detail(Head, Face, {0, 3.4, Hair == 2 ? 9.6 : 10.5}, {20*Width, 13.8, Hair == 2 ? 6.1 : 7.8},
                EClay::HairLight, FRotator(7, 0, -12), EForm::Bevel);
            for (double Side : {-1., 1.})
                Fit.Detail(Head, Face, {Side*8.15*Width, 3.6, -6.7}, {3.8, 11.8, Hair == 2 ? 8.2 : 10.4},
                    EClay::Hair, FRotator(0, 0, Side*17), EForm::Rounded);
        }
    }

    void BuildBeard(FRunnerFit& Fit, const FVector& Face, double Width, double Jaw)
    {
        const int32 Beard = Fit.FaceOption(EFace::Beard);
        if (!Beard) return;
        const EClay Color = Beard == 1 ? EClay::Stubble : EClay::Hair;
        if (Beard == 2 || Beard >= 4)
        {
            for (double Side : {-1., 1.})
                Fit.Detail(Head, Face, {Side*2.15*Width, 10.63, -4.95*Jaw}, {4.7*Width, 1.30, 1.42}, Color,
                    FRotator(Side*18, 0, 0), EForm::Rounded, false);
        }
        if (Beard == 2) return;
        const double ChinHeight = Beard == 5 ? 7. : Beard == 3 ? 5.4 : 3.6;
        Fit.Detail(Head, Face, {0, 9.4, -10.25*Jaw}, {Beard == 3 ? 6.7 : 12.4*Width, 4.1, ChinHeight},
            Color, FRotator(0, 0, -27), EForm::Rounded, false);
        if (Beard == 3) return;
        for (double Side : {-1., 1.})
            Fit.Detail(Head, Face, {Side*6.25*Width, 7.05, -8.45*Jaw}, {5.4*Width, 5.9, Beard == 5 ? 9.4 : 5.2},
                Color, FRotator(Side*26, -Side*16, 0), EForm::Rounded, false);
    }

    void BuildMark(FRunnerFit& Fit, const FVector& Face, double Width)
    {
        const int32 Mark = Fit.FaceOption(EFace::Mark);
        if (Mark == 1)
            Fit.Detail(Head, Face, {5.9*Width, 9.75, 2.9}, {.66, .32, 3.1}, EClay::Scar,
                FRotator(-19, 0, 0), EForm::Bevel, false);
        else if (Mark == 2)
            Fit.Detail(Head, Face, {-7.1*Width, 9.02, -2.95}, {.8, .52, 5.8}, EClay::Scar,
                FRotator(26, -25, 0), EForm::Bevel, false);
        else if (Mark == 3)
            Fit.Detail(Head, Face, {5.8*Width, 9.52, -3.6}, {1.05, .43, .95}, EClay::Stubble,
                {}, EForm::Oval, false);
        else if (Mark == 4)
        {
            for (double Side : {-1., 1.})
                for (int32 Dot = 0; Dot < 4; ++Dot)
                    Fit.Detail(Head, Face, {Side*(2.9+Dot*1.17)*Width, 10.44-Dot*.06, -2.32+(Dot%2)*.82},
                        {.71, .56, .64}, EClay::Scar, {}, EForm::Oval, false);
        }
        else if (Mark == 5)
        {
            for (int32 Line = 0; Line < 3; ++Line)
                Fit.Detail(Head, Face, {(-6.75+Line*.76)*Width, 8.8+Line*.21, -4.7+Line*.44},
                    {.56, .5, 2.5}, EClay::Ink, FRotator(-42, -20, 0), EForm::Bevel, false);
        }
    }

    void BuildHead(FRunnerFit& Fit, bool bPonytail)
    {
        FVector Face = Fit.Bone(Head);
        Face.Z = Fit.Crown - 9 * Fit.Scale;
        const double BodyScale=Fit.Scale;
        if (Fit.AdultFit())
        {
            Fit.Scale *= Study.Active ? Study.HeadScale : .91;
            Face.Z-=2.2*BodyScale;
            const FVector Shapes[] = {{1,1,1}, {.90,.94,1.01}, {1.02,1.14,.99},
                {1.10,1.04,.91}, {1.04,.87,1.04}, {.96,.94,1.14}};
            static_assert(UE_ARRAY_COUNT(Shapes) == FugaLook::FaceChoiceCount);
            const FVector Shape = Shapes[Fit.FaceOption(EFace::Shape)];
            Fit.Detail(Head, Face, {0,-.8,0},{19.8*Shape.X,20.2,24.8*Shape.Z},EClay::Skin,{},EForm::Rounded);
            Fit.Detail(Head, Face, {0,1.25,-6*Shape.Z},{17.3*Shape.Y,18.3,13.4*Shape.Z},EClay::Skin,{},EForm::Rounded);
            Fit.Detail(Head,Face,{0,10.05,-2.4},{3.6,4.2,5.1},EClay::Skin,FRotator(0,0,-12),EForm::Bevel);
            Fit.Detail(Head,Face,{0,10.36,-6.2},{6.8,.78,.62},EClay::Mouth,{},EForm::Bevel,false);
            if (Study.Active)
                Fit.Detail(Head,Face,{0,9.7,.1},{18.4,1.9,1.65},EClay::Ink,{},EForm::Bevel);
            for(double Side:{-1.,1.})
            {
                Fit.Detail(Head,Face,{Side*9.8*Shape.X,-1,-1.7},{3.3,4.8,6.6},EClay::Skin);
                if (Study.Active)
                {
                    Fit.Detail(Head,Face,{Side*5.1,9.95,-.44},{8.5,2.1,4.9},EClay::Ink,FRotator(Side*5,-Side*7,0),EForm::Bevel,false);
                    Fit.Detail(Head,Face,{Side*5.7,11,1.05},{5.9,.26,.38},EClay::Sole,FRotator(Side*5,-Side*7,0),EForm::Bevel,false);
                    Fit.Detail(Head,Face,{Side*9.75,4.6,.57},{1,11,1.22},EClay::Ink,{},EForm::Bevel,false);
                }
                else
                {
                    Fit.Detail(Head, Face, {Side*4.4*Shape.X, 9.18, -.03}, {3.8, 1.15, 1.55}, EClay::Cream,
                        FRotator(0, -Side*9, 0), EForm::Oval, false);
                    Fit.Detail(Head, Face, {Side*4.22*Shape.X, 9.7, 0}, {1.15, .55, 1.22}, EClay::Ink,
                        {}, EForm::Oval, false);
                    Fit.Detail(Head, Face, {Side*4.6*Shape.X, 9.1, 2.8}, {4.6, .9, .88}, EClay::Hair,
                        FRotator(Side*12, -Side*11, 0), EForm::Bevel, false);
                }
            }
            BuildHair(Fit, Face, bPonytail, Shape.X);
            BuildBeard(Fit, Face, Shape.Y, Shape.Z);
            BuildMark(Fit, Face, Shape.X);
            Fit.Scale=BodyScale;
            return;
        }
        Fit.Scale *= 1.13;
        Fit.Detail(Head, Face, {0, 0, -1.5}, {23, 23, 27}, EClay::Skin);
        Fit.Detail(Head, Face, {0, 11.3, -2.3}, {4.1, 4.5, 4.1}, EClay::Skin, {}, EForm::Oval, false);
        Fit.Detail(Head, Face, {0, 10.95, -6.5}, {6.8, 1.9, 1.75}, EClay::Mouth,
            FRotator(-6, 0, 0), EForm::Oval, false);
        for (double Side : {-1., 1.})
        {
            Fit.Detail(Head, Face, {Side * 11.1, .2, -2.7}, {5.9, 6.7, 9.1}, EClay::Skin);
            Fit.Detail(Head, Face, {Side * 4.75, 10.3, .45}, {2.7, 2.5, 3.9}, EClay::Ink, {}, EForm::Oval, false);
            Fit.Detail(Head, Face, {Side * 4.75 + .35, 11.49, 1.14}, {.78, .62, .83}, EClay::Cream, {}, EForm::Oval, false);
            Fit.Detail(Head, Face, {Side * 3.0, 10.48, -5.99}, {2.45, 1.35, 1.05}, EClay::Mouth,
                FRotator(Side * 27, 0, 0), EForm::Oval, false);
            Fit.Detail(Head, Face, {Side * 5, 9.65, 4.1}, {5.5, 2.65, 1.5}, EClay::Hair,
                FRotator(Side * 11, 0, 0), EForm::Oval, false);
        }

        Fit.Detail(Head, Face, {0, -3.2, 5.85}, {25, 23, 21.2}, EClay::Hair);
        if (bPonytail)
        {
            Fit.Detail(Head, Face, {-4, 2.7, 9.7}, {18.2, 16, 9.5}, EClay::HairLight, FRotator(-14, 0, 0));
            Fit.Detail(Head, Face, {0, -14.1, 7}, {8.9, 6, 8.9}, EClay::Jacket);
            Fit.Detail(Head, Face, {-1, -21.7, 3.6}, {11, 20.5, 13}, EClay::Hair, FRotator(0, 10, 25));
            Fit.Detail(Head, Face, {-4, -25.5, -4.5}, {10.5, 18.5, 11.6}, EClay::HairLight, FRotator(0, 15, 41));
        }
        else
        {
            Fit.Detail(Head, Face, {-3.9, 5.7, 9.7}, {17.6, 15.4, 13}, EClay::Hair, FRotator(19, -10, -9));
            Fit.Detail(Head, Face, {4.7, 6.5, 8.8}, {12.9, 12.6, 9.5}, EClay::HairLight, FRotator(12, 12, 4));
        }
        Fit.Scale=BodyScale;
    }

    void BuildTorso(FRunnerFit& Fit)
    {
        const FVector Shoulders = (Fit.Bone(Limbs[0].Shoulder) + Fit.Bone(Limbs[1].Shoulder)) * .5;
        const FVector Waist = Fit.Bone(Pelvis);
        const FVector Torso = FMath::Lerp(Waist, Shoulders, .59);
        const FVector Neck = Fit.Bone(Head) - FVector(0, 0, 5 * Fit.Scale);
        const double Width = FVector::Dist(Fit.Bone(Limbs[0].Shoulder), Fit.Bone(Limbs[1].Shoulder)) / Fit.Scale;
        const double Length = (Shoulders.Z - Waist.Z) / Fit.Scale;

        if (Fit.AdultFit())
        {
            const int32 Style = Fit.WardrobeStyle;
            Fit.Detail(Pelvis,Waist,{0,0,-2},{Width*.83,24,24},EClay::Trousers,{},EForm::Rounded);
            Fit.Detail(Chest,Neck,{0,0,0},{13,13,18},EClay::Skin);
            Fit.Detail(Chest,Torso,{0,0,1},{Width*1.04,26,Length*1.04},
                Style == 2 || Style == 4 ? EClay::Jacket : EClay::Ribbing,{},EForm::Rounded);
            Fit.Detail(Chest,Torso,{0,0,-Length*.43},{Width*.93,26.8,6},EClay::Ink,{},EForm::Bevel);
            Fit.Detail(Chest,Neck,{0,-1,-4.8},{21,19,10.4},EClay::Ribbing,{},EForm::Bevel);
            Fit.Detail(Chest,Torso,{0,13.1,1},{1.25,1.5,Length*.89},EClay::Ink,{},EForm::Bevel);
            Fit.Detail(Chest,Torso,{0,-13,9},{Width*.92,2.2,8.5},EClay::Jacket,{},EForm::Bevel);
            for(double Side:{-1.,1.})
            {
                const double PocketZ = Style == 3 || Style == 4 ? 1 : -7.2;
                const double PocketWidth = Width*(Style == 4 ? .35 : .3);
                Fit.Detail(Chest,Torso,{Side*Width*.23,12.4,8},{Width*.39,3,Style == 5 ? 13. : 7.},
                    EClay::Jacket,{},EForm::Bevel);
                Fit.Detail(Chest,Torso,{Side*Width*.25,12.6,PocketZ},{PocketWidth,3.4,10},
                    Style == 4 ? EClay::Jacket : EClay::Ribbing,{},EForm::Bevel);
                Fit.Detail(Chest,Torso,{Side*Width*.25,14.4,PocketZ+3.4},{PocketWidth,.9,1.15},
                    EClay::Ink,{},EForm::Bevel);
                if (Style == 2)
                    Fit.Detail(Chest,Torso,{Side*Width*.26,14.3,-10.9},{Width*.38,1.25,2.8},
                        EClay::Cream,{},EForm::Bevel);
            }
            Fit.Detail(Chest,Torso,{-Width*.23,14.1,8.2},{6.7,.6,1.4},EClay::Cream,{},EForm::Bevel);
            return;
        }
        Fit.Detail(Pelvis, Waist, {0, 0, -2}, {Width * .78, 23, 24}, EClay::Trousers, {}, EForm::Rounded);
        Fit.Detail(Chest, Torso, {0, 0, 0}, {Width * .96, 27, Length * .97}, EClay::Jacket, {}, EForm::Rounded);
        Fit.Detail(Chest, Torso, {0, 0, -Length * .41}, {Width * .79, 24.7, 7.7}, EClay::Ribbing, {}, EForm::Rounded);
        Fit.Detail(Chest, Neck, {0, 0, 1.3}, {11, 11, 14}, EClay::Skin);
        Fit.Detail(Chest, Neck, {0, -.2, -5.2}, {18.6, 16, 11.4}, EClay::Ribbing, {}, EForm::Rounded);
        for (double Side : {-1., 1.})
            Fit.Detail(Chest, Torso, {0, Side * 12.1, 3.3}, {Width * .93, 3.6, 7.2}, EClay::Cream,
                FRotator(Side * 21, 0, 0), EForm::Bevel, false);
    }

    void BuildArms(FRunnerFit& Fit, const FLimb& Limb, bool bView)
    {
        const FVector Shoulder = Fit.Bone(Limb.Shoulder);
        const FVector Elbow = Fit.Bone(Limb.Elbow);
        const FVector Wrist = Fit.Bone(Limb.Wrist);
        const FVector Knuckles = Fit.Bone(Limb.HandMiddle);
        if (Fit.AdultFit() || bView)
        {
            Fit.Span(Limb.Shoulder,Shoulder,Elbow,15.4,16.3,9,EClay::Jacket,EForm::Rounded);
            Fit.Span(Limb.Shoulder,FMath::Lerp(Shoulder,Elbow,.55),FMath::Lerp(Shoulder,Elbow,.73),
                15.9,16.8,1,EClay::Ribbing,EForm::Bevel);
            Fit.Span(Limb.Elbow,Elbow,FMath::Lerp(Elbow,Wrist,.78),12.8,13.3,8,EClay::Ribbing,EForm::Rounded);
            Fit.Span(Limb.Elbow,FMath::Lerp(Elbow,Wrist,.71),Wrist,10,10,1.8,EClay::Glove,EForm::Bevel);
        }
        else
        {
        Fit.Span(Limb.Shoulder, Shoulder, Elbow, 17.5, 18.3, 12.5, EClay::Jacket);
        Fit.Span(Limb.Elbow, Elbow, FMath::Lerp(Elbow, Wrist, .69), 13.4, 14.8, 10, EClay::Jacket);
        Fit.Span(Limb.Elbow, FMath::Lerp(Elbow, Wrist, .66), FMath::Lerp(Elbow, Wrist, .84),
            11.6, 12.2, 1.6, EClay::Ribbing, EForm::Rounded);
        Fit.Span(Limb.Elbow, FMath::Lerp(Elbow, Wrist, .82), Wrist, 9.2, 9.6, 5.5, EClay::Glove);
        }
        constexpr EClay Glove=EClay::Glove;
        if (bView)
        {
            // Overlapping cuff, edge binding and raised knuckle pads follow the existing bones.
            Fit.Span(Limb.Elbow,FMath::Lerp(Elbow,Wrist,.78),FMath::Lerp(Elbow,Wrist,.92),
                11.6,11.8,1.3,EClay::Trousers,EForm::Rounded);
            Fit.Span(Limb.Elbow,FMath::Lerp(Elbow,Wrist,.795),FMath::Lerp(Elbow,Wrist,.815),
                11.8,12,.36,EClay::Jacket,EForm::Bevel);
            Fit.Span(Limb.Wrist,Wrist,FMath::Lerp(Wrist,Knuckles,.42),9.2,7.8,4,Glove,EForm::Rounded);
        }
        Fit.Span(Limb.Wrist, Wrist, Knuckles, 9.5, 6.8, 6.1, Glove, EForm::Rounded);
        Fit.Span(Limb.Thumb, Fit.Bone(Limb.Thumb), Fit.Bone(Limb.ThumbTip), 3.6, 3.6, 2.6, Glove);

        // The knuckles stay attached to the existing grip as it closes around the prop.
        // The first-person mesh needs articulated fingers to read clearly near the camera.
        if (!bView)
        {
            Fit.Span(Limb.HandMiddle, Knuckles, Knuckles + (Knuckles - Wrist).GetSafeNormal() * 5 * Fit.Scale,
                7.4, 5.8, 3, Glove, EForm::Rounded);
            return;
        }

        for (const TCHAR* Finger : {TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky")})
        {
            const FName Start(*FString::Printf(TEXT("%s_01_%c"), Finger, Limb.Side));
            const FName Mid(*FString::Printf(TEXT("%s_02_%c"), Finger, Limb.Side));
            const FName End(*FString::Printf(TEXT("%s_03_%c"), Finger, Limb.Side));
            const FVector First = Fit.Bone(Start), Second = Fit.Bone(Mid), Third = Fit.Bone(End);
            const bool Small=Start.ToString().StartsWith(TEXT("pinky"));
            const double Width=Small ? 2.02 : 2.44;
            Fit.Span(Start,First,Second,Width,Width,1.75,Glove,EForm::Rounded);
            Fit.Piece(Start,First,FVector(Width*1.14,Width*1.14,Width*1.18)*Fit.Scale,
                EClay::Trousers,{},EForm::Oval,false);
            Fit.Span(Mid, Second, Third + (Third - Second).GetSafeNormal() * 1.7 * Fit.Scale,
                Width*.91, Width*.91, 1.65, Glove,EForm::Rounded);
        }
    }

    void BuildLeg(FRunnerFit& Fit, const FLimb& Limb)
    {
        const FVector Hip = Fit.Bone(Limb.Hip);
        const FVector Knee = Fit.Bone(Limb.Knee);
        const FVector Ankle = Fit.Bone(Limb.Ankle);
        if (Fit.AdultFit())
        {
            Fit.Span(Limb.Hip,Hip,Knee,18.3,19.5,13,EClay::Trousers,EForm::Rounded);
            Fit.Span(Limb.Knee,Knee,Ankle,14,15.4,10,EClay::Trousers,EForm::Rounded);
            Fit.Span(Limb.Knee,FMath::Lerp(Knee,Ankle,.74),Ankle,14.4,15.9,3.8,EClay::Ink,EForm::Bevel);
        }
        else
        {
        Fit.Span(Limb.Hip, Hip, Knee, 19.2, 21, 17, EClay::Trousers, EForm::Rounded);
        Fit.Span(Limb.Knee, Knee, FMath::Lerp(Knee, Ankle, .94), 15.8, 16.8, 14, EClay::Trousers, EForm::Rounded);
        }
        FVector Shoe = FMath::Lerp(Ankle, Fit.Bone(Limb.Ball), .63);
        Shoe.Z = Fit.Ground + 6.6 * Fit.Scale;
        Fit.Detail(Limb.Ankle, Shoe, {0, 0, 0}, {13.1, 25.5, 11.4}, Fit.AdultFit() ? EClay::Ink : EClay::Cream, {}, EForm::Rounded);
        Fit.Detail(Limb.Ankle, Shoe, {0, 0, -4.6}, {13.8, 26.4, 3.9}, EClay::Sole, {}, EForm::Rounded);
    }
}

bool FugaRunnerAppearance::Apply(USkeletalMeshComponent& Rig, bool bEast, bool bView, bool bPonytail, int32 Variant,
    TConstArrayView<int32> Outfit, TConstArrayView<int32> Face)
{
    if (!Rig.GetSkeletalMeshAsset()) return false;
    if (!bView && FugaPeople::IsHuman(Rig))
    {
        FugaPeople::Apply(Rig,Outfit,Face);
        return true;
    }
    FRunnerFit Fit(Rig, bEast, bView, FMath::Clamp(Variant, 0, 2), Outfit, Face);
    if (!Fit.IsReady()) return false;

    const auto Children = Rig.GetAttachChildren();
    for (USceneComponent* Child : Children)
        if (IsValid(Child) && Child->ComponentHasTag(AppearanceTag)) Child->DestroyComponent();

    if (!bView)
    {
        BuildTorso(Fit);
        if (!Outfit.IsValidIndex(1) || Outfit[1] != FugaWardrobe::FullHelmet) BuildHead(Fit, bPonytail);
    }
    for (const FLimb& Limb : Limbs)
    {
        BuildArms(Fit, Limb, bView);
        if (!bView) BuildLeg(Fit, Limb);
    }

    // Keep the original skeletal meshes for animation, attachment sockets and ragdoll physics.
    Rig.SetRenderInMainPass(false);
    Rig.SetRenderInDepthPass(false);
    Rig.SetCastShadow(false);
    Rig.VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    return true;
}

void FugaRunnerAppearance::UpdateOwnerVisibility(USkeletalMeshComponent& Rig)
{
    for (USceneComponent* Child : Rig.GetAttachChildren())
        if (auto* Part = Cast<UStaticMeshComponent>(Child); Part &&
            (Part->ComponentHasTag(AppearanceTag) || Part->ComponentHasTag(TEXT("FugaWardrobe"))))
            Part->SetOwnerNoSee(Rig.bOwnerNoSee);
}

int32 FugaRunnerAppearance::Atelier(UCameraComponent* Camera)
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
