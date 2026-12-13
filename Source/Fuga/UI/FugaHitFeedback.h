#pragma once

#include "CoreMinimal.h"

// Presentation clock only. The 75 ms hold never pauses the simulation or audio.
struct FFugaHitFeedback
{
    double HitAt=-10, EliminationAt=-10;
    int32 Damage=0;
    bool Head=false, Alternate=false;

    static constexpr int32 Levels=6;
    static constexpr double Window=5.;
    int32 Count=0;
    TSharedPtr<struct FFugaSeriesMedia> Media;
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
    void Badge(double Now,bool Reduced,TFunctionRef<void(UTexture2D*,int32,const FString&,float)> Paint) const
    {
        if (!Count) return;
        const float T=Held(float(Now-EliminationAt))/(1.f+.092f*(Level()-1));
        if (T<0 || T>=.73f || !Sheet()) return;
        const float Alpha=FMath::SmoothStep(0.f,.071f,T)*(1-FMath::SmoothStep(.495f,.73f,T));
        Paint(Sheet(),Reduced ? 13 : FMath::FloorToInt(T*60),Caption(),Alpha);
    }

    void Draw(double Now,bool Reduced,TFunctionRef<void(bool,int32,float,float,float,float)> Tile) const
    {
        const float Age=float(Now-HitAt);
        const float T=Head && HitAt==EliminationAt ? Held(Age) : Age;
        if (Damage<=0 || T<0 || T>=.62f) return;
        if (T<.21f && !Reduced)
        {
            const int32 Row=(Head ? 26 : 0)+(Alternate ? 13 : 0);
            Tile(false,Row+FMath::FloorToInt(T*60),0,0,64,1);
        }
        const float Pop=Reduced ? 1.f : 1.f+.31f*FMath::Exp(-12*T)*FMath::Sin(24*T);
        const float Right=Reduced ? -69.f : -69.f-14.f*FMath::Min(1.f,T/.39f);
        const float Top=Reduced ? -32.f : -20.f-47.f*(1.f-FMath::Exp(-5*T));
        const float Alpha=FMath::Min(1.f,(.62f-T)/.21f);
        float X=Right-8.236f*Pop;
        for (int32 Value=Damage;Value>0;Value/=10)
        {
            Tile(Head,(Head ? 48 : 52)+Value%10,X,Top,64*Pop,Alpha);
            X-=16.472f*Pop;
        }
    }
};
