#pragma once
#include "HouseRules.h"

namespace BayHeists
{
    inline constexpr int CrowbarKind=101, FirstSafeKey=102, MedicalPass=105;
    inline constexpr int TierOneCount=25;
    constexpr int BoxCount(int SiteId) { return SiteId<11 ? 3 : 1; }
    constexpr Site Definition(int Id)
    {
        if (Id<6) return {Id,1,HouseSpec.MeanCredits,HouseSpec.RefillSeconds,"Small House"};
        if (Id<9) return {Id,1,1500,480,"Corner Store"};
        if (Id<11) return {Id,1,1300,480,"Gas Station"};
        if (Id<15) return {Id,1,900,360,"ATM"};
        return {Id,1,600,360,"Street"};
    }
    constexpr Container BoxSpec(int Id,int Index)
    {
        if (Id<6)
        {
            auto Box=Furniture[Index];
            Box.SiteId=Id;
            return Box;
        }
        if (Id<11)
        {
            if (Index==0) return {Index,Id,2,3,0};
            if (Index==1) return {Index,Id,6,2,0};
            if (Id<9) return {Index,Id,6,20,FirstSafeKey+Id-6};
            return {Index,Id,12,4,CrowbarKind};
        }
        if (Id<15) return {Index,Id,4,25,CrowbarKind};
        return {Index,Id,12,4,0};
    }
    constexpr int BlockModel(int Id,int Index)
    {
        if (Id<6) return Index==0 ? 0 : Index==1 ? 2 : 7;
        if (Id<11) return Index==0 ? 9 : Index==1 ? 10 : Id<9 ? 7 : 21;
        return Id<15 ? 13 : 21;
    }
}
