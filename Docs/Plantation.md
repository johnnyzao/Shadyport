# The Basement

## The first round

In the empty base, look for the hatch 3.5 m towards the negative X axis from the centre of the plot. At the bottom of the stairs you have the pots in the centre, the two benches on opposite sides and the shelf and the locker on the back wall.

In the private base, use **Interact** (**E** by default) on the hatch. You start with four pots and a single free cutting per profile. Use the same key on an empty pot to plant. Come back after an hour and harvest before the automation to get ten leaves. At the bench, hold Interact for three seconds to finish the bag in progress. Collect it from the shelf to store it in the base storage.

Time keeps counting in Bahia and with the game closed. When you return, check the summary and free up space where production has stopped. A ready plant waits 15 minutes and then gives six leaves automatically. If they do not all fit, it stays waiting. After 24 harvests, clear the dry plant and put in another cutting. The leaves stay in the Basement. The bench uses five game units per bag in five minutes. The store holds 120 leaves. The shelf stops production at 40 bags.

## Balance

Option 1 is the default layout. This stage includes the interior of the Basement. Collection in Bahia, transport to the city and fitting accessories to weapons are left for the next integration.

## Electrical panel

| Upgrade | Credits | Effect |
| --- | ---: | --- |
| Pot table | 5 000 per level | Four more per level, up to twelve |
| Strong floodlights | 7 500 | Growth in 48 minutes |
| Ventilation | 5 000 | One more leaf per automatic harvest |
| Irrigation | 10 000 | Two more leaves per automatic harvest |
| Second bench | 12 000 | One bag in 150 seconds |
| Larger shelf | 8 000 | Capacity for 80 bags |

## Maintenance

Adjust the initial values in [Balance and Rules](../Source/Shadyport/Gameplay/Farm/ShadyportFarmRules.h). The times are in seconds. Crops contains the plant type and the yield. UpgradeCost and UpgradeLevels follow the order of the table. The Advance function uses events and UTC seconds. Setting the clock back keeps the remaining time. Setting it forward may favour the player while the profile is local.

The plantation uses Saved/SaveGames/Farm-v1.json and one previous copy. The credits stay in the profile. If a save warning appears, keep both files, close the competing window and check the balance before repeating a purchase. A repeated receipt must not add the cargo again. The trials use isolated profiles with -ShadyportBayProbe. The one-hour or ten-hour advance through the K menu is for development only.
