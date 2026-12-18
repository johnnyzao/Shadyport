#pragma once

#include "CoreMinimal.h"

// Presentation clock only. The 75 ms hold never pauses the simulation or audio.
struct FShadyportHitFeedback
{
    double ArmorBreakAt=-10;
    double HitAt=-10, EliminationAt=-10;
    int32 Damage=0, ArmorDamage=0;
    bool Head=false;

    static constexpr int32 Levels=6;
    static constexpr double Window=5.;
    int32 Count=0;
    TSharedPtr<struct FShadyportSeriesMedia> Media;
    TWeakObjectPtr<class UAudioComponent> Voice;

    int32 Level() const { return FMath::Min(Count,Levels); }
    void Prepare();
    void Reset();
    void Show(double Now,int32 Amount,bool HeadHit,bool Eliminated);
    void Announce(const UObject* Owner,bool Opening=false);
    class UTexture2D* Sheet() const;
    FString Caption() const;
    static float Held(float Age) { return Age-FMath::Clamp(Age-.074f,0.f,.075f); }

    // Centre at (480,372) in the 960 x 540 HUD. The atlas already includes the fade.
    void Badge(double Now,TFunctionRef<void(UTexture2D*,int32,const FString&,float)> Paint) const
    {
        if (!Count) return;
        const float T=Held(float(Now-EliminationAt))/(1.f+.092f*(Level()-1));
        if (T<0 || T>=.73f || !Sheet()) return;
        const float Alpha=FMath::SmoothStep(0.f,.071f,T)*(1-FMath::SmoothStep(.495f,.73f,T));
        Paint(Sheet(),FMath::FloorToInt(T*60),Caption(),Alpha);
    }

    static constexpr int32 Separator=-1;
    void Draw(double Now,TFunctionRef<void(bool,int32,float,float,float,float)> Tile) const
    {
        const float Age=float(Now-HitAt);
        const float T=Head && HitAt==EliminationAt ? Held(Age) : Age;
        if (Damage<=0 || T<0 || T>=.62f) return;
        const float Pop=1.f+.31f*FMath::Exp(-12*T)*FMath::Sin(24*T);
        const float Right=-69.f-14.f*FMath::Min(1.f,T/.39f);
        const float Top=-20.f-47.f*(1.f-FMath::Exp(-5*T));
        const float Alpha=FMath::Min(1.f,(.62f-T)/.21f);
        float X=Right-8.236f*Pop;
        // Lay out right to left so the plate stays beside the last digit.
        const auto Number=[&](int32 Value,bool Blue)
        {
            for (;Value>0;Value/=10)
            {
                Tile(Blue,52+Value%10,X,Top,64*Pop,Alpha);
                X-=16.472f*Pop;
            }
        };
        Number(Damage-ArmorDamage,false);
        if (ArmorDamage>0 && ArmorDamage<Damage)
        {
            Tile(false,Separator,X,Top,64*Pop,Alpha);
            X-=16.472f*Pop;
        }
        Number(ArmorDamage,true);
    }
};
