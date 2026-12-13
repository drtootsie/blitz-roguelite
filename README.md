# Blitz Roguelite

Arcade Sports Roguelite (*Tape to Tape* x *NFL Blitz / NFL Street / NBA Jam*) built in **C++20 + SDL2** targeting **Linux, Windows, and Xbox One Dev Mode (`.appx`)**.

## Core Loop
- **Draft Captain & Archetype:** Speedster, Enforcer, Sharpshooter, Playmaker.
- **3-4 Match Tournament Bracket:** Fast 2-3 minute arcade matches across Football (5v5 Blitz/Street), Basketball (3v3 NBA Jam), and Soccer (3v3 Strikers).
- **Between-Match Roguelite Relics:** Pick 1 of 3 rule-breakers (*Permanent On Fire*, *Explosive Tackles*, *Magnetic Ball*, *Teleport Pass*).
- **Boss Finals & Meta-Progression:** Persistent achievements and currency via `SDL_GetPrefPath()`.

## Build (Linux)
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j
./build/blitz_roguelite
```
