#pragma once
#include "TierOne.h"
#include "TierFour.h"
#include "HeistCapacity.h"

namespace BahiaHeists
{
    constexpr int SiteCount=37;
    constexpr int Containers(int Id)
    {
        if (Id<TierOneCount) return BoxCount(Id);
        return Id<=30 ? TierTwoBoxCount(Id) : Id<=34 ? TierThreeBoxCount(Id) : Id==37 ? 1 : TierFourBoxCount(Id);
    }
    constexpr Site Location(int Id)
    {
        return Id<TierOneCount ? Definition(Id) : Id<=30 ? TierTwoDefinition(Id) : Id<=34 ? TierThreeDefinition(Id) : TierFourDefinition(Id);
    }
    constexpr Container ContainerAt(int Id,int Index)
    {
        return Id<TierOneCount ? BoxSpec(Id,Index) : Id<=30 ? TierTwoBox(Id,Index) : Id<=34 ? TierThreeBox(Id,Index) : Id==37 ? Container{0,37,12,60,DrillKind} : TierFourBox(Id,Index);
    }
    constexpr int ModelAt(int Id,int Index)
    {
        return Id<TierOneCount ? BlockModel(Id,Index) : Id<=30 ? TierTwoModel(Id,Index) : Id<=34 ? TierThreeModel(Id,Index) : Id==37 ? 8 : TierFourModel(Id,Index);
    }
    constexpr bool HasSidePanel(int Id,int Index)
    {
        return Index==0 && ((Id>=0 && Id<25) || Id==28 || Id==30);
    }
    constexpr bool IsControl(int Id,int Index)
    {
        return (Id>=31 && Id<=35 && Index==Containers(Id)-1) || (Id==36 && Index==16) || (Id>=25 && Id<=27 && Index==3) || (Id==29 && Index==2);
    }
}
