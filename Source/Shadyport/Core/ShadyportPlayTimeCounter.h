#pragma once

namespace ShadyportPlayTime
{
    struct FCounter
    {
        static constexpr long long CheckpointMilliseconds=30000;
        static constexpr long long MaxMilliseconds=999999999999999;

        void Accumulate(double RealSeconds)
        {
            // A clock jump after suspension does not represent time in the game.
            if (RealSeconds>0. && RealSeconds<=5.) Uncommitted+=RealSeconds*1000.;
        }

        long long Pending() const { return static_cast<long long>(Uncommitted); }
        bool CheckpointDue() const { return Pending()>=CheckpointMilliseconds; }
        void Commit(long long Saved) { Uncommitted-=static_cast<double>(Saved); }

    private:
        double Uncommitted=0.;
    };
}
