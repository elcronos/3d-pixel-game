# Floe Post

Slide a little penguin across drifting ice, collect stamped letters and reach their matching post boxes without getting stranded on the wrong side of a channel.

## The route

Three turn-based boards form a single postal round. The first teaches braking against ice ridges. The second introduces a central channel and two competing deliveries. The third threads three deliveries through a broken floe.

There is no timer. Every direction sends the penguin as far as the clear ice permits. Sea and raised violet ridges stop the glide. Letters and boxes allow passage.

Mail changes hands only when the penguin stops. The orange satchel holds one letter. A matching delivery replaces the post box with a receipt. Deliver all six letters to finish the round.

## Controls

Arrow keys, WASD or the four diagonal touch arrows choose a glide.

- Right travels down-right.
- Down travels down-left.
- Left travels up-left.
- Up travels up-right.
- Undo with Space or J, or tap Undo.
- Reset the current floe with E or K, or tap Reset.

A fresh direction finishes the current animation immediately and starts the next glide. Undo restores the previous position, cargo and deliveries together.

## Strategy

Look beyond the envelope for the obstacle that will stop you on it. Work backward from each box. When a destination seems unreachable, approach its row from another corner.

A full satchel prevents another pickup. Passing over an envelope is safe. Undo is unlimited within the current board.

## Walkthrough

Each letter below is one directional input. R means Right, L means Left, U means Up and D means Down.

### Floe one

`R U L D`

Collect red on the first glide. Follow the north ridge around to the western delivery lane.

### Floe two

`U R D L U`

Collect gold and deliver it at the northern box.

`R D L D R`

Collect red against the eastern ridge and circle back through the western lane.

### Floe three

`L U R D L`

Carry red from the southwest to the central box.

`U L D R D R D L D`

Collect gold in the upper inlet and reach its southern box.

`U L U L D R D L U`

Return through the middle, collect plum and deliver it to the northern box.

## Art direction

A vermilion scarf trails behind a black and cream penguin. Its oversized dispatch satchel, projecting beak and orange feet keep the silhouette readable against pale ice.

Milky aqua banks surround blue skating lanes. Violet ridges and dark water define stopping points. Letters share their destination's color and stamp motif. Completed posts change into small teal checks.

The walking pose extends a flipper and separates the feet. Glide animation eases toward the stopping cell with a short ice wake.

## Extending the game

Add another board by defining its start, sea, ridges, letters and destinations. Keep each pickup and delivery reachable as a resting cell. Extend the stage limit and update the progress display.

The movement rule is centralized in `stop`. New terrain can change stopping behavior there without changing the visual glide. Additional postal colors need matching envelope and box sprites, a name and a palette index.

## Verification

The deterministic replay in meta.json delivers all six letters. See the [release checks](../../README.md) for platform results.
