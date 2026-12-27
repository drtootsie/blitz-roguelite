# Blitz Roguelite Roadmap

Inspired by *Tape to Tape*, *NFL Blitz*, and *NFL Street*. *(Basketball moved to `jam-roguelite`; Soccer moved to `strikers-roguelite`.)*

## 1. Roguelite Run & Meta-Progression
- [x] **Captain & Archetype Draft:** Pick Speedster, Enforcer, Sharpshooter, or Playmaker with unique active signatures.
- [x] **Tournament Bracket & Rival Scouting:** 4-round knockout bracket leading to Boss Teams (*Gridiron Titans*, *Monstar Five*, *Iron Strikers*).
- [x] **Between-Match Relic Draft (1-of-3):** *Permanent On Fire*, *Explosive Tackles*, *Magnetic Ball*, *Teleport Pass*, *Giant Goalposts*, *Bumper Walls*, *Rocket Arm*, *Greased Pig*, *4th-Down Assassin*, *Blitzkrieg*, *Ice in Veins*, *Chain Mover*. (#60)
- [x] **Duo / Synergy Relics (*Hades* / *Enter the Gungeon*):** Combining compatible relics unlocks evolved *Duo Relics* (*Shockwave Blitz*, *Warp Inferno*, *Pinball Fortress*, *Cryo Cannon*, *Phantom Chain*, *Thunder Blitz*, *Clutch Reaper*) with distinct on-field effects and HUD badges. (#61)
- [x] **Halftime Chaos Modifiers (*Mario Party*):** Random 30-second arcade twists (*Golden Ball 2x Pts*, *Low Gravity*, *Bumper Turf*).
- [x] **Curse / Risk-Reward Modifiers:** High-stakes pact nodes (e.g., *2x Score / No Turbo Regen*, *Sudden Death Overtime*).
- [x] **Locker Room Meta-Shop & Currency:** Spend Trophy Tokens between runs to unlock new captains, stadiums, and starting relics.
- [x] **Persistent Achievements (`SDL_GetPrefPath`):** *Boomshakalaka (10 On-Fire streaks)*, *No Flags Allowed (50 late hits)*, *Triple-Sport Champion*.

## 2. Football Mode (NFL Blitz / NFL Street)
- [x] **5v5 No-Penalty Blitz Rules:** 30-yard first downs, unlimited late hits after the whistle, and instant turnover fumbles.
- [x] **Turbo Meter & Wall-Juke / Spin Moves:** Street-style wall-runs, hurdles, stiff-arms, and diving catches.
- [x] **Arcade Playbook & Audibles:** 4-button quick playbook (*Da Bomb*, *Hail Mary*, *QB Sweep*, *Blitz Package*).
- [x] **Gamebreaker Meter (NFL Street):** Fill meter via big hits/jukes to trigger an unstoppable slow-mo scoring drive.

## 3. Audio, Polish & Local Co-Op
- [x] **2–4 Player Local Couch Co-Op / Versus:** Multi-controller `SDL_GameController` support for Xbox One Dev Mode.
- [x] **Announcer Callout Banner & Screen Shake:** Dynamic arcade callouts (*"FROM DOWNTOWN!"*, *"HE'S ON FIRE!"*, *"TOUCHDOWN!"*).
