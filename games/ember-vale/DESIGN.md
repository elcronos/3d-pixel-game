# Ember Vale field notes

## Rhythm of an encounter

Get close before casting. Each expanding gold ring hits everyone within 3.2 cells once. Move while holding Pulse to cover several spirits. The pink marker gives 46 ticks of warning. Dodge out of its circle or activate Veil for just over a second of protection. Wait for the cooldown before blocking again.

## Walkthrough

1. Move right until both spirits are within reach. Hold Pulse until the first shrine clears. Release both actions, then choose Pulse for additional power.
2. Follow the center of the path across the arch. Fight from the middle of the next trio, stepping out of their overlapping circles. Take Pulse again for a shorter final fight or Veil for more hearts.
3. Cross the second bridge. Block the first curse and keep Pulse active. Move diagonally clear of the guardian's pink cross. The next Veil becomes available after roughly three seconds. Clear the guardian to restore the shrines.

## Implementation and critique

The valley uses continuous motion and collision, stepped sprite animation and a fixed 60 Hz action clock. Each cast keeps a bit mask so a spirit crossing the ring twice takes one hit. The common Vitality helper prevents stacked damage from simultaneous curses. Progress grants a level after two spirits and again after the next three.

The initial face read as a single dark mark. The final cream eye patch, projecting nose, long ears and turquoise cloak separate the hero from the pink spirits. The empty western edge now has a pine and crystal border. Keep the two bridge entrances clear as you add props.

To add an encounter, extend the spirit groups and map together, update the progression thresholds and add the extra inputs to the replay. Test both power and heart upgrades.
