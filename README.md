# Particle Cavity

[日本語](README.ja.md)

A small animated wallpaper for Windows. Your GPU works out where two million particles are on every frame and builds the picture from how many land on each pixel. There are no image or video files inside.

![The ten profiles](docs/profiles.en.jpg)

- One `.exe` of about 530 KB. No installer, browser engine or runtime.
- Ten profiles, eight palettes and 9,999 shape numbers.
- Can change shape with the sound your PC is playing.
- Sits behind your desktop icons, including on Windows 11 24H2 and later.
- Stops drawing while a full-screen or maximized window hides it, or while the PC is locked.
- English and Japanese, chosen from your Windows display language.

## Use it

1. Download `ParticleCavity.zip` from [Releases](../../releases) and unzip it anywhere.
2. Run `ParticleCavity.exe`.
3. Click its icon in the notification area to change the profile, palette, shape, resolution and more. Exit is there too.

You need 64-bit Windows 10 or 11 and a GPU that supports Direct3D 10 or later. The program is not signed, so SmartScreen may warn you. The release files are built from this source by [GitHub Actions](.github/workflows/build.yml), and you can also build them yourself.

To remove it, turn off **Start with Windows**, choose **Exit** and delete the folder.

## Profiles

| `scene` | Name | What you see |
|---|---|---|
| 0 | Cavity Resonance | A round cavity humming. Particles settle where it stays still, as on a Chladni plate, and waves leak out |
| 1 | Event Horizon | Star trails spiraling into a black disc |
| 2 | Web Corridor | A knotted net flowing into the distance |
| 3 | Fiber Rings | Rings packed with colored thread, turning against each other |
| 4 | Black Sun | An eclipse with smoke uncurling from its edge |
| 5 | Ring of Fire | Ribbons of light and flying sparks |
| 6 | Celestial Globe | Orbits and lines of force |
| 7 | Fractal Flame | An iterated function system, different for every shape number |
| 8 | Strange Attractor | Silky sheets, different for every shape number |
| 9 | Prismatic Galaxies | Spiral galaxies, veils of gas and spiked stars in every color. Fills an ultrawide screen |

## Sound

Choose **React to sound** in the menu. It is off until you do. Bass, low mids, mids and highs each bend a different part of the picture, and bass sends a ripple outward. When the sound stops, the picture returns to normal.

![Top: silence. Bottom: with sound](docs/sound.jpg)

The program reads what your speakers or headphones are playing. It does not use the microphone, and it never records, saves or sends the sound. It stops listening after 15 seconds of silence, or when the wallpaper is paused.

## Settings

Every setting is in both the menu and `settings.ini`, which the first run creates beside the program. The menu offers common values. The file accepts anything in the range noted there, and changes apply when you save it. If you find a shape you like, note its `shape` number to get it back.

To make it lighter:

| Setting | Effect |
|---|---|
| `height=1080` | Renders fewer pixels. Saves VRAM and GPU load |
| `compact=1` | Uses less VRAM. With many particles, color and brightness change slightly |
| `particles=100` | Draws 1 million particles. Saves GPU load only |
| `fps=15` | Draws less often. Saves GPU load only |

The textures take about `width × height × 16` bytes at the rendered size, or 12 bytes with `compact=1`. On one 5K ultrawide PC with an NVIDIA GPU, an earlier build with the same renderer used 98 MB of RAM and 89 MB of VRAM at 30 fps with the default settings. Most of the RAM is probably the graphics driver's.

## If you can't see the wallpaper

Try 1 to 4 under **Display method** in the menu. If none works, open an issue and attach the text from **Open diagnostic log**. It holds your Windows version, GPU name, screen size, memory use and the desktop's window layout. The program never sends it anywhere.

## How it works

1. A vertex shader gets nothing but a particle's index. It turns that into random numbers, then into a position and a color.
2. Each particle adds its color to one pixel of a floating-point texture, which fades a little every frame.
3. A last pass turns density into brightness, so crowded areas glow white and sparse ones stay grainy.

No particle data is stored in memory, so more particles cost GPU time but no RAM.

On Windows 11 24H2 and later, the desktop window has no drawing surface of its own, so the picture is shown with DirectComposition in a child window between the icons and the static wallpaper. Windows has no official API for this, and a future update could break it.

## Build

```sh
sudo apt install g++-mingw-w64-x86-64
./build.sh
```

The formulas live in `src/common.glsl` and `src/scenes.glsl`, and both versions share them. After editing, run `python3 tools/generate.py`, which writes `src/shader.hlsl` and `web/index.html`. Then regenerate the compiled bytecode on Windows in `src`:

```sh
x86_64-w64-mingw32-g++ -O2 -static hc.cpp -o hc.exe -ld3dcompiler_47
./hc.exe shader.hlsl bytecode.h 0xA000
```

`0xA000` turns on full optimization with strict floating-point math.

## Wallpaper Engine version

`web/` holds a web wallpaper with the same ten profiles and sound reaction, using WebGL2. It runs in Chrome but has not been tested inside Wallpaper Engine yet.

## Credits

- This project began when [an image hal (HAL09999) posted on X](https://x.com/HAL09999) on July 3, 2026 sparked the idea of drawing with particles. The designs here are its own, and hal is not involved.
- The way the window is attached on Windows 11 24H2 and later follows Microsoft's advice to wallpaper developers, as quoted in the [Lively Wallpaper](https://github.com/rocksdanister/lively) source.

## License

[MIT](LICENSE)
