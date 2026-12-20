#include "ShadyportStudio.h"
#include "ShadyportFieldInventoryUI.h"
#include "ShadyportCaldeira.h"
#include "ShadyportCar.h"
#include "ShadyportEstaleiro.h"
#include "ShadyportPlate.h"
#include "ShadyportShapes.h"
#include "ShadyportTrade.h"
#include "Async/Async.h"
#include "Engine/Texture2D.h"
#include "Misc/FileHelper.h"
#include "UObject/StrongObjectPtr.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Components/RectLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Containers/Ticker.h"
#include "Engine/AssetManager.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CoreDelegates.h"
#include "PreviewScene.h"
#include "TextureResource.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#include "HAL/IConsoleManager.h"
#endif

namespace ShadyportStudio
{
    namespace
    {
        constexpr int32 Width=1536,Height=960;          // the negative, reduced four times for a card
        constexpr int32 CardWidth=480,CardHeight=300;
        constexpr int32 PortraitWidth=768,PortraitHeight=480;
        constexpr int32 Shelf=72;                       // cards kept, about 40 MB
        constexpr float Size=100.f;                     // every subject is scaled to this radius
        constexpr float Lens=24.f,Rise=13.f,Margin=.86f;

        // A garage portrait is a print of the same studio shot. Avoid spawning a
        // live car (including its damage panels and engine) for every visible card.
        // Fall back to the studio for new models or a missing/corrupt print.
#if WITH_EDITOR
        bool bPrintingGarage=false;
#endif
        struct FGaragePrint
        {
            TFuture<TArray<uint8>> Read;
            TStrongObjectPtr<UTexture2D> Image;
            bool bFailed=false;
        };

        EState GaragePhoto(int32 Index,UTexture*& Out)
        {
#if WITH_EDITOR
            if (bPrintingGarage) return EState::Missing;
#endif
            static TMap<int32,FGaragePrint> Prints;
            static bool bClosed=false;
            if (bClosed || !FApp::CanEverRender() || IsRunningDedicatedServer()) return EState::Missing;
            if (Prints.IsEmpty())
                FCoreDelegates::OnEnginePreExit.AddLambda([]{ bClosed=true; Prints.Reset(); });
            auto& Print=Prints.FindOrAdd(Index);
            if (Print.bFailed) return EState::Missing;
            if (!Print.Image.IsValid())
            {
                if (!Print.Read.IsValid())
                {
                    const FString Path=FPaths::ProjectContentDir()/TEXT("Shadyport/Frota/Studio")/FString::Printf(TEXT("car%d.bgra"),Index);
                    Print.Read=Async(EAsyncExecution::ThreadPool,[Path]()
                    {
                        TArray<uint8> Bytes;
                        if (!FFileHelper::LoadFileToArray(Bytes,*Path)) Bytes.Reset();
                        return Bytes;
                    });
                }
                if (!Print.Read.IsReady()) return EState::Waiting;
                const auto Bytes=Print.Read.Consume();
                if (Bytes.Num()==PortraitWidth*PortraitHeight*4)
                    Print.Image.Reset(UTexture2D::CreateTransient(PortraitWidth,PortraitHeight,PF_B8G8R8A8,NAME_None,
                        TConstArrayView64<uint8>(Bytes.GetData(),Bytes.Num())));
                if (!Print.Image.IsValid()) { Print.bFailed=true; return EState::Missing; }
                Print.Image->SRGB=true;
                Print.Image->Filter=TF_Bilinear;
                Print.Image->AddressX=Print.Image->AddressY=TA_Clamp;
                Print.Image->UpdateResource();
            }
            Out=Print.Image.Get();
            return EState::Ready;
        }

        struct FPrint
        {
            TObjectPtr<UTextureRenderTarget2D> Image;
            uint64 Used=0;
            bool bMissing=false;
        };

        class FStudio : public FPreviewScene
        {
        public:
            TMap<FString,FPrint> Prints;
            TArray<FSubject> Queue;
            FSubject Focus;
            FString PortraitKey;
            TObjectPtr<UTextureRenderTarget2D> Negative,PortraitImage;

            FStudio() : FPreviewScene(ConstructionValues().SetEditor(false).SetTransactional(false)
                .SetCreateDefaultLighting(false).AllowAudioPlayback(false).SetForceMipsResident(true))
            {
                // The game engine would otherwise tick this world with the match.
                GetWorld()->SetShouldTick(false);
                Negative=Target(Width,Height,true);
                PortraitImage=Target(PortraitWidth,PortraitHeight,false);
                Build();
                Ticker=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateRaw(this,&FStudio::Tick));
            }
            virtual ~FStudio() override { FTSTicker::GetCoreTicker().RemoveTicker(Ticker); }

            virtual void AddReferencedObjects(FReferenceCollector& Collector) override
            {
                FPreviewScene::AddReferencedObjects(Collector);
                for (auto& Print:Prints) Collector.AddReferencedObject(Print.Value.Image);
                Collector.AddReferencedObject(Negative);
                Collector.AddReferencedObject(PortraitImage);
            }
            virtual FString GetReferencerName() const override { return TEXT("ShadyportStudio"); }

            static UTextureRenderTarget2D* Target(int32 W,int32 H,bool bMips)
            {
                auto* Image=NewObject<UTextureRenderTarget2D>(GetTransientPackage(),NAME_None,RF_Transient);
                Image->RenderTargetFormat=RTF_RGBA8_SRGB;
                Image->ClearColor=FLinearColor::Black;
                Image->bAutoGenerateMips=bMips;
                Image->Filter=bMips ? TF_Trilinear : TF_Bilinear;
                Image->AddressX=Image->AddressY=TA_Clamp;
                Image->InitAutoFormat(W,H);
                Image->UpdateResourceImmediate(true);
                return Image;
            }

        private:
            FTSTicker::FDelegateHandle Ticker;
            USceneCaptureComponent2D* Camera=nullptr;
            TWeakObjectPtr<AActor> Model;
            TSharedPtr<FStreamableHandle> Loading;
            FSubject Subject;
            bool bBusy=false,bPortrait=false;
            int32 Frames=0;
            double Since=0;

            void Lamp(USpotLightComponent* Light,FVector At,uint32 Color,float Candela,float Cone,float Softness,bool bShadow)
            {
                Light->SetMobility(EComponentMobility::Movable);
                Light->IntensityUnits=ELightUnits::Candelas;
                Light->Intensity=Candela;
                Light->LightColor=FColor(Color>>16,(Color>>8)&255,Color&255);
                Light->OuterConeAngle=Cone;
                Light->InnerConeAngle=Cone*.35f;
                Light->SourceRadius=Softness;
                Light->AttenuationRadius=3000;
                Light->CastShadows=bShadow;
                AddComponent(Light,FTransform((FVector(0,0,-10)-At).Rotation(),At));
            }

            void Build()
            {
                // Cobalt floor that falls off into the dark, like the wall behind the cylinder of the menu.
                auto* Floor=NewObject<UStaticMeshComponent>(GetTransientPackage(),NAME_None,RF_Transient);
                Floor->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
                if (auto* Clay=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Palette/M_Clay.M_Clay")))
                {
                    auto* Paint=UMaterialInstanceDynamic::Create(Clay,Floor);
                    Paint->SetVectorParameterValue(TEXT("Tint"),FLinearColor::FromSRGBColor(FColor(0x34,0x4A,0x66)));
                    Floor->SetMaterial(0,Paint);
                }
                Floor->SetCastShadow(false);
                AddComponent(Floor,FTransform(FQuat::Identity,FVector::ZeroVector,FVector(90,90,1)));
                const auto Spot=[] { return NewObject<USpotLightComponent>(GetTransientPackage(),NAME_None,RF_Transient); };
                // The camera looks from +X. Warm key on the left, gold edge behind and a cool fill.
                Lamp(Spot(),{330,-300,430},0xFFF3E0,250,34,46,true);
                Lamp(Spot(),{-340,330,300},0xFFC46A,330,40,24,false);
                Lamp(Spot(),{-300,-360,210},0x9CC8FF,170,40,24,false);
                Lamp(Spot(),{420,360,160},0xD6E4F5,95,46,60,false);

                Camera=NewObject<USceneCaptureComponent2D>(GetTransientPackage(),NAME_None,RF_Transient);
                Camera->bCaptureEveryFrame=false;
                Camera->bCaptureOnMovement=false;
                Camera->bAlwaysPersistRenderingState=true;
                Camera->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
                Camera->TextureTarget=Negative;
                Camera->FOVAngle=Lens;
                auto& Show=Camera->ShowFlags;
                Show.SetMotionBlur(false);
                Show.SetTemporalAA(false);
                Show.SetAntiAliasing(true);
                Show.SetLumenGlobalIllumination(false);
                Show.SetLumenReflections(false);
                Show.SetEyeAdaptation(true);
                Show.SetFog(false);
                Show.SetAtmosphere(false);
                Show.SetDepthOfField(false);
                Show.SetLensFlares(false);
                auto& Grade=Camera->PostProcessSettings;
                Camera->PostProcessBlendWeight=1;
                Grade.bOverride_AutoExposureMethod=true;
                Grade.AutoExposureMethod=AEM_Manual;
                Grade.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
                Grade.AutoExposureApplyPhysicalCameraExposure=false;
                Grade.bOverride_AutoExposureBias=true;
                Grade.AutoExposureBias=0;
                Grade.bOverride_VignetteIntensity=true;
                Grade.VignetteIntensity=.55f;
                Grade.bOverride_AmbientOcclusionIntensity=true;
                Grade.AmbientOcclusionIntensity=.6f;
                Grade.bOverride_BloomIntensity=true;
                Grade.BloomIntensity=.2f;
                AddComponent(Camera,FTransform::Identity);
            }

            AActor* Anchor()
            {
                auto* Actor=GetWorld()->SpawnActor<AActor>();
                auto* Root=NewObject<USceneComponent>(Actor);
                Actor->SetRootComponent(Root);
                Root->RegisterComponent();
                return Actor;
            }

            AActor* Pose()
            {
                if (Subject.Kind==FSubject::Car)
                {
                    auto* Car=GetWorld()->SpawnActor<AShadyportCar>();
                    if (!Car) return nullptr;
                    Car->bEast=Subject.Index==1;
                    // BeginPlay prepares the stationary model, including wheel orientation and paint.
                    Car->SetActorTickEnabled(false);
                    if (!Car->HasActorBegunPlay()) Car->DispatchBeginPlay();
                    if (Subject.Index>1 && !Car->SelectFleetCar(Subject.Index-1)) { Car->Destroy(); return nullptr; }
                    return Car;
                }
                if (Subject.Kind==FSubject::Plate)
                {
                    auto* Plate=GetWorld()->SpawnActor<AShadyportPlate>();
                    if (Plate) Plate->DispatchBeginPlay();
                    return Plate;
                }
                AActor* Actor=Anchor();
                if (Subject.Kind==FSubject::Bag || Subject.Kind==FSubject::Safe)
                {
                    auto* Shape=Subject.Kind==FSubject::Bag ? ShadyportShapes::BagModel(Actor,FVector::ZeroVector) :
                        ShadyportShapes::SafeModel(Actor,FVector::ZeroVector);
                    if (Shape) Shape->AttachToComponent(Actor->GetRootComponent(),FAttachmentTransformRules::KeepWorldTransform);
                    return Actor;
                }
                UObject* Asset=Loading.IsValid() ? Loading->GetLoadedAsset() : nullptr;
                if (!Asset) Asset=FSoftObjectPath(Subject.Path).ResolveObject();
                UMeshComponent* Part=nullptr;
                if (auto* Static=Cast<UStaticMesh>(Asset))
                {
                    auto* C=NewObject<UStaticMeshComponent>(Actor);
                    C->SetStaticMesh(Static);
                    C->SetForcedLodModel(1);
                    Part=C;
                }
                else if (auto* Skin=Cast<USkeletalMesh>(Asset))
                {
                    auto* C=NewObject<USkeletalMeshComponent>(Actor);
                    C->SetSkeletalMesh(Skin);
                    C->SetForcedLOD(1);
                    Part=C;
                }
                if (!Part) { Actor->Destroy(); return nullptr; }
                Part->SetupAttachment(Actor->GetRootComponent());
                Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Part->RegisterComponent();
                return Actor;
            }

            // Three-quarter view. Firearms and flat things show their long side, the rest its front.
            float Turn(const FVector& Extent) const
            {
                if (Subject.Kind==FSubject::Car) return 38;
                if (Subject.Kind==FSubject::Plate) return 148; // its face looks the other way
                if (Subject.Path.Contains(TEXT("/Estaleiro/"))) return -62;
                // Printed or dished on one side only, modelled facing away from the camera.
                if (Subject.Path.Contains(TEXT("Nota"))) return 118;
                if (Subject.Path.Contains(TEXT("MareWheel"))) return Extent.X>Extent.Y ? 118 : 208;
                if (Cast<USkeletalMesh>(FSoftObjectPath(Subject.Path).ResolveObject())) return 66;
                if (Extent.X>Extent.Y*2.2f) return -62;
                if (Extent.Y>Extent.X*2.2f) return 28;
                return -32;
            }

            bool Frame(AActor& Actor)
            {
                FBox Box(ForceInit);
                Actor.ForEachComponent<UMeshComponent>(false,[&](UMeshComponent* Part)
                {
                    Part->SetTextureForceResidentFlag(true);
                    if (Part->IsVisible() && Part->IsRegistered()) Box+=Part->CalcBounds(Part->GetComponentTransform()).GetBox();
                });
                if (!Box.IsValid || Box.GetExtent().GetMax()<.01) return false;
                // The flash of the intro is pure light and only shows while it is animated.
                if (Subject.Path.Contains(TEXT("SM_Clarao"))) return false;
                const float Scale=Size/Box.GetExtent().Size();
                const FVector Extent=Box.GetExtent()*Scale;
                // Centre the subject over the floor and turn it, so that light and camera never move.
                const FQuat Spin(FVector::UpVector,-FMath::DegreesToRadians(Turn(Extent)));
                const FVector Foot(Box.GetCenter().X,Box.GetCenter().Y,Box.Min.Z);
                const FVector Origin=Actor.GetActorLocation();
                Actor.SetActorScale3D(Actor.GetActorScale3D()*Scale);
                Actor.SetActorRotation(Spin*Actor.GetActorQuat());
                Actor.SetActorLocation(Spin.RotateVector((Origin-Foot)*Scale)+FVector(0,0,.3f));

                const FVector Middle(0,0,Extent.Z);
                const FRotator Look(-Rise,180,0);
                const FVector Ahead=Look.Vector(),Right=FRotationMatrix(Look).GetUnitAxis(EAxis::Y),Up=FRotationMatrix(Look).GetUnitAxis(EAxis::Z);
                const double Across=FMath::Tan(FMath::DegreesToRadians(Lens*.5))*Margin,Tall=Across*Height/Width;
                double Far=0;
                for (int32 I=0;I<8;++I)
                {
                    const FVector Corner=Spin.RotateVector(FVector(I&1 ? 1 : -1,I&2 ? 1 : -1,I&4 ? 1 : -1)*Extent);
                    Far=FMath::Max3(Far,FMath::Abs(Corner.Dot(Right))/Across-Corner.Dot(Ahead),FMath::Abs(Corner.Dot(Up))/Tall-Corner.Dot(Ahead));
                }
                Camera->SetWorldLocationAndRotation(Middle-Ahead*Far,Look);
                return true;
            }

            void Develop(UTextureRenderTarget2D* Paper)
            {
                auto* Resource=Paper->GameThread_GetRenderTargetResource();
                if (!Resource || !Negative->GetResource()) return;
                FCanvas Canvas(Resource,nullptr,GetWorld(),GetWorld()->GetFeatureLevel());
                FCanvasTileItem Tile(FVector2D::ZeroVector,Negative->GetResource(),FVector2D(Paper->SizeX,Paper->SizeY),
                    FVector2D::ZeroVector,FVector2D(1,1),FLinearColor::White);
                // Developed over the night of the menus, so the blacks of every picture are cobalt.
                Canvas.Clear(FLinearColor::FromSRGBColor(FColor(0x0F,0x1D,0x31)));
                Tile.BlendMode=SE_BLEND_Additive;
                Canvas.DrawItem(Tile);
                Canvas.Flush_GameThread();
            }

            void Finish(bool bOk)
            {
                const FString Key=Subject.Key();
                if (bOk && bPortrait)
                {
                    Develop(PortraitImage);
                    PortraitKey=Key;
                }
                auto& Print=Prints.FindOrAdd(Key);
                Print.bMissing=!bOk;
                if (bOk && !Print.Image)
                {
                    // Reuse the paper of the card that has been out of sight for longest.
                    int32 Count=0;
                    FString Oldest;
                    uint64 Age=MAX_uint64;
                    for (const auto& Other:Prints)
                    {
                        if (!Other.Value.Image) continue;
                        ++Count;
                        if (Other.Value.Used<Age) { Age=Other.Value.Used; Oldest=Other.Key; }
                    }
                    if (Count>=Shelf && Age+2<GFrameCounter) { Prints[Key].Image=Prints[Oldest].Image; Prints.Remove(Oldest); }
                    auto& Mine=Prints[Key];
                    if (!Mine.Image) Mine.Image=Target(CardWidth,CardHeight,false);
                    Mine.Used=GFrameCounter;
                    Develop(Mine.Image);
                }
                UE_LOG(LogTemp,Log,TEXT("SHADYPORT_PHOTO %s %s ms=%.0f"),bOk ? TEXT("ready") : TEXT("missing"),*Key,(FPlatformTime::Seconds()-Since)*1000);
                if (Model.IsValid()) Model->Destroy();
                Model.Reset();
                Loading.Reset();
                bBusy=false;
            }

            bool Tick(float)
            {
                if (!bBusy)
                {
                    // The detail panel first, then the cards in the order they were asked for.
                    if (Focus.Kind!=FSubject::None && Focus.Key()!=PortraitKey) { Subject=Focus; bPortrait=true; }
                    else
                    {
                        // Cards scrolled past without being photographed give way.
                        Queue.RemoveAll([this](const FSubject& S){ const auto* P=Prints.Find(S.Key()); return !P || P->Image || P->bMissing || P->Used+4<GFrameCounter; });
                        if (Queue.IsEmpty()) return true;
                        Subject=Queue[0];
                        Queue.RemoveAt(0);
                        bPortrait=false;
                    }
                    bBusy=true;
                    Frames=0;
                    Since=FPlatformTime::Seconds();
                    if (Subject.Kind==FSubject::Mesh)
                        Loading=UAssetManager::GetStreamableManager().RequestAsyncLoad(FSoftObjectPath(Subject.Path),FStreamableDelegate(),FStreamableManager::AsyncLoadHighPriority);
                }
                if (!Model.IsValid())
                {
                    if (Loading.IsValid() && !Loading->HasLoadCompleted()) return true;
#if WITH_EDITOR
                    // Async loading can finish before the mesh compiler. Registering a
                    // preview component then forces the game thread to wait for the build.
                    if (Subject.Kind==FSubject::Mesh)
                    {
                        UObject* Asset=Loading.IsValid() ? Loading->GetLoadedAsset() : nullptr;
                        if (!Asset) Asset=FSoftObjectPath(Subject.Path).ResolveObject();
                        if (const auto* MeshAsset=Cast<UStaticMesh>(Asset); MeshAsset && MeshAsset->IsCompiling())
                            return true;
                    }
#endif
                    Model=Pose();
                    if (!Model.IsValid() || !Frame(*Model)) { if (bPortrait) Focus={}; Finish(false); }
                    return true;
                }
                const double Wait=FPlatformTime::Seconds()-Since;
#if WITH_EDITOR
                // In development a material may still be compiling. A packaged game has them all.
                if (Wait<25 && GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { Frames=0; return true; }
#endif
                if (Frames==1 && Wait<1.5 && Streaming()) return true;
                // Two exposures settle the persistent state of the capture, the last one is printed.
                Camera->CaptureScene();
                if (++Frames>=3) Finish(true);
                return true;
            }

            bool Streaming() const
            {
                bool bWaiting=false;
                Model->ForEachComponent<UMeshComponent>(false,[&](UMeshComponent* Part)
                {
                    TArray<UTexture*> Used;
                    Part->GetUsedTextures(Used,GetCachedScalabilityCVars().MaterialQualityLevel);
                    for (auto* Texture:Used)
                        if (auto* Stream=Cast<UStreamableRenderAsset>(Texture)) bWaiting|=Stream->IsStreamable() && !Stream->IsFullyStreamedIn();
                });
                return bWaiting;
            }
        };

        TUniquePtr<FStudio> Studio;
        FStudio* Open()
        {
            static bool bClosed=false;
            if (bClosed || !FApp::CanEverRender() || IsRunningDedicatedServer()) return nullptr;
            if (!Studio)
            {
                Studio=MakeUnique<FStudio>();
                FCoreDelegates::OnEnginePreExit.AddLambda([]{ bClosed=true; Studio.Reset(); });
            }
            return Studio.Get();
        }
    }

    FString FSubject::Key() const
    {
        return Kind==Mesh || Kind==Card ? Path : FString::Printf(TEXT("#%d.%d"),int32(Kind),Index);
    }

    FSubject Mesh(const FString& Path)
    {
        if (Path.IsEmpty()) return {};
        // One key for a model, however its path was written.
        return {FSubject::Mesh,Path.Contains(TEXT(".")) ? Path : Path+TEXT(".")+FPaths::GetBaseFilename(Path),0};
    }

    FSubject Weapon(int32 Design)
    {
        return Design>=0 && Design<Estaleiro::Count ? Mesh(Estaleiro::Designs[Design].MeshPath()) : FSubject();
    }

    FSubject Utility(int32 Kind)
    {
        const FString Path=ShadyportFieldInventoryUI::GrenadePicturePath(Kind,true);
        return Path.IsEmpty() ? FSubject() : Card(Path);
    }

    FSubject Gear(int32 Id)
    {
        using namespace ShadyportTrade;
        if (Id==Plate) return Card(TEXT("/Game/Shadyport/Equipamento/Bastilha/T_Supply_Bastilha_Card.T_Supply_Bastilha_Card"));
        if (Id==Estiva)
            return Card(TEXT("/Game/Shadyport/Equipamento/Estiva/HD/T_Supply_Estiva_Card.T_Supply_Estiva_Card"));
        // The medical HD items use their neutral Sombra cards (Assets/Equipamento/Medicos/Icones2D).
        if (Id==Posto || Id==Seringa || Id==Pills)
        {
            const TCHAR* Name=Id==Posto ? TEXT("Posto") : Id==Seringa ? TEXT("Seringa") : TEXT("Pills");
            return Card(FString::Printf(TEXT("/Game/Shadyport/Equipamento/Medicos/Icones2D/T_Supply_%s_Card.T_Supply_%s_Card"),Name,Name));
        }
        if (Id==Cocaine) return Mesh(TEXT("/Game/Shadyport/Equipamento/Cocaine/SM_Cocaine.SM_Cocaine"));
        if (Id>=Bica && Id<=Calafate)
        {
            const int32 Rarity=ShadyportFieldGrid::Describe(uint8(Id)).Rarity;
            return Card(FString::Printf(TEXT("/Game/Shadyport/Equipamento/Saco/T_Duffel_%d.T_Duffel_%d"),Rarity,Rarity));
        }
        // In the order of the shop. The originals are the approved pieces of Assets/Equipamento.
        constexpr const TCHAR* Models[]={TEXT("Lota"),TEXT("Barra"),TEXT("Turno"),TEXT("Cabrestante"),TEXT("Azulejo"),
            TEXT("Fonia"),TEXT("Navegante"),TEXT("Macaco"),TEXT("Cantaro"),TEXT("Penso"),TEXT("Lata"),TEXT("Socorro"),TEXT("Bule")};
        const int32 At=Id-Lota;
        if (At<0 || At>=UE_ARRAY_COUNT(Models)) return {};
        return Mesh(FString::Printf(TEXT("/Game/Shadyport/Equipamento/SM_%s.SM_%s"),Models[At],Models[At]));
    }

    EState Photo(const FSubject& Subject,UTexture*& Out)
    {
        Out=nullptr;
        if (Subject.Kind==FSubject::Pouch)
        {
            Out=ShadyportFieldInventoryUI::PouchPicture(Subject.Index);
            return Out ? EState::Ready : EState::Missing;
        }
        if (Subject.Kind==FSubject::Cash)
        {
            Out=ShadyportFieldInventoryUI::CashPicture(Subject.Index);
            return Out ? EState::Ready : EState::Missing;
        }
        if (Subject.Kind==FSubject::Ammo)
        {
            Out=ShadyportFieldInventoryUI::AmmoPicture(Subject.Index,true);
            return Out ? EState::Ready : EState::Missing;
        }
        if (Subject.Kind==FSubject::Card)
        {
            static TMap<FString,TWeakObjectPtr<UTexture2D>> Cards;
            auto& Entry=Cards.FindOrAdd(Subject.Path);
            if (!Entry.IsValid()) Entry=LoadObject<UTexture2D>(nullptr,*Subject.Path,nullptr,LOAD_NoWarn|LOAD_Quiet);
            Out=Entry.Get();
            return Out ? EState::Ready : EState::Missing;
        }
        if (Subject.Kind==FSubject::Car)
        {
            const auto State=GaragePhoto(Subject.Index,Out);
            if (State!=EState::Missing) return State;
        }
        auto* S=Subject.Kind==FSubject::None ? nullptr : Open();
        if (!S) return EState::Missing;
        const FString Key=Subject.Key();
        auto* Print=S->Prints.Find(Key);
        const bool bAway=Print && !Print->Image && !Print->bMissing && Print->Used+4<GFrameCounter;
        if (!Print) Print=&S->Prints.Add(Key);
        if (bAway || (!Print->Used && !Print->Image)) S->Queue.Add(Subject);
        Print->Used=GFrameCounter;
        Out=Print->Image;
        return Out ? EState::Ready : Print->bMissing ? EState::Missing : EState::Waiting;
    }

    EState Portrait(const FSubject& Subject,UTexture*& Out)
    {
        // The card is a good stand-in until the larger print is ready.
        const EState State=Photo(Subject,Out);
        if (State==EState::Missing || Subject.Kind==FSubject::Cash || Subject.Kind==FSubject::Ammo ||
            Subject.Kind==FSubject::Pouch || Subject.Kind==FSubject::Card || (Subject.Kind==FSubject::Car &&
            (State==EState::Waiting || Cast<UTexture2D>(Out)))) return State;
        auto* S=Open();
        S->Focus=Subject;
        if (S->PortraitKey==Subject.Key()) { Out=S->PortraitImage; return EState::Ready; }
        return State;
    }

#if WITH_EDITOR
    // Run in a fresh -game session with -ExecCmds="Shadyport.PrintGarage".
    // Inspect the output before replacing the packaged prints in Frota/Studio.
    static FAutoConsoleCommand PrintGarage(TEXT("Shadyport.PrintGarage"),TEXT("Save garage portraits to output"),
        FConsoleCommandDelegate::CreateLambda([]
        {
            if (bPrintingGarage || !FApp::CanEverRender()) return;
            bPrintingGarage=true;
            const FString Folder=FPaths::ProjectDir()/TEXT("output")/(TEXT("garage-")+FGuid::NewGuid().ToString());
            FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Folder,Id=0,Frames=0](float) mutable
            {
                UTexture* Image=nullptr;
                const auto State=Portrait(Car(Id),Image);
                if (State!=EState::Missing && ++Frames<1200)
                {
                    if (State!=EState::Ready || !Image || Image->GetSurfaceWidth()!=PortraitWidth) return true;
                    auto* Target=CastChecked<UTextureRenderTarget2D>(Image);
                    TArray<FColor> Pixels;
                    if (Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels) &&
                        FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(Pixels.GetData()),
                            Pixels.Num()*sizeof(FColor)),*(Folder/FString::Printf(TEXT("car%d.bgra"),Id))))
                    {
                        Frames=0;
                        if (++Id<=AShadyportCar::LastGarageCar+1) return true;
                        UE_LOG(LogTemp,Display,TEXT("Garage prints saved in %s"),*Folder);
                        bPrintingGarage=false;
                        return false;
                    }
                }
                UE_LOG(LogTemp,Error,TEXT("Garage print failed for car %d"),Id);
                bPrintingGarage=false;
                return false;
            }));
        }));
#endif

    int32 Pending() { return Studio ? Studio->Queue.Num() : 0; }
    int32 Stored()
    {
        int32 N=0;
        if (Studio) for (const auto& Print:Studio->Prints) N+=Print.Value.Image!=nullptr;
        return N;
    }
}
