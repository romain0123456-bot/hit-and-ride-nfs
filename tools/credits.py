#!/usr/bin/env python3
"""Writes ../CREDITS.md. Author, licence and link are read out of the model files themselves."""
import json,os,struct,re
G=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); M=G+'/assets/models/'
USE=[('BACKTALK (street bike)','bike_naked/bike_naked.glb'),('ICEPICK (sports bike)','bikes/sport.glb'),('HEARSE (cruiser) and the police bike','bikes/cruiser.glb'),('SCAPEGOAT (scrambler)','bikes/scrambler.glb'),('NINETEEN (flat track bike)','bikes/nineteen.glb'),
 ("The riders' bodies",'rider.glb'),('The helmet','helmet.glb'),
 ('Traffic: saloon','cars/saloon.glb'),('Traffic: hatchback','cars/hatch.glb'),('Traffic: sports hatchback','cars/sport.glb'),('Traffic: SUV','cars/suv.glb'),('Traffic: coupe','cars/coupe.glb'),('Traffic: fastback','cars/fastback.glb'),('Traffic: rally hatchback','cars/rally.glb'),('Traffic: small car','cars/mini.glb'),('Traffic: muscle car','cars/muscle.glb'),('Traffic: big saloon','cars/limo.glb'),('Traffic: 4x4','cars/offroad.glb'),('Traffic: pickup','cars/ute.glb'),('Traffic: lifted pickup','cars/lifted.glb'),('Traffic: van','cars/van.glb'),('Traffic: ambulance','cars/ambulance.glb'),('Traffic: light lorry','cars/lorry.glb'),('Traffic: armoured truck','cars/armored.glb'),('Traffic: ice cream truck','cars/icecream.glb'),('Traffic: motorhome','cars/motorhome.glb'),('Traffic: town bus','cars/townbus.glb'),('Traffic: taxi','cars/taxi.glb'),('Traffic: school bus','cars/civil.glb')]
def meta(f):
    b=open(M+f,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; return json.loads(b[20:20+n]).get('asset',{}).get('extras',{})
rows=[]; plain=[]
for what,f in USE:
    e=meta(f); a=re.sub(r'\s*\(.*','',e.get('author','?')); t=e.get('title','?'); u=e.get('source','?'); assert 'CC-BY-4.0' in e.get('license',''),(f,e)
    rows.append(f'| {what} | {t} | {a} | {u} |'); plain.append(f'"{t}" by {a}')
src=open(G+'/fetch_assets.py').read(); ns={}; exec(src[src.index('SKY='):src.index('FONT=')],ns)
used=''.join(open(f'{G}/src/{f}',errors='ignore').read() for f in os.listdir(G+'/src') if os.path.isfile(f'{G}/src/{f}'))
have=lambda L:', '.join(x for x in L if x in used)
open(os.path.dirname(G)+'/CREDITS.md','w').write(f'''# Credits: what we did not make

Written by `game/tools/credits.py` from the information inside the model files. The attribution part must be in the YouTube description when the video goes out.

## Models, Creative Commons Attribution 4.0 (credit is required)
| In the game | Model | Author | Link |
|---|---|---|---|
{chr(10).join(rows)}

We changed them: cut the bikes into body, steering and wheels and gave them our own colours and names, dressed the body in leathers with a shader, resized the helmet, made the pictures on the cars smaller, gave the cars other paint, windows, rims and lamps and wheels that turn, added lamps, panniers and a siren mast to the police bike.

### Ready to paste into a description
3D models (CC BY 4.0, changed by us), all from Sketchfab: {'; '.join(plain)}.

## The supermoto (MIDNIGHT SM)
- The model was made by Romain with Meshy. `tools/cut_supermoto.py` cut it into body, steering and wheels and made it lighter; it is in `assets/moto`.
- Its engine: "Ducati Monster 821 exhaust sound" by rsn267, CC0 (no credit required, but fair to mention), https://freesound.org/people/rsn267/sounds/501550/. `tools/engine_voice.py` cut it into single working cycles.

## The touring bike (AZURA GLIDE 1900)
- The model was made by Romain with Meshy. `tools/cut_bagger.py` cut it into body, steering and wheels; it is in `assets/moto`.
- Its engine: "Motorcycle - Harley Davidson vintage" by Vrymaa, CC0 (no credit required, but fair to mention), https://freesound.org/people/vrymaa/sounds/737775/. `tools/bagger_voice.py` prepared it.

## The engines of the other bikes
`tools/track_voice.py` followed the revs through these recordings, cut out the parts worth playing, marked every working cycle and evened out loudness and brightness. The results are `assets/moto/*.voice`.

| In the game | Recording | Author | Licence | Link |
|---|---|---|---|---|
| SCAPEGOAT 700 | Motorcycle(CFMOTO 450MT) start riding on the road | W3J | CC BY 4.0 (credit is required) | https://freesound.org/people/W3J/sounds/881965/ |
| BACKTALK 900 | Triumph Rocket 3 exhaust | rsn267 | CC0 | https://freesound.org/people/rsn267/sounds/584586/ |
| BACKTALK 900 | Three cylinder motorcycle flyby (Yamaha MT-09) | richwise | CC0 | https://freesound.org/people/richwise/sounds/429491/ |
| ICEPICK 1000 | Kawasaki Ninja Burnout (ZX6R) | Hurry_Joe33 | CC0 | https://freesound.org/people/Hurry_Joe33/sounds/428191/ |
| ICEPICK 1000 | Suzuki Bandit650s trip | Sadiquecat | CC0 | https://freesound.org/people/Sadiquecat/sounds/734195/ |
| HEARSE 1800 and the police bike | motorcycle.wav (Yamaha V Star custom) | rcroller | CC0 | https://freesound.org/people/rcroller/sounds/424142/ |
| NINETEEN 500 | Single Cylinder Motorcycle (Honda CRF250) | richwise | CC0 | https://freesound.org/people/richwise/sounds/361407/ |

We changed them: besides the cutting and evening out, the game plays them faster or slower to follow the revs, and the recording by W3J starts out 10% slower.

## Poly Haven (CC0: no credit required, but fair to mention): https://polyhaven.com
- Skies: {have(ns['SKY'])}
- Ground, rock, walls: {have(ns['TEX'])}
- Plants, rocks and street furniture: {have(ns['MOD'])}

## Typefaces (SIL Open Font License)
Barlow Condensed (menus and the race display), Bungee, Monoton and Pacifico (shop and neon signs).

## What others found out about the DualSense
Touch over Bluetooth: Sdore, [SAxense](https://apps.sdore.me/SAxense), was the first to publish how it works. Trigger effects: John "Nielk1" Klein, [TriggerEffectGenerator](https://gist.github.com/Nielk1/6d54cc2c00d2201ccb8c2720ad7538db) (MIT). Report layout: the Linux driver hid-playstation. We used what they found out, not their code.

## Code
stb (public domain) and cgltf (MIT) read picture and model files; meshoptimizer (MIT) makes lighter copies of the models. Metal, MetalFX and the sound output are Apple's and part of macOS; MetalFX does the edge smoothing and the upscaling. Everything else in `game/src` was written for this project. All music and all sound effects are calculated by our own code, except the engines of the bikes (see above).
''')
print(open(os.path.dirname(G)+'/CREDITS.md').read())
