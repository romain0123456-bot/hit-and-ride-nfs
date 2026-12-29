#!/bin/bash
# Double-click to play HIT & RIDE.
cd "$(dirname "$0")" || exit 1
[ "$(uname)" = Linux ] && exec linux/play.sh
if [ ! -f assets/.complete ] || [ ! -f assets/models/cars/saloon.glb ]; then
  echo "Fetching the free models and photos (once, about 1 GB)..."
  [ -x .venv/bin/python ] || python3 -m venv .venv || exit 1
  .venv/bin/pip install -q --disable-pip-version-check numpy scipy pillow && .venv/bin/python fetch_assets.py && touch assets/.complete || exit 1
fi
if [ ! -x rash ] || [ -n "$(find src third_party -newer rash -name '*.[hmc]*' ! -name '*.metal' | head -1)" ]; then echo "Building..."; ./build.sh || exit 1; fi
cat <<'KEYS'

  UNDERGROUND MOTO v3.1.0 — PLUIE, FLAMMES & BURNOUT RÉALISTE

  Menus     Arrow keys to choose, ENTER to select, ESC to go back
  Ride      UP throttle     DOWN front brake (Stoppie)     SPACE/B rear brake (Drift)     SHIFT clutch (Wheelie)
  Burnout   Hold DOWN + SHIFT + UP, then release SHIFT for progressive tire-warming burnout!
  Gearbox   X / Z shift up / down (Manual & Drag)     N nitro (NOS)
  City GPS  TAB full World Map & 3D Holo-GPS     ENTER / H enter Shop, Pub or Outrun flash
  Radio     J / K 2000s Underground FM (6 stations)     M mute     T Matin/Jour/Soir/Nuit
  Other     C camera     R reset     F fullscreen     ESC pause
  Pad       DualSense, DualShock 4 & Xbox work automatically (L1 clutch, B/Circle rear brake)

KEYS
exec ./rash
