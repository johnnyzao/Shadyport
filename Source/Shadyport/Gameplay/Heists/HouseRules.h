#pragma once

#include "HeistContracts.h"

namespace BayHeists
{
    inline constexpr Site HouseSpec{1, 1, 1200, 600, "Small House"};
    inline constexpr int PickKind = 100;
    inline constexpr Container Furniture[] = {
        {0, HouseSpec.Id, 4, 1.5, 0},
        {1, HouseSpec.Id, 8, 1.5, 0},
        {2, HouseSpec.Id, 6, 5, PickKind}
    };

    struct Lock
    {
        int User = -1;
        double Progress = 0, LastUpdate = 0;
        bool Open = false;

        void Release(double Now)
        {
            User = -1;
            LastUpdate = Now;
        }

        // Server timestamps only. Revalidate range, sight, health and role before each tick.
        template<class Consume>
        bool Hold(const Container& Spec, int Player, double Now, bool Valid, Consume Spend)
        {
            if (Player < 0 || Now < LastUpdate || (User >= 0 && User != Player)) return false;
            if (!Valid)
            {
                if (User == Player) Release(Now);
                return false;
            }
            if (Open) return true;
            const double Elapsed = Now - LastUpdate;
            LastUpdate = Now;
            if (User < 0)
            {
                User = Player;
                Progress = Progress > Elapsed * .25 ? Progress - Elapsed * .25 : 0;
                return false;
            }
            Progress += Elapsed;
            if (Progress < Spec.OpenSeconds) return false;
            Release(Now);
            if (Spec.RequiredItem && !Spend(Spec.RequiredItem))
            {
                Progress = 0;
                return false;
            }
            Open = true;
            return true;
        }
    };

    struct HouseCycle
    {
        Lock Locks[20];
        Incident Alert;
        double RefillAt = -1;
        bool HasSensor = false;
        bool AlarmRaised = false;

        void Crime(int Player, double Now)
        {
            RefillAt = Now + HouseSpec.RefillSeconds;
            if (HasSensor && Alert.State == Alarm::Idle)
                Alert = {Alarm::Pending, Now + 15, Player};
        }

        bool NotifyPolice(double Now)
        {
            if (Alert.State != Alarm::Pending || Now < Alert.Due) return false;
            AlarmRaised = true;
            Alert.State = Alarm::Silent;
            return true;
        }

        bool CanRefill(double Now, double NearestPlayerCm) const
        {
            return RefillAt >= 0 && Now >= RefillAt && NearestPlayerCm >= 8000;
        }
    };
}
