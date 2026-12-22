#pragma once
#include "TierOne.h"
#include "TierFour.h"
#include "HeistCapacity.h"

namespace BayHeists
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
    // Nothing to open: the bookcase, the shop shelf and the gold cart show their loot and take one press.
    constexpr bool OnSight(int Model) { return Model==5 || Model==10 || Model==25; }
    // Everything else needs the key held for its time. The window only appears at the end.
    constexpr bool OneTouch(int Id,int Index)
    {
        const Container Spec=ContainerAt(Id,Index);
        return Spec.Cells>0 && !Spec.RequiredItem && OnSight(ModelAt(Id,Index));
    }
    // A piece standing on its own, as in the TestZone, asks for no tool. The long ones are cut to five seconds.
    constexpr double LooseSeconds(int Model)
    {
        if (Model<0 || Model>25 || Model==24 || OnSight(Model)) return 0;
        switch (Model)
        {
        case 6: case 7: case 8: case 13: case 20: case 22: return 5;
        case 9: return 3;
        case 11: case 12: return 1;
        case 21: case 23: return 4;
        default: return 1.5;
        }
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
