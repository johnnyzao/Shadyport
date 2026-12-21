# Urban figures

Standalone study. No game, scenery, character or animation file from another project goes into the models. The concept images are generated illustrations and exist separately from the editable Blender scenes.

## Art

- [Íris](references/Iris.png) wears a violet windbreaker with light inserts, trousers with side pockets and a black nylon bag. The tied-up hair extends the silhouette above the collar.
- [Nico](references/Nico.png) has a scarf with topographic lines, a hibiscus shirt and a leather bag. In the back view, the scarf knot and the reflections on the metal fittings sit on different planes.
- [Nilo](references/Nilo.png) holds the strap of a compact pouch. The green jacket has ribbed cuffs. The configuration of the strap in the generated images may vary between views.
- [Third-person view](references/Third-person.png) and [carrying poses](references/Iris-cargo.png) are studies of framing and weight. The four poses illustrate carrying and are not an articulated sequence ready for playback.

## Independent model

Open [Nilo-Walk.blend](Nilo-Walk.blend) in Blender 5.2.5. Space plays the walk in place. The action has keys between 1 and 25 and the playback range goes from 1 to 24, at 24 frames per second. The last reference frame matches the first. The presentation rotation belongs to the video. The skeleton has 28 bones. The support shifts between the heel and the front of the foot. The tilt of the head partly compensates for the movement of the shoulders. The right hand follows the stride, the left stays next to the strap.

The [video](Nilo-360.mp4) shows the real geometry. The starting scene [Nilo.blend](Nilo.blend) has the static pose, two cameras, procedural materials and studio lighting. The [body](Nilo-Body.png) and [portrait](Nilo-Portrait.png) renders are from that version. The [walk script](Walk.py) adds the rear section of the strap, hides rigid seams and calculates the pose of the legs. To generate the walk files again, in a copy of the folder, use `blender -b Nilo.blend -P Walk.py -- --filme`.

The model is a prototype. The face, hair, hands, folds and shoulders have less detail than the illustration. The clothing has no cloth simulation. The movement is an original walk, with no running or box carrying. Íris and Nico exist only as visual proposals.
