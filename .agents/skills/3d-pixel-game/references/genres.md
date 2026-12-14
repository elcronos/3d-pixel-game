# Rules for active play

Choose one central skill the player improves. Give it a clear visual cue, immediate feedback and a recovery. A racing game needs handling and overtaking. A sports game needs interception and a contest for points. Changing a puzzle's art will not supply these decisions.

## Shared C++20 APIs

These headers are already included. Use only the systems your design needs. Time is in 60 Hz simulation ticks. No extra includes. Keep position in cells. Render from the same values you test for contact.

- Racing and sports use iso::motion::Vec{x,y} with +, -, scalar multiplication, length() and unit(). near(a,b,radius) tests a combined contact radius. approach(value,target,maxDelta) eases speed. reflect(float& position,float& speed,low,high,restitution=1) handles overshoot. Drive car{} with car.tick(steer,targetSpeed,throttle=.002f,handling=.012f,maxLateral=.085f) updates car.speed and car.lateral. Integrate both once per tick, telegraph bends, keep a wide racing line, vary boost or grip.
- Platformer uses iso::motion::Jump jump{} with jump.tick(pressed,floorHeight,impulse=.19f,gravity=.008f). Gives jump.height, jump.velocity and jump.grounded. Six ticks of grace after an edge and buffered presses. Feed -100 as floor in gaps, detect a fall above that limit, keep jump shadows on the ground and plan forgiving landings. Put world lift in 1/32 units. Use held direction and jump together.
- Action RPG and survival use iso::adventure::Meter energy{value,capacity} with gain(n), drain(n), spend(n) and empty(). Vitality body{{value,capacity}} with body.tick() before contacts and body.hit(damage,graceTicks) handles invulnerability, body.health is a Meter. Progress rank{} gains levels via rank.earn(amount), see rank.level and rank.xp. Telegraph dangers before damage. Give survival resources different costs and a legible deadline.
- Roguelike uses iso::adventure::Random rng{123u} with below(n). Maze<9> maze{} with maze.carve(rng), maze.floor(x,y) and maze.nextStep(x,y,targetX,targetY) returning a pair. Use an odd size. State the seed and maintain reachability. Offer a choice of routes or builds and a way to play a different run.
- Stealth uses iso::strategy::shuttle(turn,first,last,phase=0,dwell=1) and ray(x,y,dx,dy,length,blocks,visit) with two lambdas taking integer coordinates. Use the exact same cells for the patrol preview and danger. Provide cover and a readable alert.
- Simulation uses iso::strategy::Batch batch{} with batch.start(duration,quantity=1), tick(units=1), remaining(), ready(), idle() and take(). Reserve the cost before starting. Let at least two strategies make progress and communicate net income and deadlines.
- Rhythm uses iso::rhythm::Beat beat{firstTick,interval,window} with center(index), offset(tick,index), accepts(tick,index) and missed(tick,index). Zero-based notes and inclusive hit windows. Use early visual cues and late tolerance, an audible count-in, distinct glyphs and a playable muted path. For two stationary lanes set "controls":"duet" in board meta.json. A is the left thumb, B is the right. Use ordinary "move" controls otherwise.

For isometric games use optional "background":"cavern" or "background":"moonsea" in meta.json if the location calls for it. Otherwise omit it. Use s.hint(desktopText,touchText) to give different cues on a touchscreen. The four diagonal arrows follow screen directions. Touch down-right means grid R, up-right is U, up-left is L and down-left is D. A duet chart has no movement controls. Its proof may only use A, B and wait.

For any genre you can use s.burst(x,y,colorIndex,ageTicks,duration=18,radius=.65f,lift=12) for a short action effect. Keep its timer in Game. Separate the hero from every floor by value and shape, check the smallest phone framing and distinguish color cues by shape. Keep HUD prompts short enough to read between actions. Reserve hero and walk for the controlled actor. Give its signature action its own animation or clearly visible effect.

## Replays

A direction and one button can be held together with R+A30 or U+B12. The number after a chord applies to both. Every token, including a wait, has one additional neutral tick. Keep under 72000 total ticks. For real-time movement allow long held commands. A simulator must be able to lose honestly if it misses the objective. Use a fresh Game for the winning replay. Test a different input sequence that loses or recovers, then restart. A successful fast replay does not establish human difficulty or pacing.
