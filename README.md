# UNDERGROUND MOTO

A *Need for Speed Underground 2*-inspired open-city motorcycle racing game built in C++20 and Metal (Vulkan on Linux) with zero game engine, forked from [hit-and-ride](https://github.com/RitulKumawat/hit-and-ride).
[Recette en jeu — circulation, police et rivaux à Azuria Bay](docs/essai-azuria.md)


## What's Inside (v4.4.0 — Clean Nice Street Junctions, Road-Carved Relief, Drivable Gas Stations & Turn-by-Turn Sat-Nav GPS)

- **`NICE`, the real town at 1:1 (new, in Free Ride):**
  - 188 km of real streets from Magnan to the port, Libération and Acropolis, with their true widths, slopes, one-way signs and names, and 24,900 real buildings at their real heights, built from IGN's open data (see `CREDITS.md`).
  - Landmarks modelled by hand, floodlit at night (`src/nicemonuments.h`): the Russian cathedral, Notre-Dame, Sainte-Réparate, the Opera, the Palais de la Méditerranée, the station, la Tête Carrée, the war memorial, and Place Masséna with its arcades, checkered paving and Fountain of the Sun.
  - Traffic and the bikers of the gangs keep to their side of the road, to the tarmac and to the one-way signs, the GPS knows the town, and the world map lists real places (Negresco, Garibaldi, station, MAMAC…).
  - The voie Mathis is there with its ramps and tunnel; the A8 is not yet. The twenty career missions all take place in this town, shown in the game as Azura Bay, and the first one climbs the Colline du Château at sunset. The original circuits stay in the race mode.
  - To rebuild the map: `python3 tools/nice/download.py <folder>` then `python3 tools/nice/build_map.py <folder> assets/nice/nice.map`, then `python3 tools/nice/build_ways.py <folder> assets/nice/voies.map` for the fast roads (numpy, scipy, shapely, pyproj and mapbox_earcut, about two minutes).
- **Clean Nice Street Junctions, Road-Carved Relief & 100% Accessible Gas Stations (NEW in v4.4.0):**
  - **Road-Carved IGN Nice Elevation (`CityGrid::elevation`):** explicit IGN-calibrated altitude on every road node blended through an O(1) 128×64 spatial grid guarantees **0.0°–1.0° lateral camber** and **<= 10.2% longitudinal grade** on all 87 streets (down from 22 steep / 20 tilted edges) while preserving the dramatic surrounding IGN hills (*Colline du Château* `66 m`, *Mont Boron* `119 m`, *Colline de Cimiez*, *Fabron* `70 m`).
  - **Zero Sidewalks/Curbs Across Intersections (`buildCityRoadMesh`):** every sidewalk vertex checks distance to intersecting streets and open aprons, tapering curb height, width, and shader UV cleanly inward while enlarged paved junction discs cover all incoming road tips; eliminated all acute `< 30°` street junctions (**0 sharp junctions**, **0 road crossings**).
  - **100% Drivable Gas Stations & Bike Meet (`openZones`):** all 3 gas station forecourts (*Station Promenade · Ouest*, *Aire Autoroute A8 · Nord* with a 52 m open gap in the A8 Jersey barrier, and *Route 99 Gas & Garage* in Bayview Village) plus the *Port Bike Meet* pad feature flush asphalt aprons so you can ride straight under the canopies up to the pumps.
- **Upgraded Turn-by-Turn Sat-Nav GPS & Zoomed Local Radar (NEW in v4.4.0):**
  - Replaced the zoomed-out corner map with a **920 m local Sat-Nav GPS radar** centered on the player displaying clipped local streets, a bold glowing Dijkstra route path, directional heading triangle, and edge-clamped active destination pin (full 4.15 km World Map stays on `TAB`).
  - Added a top-center **Sat-Nav Turn-by-Turn Navigation Card** with vector directional arrows (`↑`, `↱`, `↰`, `↩`, `◎`), distance to next turn (`DANS 120 M`), upcoming street name, total remaining distance, and a crisp **3D-projected HUD waypoint diamond** (zero glowing asphalt orbs).
- **Authentic IGN Topographic Relief & Clean Vehicle Lighting (v4.3.0):**
  - Rebuilt `CityGrid::elevation` against IGN 1:25k contour maps of Nice, refined arterial street hierarchy (56 nodes, 87 edges, U-shaped Port Lympia basin, SW→ENE Voie Pierre Mathis, Pénétrante du Paillon), and strictly gated all vehicle headlights on rendered meshes (`seen`) so phantom floating headlights never appear.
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
  - **Realistic Clutch Burnout:** hold **Front Brake (`Down`/`L2`) + Clutch (`Shift`/`L1`) + Throttle (`Up`/`R2`)** to stage & rev, then **release Clutch** — the rear tire breaks traction *gradually*, spins in a neon-lit smoke cloud, warms up (`PNEU °C`), and goes on spinning under the bike when you release the front brake, until the tyre hooks up with a slight slide.
  - **Dyno ECU Boost Map (`ÉCO / STREET / RACE`) & Pops (`STOCK / POPS & BANGS / ANTI-LAG`, with another exhaust; anti-lag needs a turbo)** inside Performance Shops with live HP/Nm power curves.
- **Five preparations for every bike, each one you can hear and feel:**
  - **Cartographie** (power), **allègement** (weight), **échappement**, **turbo** and **réserve NOS**, three stages each, bought in the workshop. Saves from before keep what was paid for: the old part `TURBO / NOS` becomes both.
  - **Exhausts** (`src/exhaust.h`): a bike never spits fire through the exhaust it came with. Each of the seven bikes has its own line, with its own timbre, its own rhythm of bangs and its own flame, mirrored in puddles and wet tarmac.
  - **Turbo:** it builds pressure with revs and throttle, pulls up to 46 % harder, whistles higher and higher, and lets go through its valve when the throttle shuts or a gear goes in.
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

### Graphics check on a real GPU

After building and starting the game once to fetch the assets, run
`bash tools/graphics_check.sh` from the checkout. The recorder drives the same
six seconds of Azuria Bay at noon, sunset and in night rain (chase and helmet).
Each run writes a PNG and a log into a fresh temporary directory. The script
prints the directory and a summary. Run it on the same machine and power mode
when comparing builds.

The recorder options `--bench --hour 23.25 --rain .88 --cam 3` render every
frame even with `--shot`. The script fixes output at 1920×1080 with 67% internal
scale and discards the first 60 frames. Check GPU p50, p95 and the number
of samples over 16.67 ms (60 Hz). This excludes CPU and display time.
Verify frame pacing separately in the interactive game with dynamic resolution.

### Headless Verification Suite

Build the Linux test targets with `cmake --build build/linux --target tests`, then run `ctest --test-dir build/linux --output-on-failure`. These cover gamepads, riding, persistence and the full city simulation.

```bash
clang++ -std=c++20 -O2 -fblocks -ffunction-sections -Wl,--gc-sections -include linux/shim/prefix.h -Ilinux/shim -iquote src \
  tools/nfstest.cpp src/citygrid.cpp src/career.cpp src/track.cpp src/riders.cpp src/race.cpp src/rivals.cpp \
  src/items.cpp src/crash.cpp src/music.cpp src/engine.cpp linux/system.cpp -lzstd -lpthread -lm -o /tmp/nfstest && /tmp/nfstest
```

## Controls

### Keyboard

| Key | Action |
|---|---|
| `Up` / `W` | Throttle |
| `Down` / `S` | **Front Brake** / Reverse |
| `Space` / `B` | **Rear Brake** (trail-brake & wheelie control) |
| `Shift` | **Clutch**: with `Up` held the needle climbs to the limiter in a fraction of a second, release it to pop a **Wheelie**; without throttle the engine just falls to its idle |
| `E` / `Q` (`E` / `A` on a French keyboard) | **The rider's weight**: `E` stands him over the front wheel, `Q` hangs him back over the tail; let go and he sits down again |
| `Left` / `Right` (`A` / `D`) | Steer & lean |
| `X` / `Z` | **Shift Up / Shift Down** (Manual Gearbox & Drag) |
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

### Weight, springs and balance

The bike turns about the wheel that stays on the road: its own weight, the rider's and the push of the tyre decide which wheel comes up (`src/chassis.h`). `tools/balance.cpp` prints the figures of every bike.

| What | Keyboard | Controller | What happens |
|---|---|---|---|
| **Wheelie with his weight** | `Up` + `Q` in first or second gear | `R2`, left stick back | The front comes up and stays up near the balance point; stick forward, throttle off or rear brake brings it down. The two cruisers only do it from a standstill |
| **Stoppie** | `E`, then `Down` | Left stick forward, then `L2` | The fork sinks, the rear comes up and the bike rolls on its front wheel. Seated, the front brake only makes the rear light; hanging back keeps it on the road and stops a little shorter |
| **Burnout without the clutch** | `E` + `Down` + `Up` at a standstill | Stick forward, `L2` + `R2` | The rear wheel has no weight on it and spins. Release the front brake and it goes on spinning for a while, the tail wandering, until the tyre bites again |
| **Rear-brake slide** | `Space` in a bend | `Circle` | The tail comes round further the longer the pedal is held; let go, the grip comes back little by little, later still with the throttle open |

### Stunts at low speed

They only come when they are asked for, on every bike; ordinary riding is the same as before.

| Figure | Keyboard | PlayStation controller |
|---|---|---|
| **Slow wheelie** | Pop a wheelie (`Shift` + `Up`, release `Shift`), then hold `Up` + `Space`; steer to turn in circles | Pop it with `L1` + `R2`, then hold `R2` + `Circle`: the throttle sets the height |
| **Rolling stoppie** | Below 65 km/h, hold `Down` + `Shift` (or `Down` + `E`, up to 95 km/h) without throttle; steer at the end to swing the rear round | `L2` + `L1` or stick forward: the brake sets the height |
| **Burnout, then spin on the spot** | `Down` + `Shift` + `Up`, release `Shift`, then steer | `L2` + `L1` + `R2`, release `L1`, then steer |
| **Circle slide** | Below 50 km/h, lean into a bend with throttle on and flick `Shift`; or release `Down` at the end of a spin. Steer the other way for a figure of eight | Same with `L1`, or release `L2` |

Releasing the throttle (or the brake, in a stoppie) brings the wheel back down.

### Controller (Xbox / DualShock 4 / DualSense)

| Xbox | PlayStation | Action |
|---|---|---|
| `RT` / `LT` | `R2` / `L2` | Throttle / **Front Brake** |
| `B` | `Circle` | **Rear Brake** |
| `LB` | `L1` | **Clutch** (open the throttle and the engine revs up; release for a **Wheelie**) |
| `RB` / `X` | `R1` / `Square` | **Shift Up / Shift Down** (Manual Gearbox & Drag) |
| Left stick | Left stick | Sideways: steer & lean. Pushed forward or pulled back: **the rider's weight** |
| Right stick | Right stick | Turn the camera round the bike (sideways) and raise or lower it; it comes home once you let go and ride on. In the helmet view, turn the rider's head |
| `A` | `Cross` | Fire NOS |
| `D-Pad Up` | `D-Pad Up` | Enter **Shop / Biker Pub** or Outrun Duel |
| `D-Pad L / R` | `D-Pad L / R` | Previous / Next FM Radio station |
| `Y` | `Triangle` | Camera view |
| `View` | `Share` / `Create` | Open or close GPS map |
| `D-Pad Down` | `D-Pad Down` | Reset to road / roadside fuel |
| `Menu` | `Options` | Pause |

## Credits

Forked from [RitulKumawat/hit-and-ride](https://github.com/RitulKumawat/hit-and-ride). 3D bike, car, and rider models are CC BY 4.0 and skies/surfaces/plants are Poly Haven (CC0); see [CREDITS.md](CREDITS.md).
