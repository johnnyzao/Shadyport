#pragma once
#include "ShadyportBrumaCanvas.h"

namespace ShadyportHUDCanvas
{
    inline void SpeakerIcon(const FBruma& B,float X,float Y,FLinearColor Ice)
    {
        B.Panel(X,Y-3,6,6,Ice,1);
        for (int I=0;I<6;++I) B.Box(X+5+I,Y-3-I,1.1f,6+2*I,Ice);
        for (int Wave=0;Wave<2;++Wave)
        {
            const float R=Wave ? 10.f : 5.f;
            const auto Tint=Ice.CopyWithNewOpacity(.7f+.3f*FMath::Sin(float(FMath::Fmod(FPlatformTime::Seconds(),1.))*2*PI-Wave*PI));
            for (int I=-3;I<3;++I)
            {
                const float A=I*.25f;
                B.Line(X+12+R*FMath::Cos(A),Y+R*FMath::Sin(A),
                    X+12+R*FMath::Cos(A+.25f),Y+R*FMath::Sin(A+.25f),Tint,2);
            }
        }
    }
}
