#pragma once

namespace BayHeists
{
    enum class Alarm { Idle, Pending, Silent, Loud, Closed };
    enum class Event { Enter, Open, Take, Seen, AlarmRaised, Respond, Arrest, Exit, Deliver, Sell, Disconnect };
    struct Site { int Id, Tier, MeanCredits, RefillSeconds; const char* Name; };
    struct Container { int Id, SiteId, Cells; double OpenSeconds; int RequiredItem; };
    struct Item { int Kind, Width, Height, StackLimit, Credits; };
    struct Incident { Alarm State = Alarm::Idle; double Due = 0; int Offender = -1; };
    struct Signal { Event Type; int PlayerId, SiteId, ContainerId, Kind, Quantity; double Time; };

    // Permission belongs to ShadyportRoles::CanRob, including mask and free rules.

    // One claim per server-owned objective and beneficiary, on the game thread.
    class Reward
    {
        bool Claimed = false;
    public:
        template<class Credit>
        bool Pay(int Amount, Credit Apply)
        {
            if (Claimed || Amount <= 0) return false;
            Claimed = true;
            if (Apply(Amount)) return true;
            Claimed = false;
            return false;
        }
    };
}
