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

  UNDERGROUND MOTO v2.5.0 — NICE CÔTE D'AZUR

  Menus     Arrow keys to choose, ENTER to select, ESC to go back
  Ride      UP throttle     DOWN front brake     SPACE/B rear brake     SHIFT clutch (wheelie)
  Gearbox   X / Z shift up / down (Manual & Drag)     N nitro (NOS)
  City GPS  TAB full World Map & GPS     ENTER / H enter Shop or Biker Pub
  Radio     J / K switch FM station     M mute     T Matin/Jour/Soir/Nuit (24h live)
  Other     C camera     R reset     F fullscreen     ESC pause
  Pad       DualSense, DualShock 4 & Xbox work automatically (L1 clutch, B/Circle rear brake)

KEYS
exec ./rash
