#include "ShadyportGallery.h"
#include "ShadyportStreet.h"
#include "ShadyportRavenPaint.h"
#include "ShadyportRavenScars.h"
#include "ShadyportFitting.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Animation/Skeleton.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "HAL/IConsoleManager.h"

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
    // Measure settled frames in the same Wardrobe camera, then repeat in reverse order.
    if (bRaven && FParse::Param(FCommandLine::Get(),TEXT("RavenCost")))
    {
        if (!StreetRig) return;
        static constexpr int32 Order[]={0,1,2,3,3,2,1,0};
        static constexpr int32 Block=300;
        static double Last=0;
        static TArray<double> Times;
        const double Current=FPlatformTime::Seconds();
        const int32 At=Step%Block, Mode=Order[Step/Block];
        if (!At)
        {
            auto Look=Hero(Mode ? 1 : 0);
            if (Mode>=2)
            {
                Look[Face]=5;
                Look[HideHeart]=Look[HideArm]=0;
                Look=RavenScars::Select(RavenPaint::Select(Look,2),3);
                Look[HideHair]=int32(Mode!=3);
            }
            WearStreet(Look,0);
            OpenStreetSection(0);
            Times.Reset();
        }
        if (At>=120 && At<280) Times.Add((Current-Last)*1000.);
        Last=Current;
        if (At==280)
        {
            auto* Mesh=StreetRig->GetSkeletalMeshAsset();
            auto* Data=Mesh ? Mesh->GetResourceForRendering() : nullptr;
            int32 HairCount=0;
            for (USceneComponent* Part : StreetRig->GetAttachChildren())
                if (Part && Part->ComponentHasTag(TEXT("RavenHair"))) ++HairCount;
            Times.Sort();
            const bool Valid=Mesh && Mesh->GetName()==(Mode ? RavenMeshName : TEXT("SK_Street_M")) &&
                HairCount==int32(Mode==3) && (Mode<2 || (StreetRig->GetMorphTarget(TEXT("RavenFace05"))>.99f &&
                RavenPaint::Installed() && RavenScars::Installed()));
            if (!Valid) ++Failures;
            UE_LOG(LogTemp,Display,TEXT("RAVEN_COST mode=%d valid=%d mesh=%s skeleton=%s bones=%d triangles=%d hair=%d samples=%d median=%.3f p95=%.3f"),
                Mode,Valid,*GetNameSafe(Mesh),*GetNameSafe(Mesh ? Mesh->GetSkeleton() : nullptr),
                Mesh ? Mesh->GetRefSkeleton().GetNum() : 0,Data && Data->LODRenderData.Num() ? Data->LODRenderData[0].GetTotalFaces() : 0,
                HairCount,Times.Num(),(Times[79]+Times[80])*.5,Times[151]);
            FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("look-%d.png"),Step/Block),true,false);
        }
        if (++Step==Block*UE_ARRAY_COUNT(Order))
        {
            bDone=true;
            UE_LOG(LogTemp,Display,TEXT("RAVEN_COST failures=%d"),Failures);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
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
        if (HushAvailable() && FParse::Param(FCommandLine::Get(),TEXT("HushProof")))
        {
            Acts.Add([this]{ WearStreet(Hero(Heroes),0); OpenStreetSection(0); });
            Acts.Add([this,Expect,Shot]{
                Expect(GetNameSafe(StreetRig->GetSkeletalMeshAsset())==TEXT("SK_Hush"),TEXT("Hush preset"));
                Expect(WardrobeSet!=nullptr && FString(HeroName(Heroes))==TEXT("Hush"),TEXT("Hush card"));
                Shot(TEXT("wardrobeHush"),true);
            });
            Acts.Add([this]{ StreetKey(EKeys::Right); });
            Acts.Add([this,Expect,Shot]{
                Expect(GetNameSafe(StreetRig->GetSkeletalMeshAsset())==(RavenAvailable() ? RavenMeshName : TEXT("SK_Hush")),TEXT("second character"));
                Shot(TEXT("second-character"),true);
            });
            Acts.Add([this,Expect]{
                StreetKey(EKeys::Z);
                Expect(GetNameSafe(StreetRig->GetSkeletalMeshAsset())==TEXT("SK_Hush"),TEXT("Hush undo"));
                StreetKey(EKeys::Down);
                Expect(StreetSection==(HushCutAvailable(0) ? 3 : 0),TEXT("Hush hair page"));
            });
            // Every cut: selection, one component, packet, saved profile, then bald again.
            Acts.Add([this,Expect]{
                Expect(Hero(Heroes)[Cut]==1,TEXT("Hush default cut"));
                auto Bald=Hero(Heroes);
                Bald[Cut]=0;
                WearStreet(Bald,0);
                OpenStreetSection(3);
            });
            for (int32 I=0;I<=int32(UE_ARRAY_COUNT(HushCuts));++I)
            {
                if (I) Acts.Add([this]{ StreetKey(EKeys::Right); });
                // The first capture of a cut waits for its groom and shaders.
                for (int32 Warm=0;Warm<(I==1 ? 12 : 2);++Warm) Acts.Add([]{});
                Acts.Add([this,I,Expect,Shot]{
                    Expect(Street[Cut]==I && IsHush(Street),TEXT("Hush cut"));
                    int32 Parts=0;
                    for (USceneComponent* Part : StreetRig->GetAttachChildren())
                        if (Part->ComponentHasTag(TEXT("RavenHair")))
                        {
                            ++Parts;
                            Expect(I && Part->ComponentHasTag(FName(HushCuts[FMath::Max(0,I-1)].Id)),TEXT("Hush cut asset"));
                        }
                    Expect(Parts==int32(I>0),TEXT("Hush cut count"));
                    FLook Decoded;
                    Expect(Unpack(Pack(Street),Decoded) && Decoded==Street,TEXT("Hush cut packet"));
                    StreetKey(EKeys::Enter);
                    Expect(ShadyportStreet::Read()==Street,TEXT("Hush saved cut"));
                    Shot(FString::Printf(TEXT("cut%02d-front"),I),true);
                });
                for (const int32 Turn : {90,180,270})
                {
                    Acts.Add([this,Turn]{ Yaw=FMath::UnwindDegrees(28.+Turn); });
                    Acts.Add([]{});
                    Acts.Add([Shot,I,Turn]{ Shot(FString::Printf(TEXT("cut%02d-%d"),I,Turn),false); });
                }
                Acts.Add([this]{ FrameStreet(); });
            }
            Acts.Add([this,Expect]{
                const auto Last=Street;
                if (RavenAvailable())
                {
                    ChooseStreet(Sex,1);
                    ChooseStreet(Sex,0);
                    Expect(Street==Last,TEXT("Hush cut after Raven"));
                }
                OpenStreetSection(3);
                StreetKey(EKeys::Right);
                int32 Parts=0;
                for (USceneComponent* Part : StreetRig->GetAttachChildren()) Parts+=Part->ComponentHasTag(TEXT("RavenHair"));
                Expect(!Street[Cut] && !Parts,TEXT("Hush bald again"));
                OpenStreetSection(0);
            });
            // Beards and scars: selection, one groom, packet and saved profile.
            for (const int32 Field : {int32(ShadyportStreet::Beard),int32(ShadyportStreet::Mark)})
            {
                if (Field==Beard ? !HushFaceAvailable() : !HushScarsAvailable()) continue;
                const int32 Page=Field==Beard ? 4 : 6,Last=Field==Beard ? UE_ARRAY_COUNT(HushBeards) : UE_ARRAY_COUNT(HushScars);
                Acts.Add([this,Page]{ WearStreet(Hero(Heroes),0); OpenStreetSection(Page); });
                for (int32 I=1;I<=Last;++I)
                {
                    Acts.Add([this]{ StreetKey(EKeys::Right); });
                    for (int32 Warm=0;Warm<(I==1 ? 12 : 3);++Warm) Acts.Add([]{});
                    Acts.Add([this,I,Field,Page,Expect,Shot]{
                        Expect(StreetSection==Page && Street[Field]==I && IsHush(Street),TEXT("Hush face option"));
                        int32 Parts=0;
                        for (USceneComponent* Part : StreetRig->GetAttachChildren())
                            if (Part->ComponentHasTag(TEXT("HushBeard")))
                            {
                                ++Parts;
                                Expect(Field==Beard && Part->ComponentHasTag(FName(FString(TEXT("HushBeard"))+HushBeards[FMath::Min(I,int32(UE_ARRAY_COUNT(HushBeards)))-1].Id)),TEXT("Hush beard asset"));
                            }
                        Expect(Parts==int32(Field==Beard),TEXT("Hush beard count"));
                        FLook Decoded;
                        Expect(Unpack(Pack(Street),Decoded) && Decoded==Street,TEXT("Hush face packet"));
                        StreetKey(EKeys::Enter);
                        Expect(ShadyportStreet::Read()==Street,TEXT("Hush saved face"));
                        Shot(FString::Printf(TEXT("%s%02d"),Field==Beard ? TEXT("beard") : TEXT("scar"),I),true);
                    });
                }
                Acts.Add([this,Expect,Field]{ StreetKey(EKeys::Right); Expect(!Street[Field],TEXT("Hush face back to none")); });
            }
            // Skin tones and hair colours: selection, packet and saved profile, with a beard on.
            for (const int32 Field : {int32(ShadyportStreet::Skin),int32(ShadyportStreet::Hair)})
            {
                if (!HushColoursAvailable()) break;
                Acts.Add([this,Field]{
                    auto Bearded=Hero(Heroes);
                    Bearded[ShadyportStreet::Beard]=2;
                    WearStreet(Bearded,0);
                    OpenStreetSection(Field==ShadyportStreet::Skin ? 2 : 4);
                });
                for (int32 I=0;I<(Field==ShadyportStreet::Skin ? HushSkinTones : HushHairColours);++I)
                {
                    Acts.Add([this,Field,I]{ ChooseStreet(Field,I); });
                    for (int32 Warm=0;Warm<3;++Warm) Acts.Add([]{});
                    Acts.Add([this,Field,I,Expect,Shot]{
                        Expect(Street[Field]==I && IsHush(Street),TEXT("Hush colour"));
                        FLook Decoded;
                        Expect(Unpack(Pack(Street),Decoded) && Decoded==Street,TEXT("Hush colour packet"));
                        StreetKey(EKeys::Enter);
                        Expect(ShadyportStreet::Read()==Street,TEXT("Hush saved colour"));
                        Shot(FString::Printf(TEXT("%s%02d"),Field==ShadyportStreet::Skin ? TEXT("skin") : TEXT("hair"),I),true);
                    });
                }
            }
            Acts.Add([this,Expect]{
                OpenStreetSection(0);
                StreetKey(EKeys::Left);
                StreetKey(EKeys::Left);
                Expect(GetNameSafe(StreetRig->GetSkeletalMeshAsset())==TEXT("SK_Hush"),TEXT("Hush wrap"));
            });
        }
        else if (bRaven && FParse::Param(FCommandLine::Get(),TEXT("RavenCuts")))
        {
            Acts.Add([this]{ WearStreet(Hero(1),0); OpenStreetSection(3); });
            for (int32 I=INDEX_NONE;I<int32(UE_ARRAY_COUNT(RavenCuts));++I)
            {
                if (I!=INDEX_NONE) Acts.Add([this]{ StreetKey(EKeys::Right); });
                Acts.Add([this,I,Expect,Shot]{
                    const bool Hidden=I==INDEX_NONE;
                    Expect(Street[HideHair]==int32(Hidden) && (Hidden || Street[Cut]==I),TEXT("cut selection"));
                    int32 Parts=0;
                    for (USceneComponent* Part : StreetRig->GetAttachChildren())
                        if (Part->ComponentHasTag(TEXT("RavenHair")))
                        {
                            ++Parts;
                            Expect(!Hidden && Part->ComponentHasTag(FName(RavenCuts[I].Id)),TEXT("cut asset"));
                        }
                    Expect(Parts==int32(!Hidden),TEXT("cut component count"));
                    FLook Decoded;
                    Expect(Unpack(Pack(Street),Decoded) && Decoded==Street,TEXT("cut packet"));
                    StreetKey(EKeys::Enter);
                    Expect(ShadyportStreet::Read()==Street,TEXT("saved cut"));
                    Shot(FString::Printf(TEXT("cut-%d"),I+1),true);
                });
            }
            Acts.Add([this,Expect]{
                const auto Last=Street;
                StreetKey(EKeys::Right);
                Expect(Street[HideHair]!=0,TEXT("cut wrap"));
                StreetKey(EKeys::Z);
                Expect(Street==Last,TEXT("cut undo"));
            });
        }
        else if (bRaven && FParse::Param(FCommandLine::Get(),TEXT("RavenHairBench")))
        {
            for (int32 Mode : {0,1,2,2,1,0})
            {
                Acts.Add([this,Mode,Expect]{
                    auto Look=Hero(1);
                    Look[HideHair]=1;
                    WearStreet(Look,0);
                    auto* Cards=IConsoleManager::Get().FindConsoleVariable(TEXT("Shadyport.RavenCards"));
                    Expect(Cards!=nullptr,TEXT("hair switch"));
                    if (Cards) Cards->Set(int32(Mode==2),ECVF_SetByCode);
                    Look[HideHair]=int32(Mode==0);
                    WearStreet(Look,0);
                    OpenStreetSection(2);
                    UE_LOG(LogTemp,Display,TEXT("HAIR_SAMPLE %d"),Mode);
                });
                for (int32 I=0;I<8;++I) Acts.Add([]{});
                Acts.Add([Shot,Mode]{ Shot(FString::Printf(TEXT("hair-%d"),Mode),true); });
            }
        }
        else if (bRaven)
        {
            const auto Verify=[this,Expect](bool Female)
            {
                auto* Mesh=StreetRig->GetSkeletalMeshAsset();
                const TCHAR* Expected=RavenMeshName;
                Expect(Mesh && Mesh->GetName()==(Female ? Expected : TEXT("SK_Street_M")),TEXT("body"));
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
            if (FParse::Param(FCommandLine::Get(),TEXT("RavenPortraits")))
            {
                for (int32 I=1;I<RavenFaceCount;++I)
                {
                    Acts.Add([this,I]{
                        auto Look=Hero(1);
                        Look[Face]=I;
                        Look[HideHair]=Look[HideMakeup]=0;
                        WearStreet(Look,0);
                        OpenStreetSection(2);
                    });
                    if (I==1)
                    {
                        // Allow the groom and the portrait textures to settle on a cold editor cache.
                        for (int32 Warm=0;Warm<5;++Warm) Acts.Add([]{});
                    }
                    Acts.Add([this,I,Expect,Shot]{
                        UE_LOG(LogTemp,Display,TEXT("RAVEN_PORTRAIT face=%d mesh=%s"),I,*GetNameSafe(StreetRig->GetSkeletalMeshAsset()));
                        int32 Eyes=0;
                        bool BrowsReady=false,Surface=false;
                        for (auto* Mat : StreetRig->GetMaterials())
                        {
                            Eyes+=GetNameSafe(Mat)==TEXT("M_R3_Eye");
                            BrowsReady|=GetNameSafe(Mat)==TEXT("M_R3_Brows");
                            if (auto* Layer=Cast<UMaterialInstanceDynamic>(Mat))
                                Surface|=Layer->Parent->GetName()==TEXT("M_R4_Layers") &&
                                    Layer->K2_GetScalarParameterValue(TEXT("RavenGraphite"))==1.f &&
                                    Layer->K2_GetVectorParameterValue(TEXT("RavenSkinGain")).Equals(RavenSkinGain(I,0),.0001f);
                        }
                        Expect(StreetRig->bForceRefpose && FMath::IsNearlyZero(Yaw),TEXT("frontal bind pose"));
                        Expect(Eyes==2 && BrowsReady && Surface,TEXT("portrait materials"));
                        Shot(FString::Printf(TEXT("portrait%d"),I),true);
                    });
                    Acts.Add([this]{ Yaw+=45.; });
                    Acts.Add([Shot,I]{ Shot(FString::Printf(TEXT("angle%d"),I),true); });
                }
                Acts.Add([this]{ WearStreet(Hero(0),0); WearStreet(Hero(1),0); OpenStreetSection(2); });
            }
            if (FParse::Param(FCommandLine::Get(),TEXT("RavenFaces")))
            {
                Acts.Add([Expect]{ Expect(RavenFacesAvailable(),TEXT("face assets")); });
                for (int32 I=1;I<RavenFaceCount;++I)
                {
                    Acts.Add([this,I,Expect]{
                        StreetKey(EKeys::Right);
                        Expect(Street[Face]==I,TEXT("face selection"));
                        for (int32 Tone=0;Tone<=Tones;++Tone)
                        {
                            ChooseStreet(Skin,Tone);
                            FLook Received;
                            Expect(Unpack(Pack(Street),Received) && Received==Street,TEXT("face packet"));
                            Expect(StreetRig->GetMorphTarget(FName(*FString::Printf(TEXT("RavenFace%02d"),I)))>.99f,TEXT("face morph"));
                            bool Found=false;
                            for (int32 Slot=0;Slot<StreetRig->GetNumMaterials();++Slot)
                                if (auto* Mat=Cast<UMaterialInstanceDynamic>(StreetRig->GetMaterial(Slot)))
                                {
                                    Found |= Mat->K2_GetVectorParameterValue(TEXT("RavenSkinGain")).Equals(RavenSkinGain(I,Tone),.0001f);
                                }
                            Expect(Found,TEXT("skin gain"));
                        }
                        StreetKey(EKeys::Enter);
                        Expect(ShadyportStreet::Read()==Street,TEXT("face reload"));
                    });
                    Acts.Add([Shot,I]{ Shot(FString::Printf(TEXT("tone%d"),I),true); });
                    Acts.Add([this]{ ChooseStreet(Skin,0); });
                    Acts.Add([Shot,I]{ Shot(FString::Printf(TEXT("face%d"),I),true); });
                }
                Acts.Add([this,Expect]{
                    ChooseStreet(Face,6);
                    Expect(StreetRig->GetMorphTarget(TEXT("RavenFace06"))>.99f,TEXT("face morph"));
                    StreetKey(EKeys::Z);
                    Expect(Street[Body]==0 && Street[Face]==7,TEXT("face undo"));
                    StreetKey(EKeys::Right);
                    Expect(Street==Hero(1),TEXT("face reset"));
                    StreetKey(EKeys::Enter);
                });
                // Restore the base switch expected by the shared undo check.
                Acts.Add([this]{ WearStreet(Hero(0),0); WearStreet(Hero(1),0); });
            }
            if (FParse::Param(FCommandLine::Get(),TEXT("RavenPaint")))
            {
                Acts.Add([this,Expect]{
                    Expect(RavenPaint::Installed(),TEXT("paint installation"));
                    OpenStreetSection(5);
                });
                for (int32 I=1;I<RavenPaint::StyleCount;++I)
                {
                    Acts.Add([this,I,Expect]{
                        StreetKey(EKeys::Right);
                        Expect(Street[Makeup]==I && Street[HideMakeup],TEXT("paint selection"));
                        FLook Received;
                        Expect(Unpack(Pack(Street),Received) && Received==Street,TEXT("paint replication"));
                        StreetKey(EKeys::Enter);
                        Expect(ShadyportStreet::Read()==Street,TEXT("paint saved"));
                    });
                    Acts.Add([this,Shot,I,Expect]{
                        bool Found=false;
                        for (auto* Mat : StreetRig->GetMaterials())
                            if (auto* Layer=Cast<UMaterialInstanceDynamic>(Mat))
                                if (auto* Mask=Layer->K2_GetTextureParameterValue(TEXT("PaintMask")))
                                    Found|=Mask->GetPathName().StartsWith(RavenPaint::MaskPath(I)+TEXT("."));
                        Expect(Found,TEXT("paint texture"));
                        Shot(RavenPaint::Styles[I].Name,true);
                    });
                }
                Acts.Add([this,Expect]{
                    const auto Before=Street;
                    ChooseStreet(Shadow,3);
                    ChooseStreet(Lips,2);
                    Expect(Street[Shadow]==3 && Street[Lips]==2,TEXT("paint colours"));
                    bool Tinted=false;
                    for (auto* Mat : StreetRig->GetMaterials())
                        if (auto* Layer=Cast<UMaterialInstanceDynamic>(Mat))
                            Tinted|=Layer->K2_GetVectorParameterValue(TEXT("ShadowTint")).Equals(RavenPaint::Tint(Shadow,3,29),.001f) &&
                                Layer->K2_GetVectorParameterValue(TEXT("LipTint")).Equals(RavenPaint::Tint(Lips,2,12),.001f);
                    Expect(Tinted,TEXT("paint material colours"));
                    StreetKey(EKeys::Enter);
                    Expect(ShadyportStreet::Read()==Street,TEXT("paint colour reload"));
                    StreetKey(EKeys::Z);
                    StreetKey(EKeys::Z);
                    Expect(Street==Before,TEXT("paint undo"));
                });
                Acts.Add([this]{
                    auto Combined=Street;
                    Combined[HideHeart]=Combined[HideScar]=Combined[HideArm]=0;
                    if (RavenFacesAvailable()) Combined[Face]=Combined[Skin]=2;
                    WearStreet(Combined,0);
                });
                Acts.Add([this,Shot,Expect]{
                    bool Combined=false;
                    for (auto* Mat : StreetRig->GetMaterials())
                        if (auto* Layer=Cast<UMaterialInstanceDynamic>(Mat))
                            Combined|=Layer->K2_GetTextureParameterValue(TEXT("PaintMask")) &&
                                Layer->K2_GetScalarParameterValue(TEXT("HideArm"))==0.f &&
                                Layer->K2_GetScalarParameterValue(TEXT("HideScar"))==(RavenScars::Installed() ? 1.f : 0.f) &&
                                Layer->K2_GetScalarParameterValue(TEXT("HideHeart"))==0.f &&
                                Layer->K2_GetVectorParameterValue(TEXT("RavenSkinGain")).Equals(RavenSkinGain(Street[Face],Street[Skin]),.001f);
                    Expect(Combined,TEXT("paint with skin and marks"));
                    Shot(TEXT("combined-paint"),true);
                });
                Acts.Add([this,Expect]{
                    StreetKey(EKeys::Z);
                    StreetKey(EKeys::Right);
                    Expect(!Street[Makeup] && !Street[HideMakeup],TEXT("original makeup"));
                    StreetKey(EKeys::Right);
                    Expect(Street==Hero(1),TEXT("clean face"));
                    WearStreet(Hero(0),0);
                    WearStreet(Hero(1),0);
                    OpenStreetSection(2);
                });
            }
            if (FParse::Param(FCommandLine::Get(),TEXT("RavenScars")))
            {
                Acts.Add([this,Expect]{
                    Expect(RavenScars::Installed(),TEXT("scar installation"));
                    OpenStreetSection(6);
                    Expect(Street==Hero(1) && RavenScars::Selected(Street)==0,TEXT("clean scar default"));
                    StreetKey(EKeys::Left);
                    Expect(RavenScars::Selected(Street)==10,TEXT("scar reverse wrap"));
                    StreetKey(EKeys::Z);
                    Expect(Street==Hero(1),TEXT("scar undo"));
                });
                for (int32 I=1;I<=RavenScars::Choices;++I)
                {
                    Acts.Add([this]{ StreetKey(EKeys::Right); });
                    Acts.Add([this,Expect,Shot,Index=I%RavenScars::Choices]{
                        Expect(Street==RavenScars::Select(Hero(1),Index),TEXT("scar isolation"));
                        FLook Received;
                        Expect(Unpack(Pack(Street),Received) && Received==Street,TEXT("scar replication"));
                        StreetKey(EKeys::Enter);
                        Expect(ShadyportStreet::Read()==Street,TEXT("scar persistence"));
                        auto* Mesh=StreetRig->GetSkeletalMeshAsset();
                        bool Eye=false, Skin=false;
                        if (Mesh) for (int32 Slot=0;Slot<Mesh->GetMaterials().Num();++Slot)
                        {
                            const FString Name=GetNameSafe(Mesh->GetMaterials()[Slot].MaterialInterface.Get());
                            auto* Current=StreetRig->GetMaterial(Slot);
                            if (Name==TEXT("M_RR12_Eye_L"))
                                Eye=GetNameSafe(Current)==(Index==3 ? TEXT("M_RR12_Eye_L") : TEXT("M_RR12_Eye_R"));
                            if (Name!=TEXT("M_RR12_Skin")) continue;
                            auto* Layer=Cast<UMaterialInstanceDynamic>(Current);
                            if (!Layer || Layer->K2_GetScalarParameterValue(TEXT("HideScar"))!=1.f) continue;
                            if (!Index) Skin=Layer->Parent->GetName()!=TEXT("M_RavenScars");
                            else if (auto* Map=Layer->K2_GetTextureParameterValue(TEXT("RavenScarMap")))
                                Skin=Map->GetPathName().StartsWith(RavenScars::MaskPath(Index)+TEXT(".")) &&
                                    Layer->K2_GetScalarParameterValue(TEXT("RavenScarActive"))==1.f &&
                                    Layer->K2_GetScalarParameterValue(TEXT("RavenPaintActive"))==0.f;
                        }
                        Expect(Eye && Skin,TEXT("scar mask and eye"));
                        Shot(FString::Printf(TEXT("scar-%02d"),Index),true);
                    });
                }
                Acts.Add([this,Expect]{
                    auto Mixed=RavenScars::Select(Hero(1),5);
                    Mixed[HideHeart]=0;
                    if (RavenPaint::Installed()) Mixed=RavenPaint::Select(Mixed,4);
                    if (RavenFacesAvailable()) Mixed[Face]=Mixed[Skin]=2;
                    WearStreet(Mixed,0);
                    Expect(Street==Mixed,TEXT("combined scar"));
                });
                Acts.Add([Shot]{ Shot(TEXT("scar-combined"),true); });
                Acts.Add([this]{ WearStreet(Hero(1),0); OpenStreetSection(2); });
            }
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
                        if (!(Mask&30) && !RavenScars::Installed()) Expect(Current==Original,TEXT("original skin"));
                        else
                        {
                            auto* Layer=Cast<UMaterialInstanceDynamic>(Current);
                            Expect(Layer && Layer->K2_GetScalarParameterValue(TEXT("HideHeart"))==Wanted[HideHeart] &&
                                Layer->K2_GetScalarParameterValue(TEXT("HideScar"))==(RavenScars::Installed() ? 1.f : float(Wanted[HideScar])) &&
                                Layer->K2_GetScalarParameterValue(TEXT("HideMakeup"))==Wanted[HideMakeup] &&
                                (!(Mask&16) || Layer->K2_GetScalarParameterValue(TEXT("HideArm"))==1.f),TEXT("skin parameters"));
                        }
                    }
                    Expect(Found,TEXT("skin slot"));
                    Expect(FoundEye,TEXT("left eye slot"));
                };
                Acts.Add([this,Expect,Inspect]{
                    Inspect(31);
                    auto Decorated=Hero(1);
                    for (int32 I=HideHair;I<=HideArm;++I) Decorated[I]=0;
                    WearStreet(Decorated,0);
                    Inspect(0);
                    Expect(RavenLayersAvailable() && RavenArmAvailable(),TEXT("private facial layers"));
                    FLook Legacy;
                    auto Data=Pack(Decorated);
                    Expect(Data.Num()==HideHair && Unpack(Data,Legacy) && Legacy==Decorated,TEXT("legacy packet"));
                    Data.Add(1);
                    Expect(!Unpack(Data,Legacy),TEXT("truncated packet"));
                    Data.SetNumZeroed(Count);
                    Data[Sex]=0;
                    Data[HideScar]=255;
                    Expect(Unpack(Data,Legacy) && !Legacy[HideScar],TEXT("male layer isolation"));
                });
                for (int32 I : {0,1,4,2,3})
                {
                    Acts.Add([this,I]{
                        StreetKey(I==4 ? EKeys::Down : EKeys::Tab);
                        if (I==0) StreetKey(EKeys::Left);
                        else if (I==2 && RavenScars::Installed()) WearStreet(RavenScars::Select(Street,0));
                        else StreetKey(EKeys::Right);
                    });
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
                Acts.Add([this,Inspect]{ auto Changed=Hero(1); Changed[HideHair]=0; WearStreet(Changed,0); Inspect(30); StreetKey(EKeys::BackSpace); Inspect(31); });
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
                Acts.Add([this,Expect]{
                    WearStreet(Hero(1),0);
                    OpenStreetSection(1);
                    Expect(StreetSection==0 && Limit(Body,1)==1,TEXT("Raven has no body page"));
                    for (int32 I=0;I<4;++I)
                    {
                        auto Legacy=Hero(1);
                        Legacy[Body]=I;
                        auto Data=Pack(Legacy);
                        Expect(Data[Body]==0,TEXT("Raven outgoing packet"));
                        Data[Body]=uint8(I);
                        FLook Received;
                        Expect(Unpack(Data,Received) && Received==Hero(1),TEXT("legacy Raven packet"));
                        Check(Legacy);
                        Expect(Legacy==Hero(1),TEXT("Raven fallback"));
                    }
                    StreetKey(EKeys::Enter);
                    Expect(ShadyportStreet::Read()==Street,TEXT("Raven profile"));
                });
                Acts.Add([Shot]{ Shot(TEXT("RavenBodyCheck"),true); });
                Acts.Add([this,Expect]{
                    WearStreet(Hero(0),0);
                    OpenStreetSection(1);
                    Expect(StreetSection==1 && Limit(Body,0)>1,TEXT("male body page"));
                });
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
