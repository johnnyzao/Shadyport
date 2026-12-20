#include "ShadyportSCView.h"
#include "ShadyportAdminMenu.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportEstaleiro.h"
#include "ShadyportHomeMode.h"
#include "ShadyportPremiumStore.h"
#include "../Commerce/ShadyportLocalCommerce.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PreviewScene.h"
#include "TimerManager.h"

namespace ShadyportSCView
{
namespace
{
    int32 DesignFor(int32 Id)
    {
        if (Id>=0 && Id<ShadyportSC::CosmeticCount)
            for (int32 I=0;I<Estaleiro::Count;++I)
                if (FCString::Strcmp(Estaleiro::Designs[I].Name,ShadyportSC::Products()[Id].Weapon)==0) return I;
        return INDEX_NONE;
    }

    // Only the colour multiplier changes. Keep each weapon's normal, roughness,
    // metal, lens and UVs. No change to the mesh, attachment or gameplay model.
    void Finish(UStaticMeshComponent& Mesh,int32 Id)
    {
        static const FLinearColor Tints[]={
            {4.5f,2.1f,.58f},{.9f,2.4f,5.f},{4.2f,.55f,.34f},
            {1.1f,3.8f,.55f},{3.6f,.68f,4.7f},{4.5f,1.3f,.32f}
        };
        static_assert(UE_ARRAY_COUNT(Tints)==ShadyportSC::CosmeticCount);
        if (!Mesh.GetStaticMesh() || !Mesh.GetNumMaterials()) return;
        auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Equipamento/Armas/M_MareFinish.M_MareFinish"));
        if (!Base) return;
        const TCHAR* Weapon=Estaleiro::IdForName(ShadyportSC::Products()[Id].Weapon);
        auto* Paint=UMaterialInstanceDynamic::Create(Base,&Mesh);
        for (const TCHAR* Map:{TEXT("BaseColor"),TEXT("Normal"),TEXT("RM")})
        {
            const FString Path=FString::Printf(TEXT("/Game/Shadyport/Equipamento/Armas/%s/T_%s_%s.T_%s_%s"),Weapon,Weapon,Map,Weapon,Map);
            auto* Texture=LoadObject<UTexture2D>(nullptr,*Path);
            if (!Texture) return;
            Paint->SetTextureParameterValue(FName(Map),Texture);
        }
        Paint->SetVectorParameterValue(TEXT("Finish"),Tints[Id]);
        Mesh.SetMaterial(0,Paint);
    }

    class FInspection final : public FPreviewScene
    {
        UStaticMeshComponent* Model;
        USceneCaptureComponent2D* Lens;
        int32 LastId=INDEX_NONE;
        bool Original=false;
        float Angle=0,Scale=0;
        int32 Refresh=0;
        double RefreshAt=0;
    public:
        FInspection() : FPreviewScene(ConstructionValues().SetEditor(false).SetTransactional(false)
            .AllowAudioPlayback(false).SetForceMipsResident(true))
        {
            GetWorld()->SetShouldTick(false);
            SetLightBrightness(7.f);
            SetLightDirection(FRotator(-36,65,0));
            Model=NewObject<UStaticMeshComponent>(GetTransientPackage(),NAME_None,RF_Transient);
            Model->SetMobility(EComponentMobility::Movable);
            Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            AddComponent(Model,FTransform::Identity);
            Lens=NewObject<USceneCaptureComponent2D>(GetTransientPackage(),NAME_None,RF_Transient);
            Lens->bCaptureEveryFrame=false;
            Lens->bCaptureOnMovement=false;
            Lens->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
            Lens->FOVAngle=32;
            Lens->ShowFlags.SetMotionBlur(false);
            Lens->ShowFlags.SetTemporalAA(false);
            Lens->ShowFlags.SetLumenGlobalIllumination(false);
            auto& Grade=Lens->PostProcessSettings;
            Grade.bOverride_AutoExposureMethod=true;
            Grade.AutoExposureMethod=AEM_Manual;
            Grade.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
            Grade.AutoExposureApplyPhysicalCameraExposure=false;
            Grade.bOverride_AutoExposureBias=true;
            Grade.AutoExposureBias=0;
            Lens->PostProcessBlendWeight=1;
            auto* Image=NewObject<UTextureRenderTarget2D>(Lens,NAME_None,RF_Transient);
            Image->RenderTargetFormat=RTF_RGBA8_SRGB;
            Image->InitAutoFormat(1120,430);
            Image->UpdateResourceImmediate(true);
            Lens->TextureTarget=Image;
            AddComponent(Lens,FTransform::Identity);
        }

        UTexture* Render(int32 Id,float Yaw,float Zoom,bool bOriginal)
        {
            if (Id!=LastId || Original!=bOriginal)
            {
                const int32 Design=DesignFor(Id);
                if (Design==INDEX_NONE) return nullptr;
                auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Estaleiro::Designs[Design].MeshPath());
                if (!Mesh) return nullptr;
                Model->EmptyOverrideMaterials();
                Model->SetStaticMesh(Mesh);
                if (!bOriginal) Finish(*Model,Id);
                LastId=Id;
                Original=bOriginal;
                Refresh=12;
            }
            if (Refresh>0 || Angle!=Yaw || Scale!=Zoom || FPlatformTime::Seconds()>=RefreshAt)
            {
                RefreshAt=FPlatformTime::Seconds()+.5;
                Angle=Yaw;
                Scale=Zoom;
                const auto Bounds=Model->GetStaticMesh()->GetBounds();
                const float Width=FMath::Max(float(Bounds.BoxExtent.X),float(Bounds.BoxExtent.Z)*2.61f);
                const FRotator Rotation(0,Yaw,0);
                Model->SetWorldLocationAndRotation(-Rotation.RotateVector(Bounds.Origin),Rotation);
                Lens->SetWorldLocationAndRotation(FVector(0,-Width*4.8f/FMath::Clamp(Zoom,.7f,2.f),0),FRotator(0,90,0));
                GetWorld()->SendAllEndOfFrameUpdates();
                Lens->CaptureScene();
                if (Refresh>0) --Refresh;
            }
            return Lens->TextureTarget;
        }
    };
    TUniquePtr<FInspection> Scene;
    int32 TrialId(const UWorld& World)
    {
        return World.GetNetMode()==NM_Standalone && World.GetMapName().EndsWith(TEXT("TestZone"))
            ? FCString::Atoi(World.URL.GetOption(TEXT("SCTrial="),TEXT("-1"))) : INDEX_NONE;
    }
}

UTexture* Preview(APlayerController&,int32 Id,float Yaw,float Zoom,bool bOriginal)
{
    if (!FApp::CanEverRender()) return nullptr;
    if (!Scene) Scene=MakeUnique<FInspection>();
    return Scene->Render(Id,Yaw,Zoom,bOriginal);
}

void Clear() { Scene.Reset(); }

void Trial(APlayerController& PC,int32 Id)
{
    if (DesignFor(Id)==INDEX_NONE || PC.GetNetMode()!=NM_Standalone) return;
    Clear();
    UGameplayStatics::OpenLevel(&PC,TEXT("/Game/Shadyport/Maps/TestZone"),true,
        FString::Printf(TEXT("Admin?Parque?Profile=1?Kit?SCTrial=%d"),Id));
}

void BeginTrial(AShadyportPlayerController& PC)
{
    const int32 Id=TrialId(*PC.GetWorld());
    const int32 Design=DesignFor(Id);
    if (Design==INDEX_NONE) return;
    FTimerHandle Timer;
    PC.GetWorldTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(&PC,[&PC,Design,Id]()
    {
        auto* Runner=Cast<AShadyportCharacter>(PC.GetPawn());
        if (Runner && PC.FieldReady() && PC.EquipTestZoneItem(*Runner,Design))
        {
            PC.CityNotice(TEXT("Store trial · Esc to return"));
            UE_LOG(LogTemp,Display,TEXT("SC_TRIAL id=%d design=%d"),Id,Design);
        }
        else if (PC.GetWorld()->GetTimeSeconds()<20) BeginTrial(PC);
        else PC.CityNotice(TEXT("Trial unavailable · Esc to return"));
    }),.35f,false);
}

bool Shortcut(AShadyportPlayerController& PC,FKey Key)
{
    if (Key!=EKeys::Escape && Key!=EKeys::F6) return false;
    if (PC.Trading() || PC.FieldOpen() || PC.SettingsOpen() || PC.MapOpen() ||
        (PC.Admin && PC.Admin->bOpen) || PC.GetNetMode()!=NM_Standalone) return false;
    const int32 Id=TrialId(*PC.GetWorld());
    if (Key==EKeys::Escape && DesignFor(Id)!=INDEX_NONE)
    {
        UGameplayStatics::OpenLevel(&PC,TEXT("/Game/Shadyport/Maps/Menu"),true,FString::Printf(TEXT("SCBack=%d"),Id));
        return true;
    }
    const auto* Home=PC.GetWorld()->GetAuthGameMode<AShadyportHomeMode>();
    if (Key!=EKeys::F6 || !Home || Home->Bunker.Modal() || PC.bShowMouseCursor) return false;
    if (auto* Runner=Cast<AShadyportCharacter>(PC.GetPawn())) Runner->SuspendMatchInput();
    PC.FlushPressedKeys();
    ShadyportPremiumStore::Open(PC);
    return true;
}

void Dress(UStaticMeshComponent& Part,int32 Design,bool bLocal)
{
    if (!bLocal || Part.GetWorld()->GetNetMode()==NM_DedicatedServer) return;
    static const FName Applied(TEXT("SCFinish"));
    if (Part.ComponentTags.Remove(Applied)>0) Part.SetMaterial(0,nullptr);
    if (Design==INDEX_NONE) return;
    const int32 TrialProduct=TrialId(*Part.GetWorld());
    for (int32 Id=0;Id<ShadyportSC::CosmeticCount;++Id)
    {
        if (DesignFor(Id)!=Design) continue;
        if (TrialProduct==Id || ShadyportSC::Get().Equipped(Id))
        {
            Finish(Part,Id);
            Part.ComponentTags.AddUnique(Applied);
        }
        break;
    }
}
}
