#pragma once

namespace ShadyportWindowsVolume
{
    // Windows remembers a per-channel gain for each executable. Its mixer does
    // not show it, so a value left low by another program mutes every launch.
    // Restores that gain and leaves the player's visible mixer slider alone.
    void RestoreChannels();
}
