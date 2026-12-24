#pragma once

#include "CoreMinimal.h"

// Marks and damage number of the local player's hits. Presentation only.
struct FShadyportHitFeedback
{
    double ArmorBreakAt=-10;
    double HitAt=-10, EliminationAt=-10, KnockAt=-10;
    int32 Damage=0, ArmorDamage=0;
    bool Head=false, ArmorRemaining=false;

    // One strip per mark: 256 px cells, eight per row, 60 fps, with the fade already painted.
    // Size is the side of the cell in the 960 x 540 HUD.
    struct FMark
    {
        const TCHAR* Name;
        int32 Frames,Rows;
        float Size;
        float Seconds() const { return Frames/60.f; }
    };
    static constexpr FMark KnockMark{TEXT("KnockPunch"),28,4,66.f};
    static constexpr FMark KillMark{TEXT("KillHole"),42,6,84.f};
    static constexpr FMark BreakMark{TEXT("ShieldShatter"),32,4,58.f};
    static constexpr int32 Levels=6;
    static constexpr double Window=5.;
    int32 Count=0;
    TSharedPtr<struct FShadyportSeriesMedia> Media;
    TWeakObjectPtr<class UAudioComponent> Voice;
    static constexpr float Contact=.056f;

    int32 Level() const { return FMath::Min(Count,Levels); }
    void Prepare();
    void Reset();
    void Show(double Now,int32 Amount,bool HeadHit,bool Eliminated);
    void Announce(UObject* Owner,bool bKnock=false);
    FLinearColor Marker(bool Cleared,bool Headshot,const FLinearColor& Body) const
    {
        if (Cleared) return FLinearColor(1.f,.067f,.078f);
        if (Headshot) return FLinearColor(1.f,.32f,.015f);
        return ArmorRemaining ? FLinearColor(.025f,.61f,1.f) : Body;
    }
    // The strip of a mark. Without one, the kill's, once there is a kill.
    class UTexture2D* Sheet(const FMark* Mark=nullptr) const;

    // Centres from the crosshair. Knock and kill share the place below it.
    static constexpr float MarkY=102.f, BreakX=-39.f, BreakY=-37.f;

    // The knock or kill to show, never both. A kill always finishes, and a knock during it is only heard.
    const FMark* Badge(double Now,int32& Frame) const
    {
        const double KillAge=Now-EliminationAt, KnockAge=Now-KnockAt;
        if (Count && KillAge>=0 && KillAge<KillMark.Seconds()) { Frame=Cell(KillMark,KillAge); return &KillMark; }
        if (KnockAge<0 || KnockAge>=KnockMark.Seconds() || KnockAt<EliminationAt+KillMark.Seconds()) return nullptr;
        Frame=Cell(KnockMark,KnockAge);
        return &KnockMark;
    }
    const FMark* Shield(double Now,int32& Frame) const
    {
        const double Age=Now-ArmorBreakAt;
        if (Age<0 || Age>=BreakMark.Seconds()) return nullptr;
        Frame=Cell(BreakMark,Age);
        return &BreakMark;
    }
    static int32 Cell(const FMark& Mark,double Age) { return FMath::Min(Mark.Frames-1,FMath::FloorToInt32(Age*60.)); }

    // One number per hit. Share is how much of it the armour took, painted blue from the foot of the digits.
    static constexpr float NumberSeconds=.5f;
    // The digit inside its atlas tile, from the top.
    static constexpr float DigitTop=42.f/128.f, DigitFoot=86.f/128.f;
    static float Pop(float T)
    {
        // The same landing as the marks: big, squashed on contact, settled.
        if (T<.05f) return FMath::Lerp(1.22f,.92f,T/.05f);
        if (T<.083f) return FMath::Lerp(.92f,1.03f,(T-.05f)/.033f);
        return T<.117f ? FMath::Lerp(1.03f,1.f,(T-.083f)/.034f) : 1.f;
    }
    void Draw(double Now,TFunctionRef<void(float,int32,float,float,float,float)> Tile) const
    {
        const float T=float(Now-HitAt);
        if (Damage<=0 || T<0 || T>=NumberSeconds) return;
        const float Side=38.f*Pop(T), Advance=Side*.2574f;
        const float Left=1.f-T/NumberSeconds;
        const float Top=-36.f-4.f*(1.f-Left*Left);
        const float Alpha=FMath::Min(1.f,(NumberSeconds-T)/.14f);
        const float Share=FMath::Clamp(float(ArmorDamage)/Damage,0.f,1.f);
        // Right to left, so the last digit keeps its place beside the shield.
        float X=-65.f-Advance*.5f;
        for (int32 Value=Damage;Value>0;Value/=10)
        {
            Tile(Share,52+Value%10,X,Top,Side,Alpha);
            X-=Advance;
        }
    }
};
