#include "ShadyportVideo.h"
#include "ShadyportSettings.h"
#include "ShadyportPerformance.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"

namespace ShadyportVideo
{
    using E=EShadyportSetting;
    namespace
    {
        constexpr TCHAR Section[]=TEXT("Shadyport.Video");
        constexpr int32 Caps[]={30,60,75,90,120,144,165,180,240,0};
        constexpr int32 Methods[]={0,1,2,4}; // MSAA requires forward rendering.
        constexpr const TCHAR* Names[]={TEXT("Off"),TEXT("FXAA"),TEXT("TAA"),TEXT("TSR")};
        constexpr const TCHAR* Levels[]={TEXT("Low##quality"),TEXT("Medium"),TEXT("High##quality"),TEXT("Epic##quality")};
        struct FOption
        {
            const TCHAR* Key;
            const TCHAR* Title;
            int32 Max;
            int32 Value;
        };
        FOption Options[]={
            {TEXT("VSync"),TEXT("Vertical sync (VSync)"),1,0},
            {TEXT("FrameCap"),TEXT("FPS limit"),9,1},
            {TEXT("RenderScale"),TEXT("3D render scale"),10,10},
            {TEXT("HudScale"),TEXT("HUD scale"),6,4},
            {TEXT("Preset"),TEXT("Overall quality"),3,3},
            {TEXT("Texture"),TEXT("Textures"),3,3},
            {TEXT("Shadow"),TEXT("Shadows"),3,3},
            {TEXT("ViewDistance"),TEXT("View distance"),3,3},
            {TEXT("Reflection"),TEXT("Reflections"),3,3},
            {TEXT("Shading"),TEXT("Lighting and materials"),3,3},
            {TEXT("VisualEffect"),TEXT("Effects"),3,3},
            {TEXT("Foliage"),TEXT("Foliage"),3,3},
            {TEXT("PostProcessing"),TEXT("Post-processing"),3,3},
            {TEXT("AntiAliasing"),TEXT("Anti-aliasing quality"),3,3},
            {TEXT("Method"),TEXT("Anti-aliasing"),3,3},
            {TEXT("Sharpness"),TEXT("3D sharpness"),10,0},
            {TEXT("Blur"),TEXT("Motion blur"),5,0},
            {TEXT("Bloom"),TEXT("Bloom"),1,1},
            {TEXT("Dof"),TEXT("Depth of field"),1,1},
            {TEXT("Anisotropy"),TEXT("Anisotropic filtering"),4,4},
            {TEXT("Statistics"),TEXT("Performance"),2,0},
        };
        static_assert(UE_ARRAY_COUNT(Options)==int32(E::Statistics)+1-int32(E::VSync));
        FOption& Option(E Id) { return Options[int32(Id)-int32(E::VSync)]; }
        int32 Value(E Id) { return Option(Id).Value; }
        bool Ready=false;

        void Set(const TCHAR* Name,float Number)
        {
            if (auto* Var=IConsoleManager::Get().FindConsoleVariable(Name))
                Var->Set(Number,ECVF_SetByGameOverride);
        }

        void Apply(UGameUserSettings& User)
        {
            User.SetVSyncEnabled(Value(E::VSync)!=0);
            User.SetFrameRateLimit(Caps[Value(E::FrameCap)]);
            User.SetResolutionScaleValueEx(50+5*Value(E::RenderScale));
            User.SetTextureQuality(Value(E::Texture));
            User.SetShadowQuality(Value(E::Shadow));
            User.SetViewDistanceQuality(Value(E::ViewDistance));
            User.SetReflectionQuality(Value(E::Reflection));
            User.SetShadingQuality(Value(E::Shading));
            User.SetGlobalIlluminationQuality(Value(E::Shading));
            User.SetVisualEffectQuality(Value(E::VisualEffect));
            User.SetFoliageQuality(Value(E::Foliage));
            User.SetPostProcessingQuality(Value(E::PostProcessing));
            User.SetAntiAliasingQuality(Value(E::AntiAliasing));
            User.ApplyNonResolutionSettings();
            Set(TEXT("r.AntiAliasingMethod"),Methods[Value(E::Method)]);
            Set(TEXT("r.Tonemapper.Sharpen"),Value(E::Sharpness)*.1f);
            Set(TEXT("r.MotionBlurQuality"),Value(E::Blur) ? 3 : 0);
            Set(TEXT("r.MotionBlur.Amount"),Value(E::Blur)*.1f);
            Set(TEXT("r.BloomQuality"),Value(E::Bloom) ? 5 : 0);
            Set(TEXT("r.DepthOfFieldQuality"),Value(E::Dof) ? 2 : 0);
            Set(TEXT("r.MaxAnisotropy"),1<<Value(E::Anisotropy));
        }

        int32 Preset()
        {
            const int32 First=Value(E::Texture);
            for (int32 I=int32(E::Shadow);I<=int32(E::AntiAliasing);++I)
                if (Value(E(I))!=First) return -1;
            return First;
        }
    }

    void Initialize()
    {
        auto* User=GEngine ? GEngine->GetGameUserSettings() : nullptr;
        if (!User || !GConfig || GGameUserSettingsIni.IsEmpty()) return;
        Option(E::VSync).Value=User->IsVSyncEnabled();
        Option(E::Texture).Value=User->GetTextureQuality();
        Option(E::Shadow).Value=User->GetShadowQuality();
        Option(E::ViewDistance).Value=User->GetViewDistanceQuality();
        Option(E::Reflection).Value=User->GetReflectionQuality();
        Option(E::Shading).Value=User->GetShadingQuality();
        Option(E::VisualEffect).Value=User->GetVisualEffectQuality();
        Option(E::Foliage).Value=User->GetFoliageQuality();
        Option(E::PostProcessing).Value=User->GetPostProcessingQuality();
        Option(E::AntiAliasing).Value=User->GetAntiAliasingQuality();
        for (auto& Item : Options)
        {
            GConfig->GetInt(Section,Item.Key,Item.Value,GGameUserSettingsIni);
            Item.Value=FMath::Clamp(Item.Value,0,Item.Max);
        }
        Ready=true;
        Apply(*User);
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_VIDEO loaded hud=%d render=%d aa=%s vsync=%d fps=%d blur=%d"),
            80+5*Value(E::HudScale),50+5*Value(E::RenderScale),Names[Value(E::Method)],
            Value(E::VSync),Caps[Value(E::FrameCap)],10*Value(E::Blur));
    }

    float HudScale() { return .8f+.05f*Value(E::HudScale); }
    int32 Statistics() { return Value(E::Statistics); }
    const TCHAR* Label(E Id) { return Option(Id).Title; }
    bool Enabled(E Id) { return Value(Id)!=0; }
    void Range(E Id,int32& Index,int32& Last)
    {
        Index=Id==E::Preset ? Preset() : Value(Id);
        Last=Option(Id).Max;
    }

    FString Text(E Id)
    {
        const int32 Index=Value(Id);
        switch (Id)
        {
        case E::FrameCap: return Caps[Index] ? FString::FromInt(Caps[Index]) : TEXT("Unlimited");
        case E::RenderScale: return FString::Printf(TEXT("%d%%"),50+5*Index);
        case E::HudScale: return FString::Printf(TEXT("%d%%"),80+5*Index);
        case E::Preset: return Preset()<0 ? TEXT("Custom") : Levels[Preset()];
        case E::Method: return Names[Index];
        case E::Anisotropy: return FString::Printf(TEXT("%d×"),1<<Index);
        case E::Sharpness: return FString::Printf(TEXT("%d%%"),Index*10);
        case E::Statistics: return Index==0 ? TEXT("Off") : Index==1 ? TEXT("FPS") : TEXT("Detailed");
        case E::Blur: return Index ? FString::Printf(TEXT("%d%%"),Index*10) : TEXT("Off");
        default: return Option(Id).Max==1 ? (Index ? TEXT("On") : TEXT("Off")) : Levels[Index];
        }
    }

    bool AtLimit(E Id,int32 Direction)
    {
        const int32 Current=Id==E::Preset ? Preset() : Value(Id);
        return Current==(Direction<0 ? 0 : Option(Id).Max);
    }

    bool Step(E Id,int32 Direction)
    {
        if (!Ready) Initialize();
        auto* User=GEngine ? GEngine->GetGameUserSettings() : nullptr;
        if (!Ready || !User || Id>=E::Count || !Direction) return false;
        auto& Item=Option(Id);
        if (Item.Max==1) Item.Value=1-Item.Value;
        else
        {
            if (AtLimit(Id,Direction)) return false;
            const int32 Start=Id==E::Preset ? Preset() : Item.Value;
            Item.Value=Start<0 ? Value(E::Texture) : FMath::Clamp(Start+Direction,0,Item.Max);
        }
        if (Id==E::Preset)
            for (int32 I=int32(E::Texture);I<=int32(E::AntiAliasing);++I)
                Option(E(I)).Value=Item.Value;
        if (Id==E::Statistics) ShadyportPerformance::Refresh();
        else if (Id!=E::HudScale) Apply(*User);
        for (const auto& Entry : Options)
            GConfig->SetInt(Section,Entry.Key,Entry.Value,GGameUserSettingsIni);
        User->SaveSettings();
        ShadyportSettings::Commit();
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_VIDEO %s=%s"),Item.Key,*Text(Id));
        return true;
    }
}
