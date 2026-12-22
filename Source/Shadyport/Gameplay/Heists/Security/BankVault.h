#pragma once

#include "../TierFour.h"

namespace BayHeists
{
    struct TierFourEntry
    {
        int Pass, Delay;

        static constexpr TierFourEntry For(int SiteId, int Side)
        {
            if (SiteId == 35) return {PolicePass, 0};
            return Side == 1 ? TierFourEntry{BankPass, 90} : TierFourEntry{0, 30};
        }

        bool Arm(Incident& Alert, double Now, int Player) const
        {
            if (Alert.State != Alarm::Idle) return false;
            Alert = {Alarm::Pending, Now + Delay, Player};
            return true;
        }
    };

    // One sequence and one mounted tool per bank cycle, independent of the crew.
    struct BankVault
    {
        enum Phase : unsigned char { Sealed, GateOpen, Drilling, Jammed, Open };
        static constexpr int Duration = int(TierFourBox(36,14).OpenSeconds);
        Phase State = Sealed;
        int Cipher = 0, Decoded = 0;
        int Stops = 0;
        // While running, the server timestamp corresponding to zero work.
        // While jammed, the number of seconds of completed work.
        double Clock = 0;

        int Symbol(int Step) const
        {
            if (!Cipher || Step < 0 || Step > 2) return 0;
            return Cipher / (Step == 0 ? 1 : Step == 1 ? 10 : 100) % 10;
        }

        bool Press(int Choice)
        {
            if (State != Sealed || !Cipher) return false;
            if (Choice != Symbol(Decoded))
            {
                Decoded = 0;
                return false;
            }
            if (++Decoded == 3) State = GateOpen;
            return true;
        }

        template<class Spend>
        bool Mount(double Now, int JamMask, Spend SpendCharge)
        {
            if (State != GateOpen || !SpendCharge()) return false;
            State = Drilling;
            Stops = JamMask & 3;
            Clock = Now;
            return true;
        }

        bool Resume(double Now)
        {
            if (State != Jammed) return false;
            Clock = Now - Clock;
            State = Drilling;
            return true;
        }

        bool Advance(double Now)
        {
            if (State != Drilling) return false;
            const int Stop = (Stops & 1) ? Duration/3 : (Stops & 2) ? 2*Duration/3 : Duration;
            if (Now - Clock < Stop) return false;
            // A late tick cannot skip a jam or count downtime as work.
            Clock = Stop;
            State = Stops ? Jammed : Open;
            Stops &= Stops - 1;
            return true;
        }
    };
}
