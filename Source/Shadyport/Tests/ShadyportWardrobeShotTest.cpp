#include "ShadyportGallery.h"
#include "ShadyportStreet.h"
#include "ShadyportWardrobeSet.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/LocalLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Level.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "ImageUtils.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "ShaderCompiler.h"
#include "Slate/WidgetRenderer.h"
#include "Widgets/SLeafWidget.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadyportWardrobeShotTest,"Shadyport.WardrobeShot",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)

// Pictures of the Wardrobe without opening the game: the page with both characters, and each one chosen.
struct FShadyportWardrobeShot
{
    class SPage : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SPage) {}
        SLATE_END_ARGS()
        void Construct(const FArguments&) {}
        TWeakObjectPtr<AShadyportGallery> Page;
        TWeakObjectPtr<UShadyportGalleryUI> Panel;
        FSlateBrush Scene;
        virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1920,1080); }
        virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
        {
            FSlateDrawElement::MakeBox(Out,Layer,G.ToPaintGeometry(),&Scene,ESlateDrawEffect::NoGamma|ESlateDrawEffect::IgnoreTextureAlpha);
            return Panel->PaintStreet(*Page,G,Out,Layer+1);
        }
    };

    static bool Run(FAutomationTestBase& Test,const FString& Folder)
    {
        using namespace ShadyportStreet;
        auto* World=UWorld::CreateWorld(EWorldType::Editor,false);
        auto* P=World->SpawnActor<AShadyportGallery>();
        P->Lens=World->SpawnActor<ACameraActor>();
        auto* Panel=NewObject<UShadyportGalleryUI>(P);
        P->OpenWardrobe();
        P->WardrobeSet->DispatchBeginPlay();
        P->AimStreet(0);
        Test.TestTrue(TEXT("both characters"),P->bStreetPair && P->StreetOther && P->StreetOther->IsVisible());
        // Without the running menu the set lights itself after eight seconds.
        for (int32 I=0;I<100;++I) P->UpdateCamera(.1f);
        // The colour of the picture comes from the basement.
        auto* Basement=LoadObject<UWorld>(nullptr,TEXT("/Game/Shadyport/Maps/MenuBasement.MenuBasement"));
        auto* Cam=P->Lens->GetCameraComponent();
        for (AActor* Item : Basement ? Basement->PersistentLevel->Actors : TArray<AActor*>())
        {
            if (const auto* Lens=Cast<ACameraActor>(Item))
            {
                Cam->PostProcessSettings=Lens->GetCameraComponent()->PostProcessSettings;
                const auto& S=Cam->PostProcessSettings;
                UE_LOG(LogTemp,Display,TEXT("WARDROBE_SHOT %s method=%d/%d bias=%f/%d phys=%d/%d lens blend=%f"),*Lens->GetName(),int32(S.AutoExposureMethod),int32(S.bOverride_AutoExposureMethod),S.AutoExposureBias,int32(S.bOverride_AutoExposureBias),int32(S.AutoExposureApplyPhysicalCameraExposure),int32(S.bOverride_AutoExposureApplyPhysicalCameraExposure),Lens->GetCameraComponent()->PostProcessBlendWeight);
            }
            if (const auto* Lamp=Item ? Item->FindComponentByClass<ULocalLightComponent>() : nullptr)
                Test.TestTrue(TEXT("light units"),Lamp->IntensityUnits==ELightUnits::Candelas);
        }
        const auto Target=[]
        {
            auto* Made=NewObject<UTextureRenderTarget2D>();
            Made->AddToRoot();
            Made->InitCustomFormat(1920,1080,PF_B8G8R8A8,false);
            Made->UpdateResourceImmediate(true);
            return Made;
        };
        auto* Seen=Target();
        auto* Whole=Target();
        auto* Eye=World->SpawnActor<ASceneCapture2D>()->GetCaptureComponent2D();
        Eye->TextureTarget=Seen;
        Eye->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
        Eye->bCaptureEveryFrame=Eye->bCaptureOnMovement=false;
        Eye->bAlwaysPersistRenderingState=true;
        Eye->ShowFlags.SetTemporalAA(true);
        Eye->ShowFlags.SetAntiAliasing(true);
        Eye->ShowFlags.SetMotionBlur(false);
        FWidgetRenderer Renderer(false);
        const auto Page=SNew(SPage);
        Page->Page=P;
        Page->Panel=Panel;
        Page->Scene.SetResourceObject(Seen);
        Page->Scene.ImageSize=FVector2D(1920,1080);
        const auto Shot=[&](const TCHAR* Name)
        {
            for (int32 Frame=0;Frame<48;++Frame)
            {
                P->UpdateCamera(.05f);
                for (auto* Rig : {P->StreetRig.Get(),P->StreetOther.Get()})
                {
                    Rig->TickComponent(.05f,LEVELTICK_All,nullptr);
                    Rig->RefreshBoneTransforms();
                }
                World->SendAllEndOfFrameUpdates();
                if (!(Frame%8) && GShaderCompilingManager) GShaderCompilingManager->FinishAllCompilation();
                Eye->SetWorldLocationAndRotation(P->Lens->GetActorLocation(),P->Lens->GetActorRotation());
                Eye->FOVAngle=Cam->FieldOfView;
                Eye->PostProcessSettings=Cam->PostProcessSettings;
                Eye->CaptureScene();
                FlushRenderingCommands();
            }
            Renderer.DrawWidget(Whole,Page,FVector2D(1920,1080),0);
            Renderer.DrawWidget(Whole,Page,FVector2D(1920,1080),0);
            FlushRenderingCommands();
            TArray<FColor> Pixels;
            Whole->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);
            for (FColor& Pixel : Pixels) Pixel.A=255;
            TArray64<uint8> File;
            if (FParse::Param(FCommandLine::Get(),TEXT("RawShot")))
            {
                TArray<FColor> Raw;
                Seen->GameThread_GetRenderTargetResource()->ReadPixels(Raw);
                for (FColor& Pixel : Raw) Pixel.A=255;
                FImageUtils::PNGCompressImageArray(1920,1080,Raw,File);
                FFileHelper::SaveArrayToFile(File,*(Folder/Name+TEXT("-raw.png")));
            }
            FImageUtils::PNGCompressImageArray(1920,1080,Pixels,File);
            Test.TestTrue(Name,FFileHelper::SaveArrayToFile(File,*(Folder/Name+TEXT(".png"))));
        };
        const auto Kept=Read();
        const int32 First=P->StreetFocus;
        Shot(TEXT("both"));
        P->StreetKey(First ? EKeys::Right : EKeys::Left);
        Test.TestTrue(TEXT("looking saves nothing"),P->bStreetPair && P->StreetFocus!=First && Read()==Kept);
        Shot(TEXT("both-other"));
        const auto Other=P->StreetOtherLook;
        P->StreetKey(EKeys::Enter);
        Test.TestTrue(TEXT("the other enters"),!P->bStreetPair && P->Street==Other && Read()==Other && !P->StreetOther->IsVisible() && P->StreetRig->IsVisible());
        Shot(TEXT("chosen-other"));
        P->OpenStreetSection(3);
        P->StreetKey(EKeys::Escape);
        Test.TestTrue(TEXT("back to both"),P->bStreetPair && P->StreetOther->IsVisible() && P->StreetOtherLook==Kept);
        P->StreetKey(First ? EKeys::Left : EKeys::Right);
        P->StreetKey(EKeys::Enter);
        Test.TestTrue(TEXT("the first enters again"),!P->bStreetPair && P->Street==Kept && Read()==Kept);
        Shot(TEXT("chosen"));
        P->OpenStreetSection(3);
        Shot(TEXT("hair"));
        P->StreetKey(EKeys::Escape);
        if (FParse::Param(FCommandLine::Get(),TEXT("HushFaces")) && HushTypesAvailable())
        {
            // Hush with a beard in his own hair colour, on the page of the faces.
            FLook Man=P->bStreetPair && !IsHush(P->Street) ? P->StreetOtherLook : P->Street;
            Man[Hair]=5;
            Man[Beard]=1;
            P->StreetKey(EKeys::Enter);
            P->WearStreet(Man);
            P->OpenStreetSection(2);
            for (int32 I=0;I<HushFaceCount;++I)
            {
                Shot(*FString::Printf(TEXT("hush-face%d"),P->Street[Face]));
                P->StreetKey(EKeys::Right);
            }
            // Painting the beard leaves the hair alone.
            P->OpenStreetSection(4);
            P->ChooseStreet(BeardColor,9);
            Test.TestTrue(TEXT("beard colour"),P->Street[BeardColor]==9 && P->Street[Hair]==5 && Read()==P->Street);
            Shot(TEXT("hush-beard"));
            P->OpenStreetSection(3);
            P->StreetKey(EKeys::Escape);
        }
        P->ClearStage();
        Test.TestTrue(TEXT("nothing stays"),!P->StreetOther && !P->WardrobeSet && P->Display.IsEmpty());
        Seen->RemoveFromRoot();
        Whole->RemoveFromRoot();
        World->DestroyWorld(false);
        return true;
    }
};

// Needs -RavenShots=<folder>, which keeps it away from the profile of the player.
bool FShadyportWardrobeShotTest::RunTest(const FString&)
{
    FString Folder;
    if (!FParse::Value(FCommandLine::Get(),TEXT("RavenShots="),Folder) || !ShadyportStreet::HushAvailable() || !ShadyportStreet::RavenAvailable())
    {
        AddInfo(TEXT("Skipped: no test folder or no characters on this PC"));
        return true;
    }
    return FShadyportWardrobeShot::Run(*this,Folder);
}
#endif
