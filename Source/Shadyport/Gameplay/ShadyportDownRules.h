#pragma once

// Knockdown, revive and syringe rules. Plain C++ so the native rules suite can exercise them.
namespace ShadyportDown
{
    // Extra health a knocked runner has for an opponent to finish.
    constexpr int Health=150;
    // Knock health bleeds out on its own in this time.
    constexpr double BleedSeconds=60.;
    constexpr double GiveUpSeconds=3.;
    // A squad mate holds Interact this long; the runner stands with ReviveHealth.
    constexpr double ReviveSeconds=5.;
    constexpr int ReviveHealth=50;
    // The legendary syringe: self-injection, interrupted by damage, allowed while crawling.
    constexpr double SyringeSeconds=4.;
    constexpr int SyringeHealth=ReviveHealth;
    // Reach between reviver and patient (cm). Both may move while they stay inside it.
    constexpr double ReviveReach=220.;
    constexpr double ReviveKeep=260.;
    // Crawl speed while knocked (cm/s).
    constexpr float CrawlSpeed=110.f;
    constexpr int SquadSize=3;

    // When health reaches zero: knocked if a squad mate still stands, or if the runner carries a syringe.
    // Otherwise the runner is eliminated at once.
    constexpr bool Knocks(bool bMateStanding,bool bSyringe) { return bMateStanding || bSyringe; }

    // Knock health lost per second of bleeding. Bleeding pauses while a revive or injection runs.
    constexpr double BleedRate=Health/BleedSeconds;

    // Damage on a knocked runner goes straight to knock health; armour no longer protects.
    constexpr int AfterHit(int DownHealth,int Damage)
    {
        if (DownHealth<=0 || Damage<=0) return DownHealth;
        return Damage<DownHealth ? DownHealth-Damage : 0;
    }
}
