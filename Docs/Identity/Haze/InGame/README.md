# FUGA · Haze in Unreal Engine 5.9

The approved reference is the open Bay. The Shipyard gallery shows game frames at 1600 × 900 and the Dock 09 simulation at 1152 × 720. "Garage" shows the entry into the Bay. Choose "Haze" to see the Balcony. The position is a test condition. The time, the health, the teammates and the equipment are values from the match.

## Trying it out

- In the viewer, M opens the chart. Click a point, or place the cursor there and press Y, to mark it, click again to erase it and return with M. The point you place on the page is local and follows the minimap for 20 seconds. In Collection, "On the map" and "On the street" show the markers drawn by Unreal.
- The wheel zooms the image. The arrows go through the captures, Q shows the swap, Y shows the native ping, Tab opens the scoreboard and Esc shows the settings. The buttons in the viewer change capture. The game preferences are edited in Unreal.
- In the game, press Y or the middle mouse button to mark. In Settings → Controls · Ping you can choose a side button. With the map open, use the ping button or the left click.

- The Arsenal button goes through the Dock 07 catalogue and the Dock 09 captures with one, three and ten choices. Press K to switch between the inventory and the Dock 09 shortcuts. The inventory and the match show different moments of the simulation.

## Reproducing the captures

This archive contains the sources of the HUD and the pings, the importable chart with its generator, the font files, the tests and the viewer code. The captures are in scenes/ next to the gallery's index.html. The Visor/ folder in the ZIP is the editable source of the page and uses that same scenes/ folder and the gallery's WOFF2 files.

Reproduction in the engine requires the root of the FUGA project, the ShadyportEditor Win64 DebugGame module and Unreal Engine 5.9. The ZIP documents the change in the project itself. Keep the remaining FUGA dependencies, including the levels /Game/Shadyport/Maps/PortoGaia and /Game/Shadyport/Maps/TestZone, and the meshes, materials, animations and lighting of those levels. The HUD uses the character camera and the Dock 07 one. The tests use isolated profiles, without affecting the player's preferences.

From the FUGA root, in PowerShell, with the module compiled, run

```powershell
./Tests/HUD.ps1 -DebugGame -City -CaptureDirectory Bruma/Baia -Width 1600 -Height 900
./Tests/Gallery.ps1 -DebugGame -Range -FixedStep -Fps 30 -Width 1600 -Height 900 -CaptureDirectory Bruma/Arsenal
python -B Tests/dock09_shop.py --capture Bruma/Doca09
python -B Tests/haze_pings.py
```

The images go to output/Bruma/. The gallery uses the Bay PNGs in scenes/bay, the file Arsenal/model-1-rest.png as scenes/shortcuts.png and the garage entry in scenes/bay/HUD.png. The match values can change between runs. From Dock 09, dueto.png, inventario.png and atalhos.png are used. The chart is already imported. The generator of this chart left the project with the old Bay.

The network data comes from the local test with three processes, without external players. In the city there is a shared patrol, and the thief and civilian profiles do not have groups yet.
