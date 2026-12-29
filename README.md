# UNDERGROUND MOTO

A *Need for Speed Underground 2*-inspired open-city motorcycle racing game built in C++20 and Metal (Vulkan on Linux) with zero game engine, forked from [hit-and-ride](https://github.com/RitulKumawat/hit-and-ride).

## What's Inside (v3.1.0 — Pluie, Flammes & Burnout Edition)

- **Rain & Flames Underground VFX (NEW in v3.1.0):**
  - **Dynamic Colored Exhaust Flame Reflections on Puddles:** every **NOS boost**, **Pops & Bangs** crackle, and **Anti-Lag** burst projects a real-time colored dynamic `Light` matching your chosen exhaust flame hue directly onto mirror-smooth rain puddles, wet asphalt, nearby cars, and the concrete walls of the Tunnel de la Corniche.
  - **Enhanced Rain Puddles, Wet Roost Spray & Helmet Visor Raindrops:** deeper mirror puddles (`roughness 0.018`), livelier raindrop ripples, richer tire spray in *Nuit Néon Pluvieuse*, plus animated refracting **raindrops on your helmet visor** in 1st-person (`C`) view.
  - **Persistent Black Rubber Skidmarks:** drifts, hard braking, and burnouts leave persistent rubber trails on the tarmac (up to 320 fading road decals).
- **Realistic 4-Step Clutch-Drop Burnout, Tire Temp & Dyno Boost / Anti-Lag (NEW in v3.1.0):**
  - **Realistic Clutch Burnout:** hold **Front Brake (`Down`/`L2`) + Clutch (`Shift`/`L1`) + Throttle (`Up`/`R2`)** to stage & rev, then **release Clutch** — the rear tire breaks traction *gradually*, spins independently in a **neon-lit smoke cloud**, heats up (`PNEU °C` HUD readout), and hooks into a punchy **Burnout Launch** when you release the front brake (also works on the Drag start grid!).
  - **Dyno ECU Boost Map (`ÉCO · COUPLE / STREET / RACE · HIGH BOOST`) & Exhaust Mode (`STOCK / POPS & BANGS / ANTI-LAG`)** inside Performance Shops with live HP/Nm curve updates and Anti-Lag sustained turbo spool!
- **Arcade-Sim Stunts, Pops & Bangs & High-Speed VFX:**
  - **Stoppies (front-wheel endos)** under hard front braking with 3D front-axle pivot and HUD badge, plus **clutch-kick wheelies**, **footpeg sparks** at deep lean angles, and **exhaust Pops & Bangs** backfire flames + audio crackles on off-throttle decel.
  - **Radial Motion Blur + Chromatic Aberration + HUD Speed Lines + Screen Shake** at > 210 km/h and under NOS, **Near-Miss micro slow-mo + crisp whoosh**, forgiving wall-scrape bounces, and `< 1.25 s` instant arcade crash respawn.
- **Adaptive Underground Audio & 2000s FM Radio (6 Stations):**
  - **Turbocharger spool whine + Blow-Off Valve (`BOV`) flutter** on throttle lift & upshift, **concrete Tunnel Reverb + automatic music ducking (-32%)** inside tunnels/overpasses, and **NOS sub-bass punch**.
  - **6 persistent 2000s Underground FM stations** (`J`/`K`): *101.9 Underground Breaks*, *95.7 Street Cypher (94 BPM Hip-Hop)*, *107.7 Overdrive Rock*, *98.5 Synthwave Nights*, *104.3 Liquid DnB*, *92.1 Côte d'Azur Drive* + *OFF*.
- **Deep Underground Customisation, Interactive Dyno Bench & Visual Star Rating:**
  - **Paint Finishes** (*Gloss, Matte, Metallic Flake, Pearlescent Fresnel, Mirror Chrome*), **5 Procedural 2000s Vinyls** (*Racing Stripes, Street Flames, Tribal 2000s, Checkered Flag, Carbon Fiber*), **Anodized Rim Colours**, **Extended Drag Swingarm** (3D rear-wheel stretch + launch anti-wheelie), and **BPM/RPM-Synced Underglow + Wheel-Rim Neons**.
  - **Interactive Dyno Test Bench** inside Performance Shops with live **HP / Nm power-curve graph** plus **Gear Ratio** and **Suspension Stiffness** tuning sliders.
  - **Visual Star Rating (`0.5★..5.0★`)** unlocking full-screen **Magazine Cover** overlays (`MOTO TUNING`, `STREET RIDERS`, `TURBO NIGHTS`, `UNDERGROUND KING`) with Cash & REP bonuses.
- **3D Holographic GPS, Street X / Drift Mode & Enhanced Drag / Outrun:**
  - **3D glowing holographic GPS ground chevrons** along your active route from Nice to the Docks, Mont Boron, or Bayview Village.
  - New **Street X / Drift (`MODE_DRIFT`)** mode with live combo/multiplier (`1x..5x`), wall-proximity (`×1.5`) bonus, crash chain-wipe risk, and 2 new Career Drift missions (`m17`, `m18`).
  - Enhanced **Drag Race** (launch wheelie control + dense traffic) and **Outrun** (visual headlight flash on `H` + 250–300 m duel target) with balanced AI rubber-banding.
- **Expanded Mediterranean Open World (`NICE — CÔTE D'AZUR` + `DOCKS` + `MONT BORON` + `BAYVIEW VILLAGE`):**
  - Organic seafront **Nice** (*Baie des Anges*, *Promenade des Anglais*, *Hôtel Negresco*, *Place Masséna*, *Vieille Ville*, *Colline du Château*, *Port de Nice*) now expanded with the **Zone Industrielle / Docks du Port** (wide drift loop, warehouses, containers, cranes), **Lacets panoramiques du Mont Boron** (technical hillside switchbacks & belvedere), and the 3D **Tunnel de la Corniche** leading seamlessly into **Bayview Village (Map 2)** — 44-node Dijkstra GPS network.
  - **11 POIs including 3 Hidden Shops (`?`)** to discover in Career Mode (`+$500` bonus on proximity).
  - **Live Accelerated 24-Hour Cycle (`Matin → Jour → Soir → Nuit`)** PLUS the new **`NUIT NÉON PLUVIEUSE`** preset (mirror-wet neon asphalt, live rain streaks, and rain audio — toggle in Pause / Options or jump time with `T`).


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
| `T` | Jump Time of Day instantly (**Matin / Jour / Soir / Nuit**, zero reload) |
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
