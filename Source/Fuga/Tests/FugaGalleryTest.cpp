#include "FugaGallery.h"
#include "FugaFacetas.h"

#if !UE_BUILD_SHIPPING
#include "FugaMenu.h"
#include "FugaCar.h"
#include "FugaGame.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "NiagaraComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "FugaWardrobe.h"
#include "FugaLook.h"
#include "FugaRunnerAppearance.h"
#include "FugaPeople.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "StaticMeshResources.h"
#include "Misc/FileHelper.h"

#include "Engine/SkeletalMesh.h"
#include "ImageUtils.h"

// Native wardrobe regression and portrait sheet. Run -FugaWardrobe -WardrobeTest
// -GalleryShots=<folder> at 1280x720. Never writes the player's profile.
void AFugaGallery::WardrobeTest()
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
    if (!Skin || !FugaPeople::IsHuman(*Skin)) return Finish(false);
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
                DressChoice(FugaPeople::Shoes,LookId);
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
                    if (!Child->ComponentHasTag(TEXT("FugaWardrobe"))) continue;
                    ++Parts;
                    if (auto* Cloth=Cast<USkeletalMeshComponent>(Child))
                    {
                        if (Cloth->LeaderPoseComponent.Get()!=Skin || !Cloth->GetSkeletalMeshAsset() ||
                            Cloth->GetSkeletalMeshAsset()->GetOutermost()->GetName()!=FugaWardrobe::Asset(0,LookId))
                            return Finish(false);
                    }
                    else if (auto* Part=Cast<UStaticMeshComponent>(Child))
                    {
                        if (!Part->GetStaticMesh() || Part->GetAttachSocketName().IsNone()) return Finish(false);
                        const auto Package=Part->GetStaticMesh()->GetOutermost()->GetName();
                        bool Found=false;
                        for (int32 Id=1;Id<=3;++Id) Found |= Package==FugaWardrobe::Asset(Id,Outfit[Id]);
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
                if (Child->ComponentHasTag(TEXT("FugaWardrobe")) && !Cast<USkeletalMeshComponent>(Child))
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
        ChooseFace(FugaPeople::Shape,0);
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
        if (Index<7) ChooseFace(FugaPeople::Shape,Index+1);
        else
        {
            UGameViewportClient::OnScreenshotCaptured().Remove(Handle);
            TArray64<uint8> Data;
            FImageUtils::PNGCompressImageArray(W*8,H,Atlas,Data);
            if (!FFileHelper::SaveArrayToFile(Data,*(Folder/TEXT("RostosLadrao.png")))) return Finish(false);
            Atlas.Reset();
            for (int32 Field : {0,1,2,3,FugaPeople::Style})
                ChooseFace(Field,FugaPeople::Limit(FugaPeople::Avatar,Field)-1);
            FrameWardrobe();
        }
    }
    else if (Phase==18) Shot(TEXT("hair.png"));
    else if (Phase==19) { OpenCollection(0); DressPreset(0); DressChoice(FugaPeople::Shoes,3); }
    else if (Phase==20) Shot(TEXT("outfit.png"));
    else if (Phase==21) { DressCategory(1); DressChoice(1,2); }
    else if (Phase==22) Shot(TEXT("hat.png"));
    else if (Phase==23) { DressChoice(1,0); DressCategory(2); DressChoice(2,4); }
    else if (Phase==24) Shot(TEXT("extras.png"));
    else if (Phase==25) { DressCategory(3); DressChoice(3,3); }
    else if (Phase==26) Shot(TEXT("pack.png"));
    else
    {
        for (int32 SlotId=0;SlotId<=FugaPeople::Shoes;++SlotId)
        {
            const int32 Count=SlotId==FugaPeople::Shoes ? FugaLook::FaceChoiceCount : FugaWardrobe::Count(SlotId);
            for (int32 Id=0;Id<Count;++Id)
            {
                DressChoice(SlotId,Id);
                if (DressValue(SlotId)!=Id) return Finish(false);
            }
        }
        Dress(EKeys::Enter);
        return Finish(!bFitting && FugaLook::Read(FugaPeople::Avatar)==Outfit && FugaLook::ReadFace(FugaPeople::Avatar)==FaceDraft);
    }
    ++Phase;
}


void AFugaGallery::Test()
{
    static int32 Step=0;
    static bool bNextModel=false;
    static FVector SavedWalk;
    static FRotator SavedLook;
    static double Next=1.5;
    const double Now=GetWorld()->GetTimeSeconds();
    if (Now<Next || Step<0) return;
    Next=Now+.28;
    auto Key=[&](FKey K)
    {
        if (bShowMouseCursor)
        {
            const FKeyEvent E(K,FModifierKeysState(),0,false,0,0);
            FSlateApplication::Get().ProcessKeyDownEvent(E);
            FSlateApplication::Get().ProcessKeyUpEvent(E);
            return;
        }
        for (auto Event : {IE_Pressed,IE_Released})
            InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                K,Event,Event==IE_Pressed ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
    };
    if (bNextModel)
    {
        bNextModel=false;
        Key(EKeys::PageDown);
        return;
    }
    auto Capture=[](const TCHAR* Filename)
    {
        FString Folder;
        if (FParse::Value(FCommandLine::Get(),TEXT("GalleryShots="),Folder))
            FScreenshotRequest::RequestScreenshot(Folder/Filename,true,false);
    };
    auto Finish=[&](bool Ok)
    {
        UE_LOG(LogTemp,Display,TEXT("GALLERY_TEST %s step=%d view=%d focus=%d pin=%d selected=%d results=%d status=%s"),
            Ok ? TEXT("PASS") : TEXT("FAIL"),Step,int(View),Focus,Pin,Selected,Results.Num(),*Status);
        Step=-1;
        FPlatformMisc::RequestExit(false);
    };
    if (GetNetMode()!=NM_Standalone || GetWorld()->GetGameState<AFugaGameState>() ||
        GetWorld()->GetAuthGameMode<AFugaGameMode>() || TActorIterator<AFugaCharacter>(GetWorld()) || GetPawn())
        return Finish(false);
    switch (Step)
    {
    case 0:
    {
        UE_LOG(LogTemp,Display,TEXT("GALLERY_TEST initial row=%d clips=%d"),MenuRow,Clips.Num());
        if (View!=EGalleryView::Menu || Clips.IsEmpty()) return Finish(false);
        // The desktop cursor may already be hovering another item.
        MenuRow=FugaMenu::Play;
        int32 Models=0, Cars=0;
        for (int32 I=0;I<Items.Num();++I)
        {
            Query=Items[I].Name;
            Filter();
            if (!Results.Contains(I)) return Finish(false);
            if (Items[I].Path.StartsWith(TEXT("/Game/Weapons/")) || Items[I].Path.StartsWith(TEXT("/Game/Fuga/Cais/"))) return Finish(false);
            if (Items[I].Group) ++Models;
            if (Items[I].Group==2) ++Cars;
        }
        FilterGroup=3;
        Query.Reset();
        Filter();
        if (Models<16 || Cars!=2 || Results.Num()!=1 || Items[Results[0]].Path!=FugaPeople::MainMesh) return Finish(false);
        Query=TEXT("ladrao");
        Filter();
        if (Results.Num()!=1) return Finish(false);
        FilterGroup=0;
        UE_LOG(LogTemp,Display,TEXT("GALLERY_TEST search=%d models=%d avatar=1"),Items.Num(),Models);
        Query.Reset();
        Filter();
        UE_LOG(LogTemp,Display,TEXT("GALLERY_TEST menu art=%s"),MenuArt ? TEXT("loaded") : TEXT("fallback"));
        if (FParse::Param(FCommandLine::Get(),TEXT("PeopleTest")))
        {
            Jump(0);
            Browse(3);
            Key(EKeys::Enter);
            Step=57;
            return;
        }
        Capture(TEXT("menu.png"));
        break;
    }
    case 1:
        Pin=INDEX_NONE;
        Jump(0);
        SwitchView(EGalleryView::Hall);
        break;
    case 2:
        if (View!=EGalleryView::Hall) return Finish(false);
        Capture(TEXT("hall.png")); break;
    case 3: Key(EKeys::One); break;
    case 4:
        if (!Items.IsValidIndex(Focus) || Items[Focus].Group!=1) return Finish(false);
        Key(EKeys::Two); break;
    case 5:
        if (!Items.IsValidIndex(Focus) || Items[Focus].Group!=2) return Finish(false);
        Key(EKeys::C); Key(EKeys::Two); break;
    case 6:
        SavedWalk=Walk; SavedLook=Look; Key(EKeys::C); break;
    case 7:
        if (!bCompare || Display.Num()!=2 || !Cast<AFugaCar>(Display[0]) || !Cast<AFugaCar>(Display[1]) ||
            Display[0]->GetActorScale3D()!=Display[1]->GetActorScale3D() || Items[Pin].Variant==Items[Selected].Variant) return Finish(false);
        Capture(TEXT("pair.png")); Key(EKeys::SpaceBar); break;
    case 8:
        if (!CastChecked<AFugaCar>(Display[0])->bOpen || Sound || Effect) return Finish(false);
        Key(EKeys::Up); if (Zoom>=1) return Finish(false);
        Key(EKeys::R); if (Zoom!=1) return Finish(false);
        Key(EKeys::Escape); break;
    case 9:
        if (View!=EGalleryView::Hall || Walk!=SavedWalk || Look!=SavedLook || !Display.IsEmpty()) return Finish(false);
        Key(EKeys::Three); break;
    case 10:
        if (!Items.IsValidIndex(Focus) || Items[Focus].Group!=3) return Finish(false);
        Key(EKeys::E); break;
    case 11:
        Key(EKeys::SpaceBar);
        if (Display.IsEmpty() || Status.IsEmpty() || !Display[0]->FindComponentByClass<USkeletalMeshComponent>()->IsPlaying()) return Finish(false);
        Capture(TEXT("person.png")); break;
    case 12: Key(EKeys::Escape); Key(EKeys::Four); break;
    case 13: Key(EKeys::Four); break;
    case 14: Key(EKeys::Four); break;
    case 15:
        if (!Items.IsValidIndex(Focus) || Items[Focus].Kind!=EExhibit::Plate) return Finish(false);
        Key(EKeys::E); Key(EKeys::F1); Key(EKeys::SpaceBar); Key(EKeys::F);
        if (!bReduced || Effect || Display.IsEmpty() || CastChecked<AFugaPlate>(Display[0])->Segments()!=3) return Finish(false);
        Key(EKeys::F1); Key(EKeys::SpaceBar); break;
    case 16:
        if (CastChecked<AFugaPlate>(Display[0])->TiltDegrees()<30) return Finish(false);
        Key(EKeys::F);
        if (!IsValid(Effect)) return Finish(false);
        Key(EKeys::Escape);
        if (Effect || Sound) return Finish(false);
        Key(EKeys::Five); break;
    case 17:
        if (!Items.IsValidIndex(Focus) || Items[Focus].Group!=5) return Finish(false);
        Key(EKeys::Tab); break;
    case 18:
        if (View!=EGalleryView::Index) return Finish(false);
        Capture(TEXT("index.png")); break;
    case 19:
        for (TCHAR C : FString(TEXT("mare gt")))
            FSlateApplication::Get().ProcessKeyCharEvent(FCharacterEvent(C,FModifierKeysState(),0,false));
        if (Results.Num()!=2) return Finish(false);
        Key(EKeys::Enter); break;
    case 20:
        if (View!=EGalleryView::Inspect || Items[Selected].Kind!=EExhibit::Car) return Finish(false);
        Key(EKeys::Escape); break;
    case 21:
        if (View!=EGalleryView::Index || Results.Num()!=2) return Finish(false);
        Key(EKeys::Escape); break;
    case 22: Key(EKeys::Escape); break;
    case 23:
        if (View!=EGalleryView::Menu || MenuRow!=FugaMenu::Play) return Finish(false);
        Pin=INDEX_NONE;
        Jump(0);
        SwitchView(EGalleryView::Hall);
        break;
    case 24:
        if (View!=EGalleryView::Hall || Pin!=INDEX_NONE) return Finish(false);
        Key(EKeys::Escape); break;
    case 25:
    {
        if (View!=EGalleryView::Menu || MenuRow!=FugaMenu::Play) return Finish(false);
        Key(EKeys::Up);
        if (MenuRow!=FugaMenu::Quit) return Finish(false);
        Key(EKeys::Down);
        if (MenuRow!=FugaMenu::Play) return Finish(false);
        const auto& Geometry=Panel->GetCachedGeometry();
        const FVector2D Size=Geometry.GetLocalSize();
        const double Scale=FMath::Min(Size.X/1280.,Size.Y/720.);
        const auto Click=[&](FVector2D Position)
        {
            const FVector2D Screen=Geometry.LocalToAbsolute(Size*.5+(Position-FVector2D(640,360))*Scale);
            const TSet<FKey> Buttons{EKeys::LeftMouseButton};
            const FPointerEvent Mouse(0,Screen,Screen,Buttons,EKeys::LeftMouseButton,0.f,FModifierKeysState());
            Panel->NativeOnMouseButtonDown(Geometry,Mouse);
        };
        const auto& PlayRow=FugaMenu::Rows[FugaMenu::Play];
        const auto& OutfitRow=FugaMenu::Rows[FugaMenu::Outfit];
        // The space between rows must not activate either mode.
        Click(FVector2D(FugaMenu::Left+60,(PlayRow.Y+PlayRow.Height+FugaMenu::Rows[FugaMenu::Base].Y)*.5));
        if (View!=EGalleryView::Menu || MenuRow!=FugaMenu::Play) return Finish(false);
        Click(FVector2D(FugaMenu::Left+90,OutfitRow.Y+OutfitRow.Height*.5));
        if (View!=EGalleryView::Inspect || MenuRow!=FugaMenu::Outfit || !bFitting || !FugaPeople::Supports(Items[Selected].Name)) return Finish(false);
        {
            const int32 FirstAvatar=Selected;
            Key(EKeys::PageDown);
            if (!bFitting || Selected!=FirstAvatar || Items[Selected].Path!=FugaPeople::MainMesh) return Finish(false);
            auto* Model=Display[0]->FindComponentByClass<USkeletalMeshComponent>();
            if (!Model || !FugaPeople::IsHuman(*Model)) return Finish(false);
            ChooseFace(FugaPeople::Shape,2);
            ChooseFace(3,29);
            ChooseFace(FugaPeople::Style,1);
            for (const bool Hair : {false,true})
            {
                const auto TargetName=FugaPeople::Target(*Model->GetSkeletalMeshAsset(),Hair ? 0 : 2,Hair);
                if (TargetName.IsNone() || Model->GetMorphTarget(TargetName)!=1.f) return Finish(false);
            }
            UndoLook();
            if (FaceDraft[FugaPeople::Style]!=0) return Finish(false);
            OpenCollection(0);
            DressPreset(1);
            DressChoice(FugaPeople::Shoes,3);
            Key(EKeys::Enter);
            if (FugaLook::Read(FugaPeople::Avatar)!=Outfit || FugaLook::ReadFace(FugaPeople::Avatar)!=FaceDraft)
                return Finish(false);
        }
        if (bFitting || View!=EGalleryView::Menu || !bShowMouseCursor) return Finish(false);
        Pin=INDEX_NONE;
        Jump(0);
        SwitchView(EGalleryView::Hall);
        Key(EKeys::Two); break;
    }
    case 26:
    {
        if (!Items.IsValidIndex(Focus) || Items[Focus].Kind!=EExhibit::Car) return Finish(false);
        Key(EKeys::One);
        Step=33;
        break;
    }
    case 34:
        if (!Items.IsValidIndex(Focus) || Items[Focus].Name!=TEXT("Vaga")) return Finish(false);
        Key(EKeys::E); break;
    case 35: case 36: case 37: case 38: case 39: case 40: case 41:
    {
        const int32 Id=Step-35;
        const TCHAR* Expected[]={TEXT("Vaga"),TEXT("Brasa"),TEXT("Salina"),TEXT("Falesia"),TEXT("Duna"),TEXT("Norte"),TEXT("Basalto")};
        if (Display.Num()!=1 || !Status.IsEmpty()) return Finish(false);
        const auto* Part=Display[0]->FindComponentByClass<UStaticMeshComponent>();
        if (!Part || !Part->GetStaticMesh() || Part->GetNumMaterials()<4 ||
            Part->GetStaticMesh()->GetName()!=FString(TEXT("SM_"))+Expected[Id]) return Finish(false);
        for (int32 I=0;I<Part->GetNumMaterials();++I)
            if (!Part->GetMaterial(I) || !Part->GetMaterial(I)->GetPathName().StartsWith(TEXT("/Game/Fuga/Estaleiro/MI_")))
                return Finish(false);
        Capture(*FString::Printf(TEXT("estaleiro-%02d.png"),Id+1));
        if (Step<41) bNextModel=true;
        else for (int32 I=0;I<Facetas::Count;++I)
        {
            Key(EKeys::PageDown);
            if (Items[Selected].Path!=Facetas::Designs[I].Path() || Display.Num()!=1) return Finish(false);
            TInlineComponentArray<UStaticMeshComponent*> Pieces(Display[0].Get());
            if (Pieces.Num()!=(I==1 ? 3 : 1)) return Finish(false);
            for (auto* C:Pieces)
                if (!C->GetStaticMesh() || !C->GetNumMaterials()) return Finish(false);
        }
        break;
    }
    case 42:
        Key(EKeys::Escape); Key(EKeys::Escape);
        Step=51;
        break;
    case 52:
        if(View!=EGalleryView::Menu || MenuRow!=FugaMenu::Play) return Finish(false);
        SwitchView(EGalleryView::Hall);
        Key(EKeys::Tab);
        if(View!=EGalleryView::Index || Results.Num()!=Items.Num()) return Finish(false);
        Key(EKeys::Right);
        break;
    case 53:
        if (FilterGroup!=1 || Results.Num()!=7+Facetas::Count) return Finish(false);
        Capture(TEXT("armas.png"));
        break;
    case 54:
        Key(EKeys::Right);
        if (FilterGroup!=2 || Results.Num()!=2) return Finish(false);
        break;
    case 55:
        Capture(TEXT("carros.png"));
        break;
    case 56:
        Key(EKeys::Escape); Key(EKeys::Escape);
        for (int32 I=0;I<FugaMenu::Outfit;++I) Key(EKeys::Down);
        Key(EKeys::Enter);
        if (!bFitting) return Finish(false);
        Key(EKeys::Escape);
        if (View!=EGalleryView::Menu) return Finish(false);
        Inspect(Items.IndexOfByPredicate([](const FFugaEntry& Entry){return Entry.Path==FugaPeople::MainMesh;}),false);
        break;
    case 57:
    {
        if (View!=EGalleryView::Inspect || Display.Num()!=1 || !Items.IsValidIndex(Selected) ||
            Items[Selected].Path!=FugaPeople::MainMesh || bFitting) return Finish(false);
        auto* Skin=Display[0]->FindComponentByClass<USkeletalMeshComponent>();
        if (!Skin || !Skin->GetSkeletalMeshAsset() || Skin->GetSkeletalMeshAsset()->GetOutermost()->GetName()!=FugaPeople::MainMesh ||
            !Skin->GetPhysicsAsset() || Skin->GetNumMaterials()!=2 || Skin->GetBoneIndex(TEXT("head"))==INDEX_NONE)
            return Finish(false);
        Capture(TEXT("ladrao.png"));
        Key(EKeys::SpaceBar);
        break;
    }
    case 58:
        Capture(TEXT("corrida.png"));
        return Finish(Display[0]->FindComponentByClass<USkeletalMeshComponent>()->IsPlaying());
    }
    ++Step;
}
#endif
