#pragma once

#if !UE_BUILD_SHIPPING
class AShadyportCar;
namespace ShadyportPoleTest
{
    inline const AShadyportCar* Front=nullptr;
    inline const AShadyportCar* Back=nullptr;
    inline int Sequence=0,Post=0,Bumper=0,Pit=0;
    inline void Track(const AShadyportCar* Leader,const AShadyportCar* Pursuer)
    {
        Front=Leader;
        Back=Pursuer;
        Sequence=Post=Bumper=Pit=0;
    }
}
#endif
