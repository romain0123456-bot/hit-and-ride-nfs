# UNDERGROUND MOTO

A *Need for Speed Underground 2*-inspired open-city motorcycle racing game built in C++20 and Metal (Vulkan on Linux) with zero game engine, forked from [hit-and-ride](https://github.com/RitulKumawat/hit-and-ride).

## What's Inside (v2.1.0)

- **True Story Mode + Free Ride + Dedicated Save (`underground_save.txt`):**
  - Start on the smallest bike (`NINETEEN 500`, 500cc single-cylinder, `$0`, `$500` cash, solo rider).
  - Clear **Prologue Mission 1**, then ride to one of the **4 Biker Gang Pubs** on the city map to join a gang (`+$1,500` bonus) and **unlock the 3 City Customisation Shops**.
  - Earn Cash (`$`) & REP across **16 Night, Sunset & Day missions** to tune your bike and buy bigger machines (`SCAPEGOAT 700`, `BACKTALK 900`, `HEARSE 1800`, `ICEPICK 1000`).
  - **Free Ride — Explore City** is always 1 click away from the Home Menu for open two-way cruising, plus explicit **Save Career** buttons in Home, Settings, and Pause.
- **Open-City Metropolis (`NEON BAY CITY` — 8.97 km, 16.8 m 4-lane boulevards, 6 districts):**
  - Open urban sidewalks on straights, denser cross-streets, two-way Free Ride cruising (no wrong-way barrier), and live glowing 3D neon street beacons outside every Shop, Biker Pub, and Mission meetup.
  - Plus 3 surrounding roads (*Bayview Coast*, *Red Mesa Canyon*, *Glacier Touge*) playable at **Night**, **Sunset**, or **Day**.
- **Physical City Shops (Shop-Only Customisation!) & 4 Biker Gang Pubs:**
  - **Body & Paint Shop** (*Harbour Blvd*) — 12 Underground paints & motorcycle dealership.
  - **Apex Performance Shop** (*Downtown Core*) — Engine/ECU, Turbo/NOS, Brakes, Tires & Weight upgrades (Stages 0–3).
  - **Neon & Visuals Shop** (*Neon Market*) — Real 3D Neon Underglow lighting (8 colours) & 4 NOS exhaust flames.
  - **4 Biker Gang Pubs** (*Redline Tavern*, *Apex Lounge*, *Phantom Club*, *Jackals Bar*) — Ride to any Pub and enter it to join that gang and activate its passive perk.
- **Expandable Full-Screen World Map & Live GPS Guidance (`TAB`):**
  - Open the full interactive city map at any time (`TAB` while riding or from Home / Pause), browse all 3 Shops, 4 Biker Pubs & Story Mission markers, click or select any destination (`ENTER`) to plot a **live GPS route** on both the Full Map and Minimap, with distance & directional cues (`AHEAD >>>` / `<<< TURN AROUND`) and arrival entry prompts.
- **Motorcycle Analog + Digital Instrument Cluster:**
  - Circular analog Tachometer with bike-accurate redline ticks, sweeping needle, shift light LED, digital RPM readout, large digital `KM/H`, Gear & `MANUAL`/`AUTO` badge, live `F-BRK` / `R-BRK` / `CLUTCH` telemetry bars, live `WHEELIE XX°` badge, and NOS bottles.
- **Separated Front & Rear Brakes, Clutch-Kick Wheelies & Manual/Auto Gearbox:**
  - Independent **Front Brake** (`Down` / `S` or `L2` / `LT`) and **Rear Brake** (`Space` / `B` or `Circle` / `B`) with trail-braking turn-in and zero unrealistic low-speed stoppies.
  - **Clutch (`Shift` or `L1` / `LB`):** hold to disconnect drive and free-rev the engine; release while revving to pop a real 3D **wheelie** around the rear axle, balance with throttle, and bring the nose down cleanly with the rear brake.
  - Toggle **Transmission (`AUTOMATIC` / `MANUAL`)** anytime in Settings or Pause.
- **Persistent In-Game FM Radio:** 5 procedurally synthesized FM stations (including `99.9 FM UNDERGROUND — MIDNIGHT SHIFT` at 128 BPM) + Radio Off (`J` / `K` or `D-Pad L/R`).

## Build & Play

### On a Mac (Apple Silicon, macOS 15+)

```bash
xcode-select --install        # Apple Clang, if not installed yet
git clone https://github.com/romain0123456-bot/hit-and-ride-nfs.git
cd hit-and-ride-nfs
./play.command
```

Already cloned? Update and rebuild in one command:

```bash
cd hit-and-ride-nfs && git pull && ./play.command
```

To build a standalone `.dmg` locally on your Mac:

```bash
mac/make_dmg.sh
```

### On Linux (Vulkan 1.3 + SDL3)

```bash
cmake -S linux -B build/linux -G Ninja && cmake --build build/linux -j 4
linux/play.sh
```

### Headless Verification Suite

```bash
clang++ -std=c++20 -O2 -fblocks -include linux/shim/prefix.h -Ilinux/shim -iquote src \
  tools/nfstest.cpp src/career.cpp src/track.cpp src/riders.cpp src/race.cpp src/rivals.cpp \
  src/items.cpp src/crash.cpp src/music.cpp linux/system.cpp -lzstd -lpthread -lm -o /tmp/nfstest && /tmp/nfstest
```

## Controls

### Keyboard

| Key | Action |
|---|---|
| `Up` / `W` | Throttle |
| `Down` / `S` | **Front Brake** / Reverse |
| `Space` / `B` | **Rear Brake** (trail-brake & wheelie control) |
| `Shift` | **Clutch** (hold + rev + release to pop a **Wheelie**!) |
| `Left` / `Right` (`A` / `D`) | Steer & lean |
| `X` / `Z` (or `E` / `Q` in Manual) | **Shift Up / Shift Down** (Manual Gearbox & Drag) |
| `Tab` | Open **Full-Screen World Map & GPS** |
| `Enter` / `H` | Enter nearby **City Shop / Biker Pub** or challenge Outrun duel |
| `N` | Fire NOS (recharges via Near Misses, Wheelies & slipstream) |
| `J` / `K` | Previous / Next FM Radio station |
| `M` | Mute / Unmute FM Radio |
| `T` | Cycle Time of Day (Night / Sunset / Day) |
| `C` | Third-person / First-person camera |
| `R` | Reset to road (or Back to Street from Shop) |
| `F` | Toggle Fullscreen / Window |
| `Esc` | Pause / Back |

### Controller (Xbox / DualShock 4 / DualSense)

| Xbox | PlayStation | Action |
|---|---|---|
| `RT` / `LT` | `R2` / `L2` | Throttle / **Front Brake** |
| `B` | `Circle` | **Rear Brake** |
| `LB` | `L1` | **Clutch** (rev + release for **Wheelie**) |
| `RB` / `X` | `R1` / `Square` | **Shift Up / Shift Down** (Manual Gearbox & Drag) |
| Left stick | Left stick | Steer & lean |
| `A` | `Cross` | Fire NOS |
| `D-Pad Up` | `D-Pad Up` | Enter **Shop / Biker Pub** or Outrun Duel |
| `D-Pad L / R` | `D-Pad L / R` | Previous / Next FM Radio station |
| `Y` | `Triangle` | Camera view |
| `View` / `Menu` | `Share` / `Options` | Reset / Pause |

## Credits

Forked from [RitulKumawat/hit-and-ride](https://github.com/RitulKumawat/hit-and-ride). 3D bike, car, and rider models are CC BY 4.0 and skies/surfaces/plants are Poly Haven (CC0); see [CREDITS.md](CREDITS.md).
