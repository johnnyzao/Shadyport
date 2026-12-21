# FUGA · Originals

Consult the [index by family](../Docs/Organization.md#encontrar-os-originais) to find art, models, audio and studies. The imported resources are in [Content/Shadyport](../Content/Shadyport/).

## 3D studio

Open [FUGA.blend](Shared/FUGA.blend) in Blender 4.5. The scene selector shows **Garagem**, **Estaleiro** and **Guarda-roupa** (Garage, Shipyard and Wardrobe). Each model has a collection and a parent object. The Estúdio collection contains the base, the camera and the lights. Use the 0 key of the numeric keypad to switch between the camera and the free view.

You can also import the 17 GLB files separately. The dimensions are in metres.

- [Garage](Vehicles/Models/Garage/) includes seven bodies with rims, windows and finishes. Each vehicle is a static mesh.
- [Shipyard](Weapons/Shipyard/Models/) includes the seven approved GLB meshes. Blender imports them without changing the originals.
- [Wardrobe](Wardrobe/Models/) includes the original pieces of the Maré Alta, Farol and Oficina outfits in display pose. The external outfits are static and do not include the body or the skeleton of the Epic mannequins. In Unreal the pieces attach to the bones of the character.

## Reproduction

In the project root, after compiling the editor, run the Showcase test and the conversion with Blender. The test extracts only the original models. The third command rebuilds the studio file from the GLB files.

```powershell
$run=New-Item -ItemType Directory -Path (Join-Path $PWD ('.artifacts/models-'+[guid]::NewGuid().ToString('N')))
try {
    .\Tests\Gallery.ps1 -ExportDirectory $run.FullName
    blender -b --factory-startup --python-exit-code 1 --python .\Tools\export_models.py -- $run.FullName
    if ($LASTEXITCODE) {throw 'Falha ao criar os GLB'}
    blender -b --factory-startup --python-exit-code 1 --python .\Tools\studio.py
    if ($LASTEXITCODE) {throw 'Falha ao criar o estúdio'}
} finally {
    Get-ChildItem -LiteralPath $run.FullName -File | Remove-Item
    Remove-Item -LiteralPath $run.FullName
}
```

## Shipyard 07

The approved GLB files in Assets/Weapons/Shipyard/Models are the source of the meshes. The exporter prepares the orientation, the UV coordinates, three tileable textures and the Lighthouse and Tide charms. The importer creates the material instances and loads the seven [original sounds](../Assets/Weapons/Shipyard/Audio/README.md). The Blender studio keeps the original finish of the GLB files. The surface details and the charms are applied in Unreal.

To reimport, prepare an empty temporary folder in .artifacts and point FUGA_ESTALEIRO_SRC to the absolute path of that folder. Run from the FUGA root with Unreal 5.9 and Blender 4.5 available.

~~~powershell
blender -b --factory-startup --python-exit-code 1 -P Tools/export_shipyard.py -- $env:FUGA_ESTALEIRO_SRC
if ($LASTEXITCODE) { throw 'Falha ao exportar o Estaleiro' }
& "$env:UE_ROOT/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/Shadyport.uproject" -run=pythonscript "-script=$PWD/Tools/import_shipyard.py" -NullRHI -unattended -NoSound -NoLiveCoding -nop4 -ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False
if ($LASTEXITCODE) { throw 'Falha ao importar o Estaleiro' }
~~~

Remove the temporary folder of this run at the end. To regenerate the WAV files use python -B Tools/shipyard_audio.py before the import.
