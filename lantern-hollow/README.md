# Lantern Hollow

A cozy 3D diorama diving game that runs in the browser. Climb the diving tower over a koi pond,
time your jump, pull off flips, twists and shapes in the air, and get scored on how spectacular
the splash is. Each scored dive can play back as a TV-style replay.

Play it at <https://jorgeper.github.io/lantern-hollow/>.

## Running it

It is one file, `index.html`, with no build step. three.js (r160) loads from jsDelivr and the
fonts from Google Fonts, so it needs a network connection. Open it from any static server:

```sh
python3 -m http.server
# then open http://localhost:8000/
```

## Controls

| | Keyboard | Touch |
|---|---|---|
| Walk | Arrows or WASD, or click where to go | Tap where to go |
| Jump | Hold Space, let go in the gold zone | Hold Jump, let go in the gold zone |
| Flip | W / S | Front / Back |
| Twist | A / D | Twist buttons |
| Side flip | Q / E | Side buttons |
| Shapes | Hold J tuck, K pike, L swan | Tuck, Pike, Swan |
| Replay | R | Watch replay |

On iPhone and other touch screens the on-screen buttons show automatically (add `?touch` to the
URL to force them on a desktop). The best score and the replay setting are kept in
`localStorage`; nothing is sent anywhere.

## How it is built

- three.js with an EffectComposer chain: bloom, a tilt-shift miniature blur, a vignette, and a
  broadcast look (chromatic fringe, grade, scanlines) during replays.
- Shader water with ripples and caustics, instanced grass and reeds, volumetric light shafts,
  lanterns that light up at dusk, and three times of day.
- The diver is a jointed rig of simple shapes with physical materials and a rim light. Poses are
  rows of joint angles that blend, so tuck, pike and swan mix smoothly with the spin.
- Every frame of a dive is recorded (position, rotation, pose and events), and the replay plays it
  back with planned camera cuts and slow motion at the entry.
