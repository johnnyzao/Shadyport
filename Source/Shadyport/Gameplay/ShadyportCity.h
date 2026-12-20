#pragma once

#include "CoreMinimal.h"
#include "ShadyportTradeRules.h"

namespace ShadyportCity
{
    enum EProfile : uint8 { Thief, Police, Civil };
    inline const TCHAR* Name(uint8 Job)
    {
        return Job==Police ? TEXT("Police") : Job==Civil ? TEXT("Civilian") : TEXT("Thief");
    }
    inline const FVector Card(-1200,410,295);
    inline const FVector Vault(1000,0,265);
    inline const FVector Dispatch(-900,-430,295);
    inline const FVector Depot(15100,-600,95);
    inline constexpr double Reach=230;

    // Locations are the front edges of real counters, not pickup spawn points.
    inline const FVector Market(-8950,-11500,105);
    inline const FVector Raids[]={{-2730,-5300,110},{4670,4300,110}};
    inline const FVector Exchange(15300,420,95);
    inline bool AtCounter(const FVector& Here,const FVector& Point)
    {
        return Here.X<Point.X+18 && FVector::DistSquared(Here,Point)<=Reach*Reach;
    }

    struct FBase : ShadyportTrade::Kit
    {
        FString LocalRevision;
        int32 TableCash=0;
        int32 MissionPicks=0;
        int32 Hauls=0, Arrests=0, Deliveries=0;
        bool Load();
        bool Decode(const FString& Data);
        FString Encode() const;
        bool Save() const;
    };
}
