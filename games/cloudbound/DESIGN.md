# Cloudbound

Move along the garden path with A and D, arrows or the stick. Jump with Space or J. Dash midair with E or K. Q and R rotate the view. After a quarter turn use up or down to travel along the path. The route follows one horizontal world axis.

## Flight plan

Hold right and press Jump as the hare enters the gold edge tile. A small star above the hare marks the ideal takeoff. The first three leaps require only a running start. The last of these lands on a rising lift. Use Dash once in the air across the two gaps marked by feathers. Finish with a normal running jump to the blue mill's island. Walk to the flag. All six coins are optional.

Lanterns at islands three, five and six become checkpoints on landing. A fall costs a life. Retry starts the full course again. A golden coin sits near each apex. After jumping, release right briefly to shorten a landing or use Dash to extend it. Dash recharges when the hare touches ground.

## Art and code

White ears and a streaming red scarf identify the hare against the gold paths. The airborne pose splits the boots and spreads the forepaws. A shadow stays on the supporting surface. The shared Jump controller offers six ticks of grace and a seven-tick input buffer. Passing the lift’s vertical travel from one frame to the next prevents the ascending surface from slipping through the hare’s feet. The stage table defines the inclusive horizontal span, lift in thirty-seconds and grass tint of each garden. Keep the lantern locations and feather signs aligned when changing spans.
