#pragma once
#include "CoreMinimal.h"
class AShadyportCharacter;
class AShadyportCar;

namespace ShadyportRewind
{
    constexpr double MaxAge=.225;
    inline uint16 Stamp(double Now) { return uint16(FMath::RoundToInt64(Now*1000.)); }
    inline double ValidatedAge(double Estimated,double Now,uint16 Seen)
    {
        if (!Seen || Estimated<=0.) return Estimated;
        // Unsigned subtraction also covers the 65.536-second wrap. Reject future,
        // stale and implausible samples. The client never supplies a hit or target.
        const double Age=uint16(Stamp(Now)-Seen)*.001;
        const double Window=FMath::Min(.060,Estimated*.45);
        return Age<=MaxAge && FMath::Abs(Age-Estimated)<=Window ? Age : Estimated;
    }
    // ExactPing already includes packet scheduling. Reserve only the residual
    // presentation delay, not another full server tick on top of the RTT.
    inline double FromPing(double Ms)
    {
        return FMath::IsFinite(Ms) && Ms>0 ? FMath::Min(MaxAge,Ms*.001+FMath::Min(.005,Ms*.0005)) : 0.;
    }
    void Record(AShadyportCharacter* Runner);
    void Record(AShadyportCar* Car);
    FTransform Chassis(AShadyportCar* Car,double SecondsAgo);
    double Seconds(const AShadyportCharacter& Shooter);
    void BodyFrame(AShadyportCharacter* Runner,double Age,FVector& Centre,FVector& Forward,double& Radius,double& HalfHeight);
    inline bool Testing()
    {
#if UE_BUILD_SHIPPING
        return false;
#else
        static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("ShadyportRewindTest"));
        return Enabled;
#endif
    }
}
