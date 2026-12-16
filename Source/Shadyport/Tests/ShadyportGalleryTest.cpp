#include "ShadyportGallery.h"

#if !UE_BUILD_SHIPPING
#include "ShadyportMenu.h"
#include "ShadyportGame.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "ShadyportWardrobe.h"
#include "ShadyportLook.h"
#include "ShadyportRunnerAppearance.h"
#include "ShadyportPeople.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "StaticMeshResources.h"
#include "Misc/FileHelper.h"

#include "Engine/SkeletalMesh.h"
#include "ImageUtils.h"

// Native wardrobe regression and portrait sheet. Run -ShadyportWardrobe -WardrobeTest
// -GalleryShots=<folder> at 1280x720. Never writes the player's profile.
void AShadyportGallery::WardrobeTest()
{
    static int32 Phase=0;
    static double Next=3.;
    const double Now=GetWorld()->GetTimeSeconds();
    if (Now<Next || Phase<0) return;
    Next=Now+.6;
    auto Finish=[&](bool Ok)
    {
        UE_LOG(LogTemp,Display,TEXT("WARDROBE_TEST %s phase=%d"),Ok ? TEXT("PASS") : TEXT("FAIL"),Phase);
        Phase=-1;
        FPlatformMisc::RequestExit(false);
    };
    FString Folder;
    if (!FParse::Value(FCommandLine::Get(),TEXT("GalleryShots="),Folder) ||
        !bFitting || Display.Num()!=1 || !Customizable()) return Finish(false);
    auto* Skin=Display[0]->FindComponentByClass<USkeletalMeshComponent>();
    if (!Skin || !ShadyportPeople::IsHuman(*Skin)) return Finish(false);
    auto Shot=[&](const TCHAR* Name){ FScreenshotRequest::RequestScreenshot(Folder/Name,true,false); };
    if (FParse::Param(FCommandLine::Get(),TEXT("CaisTest")))
    {
        if (Phase==0)
        {
            OpenCollection(0);
            Dress(EKeys::BackSpace);
            DressCategory(0);
            Yaw=0;
        }
        else if (Phase==1) Shot(TEXT("front.png"));
        else if (Phase==2) Yaw=180;
        else if (Phase==3) Shot(TEXT("back.png"));
        else if (Phase<=39)
        {
            const int32 LookId=(Phase-4)/6;
            const int32 Pass=(Phase-4)%6;
            if (Pass==0)
            {
                DressChoice(0,LookId);
                DressChoice(1,LookId+1);
                DressChoice(2,LookId+1);
                DressChoice(3,(LookId+1)%6);
                DressChoice(4,LookId);
                DressChoice(ShadyportPeople::Shoes,LookId);
                DressCategory(1);
                Yaw=18;
            }
            else if (Pass==2) { DressCategory(3); Yaw=198; }
            else if (Pass==4) { DressCategory(0); Yaw=-23; }
            else
            {
                Shot(*FString::Printf(TEXT("look%d-%d.png"),LookId,Pass));
                int32 Parts=0;
                for (USceneComponent* Child:Skin->GetAttachChildren())
                {
                    if (!Child->ComponentHasTag(TEXT("ShadyportWardrobe"))) continue;
                    ++Parts;
                    if (auto* Cloth=Cast<USkeletalMeshComponent>(Child))
                    {
                        if (Cloth->LeaderPoseComponent.Get()!=Skin || !Cloth->GetSkeletalMeshAsset() ||
                            Cloth->GetSkeletalMeshAsset()->GetOutermost()->GetName()!=ShadyportWardrobe::Asset(0,LookId))
                            return Finish(false);
                    }
                    else if (auto* Part=Cast<UStaticMeshComponent>(Child))
                    {
                        if (!Part->GetStaticMesh() || Part->GetAttachSocketName().IsNone()) return Finish(false);
                        const auto Package=Part->GetStaticMesh()->GetOutermost()->GetName();
                        bool Found=false;
                        for (int32 Id=1;Id<=3;++Id) Found |= Package==ShadyportWardrobe::Asset(Id,Outfit[Id]);
                        if (!Found) return Finish(false);
                    }
                    else return Finish(false);
                }
                if (Parts!=(LookId==5 ? 3 : 4)) return Finish(false);
            }
        }
        else if (Phase==40) { Dress(EKeys::BackSpace); DressCategory(3); Yaw=180; }
        else if (Phase==41) Shot(TEXT("empty.png"));
        else if (Phase==42)
        {
            if (!ClothingArt || !Portraits || Outfit!=TArray<int32>({0,0,0,0,0})) return Finish(false);
            for (USceneComponent* Child:Skin->GetAttachChildren())
                if (Child->ComponentHasTag(TEXT("ShadyportWardrobe")) && !Cast<USkeletalMeshComponent>(Child))
                    return Finish(false);
            DressPreset(1);
            Play();
            Next=Now+.24;
        }
        else if (Phase==43)
        {
            if (!Skin->IsPlaying()) return Finish(false);
            Shot(TEXT("run.png"));
        }
        else return Finish(true);
        ++Phase;
        return;
    }
    if (Phase==0)
    {
        Shot(TEXT("original.png"));
        Next=Now+1.;
    }
    else if (Phase==1)
    {
        Dress(EKeys::BackSpace);
        ChooseFace(ShadyportPeople::Shape,0);
    }
    else if (Phase<=17)
    {
        const int32 Index=(Phase-2)/2;
        constexpr int32 W=324,H=360;
        static TArray<FColor> Atlas;
        static FDelegateHandle Handle;
        static int32 Completed=0;
        if (Phase==2)
        {
            Atlas.SetNumUninitialized(W*H*8);
            Handle=UGameViewportClient::OnScreenshotCaptured().AddLambda([](int32 Width,int32 Height,const TArray<FColor>& Pixels)
            {
                const int32 X=FMath::RoundToInt(Width*.685)-W/2,Y=FMath::RoundToInt(Height*.305)-H/2;
                if (X<0 || Y<0 || X+W>Width || Y+H>Height || Completed>=8) return;
                for (int32 Line=0;Line<H;++Line)
                    FMemory::Memcpy(Atlas.GetData()+(Line*8+Completed)*W,Pixels.GetData()+(Y+Line)*Width+X,W*sizeof(FColor));
                ++Completed;
            });
        }
        if (Phase%2==0)
        {
            FScreenshotRequest::RequestScreenshot(false);
            ++Phase;
            return;
        }
        if (Completed!=Index+1) return Finish(false);
        if (Index<7) ChooseFace(ShadyportPeople::Shape,Index+1);
        else
        {
            UGameViewportClient::OnScreenshotCaptured().Remove(Handle);
            TArray64<uint8> Data;
            FImageUtils::PNGCompressImageArray(W*8,H,Atlas,Data);
            if (!FFileHelper::SaveArrayToFile(Data,*(Folder/TEXT("RostosLadrao.png")))) return Finish(false);
            Atlas.Reset();
            for (int32 Field : {0,1,2,3,ShadyportPeople::Style})
                ChooseFace(Field,ShadyportPeople::Limit(ShadyportPeople::Avatar,Field)-1);
            FrameWardrobe();
        }
    }
    else if (Phase==18) Shot(TEXT("hair.png"));
    else if (Phase==19) { OpenCollection(0); DressPreset(0); DressChoice(ShadyportPeople::Shoes,3); }
    else if (Phase==20) Shot(TEXT("outfit.png"));
    else if (Phase==21) { DressCategory(1); DressChoice(1,2); }
    else if (Phase==22) Shot(TEXT("hat.png"));
    else if (Phase==23) { DressChoice(1,0); DressCategory(2); DressChoice(2,4); }
    else if (Phase==24) Shot(TEXT("extras.png"));
    else if (Phase==25) { DressCategory(3); DressChoice(3,3); }
    else if (Phase==26) Shot(TEXT("pack.png"));
    else
    {
        for (int32 SlotId=0;SlotId<=ShadyportPeople::Shoes;++SlotId)
        {
            const int32 Count=SlotId==ShadyportPeople::Shoes ? ShadyportLook::FaceChoiceCount : ShadyportWardrobe::Count(SlotId);
            for (int32 Id=0;Id<Count;++Id)
            {
                DressChoice(SlotId,Id);
                if (DressValue(SlotId)!=Id) return Finish(false);
            }
        }
        Dress(EKeys::Enter);
        return Finish(!bFitting && ShadyportLook::Read(ShadyportPeople::Avatar)==Outfit && ShadyportLook::ReadFace(ShadyportPeople::Avatar)==FaceDraft);
    }
    ++Phase;
}

// Packaged menu smoke test (-GalleryTest [-GalleryShots=<folder>]): menu art,
// map, base and Vestuário round trips.
void AShadyportGallery::Test()
{
    static int32 Step=0;
    static double Next=1.5;
    const double Now=GetWorld()->GetTimeSeconds();
    if (Now<Next || Step<0) return;
    Next=Now+.5;
    auto Key=[&](FKey K)
    {
        const FKeyEvent E(K,FModifierKeysState(),0,false,0,0);
        FSlateApplication::Get().ProcessKeyDownEvent(E);
        FSlateApplication::Get().ProcessKeyUpEvent(E);
    };
    auto Capture=[](const TCHAR* Filename)
    {
        FString Folder;
        if (FParse::Value(FCommandLine::Get(),TEXT("GalleryShots="),Folder))
            FScreenshotRequest::RequestScreenshot(Folder/Filename,true,false);
    };
    auto Finish=[&](bool Ok)
    {
        UE_LOG(LogTemp,Display,TEXT("GALLERY_TEST %s step=%d view=%d selected=%d status=%s"),
            Ok ? TEXT("PASS") : TEXT("FAIL"),Step,int(View),Selected,*Status);
        Step=-1;
        FPlatformMisc::RequestExit(false);
    };
    if (GetNetMode()!=NM_Standalone || GetWorld()->GetGameState<AShadyportGameState>() ||
        GetWorld()->GetAuthGameMode<AShadyportGameMode>() || TActorIterator<AShadyportCharacter>(GetWorld()) || GetPawn())
        return Finish(false);
    switch (Step)
    {
    case 0:
        if (View!=EGalleryView::Menu || Clips.IsEmpty() || !Items.IsValidIndex(0) || Items[0].Path!=ShadyportPeople::MainMesh)
            return Finish(false);
        UE_LOG(LogTemp,Display,TEXT("GALLERY_TEST menu art=%s clips=%d"),MenuArt ? TEXT("loaded") : TEXT("fallback"),Clips.Num());
        Capture(TEXT("menu.png"));
        break;
    case 1:
        MenuRow=ShadyportMenu::Map;
        Key(EKeys::Enter);
        if (!bMap || !MapTerrain || !MapFog) return Finish(false);
        break;
    case 2:
        Capture(TEXT("mapa.png"));
        Key(EKeys::Two);
        break;
    case 3:
        if (WorldMap.Focus!=ShadyportWorldMap::Home) return Finish(false);
        Key(EKeys::Enter);
        Next=Now+2; // Allow the entry animation to finish before travel.
        break;
    case 4:
        if (!GetWorld()->URL.HasOption(TEXT("WorldMap")) || bBase || !bMap) return Finish(false);
        break;
    case 5:
        if (bBase || !bMap) return Finish(false);
        Capture(TEXT("regresso.png"));
        Key(EKeys::Zero);
        Key(EKeys::Escape);
        if (bMap) return Finish(false);
        break;
    case 6:
        // The desktop cursor may already be hovering another item.
        MenuRow=ShadyportMenu::Map;
        for (int32 I=0;I<ShadyportMenu::Outfit;++I) Key(EKeys::Down);
        if (MenuRow!=ShadyportMenu::Outfit) return Finish(false);
        Key(EKeys::Enter);
        break;
    case 7:
    {
        if (View!=EGalleryView::Inspect || !bFitting || Display.Num()!=1) return Finish(false);
        auto* Skin=Display[0]->FindComponentByClass<USkeletalMeshComponent>();
        if (!Skin || !ShadyportPeople::IsHuman(*Skin) || Skin->GetBoneIndex(TEXT("head"))==INDEX_NONE) return Finish(false);
        Capture(TEXT("vestuario.png"));
        break;
    }
    case 8:
        Key(EKeys::Escape);
        break;
    case 9:
        if (bFitting || View!=EGalleryView::Menu || !Display.IsEmpty()) return Finish(false);
        return Finish(true);
    }
    ++Step;
}
#endif
