# UNDERGROUND MOTO

A *Need for Speed Underground 2*-inspired open-city motorcycle racing game built in C++20 and Metal (Vulkan on Linux) with zero game engine, forked from [hit-and-ride](https://github.com/RitulKumawat/hit-and-ride).

## What's Inside (v2.5.0)

- **Mediterranean Open World: `NICE — CÔTE D'AZUR` (Map 1) + `BASSE CORNICHE · ROUTE 99` + `BAYVIEW VILLAGE` (Map 2):**
  - The square grid has been completely rebuilt into an organic, non-square Mediterranean seafront city inspired by real **Nice, France**:
    - Sweeping **Baie des Anges & Promenade des Anglais** lined with palms, white Riviera stone promenade & balustrade, blue beach pergolas, and the Belle-Époque **Hôtel Negresco** with its iconic rose-pink cupola dome.
    - Open drivable **Place Masséna** featuring its black-and-white checkerboard tiles, red-ochre arched arcades with yellow cornices & green shutters, **7 tall masts topped with glowing seated Jaume Plensa sculptures**, and Belle-Époque globe lamps.
    - Angled **Avenue Jean-Médecin**, diagonal **Avenue Félix Faure / Promenade du Paillon**, warm terracotta-roofed **Vieille Ville** & Cours Saleya, **Colline du Château** limestone headland with citadel ramparts, cypresses & umbrella pines, **#ILoveNICE** cape on Quai Rauba-Capeù, **Port de Nice** yachts, and curved northern **Voie Pierre Mathis**.
  - Blast East from Port de Nice along the scenic **1.2 km Basse Corniche / Route 99** directly into **Bayview Village (Map 2)** — a classic American roadside village (*Route 99 Gas & Garage*, *Bayview Motor Inn* motel, 1950s Diner, zero skyscrapers) with **no loading screen**.
- **Live Accelerated 24-Hour Day / Evening / Night / Morning Cycle (Zero Reload!):**
  - Watch the sun continuously travel across the Mediterranean sky (~2m24s per full 24h cycle): **Matin → Jour → Soir → Nuit** with smooth transitions for sky zenith/horizon, solar glow, stars, turquoise-to-sapphire sea reflections, dry daytime vs glossy damp night asphalt, street lamps, building windows, and vehicle headlights/neons — **zero world reload!**
  - Press **`T`** at any time to jump instantaneously between phases, or toggle `CYCLE JOUR / NUIT: ACCÉLÉRÉ (24H) / FIXE` in **Pause** or **Options**.
- **Moto Underground UI, Career Mode, Balade Libre & Course Rapide:**
  - Dedicated Career Mode (`underground_save.txt`) starting on the `NINETEEN 500`, Balade Libre (pick any map & bike), and Course Rapide (Circuit, Sprint, Drag, Outrun on any map & bike).
  - **10 Open-World POIs** (3 Nice Shops, 4 Nice Biker Pubs, 1 Promenade Mission spot + Bayview Village Gas Station & Motel) with expandable full-screen curved Nice + Bayview GPS map (`TAB`) and live 38-node Dijkstra turn-by-turn routing.
  - **Controllable Power-Slides, Rear-Brake Slides, Realistic Multi-Layer Brake Audio, Analog+Digital Tachometer/Speedometer, Clutch-Kick Wheelies (`Shift` / `L1`), Manual/Auto Gearbox & Persistent FM Radio (`J`/`K`).**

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
