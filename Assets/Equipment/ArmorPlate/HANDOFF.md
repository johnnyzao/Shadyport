# ArmorPlate · ballistic plate

Player's concept and model V3 approved on 20 December 2026. The Charcoal version is archived. Item 19 keeps its name, its prices, the five vests and the apply action. The front with the stripes corresponds to the side of the old lettering. The strap with the X is on the body side.

## Sources
- ArmorPlate.blend with packed maps and standalone ArmorPlate.glb. Blender 4.5.15. 93 768 triangles, width 19.8 cm and height with strap of about 25.3 cm. The game centres the box and adjusts the height to 25 cm. Simple UBX collision. Nanite enabled.
- Player's concept in reference.png. Own weave and masks. Nylon base from VibeTextureDesigner, revision cd2ed2f5855dc8ad30f9e803f1d6fb8758ac8a28. To regenerate, copy this folder to an empty working folder. Run paint.py with NumPy and OpenCV and then blender -b -P build.py in that copy. The GLB stores an OpenGL normal, inverted once on import. Linear RM with roughness in G and metal in B. The two lines are geometry with constant colour and roughness.
- Icones2D/ArmorPlate.png is the illustrated cutout generated from the approved front. At the root run python Assets/Equipment/ArmorPlate/Icons2D/gerar.py Assets/Interface/Inventory/T_Field_19.png to generate the inventory image and the Shadow card.
- Export at the root with blender -b -P Assets/Equipment/ArmorPlate/export_plate.py -- output/ArmorPlate01/ue. Import with Tools/RunTest.py -n 1 and UnrealEditor-Cmd -run=pythonscript pointed at import_plate.py in NullRHI. Add -ArmorPlateVerify to verify without saving.

## Validation
Khronos GLB with no errors or warnings. Engine tests in Tests/armorplate.py and Tests/plates_network.py, always through Tools/RunTest.py with 1 and 3 instances respectively.

### Result at the root
Unreal Development of 20 December 2026. BASTILHA_IMPORT and BASTILHA_VERIFY passed. Tests/armorplate.py passed in the TestZone with inventory, shortcut 3, mesh in use, consumption, 25 protection and a single card in K. Captures and logs in output/ArmorPlate01/use/. Languages passed with 1755 texts.
PlatePose recorded id 19 ok 1 in the four solo passes and in the host's four, with release 15 in both. The aggregate test failed on item 18 and the remote client exceeded the time limit. In placas_rede the profile started without a backpack or vest. Validation of the five vests and visual inspection of the contacts over the network are pending. Logs in output/plate-f0d7fadb48434b7188d7cbccd7edb441 and output/ArmorPlate01/rede.log.
