# UNDERGROUND MOTO

A *Need for Speed Underground 2*-inspired open-city motorcycle racing game built in C++20 and Metal (Vulkan on Linux) with zero game engine, forked from [hit-and-ride](https://github.com/RitulKumawat/hit-and-ride).

## What's Inside (v2.3.0)

- **Connected Open World: `NEON BAY CITY` (Map 1) + `ROUTE 99 COASTAL HIGHWAY` + `BAYVIEW VILLAGE` (Map 2):**
  - Ride freely in 360° across **Neon Bay City**'s 6 East-West Avenues × 7 North-South Cross-Streets (**42 intersections**, **30 solid city blocks**, Downtown skyscrapers, Neon Market, Harbourfront Ferris wheel), then blast East out of Harbour Blvd along the **1.2 km Route 99 Coastal Highway** overlooking the bay straight into **Bayview Village** — **no loading screen!**
  - **Bayview Village (Map 2 — Typical American Roadside Village, ZERO Skyscrapers):** a charming 3×3 small-town street grid featuring a classic **American Gas Station** (*Route 99 Gas & Garage* with illuminated canopy, 4 pumps & tall roadside price pole), a 2-storey **American Roadside Motel** (*Bayview Motor Inn* with exterior balcony & retro neon sign), a 1950s **Roadside Diner & Water Tower**, a Village Roadhouse Pub, clapboard porch homes, wooden utility poles, and coastal pine groves.
  - Selecting **Bayview Village** for Free Ride from the Home Menu spawns you directly in the village (connected West via Route 99 to Neon Bay City), while Circuit/Sprint missions on `coast` also run through the sunset coastal village!
  - Plus *Red Mesa Canyon* and *Glacier Touge* playable at **Night**, **Sunset**, or **Day**.
- **True Story Mode + Free Ride + Dedicated Save (`underground_save.txt`):**
  - Start on the smallest bike (`NINETEEN 500`, 500cc single-cylinder, `$0`, `$500` cash, solo rider).
  - Clear **Prologue Mission 1**, then ride to one of the **Biker Gang Pubs** (in Neon Bay City or Bayview Village) to join a gang (`+$1,500` bonus) and **unlock the Customisation Shops**.
  - Earn Cash (`$`) & REP across **16 Night, Sunset & Day missions** to tune your bike and buy bigger machines (`SCAPEGOAT 700`, `BACKTALK 900`, `HEARSE 1800`, `ICEPICK 1000`).
- **Physical Shops (Shop-Only Customisation!) & Biker Pubs (10 Open-World POIs):**
  - **City Shops:** *Body & Paint Shop* (Harbour Blvd), *Apex Performance Shop* (Downtown Core), *Neon & Visuals Shop* (Neon Market).
  - **City Biker Pubs:** *Redline Tavern* (Old Town), *Apex Lounge* (Downtown Core), *Phantom Club* (Neon Market), *Jackals Bar* (Port Docks).
  - **Bayview Village POIs:** *Route 99 Gas & Garage* (American Gas Station & Tuning Bay) and *Bayview Motel & Bar* (American Motel & Roadhouse).
- **Expandable Full-Screen World Map & 51-Node 2D Turn-by-Turn GPS (`TAB`):**
  - Displays the entire connected region (**Neon Bay City + Route 99 Coastal Highway + Bayview Village**) with live **51-node Dijkstra shortest-path 2D GPS routing** across both maps, exact road distance, live street/district HUD readout, and turn-by-turn cues.
- **Reworked Motorcycle Handling (Controllable Power-Slides & Rear-Brake Slides) & Realistic Braking Audio:**
  - **Corner-Exit Power-Slides:** opening the throttle too early/hard while leaned in a bend gently steps the rear tire out (`POWER DRIFT`) with smooth self-centering stability — thrilling, expressive, and easy to control with zero unfair falls.
  - **Rear-Brake Slides:** heavy rear braking (`Space` / `B` or `Circle` / `B`) slides the rear tire cleanly (`REAR SLIDE`) to tighten corner entry, emitting tire smoke and recovering smoothly on release.
  - **Realistic Multi-Layer Braking & Slide Audio:** speed-tracked drilled stainless brake rotor & sintered pad friction whir, heavy front-tire asphalt rubber scrub + subtle ABS pulse, and organic pitch-modulated stick-slip rear tire slide sound (adapting to dry vs wet roads).
  - **Analog + Digital Instrument Cluster, Clutch-Kick Wheelies (`Shift` / `L1`), Manual/Auto Gearbox & Persistent FM Radio (`J`/`K`).**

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
cd hit-and-ride-nfs && git pull && rm -rf build rash && ./play.command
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
  tools/nfstest.cpp src/citygrid.cpp src/career.cpp src/track.cpp src/riders.cpp src/race.cpp src/rivals.cpp \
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
