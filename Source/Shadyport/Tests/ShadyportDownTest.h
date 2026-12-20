#pragma once
#if !UE_BUILD_SHIPPING
class AShadyportGameMode;

// Knockdown regression for the TestZone (ShadyportDownTest.cpp).
struct FShadyportDownTest
{
    static bool Enabled();
    static void Tick(AShadyportGameMode& Mode);
};
#endif
