#include "ShadyportRunnerAppearance.h"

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
            static const bool bRequested=FParse::Param(FCommandLine::Get(),TEXT("ShadyportAtelier"));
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
            constexpr auto Key=TEXT("Shadyport.Atelier");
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
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_ATELIER revision=%d active=%d head=%.2f"),Revision,int32(Active),HeadScale);
        }
    };
    FStudy Study;
    const FName AppearanceTag(TEXT("ShadyportRunnerAppearance"));
}

void ShadyportRunnerAppearance::UpdateOwnerVisibility(USkeletalMeshComponent& Rig)
{
    for (USceneComponent* Child : Rig.GetAttachChildren())
        if (auto* Part=Cast<UPrimitiveComponent>(Child); Part &&
            (Part->ComponentHasTag(TEXT("ShadyportWearPack")) || Part->ComponentHasTag(TEXT("ShadyportStreetWorn"))))
            Part->SetOwnerNoSee(Rig.bOwnerNoSee);
}

int32 ShadyportRunnerAppearance::Atelier(UCameraComponent* Camera)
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
