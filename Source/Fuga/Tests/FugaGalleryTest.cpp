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
#include "FugaFleet.h"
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
#include "Serialization/MemoryWriter.h"

namespace
{
    bool HasHandTint(const USkeletalMeshComponent& Rig, int32 Choice)
    {
        const FLinearColor Expected=FugaWardrobe::Swatch(FugaWardrobe::GloveSlot,Choice);
        bool Left=false, Right=false;
        for (USceneComponent* Child : Rig.GetAttachChildren())
        {
            auto* Part=Cast<UStaticMeshComponent>(Child);
            if (!Part || !Part->ComponentHasTag(TEXT("FugaRunnerAppearance"))) continue;
            auto* Mat=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0));
            if (!Mat || !Mat->K2_GetVectorParameterValue(TEXT("Tint")).Equals(Expected,.001f)) continue;
            Left |= Part->GetAttachSocketName()==TEXT("hand_l");
            Right |= Part->GetAttachSocketName()==TEXT("hand_r");
        }
        return Left && Right;
    }

    bool CheckSoloGloves(AActor& Model, const TArray<int32>& Outfit, const TArray<int32>& Face)
    {
        auto* Body=Model.FindComponentByClass<USkeletalMeshComponent>();
        if (!Body || !HasHandTint(*Body,Outfit[FugaWardrobe::GloveSlot])) return false;
        auto* Probe=Model.GetWorld()->SpawnActor<AActor>();
        auto* Arms=NewObject<USkeletalMeshComponent>(Probe);
        Probe->SetRootComponent(Arms);
        Arms->RegisterComponent();
        Arms->SetSkeletalMesh(Body->GetSkeletalMeshAsset());
        TArray<int32> Saved;
        const auto Clothes=FugaLook::EquipSolo(Body,Arms,Saved);
        // The studio remembers the preview bag. Capacity belongs to the city inventory.
        TArray<int32> ExpectedSolo=Outfit;
        ExpectedSolo[3]=0;
        const bool Ok=Clothes==ExpectedSolo && Saved==Face && FugaLook::Read(FugaLook::Active())==Outfit &&
            FugaRunnerAppearance::Apply(*Arms,false,true,false,0,Clothes,Saved) &&
            HasHandTint(*Arms,Outfit[FugaWardrobe::GloveSlot]);
        Probe->Destroy();
        return Ok;
    }

    // Only the original coachwork and accessory transforms are sent to Blender.
    bool ExportFleet(const UStaticMeshComponent* Part,int32 Id)
    {
        FString Folder;
        if (!FParse::Value(FCommandLine::Get(),TEXT("FleetExport="),Folder)) return true;
        const auto* Data=Part->GetStaticMesh()->GetRenderData();
        if (!Data || !Data->LODResources.Num()) return false;
        const auto& LOD=Data->LODResources[0];
        const auto Indices=LOD.IndexBuffer.GetArrayView();
        TArray<uint8> Bytes;
        FMemoryWriter Writer(Bytes);
        for (const auto& Section : LOD.Sections)
        {
            const auto* Material=Part->GetMaterial(Section.MaterialIndex);
            if (!Material || !Material->GetName().StartsWith(TEXT("M_"))) return false;
            FString Surface=Material->GetName().Mid(2);
            Writer << Surface;
            int32 Count=Section.NumTriangles;
            Writer << Count;
            for (int32 I=0;I<Count*3;++I)
            {
                const int32 V=Indices[Section.FirstIndex+I];
                FVector3f P=LOD.VertexBuffers.PositionVertexBuffer.VertexPosition(V);
                FVector3f N=FVector3f(LOD.VertexBuffers.StaticMeshVertexBuffer.VertexTangentZ(V));
                Writer << P << N;
            }
        }
        return FFileHelper::SaveArrayToFile(Bytes,*(Folder/FString::Printf(TEXT("Fleet%d.bin"),Id)));
    }

    bool ExportLook(AActor* Model,int32 Style)
    {
        FString Folder;
        if (!FParse::Value(FCommandLine::Get(),TEXT("FleetExport="),Folder)) return true;
        FString Lines;
        TInlineComponentArray<UStaticMeshComponent*> Pieces(Model);
        for (const auto* Part : Pieces)
        {
            if (!Part->ComponentHasTag(TEXT("FugaWardrobe"))) continue;
            const auto T=Part->GetComponentTransform().GetRelativeTransform(Model->GetActorTransform());
            const auto P=T.GetLocation(), S=T.GetScale3D();
            const auto Q=T.GetRotation();
            Lines+=FString::Printf(TEXT("%s %s %.4f %.4f %.4f %.6f %.6f %.6f %.6f %.6f %.6f %.6f\n"),
                *Part->GetStaticMesh()->GetName(),*Part->GetMaterial(0)->GetName().Mid(2),
                P.X,P.Y,P.Z,Q.W,Q.X,Q.Y,Q.Z,S.X,S.Y,S.Z);
        }
        return !Lines.IsEmpty() && FFileHelper::SaveStringToFile(Lines,*(Folder/FString::Printf(TEXT("Look%d.txt"),Style)),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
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
    auto WardrobeClick=[&](float X,float Y)
    {
        const auto& G=Panel->GetCachedGeometry();
        const FVector2D Size=G.GetLocalSize();
        const double Scale=FMath::Min(Size.X/1280.,Size.Y/720.);
        const auto At=G.LocalToAbsolute(Size*.5+(FVector2D(X,Y)-FVector2D(640,360))*Scale);
        const TSet<FKey> Buttons{EKeys::LeftMouseButton};
        const FPointerEvent Event(0,At,At,Buttons,EKeys::LeftMouseButton,0.f,FModifierKeysState());
        Panel->NativeOnMouseButtonDown(G,Event);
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
        if (View!=EGalleryView::Menu || MenuRow!=FugaMenu::Play || Clips.IsEmpty()) return Finish(false);
        int32 Models=0;
        for (int32 I=0;I<Items.Num();++I)
        {
            Query=Items[I].Name;
            Filter();
            if (!Results.Contains(I)) return Finish(false);
            if (Items[I].Path.StartsWith(TEXT("/Game/Weapons/")) || Items[I].Path.StartsWith(TEXT("/Game/Fuga/Cais/"))) return Finish(false);
            if (Items[I].Group) ++Models;
        }
        Query=TEXT("visitante");
        Filter();
        if (Models<23 || Results.IsEmpty() || Items[Results[0]].Group!=3) return Finish(false);
        UE_LOG(LogTemp,Display,TEXT("GALLERY_TEST search=%d models=%d fixture=3"),Items.Num(),Models);
        Query.Reset();
        Filter();
        UE_LOG(LogTemp,Display,TEXT("GALLERY_TEST menu art=%s"),MenuArt ? TEXT("loaded") : TEXT("fallback"));
        if (FParse::Param(FCommandLine::Get(),TEXT("PeopleTest")))
        {
            Jump(0);
            Browse(3);
            Step=74;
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
        Click(FVector2D(FugaMenu::Left+60,(PlayRow.Y+PlayRow.Height+OutfitRow.Y)*.5));
        if (View!=EGalleryView::Menu || MenuRow!=FugaMenu::Play) return Finish(false);
        Click(FVector2D(FugaMenu::Left+90,OutfitRow.Y+OutfitRow.Height*.5));
        if (!bFitting || MenuRow!=FugaMenu::Outfit) return Finish(false);
        Key(EKeys::Escape);
        Key(EKeys::Escape);
        Pin=INDEX_NONE;
        Jump(0);
        SwitchView(EGalleryView::Hall);
        Key(EKeys::Two); Key(EKeys::Two); Key(EKeys::Two); break;
    }
    case 26:
        if (!Items.IsValidIndex(Focus) || Items[Focus].Kind!=EExhibit::Fleet) return Finish(false);
        Key(EKeys::E);
        Next=Now+1.; // Allow the first vehicle's render state to settle before the capture.
        break;
    case 27: case 28: case 29: case 30: case 31: case 32: case 33:
    {
        const int32 Id=Step-27;
        if (Display.Num()!=1 || Items[Selected].FleetId!=Id) return Finish(false);
        const auto* Part=Display[0]->FindComponentByClass<UStaticMeshComponent>();
        if (!Part || !Part->GetStaticMesh() || !ExportFleet(Part,Id)) return Finish(false);
        for (const auto& Material : Part->GetStaticMesh()->GetStaticMaterials())
            if (!Material.UVChannelData.bInitialized) return Finish(false);
        const FVector Size=Part->GetStaticMesh()->GetBoundingBox().GetSize();
        const auto& V=FugaFleet::Catalog()[Id];
        UE_LOG(LogTemp,Display,TEXT("GALLERY_TEST fleet=%d size=%s"),Id,*Size.ToString());
        if (FMath::Abs(Size.X-V.Length)>15 || FMath::Abs(Size.Y-V.Width)>22 || FMath::Abs(Size.Z-V.Height)>17) return Finish(false);
        if (Id==0) Capture(TEXT("super.png"));
        if (Id==3) Capture(TEXT("pickup.png"));
        if (Id==2) Capture(TEXT("jeep.png"));
        if (Id==5) Capture(TEXT("coupe.png"));
        if (Id==6) { Key(EKeys::Escape); Key(EKeys::One); }
        else bNextModel=true;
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
        Key(EKeys::Escape); Key(EKeys::Three);
        Key(EKeys::E); Key(EKeys::V);
        if (!bFitting || Outfit!=TArray<int32>({0,0,0,0,0})) return Finish(false);
        break;
    case 43: case 45: case 47:
        for (int32 I=0;I<FugaWardrobe::SlotCount;++I) { Key(EKeys::Right); Key(EKeys::Down); }
        break;
    case 44: case 46: case 48:
    {
        const int32 Style=(Step-42)/2;
        if (Outfit!=TArray<int32>({Style,Style,Style,Style,Style}) || !ExportLook(Display[0],Style)) return Finish(false);
        if (Style==1) Capture(TEXT("look1.png"));
        if (Style==2) Capture(TEXT("look2.png"));
        if (Style==3) Capture(TEXT("look3.png"));
        break;
    }
    case 49:
        Key(EKeys::Enter);
        if (bFitting || FugaLook::Read(Items[Selected].Name)!=Outfit) return Finish(false);
        Key(EKeys::V); Key(EKeys::BackSpace); Key(EKeys::Escape);
        if (bFitting || Outfit[0]!=3) return Finish(false);
        Key(EKeys::PageDown); Key(EKeys::V);
        if (!bFitting || Outfit[0]!=0) return Finish(false);
        for (int32 I=0;I<FugaWardrobe::SlotCount;++I) { Key(EKeys::Right); Key(EKeys::Down); }
        break;
    case 50:
        if (Items[Selected].Name!=TEXT("Quinn")) return Finish(false);
        Capture(TEXT("quinn.png")); Key(EKeys::Enter); Key(EKeys::SpaceBar); break;
    case 51:
        if (FugaLook::Read(TEXT("Manny"))[0]!=3 || FugaLook::Read(TEXT("Quinn"))[0]!=1) return Finish(false);
        Key(EKeys::Escape); Key(EKeys::Escape); break;
    case 52:
        if(View!=EGalleryView::Menu || MenuRow!=FugaMenu::Play) return Finish(false);
        Key(EKeys::Down); Key(EKeys::Down); Key(EKeys::Enter);
        if(View!=EGalleryView::Index || Results.Num()!=Items.Num()) return Finish(false);
        Key(EKeys::Right);
        break;
    case 53:
        if (FilterGroup!=1 || Results.Num()!=7+Facetas::Count) return Finish(false);
        Capture(TEXT("armas.png"));
        break;
    case 54:
        Key(EKeys::Right);
        if (FilterGroup!=2 || Results.Num()!=9) return Finish(false);
        break;
    case 55:
        Capture(TEXT("carros.png"));
        break;
    case 56:
        Key(EKeys::Escape); Key(EKeys::Escape);
        Key(EKeys::Down); Key(EKeys::Down); Key(EKeys::Down); Key(EKeys::Enter);
        if (!bFitting || !bShowMouseCursor || Items[Selected].Name!=TEXT("Leonor") ||
            FugaLook::Active()!=TEXT("Quinn")) return Finish(false);
        // The wardrobe previews the new pair without rewriting a legacy profile.
        // Re-open Quinn in the catalogue to exercise the previous customisation controls.
        Key(EKeys::Escape);
        Inspect(Items.IndexOfByPredicate([](const FFugaEntry& Entry){return Entry.Name==TEXT("Quinn");}),false);
        Key(EKeys::V);
        if (!bFitting || Items[Selected].Name!=TEXT("Quinn")) return Finish(false);
        DressPreset(0);
        if (Outfit!=FugaWardrobe::Preset(0)) return Finish(false);
        break;
    case 57:
        Capture(TEXT("provador.png")); break;
    case 58:
        Key(EKeys::Tab); Key(EKeys::Right);
        if (!bFaceMode || FaceDraft==SavedFace) return Finish(false);
        ChooseFace(2,3); ChooseFace(5,4);
        break;
    case 59:
        Capture(TEXT("rosto.png")); break;
    case 60:
        Key(EKeys::Tab);
        if (bFaceMode || FaceDraft[2]!=3) return Finish(false);
        break;
    case 61:
        Capture(TEXT("combone.png")); break;
    case 62:
        Key(EKeys::Enter);
        if (bFitting || FugaLook::ReadFace(Items[Selected].Name)!=FaceDraft) return Finish(false);
        Key(EKeys::V); Key(EKeys::Tab); Key(EKeys::Right);
        if (!bFaceMode || FaceDraft==SavedFace) return Finish(false);
        Key(EKeys::Escape);
        if (FaceDraft!=SavedFace || FugaLook::ReadFace(Items[Selected].Name)!=SavedFace) return Finish(false);
        Key(EKeys::V);
        Key(EKeys::BackSpace);
        Key(EKeys::Down); Key(EKeys::Left);
        if (Outfit[1]!=FugaWardrobe::FullHelmet) return Finish(false);
        Key(EKeys::Down); Key(EKeys::Left);
        if (Outfit[2]!=6) return Finish(false);
        break;
    case 63:
        Capture(TEXT("cruz.png")); break;
    case 64:
        Key(EKeys::Up);
        break;
    case 65:
        Capture(TEXT("integral.png")); break;
    case 66:
        Key(EKeys::Up); Key(EKeys::Up);
        if (Slot!=FugaWardrobe::GloveSlot) return Finish(false);
        for (int32 I=0; I<4; ++I) Key(EKeys::Right);
        break;
    case 67:
        Capture(TEXT("luvas.png")); break;
    case 68:
        Key(EKeys::Tab);
        if (!bFaceMode || FaceDraft!=SavedFace) return Finish(false);
        ChooseFace(1,5); ChooseFace(2,5); ChooseFace(3,3);
        break;
    case 69:
        Capture(TEXT("descoberto.png")); break;
    case 70:
        Key(EKeys::Enter);
        Key(EKeys::V);
        if (Outfit!=TArray<int32>({0,6,6,0,4}) || FaceDraft[1]!=5 || FaceDraft[2]!=5 || FaceDraft[3]!=3)
            return Finish(false);
        if (!CheckSoloGloves(*Display[0], Outfit, FaceDraft)) return Finish(false);
        DressChoice(2,4);
        if (!Display[0]->GetComponentsByTag(UStaticMeshComponent::StaticClass(), TEXT("FugaWardrobeAccessory")).IsEmpty())
            return Finish(false);
        DressChoice(1,0);
        if (Display[0]->GetComponentsByTag(UStaticMeshComponent::StaticClass(), TEXT("FugaWardrobeAccessory")).IsEmpty())
            return Finish(false);
        DressChoice(2,6);
        break;
    case 71:
        Capture(TEXT("pendente.png")); break;
    case 72:
        Key(EKeys::Escape);
        if (Outfit!=TArray<int32>({0,6,6,0,4}) || FugaLook::Read(Items[Selected].Name)!=Outfit)
            return Finish(false);
        Key(EKeys::PageUp); Key(EKeys::V);
        if (!bFitting || Items[Selected].Name!=TEXT("Manny")) return Finish(false);
        DressChoice(1,FugaWardrobe::FullHelmet); DressChoice(2,6); DressChoice(4,3);
        Key(EKeys::Enter);
        if (!CheckSoloGloves(*Display[0],Outfit,FaceDraft)) return Finish(false);
        Key(EKeys::V); DressChoice(1,FugaWardrobe::FullHelmet);
        break;
    case 73:
        Capture(TEXT("manny-integral.png")); break;
    case 74:
        if (View!=EGalleryView::Index) {Key(EKeys::Escape); Key(EKeys::Escape);}
        if (View!=EGalleryView::Index || FilterGroup!=3) return Finish(false);
        {
            WardrobeClick(720,42);
            if (!bFitting || Items[Selected].Name!=TEXT("Duarte")) return Finish(false);
        }
        break;
    case 75: case 79:
    {
        if (!bFitting || Display.Num()!=1 || Items[Selected].Name!=(Step==75 ? TEXT("Duarte") : TEXT("Leonor"))) return Finish(false);
        auto* Skin=Display[0]->FindComponentByClass<USkeletalMeshComponent>();
        if (!Skin || !FugaPeople::IsHuman(*Skin) || Skin->GetNumMaterials()<8 ||
            Skin->GetBoneIndex(TEXT("head"))==INDEX_NONE || Skin->GetBoneIndex(TEXT("hand_l"))==INDEX_NONE)
            return Finish(false);
        for (int32 I=0;I<Skin->GetNumMaterials();++I)
            if (!Cast<UMaterialInstanceDynamic>(Skin->GetMaterial(I))) return Finish(false);
        Capture(Step==75 ? TEXT("duarte.png") : TEXT("leonor.png"));
        break;
    }
    case 76:
    {
        if (!ClothingArt || ClothingArt->GetSizeX()!=1024 || ClothingArt->GetSizeY()!=1024 || !CategoryArt || !bFaceMode) return Finish(false);
        if (!Portraits || Portraits->GetSizeX()!=2048 || Portraits->GetSizeY()!=512) return Finish(false);
        auto* Rig=Display[0]->FindComponentByClass<USkeletalMeshComponent>();
        if (FaceDraft[FugaPeople::Shape]!=5 || !Rig) return Finish(false);
        for (int32 I=0;I<8;++I)
        {
            WardrobeClick(105+81*(I%4),201+89*(I/4));
            if (FaceDraft[FugaPeople::Shape]!=I) return Finish(false);
            for (int32 J=0;J<8;++J)
            {
                if (J==5) continue;
                const auto Name=FugaPeople::Target(*Rig->GetSkeletalMeshAsset(),J);
                if (Name.IsNone() || !FMath::IsNearlyEqual(Rig->GetMorphTarget(Name),float(I==J)))
                {
                    UE_LOG(LogTemp,Error,TEXT("GALLERY_TEST missing face index=%d selected=%d name=%s"),J,I,*Name.ToString());
                    return Finish(false);
                }
            }
        }
        WardrobeClick(484,204);
        WardrobeClick(511,253);
        WardrobeClick(551,393);
        if (FaceDraft[1]!=2 || FaceDraft[0]!=3 || FaceDraft[2]!=29) return Finish(false);
        Step=100;
        return;
    }
    case 100:
        Capture(TEXT("rosto-08.png")); break;
    case 101:
        WardrobeClick(40,221); WardrobeClick(345,408);
        if (FaceDraft[3]!=29) return Finish(false);
        WardrobeClick(365,650);
        if (FaceDraft!=SavedFace) return Finish(false);
        WardrobeClick(40,254);
        WardrobeClick(268,249);
        if (Outfit[0]!=2) return Finish(false);
        WardrobeClick(40,291);
        WardrobeClick(109,251);
        if (Outfit[1]!=1 || Slot!=1) return Finish(false);
        WardrobeClick(109,251);
        if (Outfit[1]!=0) return Finish(false);
        Key(EKeys::Z);
        if (Outfit[1]!=1) return Finish(false);
        Step=90;
        return;
    case 90:
        Capture(TEXT("bruma-cabeca.png")); break;
    case 91:
        WardrobeClick(324,181);
        WardrobeClick(276,245);
        if (Outfit[3]!=3 || Slot!=3) return Finish(false);
        break;
    case 92:
        Capture(TEXT("bruma-costas.png")); break;
    case 93:
        WardrobeClick(40,253);
        WardrobeClick(329,182);
        WardrobeClick(109,343);
        if (DressValue(FugaPeople::Shoes)!=3 || Slot!=FugaPeople::Shoes) return Finish(false);
        break;
    case 94:
        Capture(TEXT("bruma-calcado.png")); break;
    case 95:
        WardrobeClick(258,645);
        if (DressValue(FugaPeople::Shoes)!=0 || Outfit[3]!=3) return Finish(false);
        WardrobeClick(40,325);
        WardrobeClick(198,267);
        if (!bSets || Outfit!=FugaWardrobe::Preset(1)) return Finish(false);
        break;
    case 96:
        Capture(TEXT("bruma-conjuntos.png")); break;
    case 97:
        WardrobeClick(368,650);
        WardrobeClick(40,252);
        if (bSets || Outfit!=SavedOutfit || FaceDraft!=SavedFace) return Finish(false);
        WardrobeClick(40,185);
        if (!bFaceMode) return Finish(false);
        Step=77;
        return;
    case 80:
        Key(EKeys::Tab);
        if (!bFaceMode) return Finish(false);
        break;
    case 77: case 81:
        Capture(Step==77 ? TEXT("duarte-face.png") : TEXT("leonor-face.png"));
        break;
    case 78:
        WardrobeClick(1185,95);
        if (!bFaceMode) return Finish(false);
        Key(EKeys::Tab);
        break;
    case 82:
        WardrobeClick(468,257); WardrobeClick(358,283); WardrobeClick(549,392);
        Key(EKeys::PageUp);
        if (Items[Selected].Name!=TEXT("Leonor") || FaceDraft[5]!=7 || FaceDraft[2]!=29) return Finish(false);
        WardrobeClick(40,254);
        WardrobeClick(321,181);
        WardrobeClick(109,342);
        WardrobeClick(111,648);
        if (bFitting || FugaLook::ReadFace(TEXT("Leonor"))[FugaPeople::ShoeField]!=3) return Finish(false);
        if (FugaLook::Active()!=TEXT("Leonor") || FugaLook::ReadFace(TEXT("Leonor"))[0]!=1 ||
            FugaLook::ReadFace(TEXT("Leonor"))[FugaPeople::Shape]!=7 || FugaLook::ReadFace(TEXT("Leonor"))[2]!=29) return Finish(false);
        {
            auto* Probe=GetWorld()->SpawnActor<AActor>();
            auto* Body=NewObject<USkeletalMeshComponent>(Probe);
            Probe->SetRootComponent(Body);
            Body->RegisterComponent();
            Body->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")));
            auto* Physics=Body->GetPhysicsAsset();
            auto* Arms=NewObject<USkeletalMeshComponent>(Probe);
            TArray<int32> Saved;
            const auto Clothing=FugaLook::EquipSolo(Body,Arms,Saved);
            const bool Equipped=Clothing==Outfit && Saved==FaceDraft && FugaPeople::IsHuman(*Body) &&
                Body->GetPhysicsAsset()==Physics && Body->GetSkeletalMeshAsset()->GetFName()==TEXT("SK_Leonor") &&
                FugaRunnerAppearance::Apply(*Body,false,false,false,0,Clothing,Saved);
            Probe->Destroy();
            if (!Equipped) return Finish(false);
        }
        Key(EKeys::SpaceBar);
        if (!Display[0]->FindComponentByClass<USkeletalMeshComponent>()->IsPlaying()) return Finish(false);
        break;
    case 83:
        Capture(TEXT("leonor-motion.png"));
        break;
    case 84:
        Key(EKeys::Escape);
        break;
    case 85:
        if (View!=EGalleryView::Index) return Finish(false);
        Capture(TEXT("bruma-inventario.png"));
        Step=99;
        return;
    case 99:
        Key(EKeys::Escape);
        Step=86;
        return;
    case 86:
        if (View!=EGalleryView::Hall) return Finish(false);
        Key(EKeys::Escape);
        return Finish(View==EGalleryView::Menu && MenuRow==FugaMenu::Play);
    }
    ++Step;
}
#endif
