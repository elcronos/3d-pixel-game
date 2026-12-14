# Neon Tides

Neon Tides is a short real time rhythm concert. You play a small electric blue otter drummer with big headphones and a coral scarf. The otter stands on a floating purple stage in a midnight sea. A crowd of starfish bobs in the water in front of the stage. Keep them lit by striking two drums in time.

## The loop

Glowing glyphs slide down two lanes toward two drums beside the otter. Orange sun glyphs come down the left lane to the orange Sun drum. Turquoise crescent glyphs come down the right lane to the turquoise Moon drum. Press Sun or Moon as a glyph lands on its drum. A good strike lights a starfish and grows your combo. A miss or a wrong drum dims two starfish. If every starfish goes dark the crowd drifts away and the song ends. Finish the song with any starfish still lit for an encore.

## Controls

Sun strikes the left drum. Moon strikes the right drum. Nothing else is needed. The otter never walks. On the board the sun lane runs down toward the lower right and the moon lane runs down toward the lower left, so both glyphs fall into the center of the stage.

## Timing and score

The song uses a steady beat of 45 ticks, about 1.33 beats per second. Each strike is judged against the moment its glyph reaches the drum. Within 4 ticks is PERFECT, within 9 is GOOD, and within 13 is OK. The hint line says whether a GOOD or OK strike was early or late. Points grow with the combo up to triple value. The crowd starts with seven lit starfish out of ten. Every hit relights one. Every miss dims two, so four misses in a row end the show. A press with no glyph near the drum is OFFBEAT. It breaks the combo but costs no starfish.

## The song

Two count in chimes play first while the first sun glyph is already gliding in. The song then plays 36 notes in three phrases of twelve, lasting about 28 seconds. Sway alternates Sun and Moon. Pairs doubles each drum, Sun Sun Moon Moon. Waves mixes doubles and singles so you must read each glyph. Every hit plays a rising pentatonic note, with Moon a little higher than Sun and each phrase higher than the last.

## Playing without sound

Everything you hear is also on screen. The drum you need next wears a bright rim that flashes white on each beat. The next glyph carries a sparkle. The center dais, speakers, edge lights and starfish all bounce on the beat. Gold sparks mean PERFECT, white sparks mean GOOD, lavender means OK, and a splash means a miss. The starfish row is your health bar.

## Strategy

Watch the lane, not the drum. A glyph needs three lane cells to arrive, which is two full beats of warning. Tap on the pulse of the stage rather than when the glyph first touches the rim. In Pairs, strike the same drum twice without hurrying. In Waves, read the next glyph before the current one lands. Low on starfish, chase safe OK strikes rather than risky early taps.

## Art direction

The palette is a deep navy midnight with saturated sunset orange and sea turquoise accents. Magenta and gold edge lights chase around the stage. The otter has a navy outline, a pale muzzle, blushing cheeks, and glowing turquoise headphone cups. The coral scarf trails to the right in the idle pose and flies left in the strike pose, so the silhouette changes clearly. The strike pose raises one stick overhead, swings the other down, squeezes the eyes shut, opens the mouth and kicks a leg. Starfish switch to a dim lavender shape when they lose heart.

## Walkthrough

Press nothing during the count in. When the first sun glyph reaches the left drum, press Sun. Then press Moon for the crescent, and keep alternating for the first twelve notes. In the second phrase press Sun twice, then Moon twice, and repeat. In the last phrase follow the glyphs in the order Sun Moon Moon Sun Moon Sun Sun Moon Sun Moon Moon Sun. After the last note the otter takes a bow and the starfish cheer.

## Extending

Write a new chart string with S and M letters to make a new song. Keep the length in step with kNotes and kPhraseLen. Change the Beat values to speed up or slow down, and adjust kTravel so glyphs still take about two beats to arrive. New phrase names live in statusText. Add a held note by giving a glyph a tail and checking holdA or holdB. A new venue can reuse the stage functions with fresh tiles and scenery.
