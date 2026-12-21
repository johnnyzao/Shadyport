#include "ShadyportGallery.h"
#include "ShadyportStreet.h"
#include "ShadyportFitting.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
// -StreetShots=<folder> walks every page and choice of the street wardrobe and saves pictures.
// -StreetThumbs=<folder> saves one close-up per choice, in the order of the thumbnail sheet.
void AShadyportGallery::StreetProbe()
{
    using namespace ShadyportStreet;
    static int32 Step=0;
    static double Next=0;
    static bool bDone=false;
    static TArray<TFunction<void()>> Acts;
    static int32 Failures=0;
    FString Folder;
    const bool bThumbs=FParse::Value(FCommandLine::Get(),TEXT("StreetThumbs="),Folder);
    const bool bOutfit=FParse::Value(FCommandLine::Get(),TEXT("StreetOutfitShots="),Folder);
    const bool bRaven=FParse::Value(FCommandLine::Get(),TEXT("RavenShots="),Folder);
    if (bDone || (!bRaven && !bOutfit && !bThumbs && !FParse::Value(FCommandLine::Get(),TEXT("StreetShots="),Folder))) return;
    const double Now=GetWorld()->GetTimeSeconds();
    if (Next==0) Next=Now+6;
    if (Now<Next || (!Step && !StreetRig)) return;
    Next=Now+(bThumbs ? .45 : .7);
    const auto Shot=[Folder](const FString& Name,bool bUI){ FScreenshotRequest::RequestScreenshot(Folder/(Name+TEXT(".png")),bUI,false); };
    const auto Expect=[](bool bOk,const TCHAR* What)
    {
        if (!bOk) { ++Failures; UE_LOG(LogTemp,Display,TEXT("STREET_PROBE missing %s"),What); }
    };
    if (Acts.IsEmpty())
    {
        if (!bOutfit) WearStreet(Street,0);
        if (bRaven)
        {
            const auto Verify=[this,Expect](bool Female)
            {
                auto* Mesh=StreetRig->GetSkeletalMeshAsset();
                Expect(Mesh && Mesh->GetName()==(Female ? TEXT("SK_Fit12") : TEXT("SK_Street_M")),TEXT("body"));
                int32 Grooms=0;
                for (USceneComponent* Child : StreetRig->GetAttachChildren())
                {
                    if (Child->ComponentHasTag(TEXT("RavenHair"))) ++Grooms;
                    if (Female)
                        if (auto* Part=Cast<USkeletalMeshComponent>(Child))
                            Expect(!Part->GetSkeletalMeshAsset(),TEXT("legacy part"));
                }
                Expect(Grooms==int32(Female && !Street[HideHair]),TEXT("groom count"));
            };
            Acts.Add([this]{ WearStreet(Hero(0),0); OpenStreetSection(0); });
            Acts.Add([this,Verify]{ Verify(false); StreetKey(EKeys::Right); });
            Acts.Add([Shot,Verify]{ Verify(true); Shot(TEXT("raven"),true); });
            Acts.Add([this]{ OpenStreetSection(2); });
            Acts.Add([Shot,Verify]{ Verify(true); Shot(TEXT("face"),true); });
            if (FParse::Param(FCommandLine::Get(),TEXT("RavenModules")))
            {
                const auto Inspect=[this,Expect,Verify](int32 Mask)
                {
                    Verify(true);
                    FLook Wanted=Hero(1), Received;
                    for (int32 I=0;I<5;++I) Wanted[HideHair+I]=(Mask>>I)&1;
                    Expect(Street==Wanted,TEXT("isolated fields"));
                    FString Fields;
                    for (int32 Value : Street) Fields+=FString::Printf(TEXT("%d."),Value);
                    UE_LOG(LogTemp,Display,TEXT("RAVEN_STATE mask=%d fields=%s"),Mask,*Fields);
                    Expect(Unpack(Pack(Street),Received) && Received==Wanted,TEXT("layer replication"));
                    auto* Mesh=StreetRig->GetSkeletalMeshAsset();
                    bool Found=false, FoundEye=false;
                    if (Mesh) for (int32 I=0;I<Mesh->GetMaterials().Num();++I)
                    {
                        auto* Original=Mesh->GetMaterials()[I].MaterialInterface.Get();
                        if (Original && Original->GetName()==TEXT("M_RR12_Eye_L"))
                        {
                            FoundEye=true;
                            Expect(GetNameSafe(StreetRig->GetMaterial(I))==(Wanted[HideScar] ? TEXT("M_RR12_Eye_R") : TEXT("M_RR12_Eye_L")),
                                TEXT("eye follows scar"));
                        }
                        if (!Original || Original->GetName()!=TEXT("M_RR12_Skin")) continue;
                        Found=true;
                        auto* Current=StreetRig->GetMaterial(I);
                        if (!(Mask&30)) Expect(Current==Original,TEXT("original skin"));
                        else
                        {
                            auto* Layer=Cast<UMaterialInstanceDynamic>(Current);
                            Expect(Layer && Layer->K2_GetScalarParameterValue(TEXT("HideHeart"))==Wanted[HideHeart] &&
                                Layer->K2_GetScalarParameterValue(TEXT("HideScar"))==Wanted[HideScar] &&
                                Layer->K2_GetScalarParameterValue(TEXT("HideMakeup"))==Wanted[HideMakeup] &&
                                (!(Mask&16) || Layer->K2_GetScalarParameterValue(TEXT("HideArm"))==1.f),TEXT("skin parameters"));
                        }
                    }
                    Expect(Found,TEXT("skin slot"));
                    Expect(FoundEye,TEXT("left eye slot"));
                };
                Acts.Add([Expect,Inspect]{
                    Inspect(0);
                    Expect(RavenLayersAvailable() && RavenArmAvailable(),TEXT("private facial layers"));
                    FLook Legacy;
                    auto Data=Pack(Hero(1));
                    Expect(Data.Num()==HideHair && Unpack(Data,Legacy) && Legacy==Hero(1),TEXT("legacy packet"));
                    Data.Add(1);
                    Expect(!Unpack(Data,Legacy),TEXT("truncated packet"));
                    Data.SetNumZeroed(Count);
                    Data[Sex]=0;
                    Data[HideScar]=255;
                    Expect(Unpack(Data,Legacy) && !Legacy[HideScar],TEXT("male layer isolation"));
                });
                for (int32 I : {0,1,4,2,3})
                {
                    Acts.Add([this]{ StreetKey(EKeys::Down); StreetKey(EKeys::Right); });
                    Acts.Add([this,Inspect,I,Shot]{
                        Inspect(1<<I);
                        Shot(FString::Printf(TEXT("off-%d"),I),true);
                    });
                    Acts.Add([this,Inspect]{ StreetKey(EKeys::Z); Inspect(0); });
                }
                for (int32 Mask=1;Mask<32;++Mask)
                    Acts.Add([this,Mask,Inspect,Shot,Expect]{
                        auto Variant=Hero(1);
                        for (int32 I=0;I<5;++I) Variant[HideHair+I]=(Mask>>I)&1;
                        WearStreet(Variant,0);
                        Inspect(Mask);
                        StreetKey(EKeys::Enter);
                        Expect(ShadyportStreet::Read()==Variant,TEXT("saved layers"));
                        OpenStreetSection(2);
                        Shot(FString::Printf(TEXT("variant-%02d"),Mask),true);
                    });
                Acts.Add([this,Inspect,Shot]{ Inspect(31); Shot(TEXT("bare"),true); });
                Acts.Add([this,Inspect]{ WearStreet(Hero(1),0); Inspect(0); StreetKey(EKeys::BackSpace); Inspect(31); });
                Acts.Add([this]{ WearStreet(Hero(0),0); WearStreet(Hero(1),0); });
            }
            if (FParse::Param(FCommandLine::Get(),TEXT("RavenClothes")))
            {
                Acts.Add([this,Expect]{
                    Expect(StreetFitting::RavenInstalled(),TEXT("private clothing"));
                    OpenStreetSection(8);
                    Expect(StreetSection==8,TEXT("clothing page"));
                });
                for (int32 Outfit=1;Outfit<=6;++Outfit)
                {
                    Acts.Add([this]{ StreetKey(EKeys::Right); });
                    Acts.Add([this,Shot,Expect,Outfit]{
                        const int32 Pieces=Outfit%6;
                        Expect(StreetPieces==Pieces,TEXT("Raven outfit selection"));
                        for (const int32 Bit : {StreetFitting::Jacket,StreetFitting::FaceSlot})
                        {
                            int32 Num=0;
                            for (USceneComponent* Child : StreetRig->GetAttachChildren())
                            {
                                if (!Child->ComponentHasTag(Bit==1 ? TEXT("StreetJacket") : TEXT("StreetMask"))) continue;
                                ++Num;
                                auto* Part=Cast<USkeletalMeshComponent>(Child);
                                const TCHAR* Expected=Bit==1 ? TEXT("SK_Jacket_Raven") :
                                    (Pieces&StreetFitting::Wave) ? TEXT("SK_Onda_Raven") : TEXT("SK_Mask_Raven");
                                Expect(Part && Part->IsVisible() && Part->LeaderPoseComponent.Get()==StreetRig.Get() &&
                                    GetNameSafe(Part->GetSkeletalMeshAsset())==Expected,TEXT("Raven fitted piece"));
                                if (Part)
                                {
                                    Expect(Part->GetNumMaterials()>0,TEXT("Raven clothing slots"));
                                    for (int32 I=0;I<Part->GetNumMaterials();++I)
                                        Expect(Part->GetMaterial(I)!=nullptr,TEXT("Raven clothing material"));
                                }
                            }
                            Expect(Num==int32((Pieces&Bit)!=0),TEXT("Raven outfit count"));
                        }
                        StreetKey(EKeys::Enter);
                        Expect(StreetFitting::Read()==Pieces,TEXT("Raven outfit saved"));
                        Shot(FString::Printf(TEXT("outfit-%d"),Pieces),true);
                    });
                    if (Outfit==5)
                    {
                        Acts.Add([this]{ Action(EKeys::SpaceBar); });
                        for (int32 Frame=0;Frame<4;++Frame)
                            Acts.Add([Shot,Frame]{ Shot(FString::Printf(TEXT("coat-motion-%d"),Frame),true); });
                        Acts.Add([this]{ Action(EKeys::SpaceBar); });
                    }
                }
                Acts.Add([this,Expect]{ StreetKey(EKeys::Z); Expect(StreetPieces==5,TEXT("undo outfit")); StreetKey(EKeys::BackSpace); });
                Acts.Add([this]{ WearStreet(Hero(0),0); WearStreet(Hero(1),0); OpenStreetSection(0); });
            }
            Acts.Add([this]{ StreetKey(EKeys::Z); });
            Acts.Add([this,Verify]{ Verify(false); WearStreet(Hero(1),0); });
            Acts.Add([this,Verify,Expect]{
                Verify(true);
                FLook Received;
                Expect(Unpack(Pack(Street),Received) && Received==Street,TEXT("replication"));
                StreetKey(EKeys::Enter);
                Expect(ShadyportStreet::Read()==Street,TEXT("saved profile"));
                Action(EKeys::SpaceBar);
            });
            Acts.Add([Shot,Verify]{ Verify(true); Shot(TEXT("motion"),true); });
            if (FParse::Param(FCommandLine::Get(),TEXT("RavenForms")))
            {
                Acts.Add([this]{ Action(EKeys::SpaceBar); WearStreet(Hero(0),0); WearStreet(Hero(1),0); OpenStreetSection(1); });
                for (int32 I=0;I<4;++I)
                {
                    Acts.Add([this,I,Expect]{
                        if (I) StreetKey(EKeys::Right);
                        Expect(StreetSection==1 && Street[Body]==I,TEXT("body selection"));
                        FLook Received;
                        Expect(Unpack(Pack(Street),Received) && Received==Street,TEXT("body packet"));
                        StreetKey(EKeys::Enter);
                        Expect(ShadyportStreet::Read()==Street,TEXT("body profile"));
                        if (I) Expect(StreetRig->GetMorphTarget(FName(*(FString(TEXT("Raven"))+RavenForms[I])))>.99f,TEXT("body morph"));
                    });
                    Acts.Add([Shot,I]{ Shot(RavenForms[I],true); });
                    Acts.Add([this]{ WearStreet(Street,StreetFitting::Jacket); });
                    Acts.Add([this,Shot,I,Expect]{
                        Shot(FString(RavenForms[I])+TEXT("_jacket"),true);
                        bool Found=false;
                        const FName Morph(*(FString(TEXT("Raven"))+RavenForms[I]));
                        for (USceneComponent* Child : StreetRig->GetAttachChildren())
                            if (auto* Part=Cast<USkeletalMeshComponent>(Child); Part && Part->ComponentHasTag(TEXT("StreetJacket")))
                                Found=FMath::IsNearlyEqual(Part->GetMorphTarget(Morph),StreetRig->GetMorphTarget(Morph));
                        Expect(Found,TEXT("matching jacket shape"));
                    });
                    Acts.Add([this]{ WearStreet(Street,0); });
                }
                Acts.Add([this,Expect]{
                    ChooseStreet(HideArm,1);
                    ChooseStreet(HideScar,1);
                    Expect(Street[Body]==3 && Street[HideScar] && Street[HideArm],TEXT("independent body and layers"));
                });
                Acts.Add([Shot]{ Shot(TEXT("Bulky_layers"),true); });
                Acts.Add([this,Expect]{ StreetKey(EKeys::Right); Expect(!Street[Body],TEXT("wrap to Slim")); StreetKey(EKeys::Z); Expect(Street[Body]==3,TEXT("undo body")); });
            }
        }
        else if (bOutfit)
        {
            const auto Verify=[this,Expect](int32 Pieces)
            {
                Expect(StreetPieces==Pieces,TEXT("outfit state"));
                for (int32 Bit : {StreetFitting::Jacket,StreetFitting::Mask})
                {
                    int32 Found=0;
                    for (USceneComponent* Child : StreetRig->GetAttachChildren())
                    {
                        if (!Child->ComponentHasTag(Bit==1 ? TEXT("StreetJacket") : TEXT("StreetMask"))) continue;
                        const auto* Part=Cast<USkeletalMeshComponent>(Child);
                        ++Found;
                        Expect(Part && Part->LeaderPoseComponent.Get()==StreetRig.Get() && Part->IsVisible(),TEXT("outfit leader"));
                        const FString Asset=FString(Bit==1 ? TEXT("SK_Jacket_") : (Pieces&StreetFitting::Wave) ? TEXT("SK_Wave_") : TEXT("SK_Mask_"))+TEXT("M");
                        Expect(Part && GetNameSafe(Part->GetSkeletalMeshAsset())==Asset,TEXT("outfit asset"));
                        if (Part && Bit==1)
                            Expect(Part->GetMorphTarget(TEXT("Fit_idle0"))>0.f,TEXT("idle correction"));
                    }
                    Expect(Found==((Pieces&(Bit==1 ? Bit : StreetFitting::FaceSlot)) ? 1 : 0),TEXT("outfit component count"));
                }
            };
            // Raven's own pieces are covered by -RavenClothes.
            {
                constexpr int32 S=0;
                Acts.Add([this]{ WearStreet(Hero(0),0); OpenStreetSection(8); });
                for (int32 Bits=1;Bits<=3;++Bits)
                {
                    Acts.Add([this]{ StreetKey(EKeys::Right); });
                    Acts.Add([Verify,Bits,Shot,S]{ Verify(Bits); Shot(FString::Printf(TEXT("outfit-%d-%d"),S,Bits),true); });
                }
                Acts.Add([this,Verify]{ StreetKey(EKeys::Z); Verify(2); StreetKey(EKeys::Right); });
                for (int32 B=1;B<Limit(Body,S);++B)
                {
                    Acts.Add([this,B]{ ChooseStreet(ShadyportStreet::Body,B); FrameStreet(); });
                    Acts.Add([Verify,Shot,S,B]{ Verify(3); Shot(FString::Printf(TEXT("body-%d-%d"),S,B),true); });
                }
                if (StreetFitting::HasWave())
                {
                    Acts.Add([this]{ ChooseStreet(ShadyportStreet::Body,0); StreetKey(EKeys::Right); });
                    Acts.Add([Verify,Shot,S]{ Verify(4); Shot(FString::Printf(TEXT("wave-%d"),S),true); });
                    Acts.Add([this]{ StreetKey(EKeys::Right); });
                    Acts.Add([Verify,Shot,S]{ Verify(5); Shot(FString::Printf(TEXT("wave-coat-%d"),S),true); });
                    Acts.Add([this,Verify]{ StreetKey(EKeys::Right); Verify(0); StreetKey(EKeys::Z); Verify(5); });
                }
                Acts.Add([this]{ ChooseStreet(ShadyportStreet::Body,0); FrameStreet(); Action(EKeys::SpaceBar); });
                Acts.Add([Shot,S]{ Shot(FString::Printf(TEXT("motion-%d"),S),true); });
            }
            Acts.Add([this,Verify]{ WearStreet(Street,0); Verify(0); });
        }
        else if (bThumbs)
        {
            static int32 Id=0;
            const auto Add=[this,Shot](FLook Look,int32 Page,int32 Area=INDEX_NONE)
            {
                Acts.Add([this,Look,Page,Area]{ WearStreet(Look); OpenStreetSection(Page); StreetArea=Area; FrameStreet(); });
                Acts.Add([Shot]{ Shot(FString::Printf(TEXT("%03d"),Id++),false); });
            };
            for (int32 I=0;I<Heroes;++I) Add(Hero(I),2);
            for (const int32 F : {Body,Face,Cut,Beard,Makeup,ShadyportStreet::Mark})
                {
                    for (int32 I=F==Body || F==Face ? 0 : 1;I<Limit(F,0);++I)
                    {
                        auto Look=Hero(0);
                        for (int32 A=0;A<InkAreas;++A) Look[InkFace+A]=0;
                        Look[ShadyportStreet::Mark]=Look[Makeup]=Look[Beard]=0;
                        Look[Skin]=2;
                        Look[Cut]=F==Cut ? 0 : 1;
                        Look[F]=I;
                        if (F==Makeup) { Look[Shadow]=4; Look[Lips]=3; }
                        Add(Look,F==Body ? 1 : F==Face ? 2 : F==Cut ? 3 : F==Beard ? 4 : F==Makeup ? 5 : 6);
                    }
                }
        }
        else
        {
            for (int32 I=0;I<Heroes;++I)
            {
                Acts.Add([this,I]{ WearStreet(Hero(I)); OpenStreetSection(0); });
                Acts.Add([Shot,I]{ Shot(FString::Printf(TEXT("hero%d"),I),true); });
                Acts.Add([this]{ OpenStreetSection(2); });
                Acts.Add([Shot,I]{ Shot(FString::Printf(TEXT("hero%d-face"),I),true); });
            }
            for (int32 P=1;P<8;++P)
            {
                Acts.Add([this,P]{ WearStreet(Hero(P%2 ? 2 : 1)); OpenStreetSection(P); });
                Acts.Add([Shot,P]{ Shot(FString::Printf(TEXT("page%d"),P),true); });
            }
            Acts.Add([this]{ WearStreet(Hero(0)); OpenStreetSection(7); StreetArea=3; FrameStreet(); });
            Acts.Add([Shot]{ Shot(TEXT("back"),true); });
            Acts.Add([this]{ OpenStreetSection(0); Action(EKeys::SpaceBar); });
            Acts.Add([Shot]{ Shot(TEXT("jog"),true); });
            // Every choice of every field has to resolve its mesh and material slots.
            Acts.Add([this,Expect]
            {
                for (int32 S=0;S<2;++S) for (int32 F=1;F<Count;++F) for (int32 I=0;I<Limit(F,S);++I)
                {
                    auto Look=Hero(S);
                    Look[F]=I;
                    ShadyportStreet::Apply(*StreetRig,Look);
                    if (S && !RavenAvailable())
                    {
                        Expect(GetNameSafe(StreetRig->GetSkeletalMeshAsset())==TEXT("SK_Street_M"),TEXT("stand-in body"));
                        continue;
                    }
                    if (S)
                    {
                        Expect(StreetRig->ComponentHasTag(TEXT("Fit12Body")),TEXT("fixed female body"));
                        Expect(!Look[HideHair]==StreetRig->GetAttachChildren().ContainsByPredicate([](const USceneComponent* Part)
                            { return Part && Part->ComponentHasTag(TEXT("RavenHair")); }),TEXT("fixed female hair"));
                    }
                    int32 Parts=0;
                    for (USceneComponent* Child : StreetRig->GetAttachChildren())
                        if (auto* Part=Cast<USkeletalMeshComponent>(Child)) Parts+=Part->GetSkeletalMeshAsset()!=nullptr;
                    const int32 Wanted=S ? 0 : int32(Look[Cut]>0)+int32(Look[Beard]>0);
                    if (Parts!=Wanted) Expect(false,*FString::Printf(TEXT("hair sex=%d field=%d choice=%d"),S,F,I));
                }
                ShadyportStreet::Apply(*StreetRig,Street);
                const auto Before=Street;
                ChooseStreet(Skin,(Street[Skin]+1)%Tones);
                Action(EKeys::Z);
                Expect(Street==Before,TEXT("undo"));
                Action(EKeys::Escape);
                Expect(!StreetRig && !bFitting && Display.IsEmpty() && View==EGalleryView::Menu,TEXT("leave"));
            });
            Acts.Add([]{});
            Acts.Add([this,Expect]{ OpenWardrobe(); Expect(bFitting && StreetRig,TEXT("second visit")); });
            Acts.Add([this,Expect]{ Action(EKeys::Escape); Expect(!bFitting,TEXT("leave again")); });
        }
    }
    if (Step<Acts.Num()) { const auto Act=Acts[Step++]; Act(); return; }
    bDone=true;
    UE_LOG(LogTemp,Display,TEXT("STREET_PROBE %s steps=%d failures=%d"),Failures ? TEXT("FAIL") : TEXT("PASS"),Step,Failures);
    FPlatformMisc::RequestExit(false);
}
#endif
