# Moss Vault field notes

## The run

Select a seed from 1 through 99 with Seed before moving. A fresh run begins at 1. To retry another map, tap Seed until its number returns. Each seed generates three connected floors. Time stops between turns. Beetles follow a shortest path every other step. If they enter your cell you lose health. Step into them first to defeat them. Thorns cost a heart once.

Stun stops every beetle for three steps and recharges in eight. Seed spends one stored pod to recover up to two hearts during play. Collect the red berries to replenish pods. Each descent grants one heart. Reach the last staircase with its key to win.

## Seed 1 walkthrough

The key is at the right corner on the first floor, left corner on the second and right again on the third. The stair is always at the lowest corner. The following input sequence uses U, D, L and R for arrow keys, A for Stun and B for Seed. Right travels down-right, Down down-left, Left up-left and Up up-right.

```text
DADRRDDRRRARUURRUUDADDDBDDLLLBALDDRRRR
ARRDDDDDDALLDDUURRADDRRRRRR
ARRDDRRUUARRRRDDDDADDDBD
```

## Implementation and critique

Each 11×11 maze starts as a depth-first spanning tree with extra connections. The secondary random stream is determined by the seed and floor number. Key, stair, beetles, pods and thorns have distinct starting cells. The shared tests verify connectivity across all 297 floor layouts. A controller test also clears each of the 99 seeds using only movement, Stun and Seed. The shipped replay demonstrates seed 1.

The mushroom cap and green pack distinguish the courier from purple beetles. Repeated border weeds distracted from the route in early captures. Moss pillars and cyan torches now break up the perimeter. Beetles rise above items they share so a key stays visible. Retest passage width and item placement whenever changing the map size.
