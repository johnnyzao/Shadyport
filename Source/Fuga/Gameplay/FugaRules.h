#pragma once

// Pure gameplay state. All timestamps are server milliseconds relative to round start.
namespace FugaRules
{
    enum class Result : unsigned char { Open, West, East, Expired };

    constexpr int Respawn = 8000;
    constexpr int Vault = 2000;
    constexpr int Unload = 1000;
    inline int AfterHit(int hp, bool friendly, bool protectedNow, bool compact, bool bot)
    {
        if (hp<=0 || friendly || protectedNow) return hp;
        const int next=hp-(bot ? 14 : compact ? 38 : 26);
        return next>0 ? next : 0;
    }

    struct Round
    {
        static constexpr int Limit = 180000;
        static constexpr int Hold = 2000;
        bool Continuous = false;
        int Owner = -1;
        int Started = -1;
        int Revision = 0;
        Result Outcome = Result::Open;

        bool Pickup(int player, int expectedRevision, int now)
        {
            if (player < 0 || Owner >= 0 || expectedRevision != Revision ||
                Outcome != Result::Open || (!Continuous && now >= Limit))
                return false;
            Owner = player;
            ++Revision;
            return true;
        }

        bool Drop(int player)
        {
            if (player < 0 || Owner != player || Outcome != Result::Open)
                return false;
            Owner = Started = -1;
            ++Revision;
            return true;
        }

        bool EndFlight(int expectedRevision)
        {
            if (expectedRevision!=Revision || Owner>=0 || Outcome!=Result::Open) return false;
            ++Revision;
            return true;
        }

        void Advance(int now, bool onDeck, bool east)
        {
            if (Outcome != Result::Open) return;
            if (Owner < 0 || !onDeck) Started = -1;
            else if (Started < 0 && now < Limit) Started = now;
            if (Started >= 0 && now - Started >= Hold)
                Outcome = east ? Result::East : Result::West;
            else if (now >= Limit && Started < 0)
                Outcome = Result::Expired;
        }
    };

    struct Plate
    {
        int Remaining = 3;
        int ReadyAt = 0;

        bool Hit(int now)
        {
            if (now < ReadyAt) return false;
            if (Remaining == 0) Remaining = 3;
            if (--Remaining == 0) ReadyAt = now + 1600;
            return true;
        }
    };
}
