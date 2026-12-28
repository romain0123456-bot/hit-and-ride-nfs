# UNDERGROUND MOTO

A *Need for Speed Underground 2*-inspired open-city motorcycle racing game built in C++20 and Metal (Vulkan on Linux) with zero game engine, forked from [hit-and-ride](https://github.com/RitulKumawat/hit-and-ride).

## What's Inside

- **Full Metropolis (`NEON BAY CITY` — 8.97 km, 6 named districts):** *Harbour Boulevard* (with a 1 km drag straight), *Old Town*, *Downtown Core*, *Neon Market*, *Port Docks*, and *El-Way Express*, plus 3 surrounding regions (*Bayview Coast*, *Red Mesa Canyon*, *Glacier Touge*).
- **Day, Sunset & Night Races:** Switch lighting live (`T` on Home, or in Pause / Garage) between wet neon night with reflections, golden sunset, and bright dry daylight.
- **5 Underground Modes (Zero Road Rash Combat):**
  - **Free Roam** — cruise the entire city, earn Near-Miss NOS, and challenge roaming rival crew riders to instant 1v1 street **Outrun** duels (`Space` / `X`).
  - **Circuit** — multi-lap street races through city traffic.
  - **Sprint** — point-to-point street dashes across city districts.
  - **Drag** — 1 km manual-shift quarter-mile on Harbour Boulevard with Launch Control and green-zone **Perfect Shifts**.
  - **Outrun** — 1v1 underground duel; pull 200 m ahead of your rival to take the win.
- **Garage & Tuning Shop:** Buy all 5 motorcycles with earned Cash (`$`), upgrade 5 performance categories per bike (**Engine / ECU**, **Turbo / NOS**, **Brakes**, **Tires & Suspension**, **Weight Reduction** — Stages 0 to 3 with real physics gains), pick from **12 Underground paints**, **real 3D Neon Underglow lighting** (8 neon colours + Off), and **4 custom NOS exhaust flames**.
- **4 Joinable Biker Gangs (Crews):**
  - **Midnight Apex** (+15% NOS recharge & Sprint top speed)
  - **Redline Syndicate** (+15% Cash on every race & mission)
  - **Iron Jackals** (+12% Launch & Drag acceleration)
  - **Neon Phantoms** (+20% Crew REP & Outrun rewards)
  - Progress through 6 Crew Ranks (`ROOKIE` → `KINGPIN`).
- **16 Career Missions:** Structured Night, Sunset, and Day missions across all 4 gangs and modes with Cash & REP payouts and a live Mission Tracker.
- **Persistent In-Game FM Radio:** 5 procedurally synthesized FM stations (including `99.9 FM UNDERGROUND — MIDNIGHT SHIFT` at 128 BPM) + Radio Off. Keep your station playing across menus, garage, and races, and switch live while riding (`Q` / `E` or `L1` / `R1`).

## Build & Play

### On a Mac (Apple Silicon, macOS 15+)

```bash
xcode-select --install        # Apple Clang, if not installed yet
git clone https://github.com/romain0123456-bot/hit-and-ride-nfs.git
cd hit-and-ride-nfs
./play.command
```

The first launch downloads the free CC0/CC-BY 3D models, skies, and textures, compiles the Metal binary, and prepares the 4 worlds + 5 synthesized FM radio tracks.

To build a standalone `.dmg` locally on your Mac:

```bash
mac/make_dmg.sh
```

Every push to `main` also triggers `.github/workflows/mac.yml` on GitHub Actions (`macos-15`) to produce the `HitAndRide-mac` (`.dmg`) artifact.

### On Linux (Vulkan 1.3 + SDL3)

```bash
cmake -S linux -B build/linux -G Ninja && cmake --build build/linux -j 4
linux/play.sh
```

### Headless Verification Suites

```bash
# Underground Moto automated test suite (city geometry, Day/Sunset/Night, tuning, Drag manual shift, Outrun, Near-Miss NOS, 5th FM radio synthesis, 16 missions)
clang++ -std=c++20 -O2 -fblocks -include linux/shim/prefix.h -Ilinux/shim -iquote src \
  tools/nfstest.cpp src/career.cpp src/track.cpp src/riders.cpp src/race.cpp src/rivals.cpp \
  src/items.cpp src/crash.cpp src/music.cpp linux/system.cpp -lzstd -lpthread -lm -o /tmp/nfstest && /tmp/nfstest
```

## Controls

### Keyboard

| Key | Action |
|---|---|
| `Up` / `W` | Throttle |
| `Down` / `S` | Brake / Reverse |
| `Left` / `Right` (`A` / `D`) | Steer & lean |
| `N` | Fire NOS (recharges via Near Misses, slipstream & cornering) |
| `Space` / `X` | Challenge nearby crew rider to Outrun (Free Roam) / **Shift Up** (Drag) |
| `Z` / `B` | **Shift Down** (Drag) |
| `Q` / `E` | Previous / Next FM Radio station (while riding) — Switch Garage Tabs (in Garage) |
| `Tab` | Switch Garage Tabs (Paint / Tuning / Neon & Flames) |
| `T` | Cycle Time of Day (Night / Sunset / Day) on Home |
| `M` | Mute / Unmute FM Radio |
| `C` | Third-person / First-person camera |
| `R` | Reset to road (or quick Ride Out from Garage) |
| `F` | Toggle Fullscreen / Window |
| `Esc` | Pause / Back |

### Controller (Xbox / DualShock 4 / DualSense)

| Xbox | PlayStation | Action |
|---|---|---|
| `RT` / `LT` | `R2` / `L2` | Throttle / Brake |
| Left stick / D-pad | Left stick / D-pad | Steer |
| `A` | `Cross` | Fire NOS |
| `X` | `Square` | Challenge Outrun (Free Roam) / Shift Up (Drag) / Garage Tab |
| `B` | `Circle` | Shift Down (Drag) / Back |
| `LB` / `RB` | `L1` / `R1` | Switch FM Radio station (or Shift Down / Up in Drag) |
| `Y` | `Triangle` | Camera view |
| `View` / `Menu` | `Share` / `Options` | Reset / Pause |

## Credits

Forked from [RitulKumawat/hit-and-ride](https://github.com/RitulKumawat/hit-and-ride). 3D bike, car, and rider models are CC BY 4.0 and skies/surfaces/plants are Poly Haven (CC0); see [CREDITS.md](CREDITS.md).
