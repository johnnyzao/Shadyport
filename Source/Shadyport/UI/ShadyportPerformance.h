#pragma once

// Performance line in the top right corner, small letters only: Settings → Graphics → HUD and camera.
// It has its own layer, so it also shows in the menus and above every page.
namespace ShadyportPerformance
{
    enum class EMode : int { Off, Fps, Detailed };

    // Puts the line on the screen, or takes it off, to match the saved setting.
    // Loading a map clears the screen, so it is called again after each one.
    void Refresh();
    void Close();
}
