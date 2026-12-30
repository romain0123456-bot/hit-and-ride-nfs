# UNDERGROUND MOTO

A *Need for Speed Underground 2*-inspired open-city motorcycle racing game built in C++20 and Metal (Vulkan on Linux) with zero game engine, forked from [hit-and-ride](https://github.com/RitulKumawat/hit-and-ride).

## What's Inside (v4.3.0 — IGN Nice Relief, Arterial Road Trace & Clean Vehicle Lighting)

- **Authentic IGN Topographic Relief & Nice Road Hierarchy (NEW in v4.3.0):**
  - Rebuilt `CityGrid::elevation` against IGN 1:25k contour maps of Nice: dead-flat **Plaine Alluviale de Nice** (`0.00°` coastal camber along Promenade des Anglais, Quai des États-Unis, Rauba-Capeù & Port Lympia), real **Vallée du Paillon** river trough (`~11 m`), steep flat-topped **Colline du Château** (`66 m`), dramatic **Mont Boron & Mont Alban** headland ridge (`~118 m`) jutting South to **Cap de Nice** East of Port Lympia, distinct **Colline de Cimiez** (`69 m`), and **Fabron / Baumettes / La Madeleine** terraced western hills (`~76 m`) with the **Vallon de Magnan** crease.
  - Refined arterial street trace (56 nodes, 87 edges, **0 unintended crossings**): signature **SW→ENE diagonal Voie Pierre Mathis** running past Gare de Nice-Ville straight into **Acropolis & NNE Pénétrante du Paillon**, authentic **U-shaped Port Lympia basin** (*Quai Lunel*, *Notre-Dame-du-Port*, *Quai des Deux-Emmanuel*, *Bd Franck Pilatte / Cap de Nice*), **Basse Corniche (M6098)** & **Moyenne Corniche / Mont Boron (M6007)**, and detailed terracotta side facades on **Place Masséna**.
- **Eliminated Floating Light Orbs & Phantom Vehicle Headlights (NEW in v4.3.0):**
  - Removed the floating glowing 5-orb 3D GPS chevron spheres hovering over the asphalt and compacted POI street beacons into subtle grounded sidewalk markers.
  - Strictly gated all motorcycle, traffic car, and police light glows & dynamic road headlight pools on visible rendered meshes (`seen`), extended car detailed LOD out to `165 m`, and capped/faded distant headlight billboard radii so floating headlights never appear without a visible vehicle body.
- **GPS-Calibrated Real Nice Plan & Flat Mediterranean Seafront (v4.2.0):**
  - True gentle **Baie des Anges** arc, NNW **Avenue Jean-Médecin**, parallel **Rue de France / Bd Victor Hugo / Avenue Thiers**, Vieux-Nice triangle (**Cours Saleya** striped flower market, **Cathédrale Sainte-Réparate**), **Cascade du Château** waterfall, **Hôtel Negresco**, **Palais de la Méditerranée**, and **Gare de Nice-Ville** along a completely horizontal Promenade des Anglais with green cycle lane, white balustrade, stone sea-wall & pebble beach cabanas.
- **Clean Optical Lighting, Tapered Exhaust Flames, Realistic Stoppie & Audio (v4.2.0):**
  - Pin-point streetlamp glare, tight depth occlusion, fork-compression & wet-grip-sensitive **Stoppie** physics, **pitch-tracked tapered supersonic exhaust jet cones**, and overhauled **4-stroke engine growl, broadband supersonic backfire crackles, BOV air flutter & disc-brake audio**.
- **Faithful 3D Mediterranean City — `AZURIA BAY`:**
  - Rebuilt seafront inspired by Nice: **Promenade des Anglais** with planted floral beds, Riviera *Chaises Bleues*, and a continuous golden bay lamp ribbon; **Jardin Albert 1er** with manicured lawns, the **Grande Roue** Ferris wheel, and the monumental **Arc de Venet 115.5°**; **Place Masséna** checkerboard plaza with the **Fontaine du Soleil (Apollo statue)**; **Promenade du Paillon & Miroir d'Eau**; **Les Ponchettes** white arched seafront colonnades; **Vieille Ville** tangerine/ochre/pink facades with wrought-iron Juliet balconies, café parasols, **Cathédrale Sainte-Réparate** Baroque dome, and **Tour Saint-François** belfry; and **Port d'Azuria (Port Lympia)** with 18 yachts, quay trees, and Fort du Mont Alban.
- **Autoroute Nord A8 & Dedicated 1000 m Straight Drag Strip (NEW in v4.0.0):**
  - **Autoroute Nord A8 (`A8 · AUTOROUTE AZURIA`)**: full high-speed 2×2 northern motorway with Jersey barriers, viaduct piers, French motorway gantries, **Aire d'Autoroute A8** service station, and **Tunnel Autoroute A8** connecting Azuria Bay North directly into **Bayview Village (Map 2)** alongside the coastal Basse Corniche / Route 99.
  - **Dedicated 1000 m Dead-Straight Drag Strip (`LIGNE DROITE · DRAG 1000M`)**: exact 1000.0 m flat straightaway with START/FINISH gantries, 250/500/750 m distance arches, Christmas tree, and true open-world `openDrag()` manual-shift physics.
- **Fuel System, 3 Interactive Gas Stations & Port Bike Meet (NEW in v4.0.0):**
  - Realistic fuel tank (`ESSENCE XX%` HUD gauge, persistent save, consumption scaled by throttle/RPM/NOS/Dyno Boost Map), blinking `RÉSERVE` warning (`< 18%`), limp mode at `0%` (~47 km/h + `R` roadside tow for `$150`), and **3 interactive 3D Gas Stations** (*Station Promenade Ouest*, *Aire Autoroute A8 Nord*, and *Route 99 Gas & Garage* in Bayview Village).
  - **Port d'Azuria Bike Meet (`RASSEMBLEMENT DU PORT`)**: waterfront neon-lit meet pad with 5 custom parked motorcycles under floodlights and an interactive `MEET` hub launching **Duel du Port**, **Départ Place Masséna**, **Soirée Promenade**, and **Drag 1000 m**.
- **7-Chapter Guided Story Career & 20 Azuria Bay Missions (NEW in v4.0.0):**
  - Guided 7-chapter progression (`Ch.1 Premiers Tours de Roue` → `Ch.2 Rejoindre un Gang` → `Ch.3 Le Plein Avant la Nuit` → `Ch.4 Soirée sur la Promenade` → `Ch.5 Rassemblement Port & Place Masséna` → `Ch.6 Drag 1000m & Autoroute A8 -> Village` → `Ch.7 Roi d'Azuria Bay`) with automatic Dijkstra GPS routing, real landmark starts, and 16 clickable POIs on the full-screen World Map (`TAB`).
- **Rain & Flames Underground VFX + Realistic 4-Step Clutch-Drop Burnout:**
  - **Dynamic Colored Exhaust Flame Reflections on Puddles:** every **NOS boost**, **Pops & Bangs** crackle, and **Anti-Lag** burst projects a real-time colored dynamic `Light` matching your chosen exhaust flame hue onto rain puddles, wet asphalt, and tunnel walls, plus persistent rubber skidmarks and 1st-person visor raindrops.
  - **Realistic Clutch Burnout:** hold **Front Brake (`Down`/`L2`) + Clutch (`Shift`/`L1`) + Throttle (`Up`/`R2`)** to stage & rev, then **release Clutch** — the rear tire breaks traction *gradually*, spins in a neon-lit smoke cloud, warms up (`PNEU °C`), and hooks into a **Burnout Launch** when you release the front brake.
  - **Dyno ECU Boost Map (`ÉCO / STREET / RACE`) & Exhaust Mode (`STOCK / POPS & BANGS / ANTI-LAG`)** inside Performance Shops with live HP/Nm power curves.
- **Arcade-Sim Stunts, Adaptive Audio, Deep Customisation & 24h Dynamic Lighting:**
  - **Stoppies**, **clutch-kick wheelies**, **footpeg sparks**, **turbo spool + BOV flutter**, **Tunnel Reverb + music ducking**, **6 persistent 2000s Underground FM stations** (`J`/`K`), **Visual Star Rating (`0.5★..5.0★`) & Magazine Covers**, **3D Holographic GPS**, **Street X / Drift**, **Live 24h Cycle (`Matin → Jour → Soir → Nuit`)**, and **`NUIT NÉON PLUVIEUSE`** preset.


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
