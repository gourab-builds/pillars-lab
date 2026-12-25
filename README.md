<div align="center">

# PILLARS LAB

### A volumetric cosmos, rendered in your browser.

[![Live Demo](https://img.shields.io/badge/Live-Explore%20Pillars-22b8cf?style=for-the-badge)](https://pillars-lab-gourab.pages.dev/)
[![GitHub](https://img.shields.io/badge/GitHub-Source-101820?style=for-the-badge&logo=github)](https://github.com/gourab-builds/pillars-lab)
![WebGL2](https://img.shields.io/badge/Renderer-WebGL2%20%2B%20GLSL-1b6b9c?style=flat-square)
![C++17](https://img.shields.io/badge/Volume-C%2B%2B17-00599c?style=flat-square&logo=cplusplus)
![Python](https://img.shields.io/badge/Build-Python-3776ab?style=flat-square&logo=python)

[Live demo ↗](https://pillars-lab-gourab.pages.dev/) · [Download ZIP ↗](https://github.com/gourab-builds/pillars-lab/archive/refs/heads/main.zip) · [Setup](#start-locally) · [Rendering pipeline](#rendering-pipeline)

</div>

An interactive, real-time astronomical visualization of the Eagle Nebula, inspired by [Denys Bondartsov's procedural animation](https://x.com/ZimOby/status/2136320995426189518).

![Interactive nebula preview](docs/preview.png)

Version 2 combines a scientific-visualization geometry reference with an independently written, high-resolution artistic volumetric renderer. It is not a scientific density measurement or a copy of the reference video.

## Features

| Feature | Description |
|---|---|
| 16.7 million voxels | NASA/STScI four-pillar geometry with a custom procedural, lit dust and gas density field. |
| Real-time 3D orbit | True volumetric ray marching, interactive drag, pinch/scroll zoom and keyboard controls. |
| Progressive loading | Lower-resolution preview appears first, then the full 256³ texture replaces it. |
| Artistic controls | Three palettes, density, emission, exposure, adaptive and high-detail modes. |
| Cinema mode | Uncluttered view of the bounding volume and the orbiting scene. |
| 3K export | Render and download a genuine 3072-pixel PNG, not an upscaled screenshot. |
| Local-first | No account, backend, telemetry, or external runtime dependencies. |

![Cinema view](docs/cinema.png)

## Start locally

To download the project, select Code → Download ZIP on GitHub or clone:

```sh
git clone https://github.com/gourab-builds/pillars-lab.git
cd pillars-lab
```


No npm installation, API key, remote GPU, account or external runtime asset is required. Use an up-to-date Chrome, Edge, Firefox, or Safari supporting WebGL2 and native gzip decompression.

1. Open Terminal in this folder (or double-click `START-MAC.command` on macOS).
2. Run `python3 -m http.server 8836 --bind 127.0.0.1`.
3. Open http://127.0.0.1:8836/ and allow the compressed volume to load.

Drag to orbit, scroll/pinch to zoom, toggle auto-orbit or the volume guides, reset camera, enter Cinema mode, open Render for lighting/palette/quality, and use **Capture** to render an actual 3072-pixel PNG at 224 ray-march samples. Keyboard arrows/space work when the canvas is focused. Reduced-motion preferences disable autoplay. Adaptive quality reduces rendering load on slower hardware; High detail uses a larger render resolution and more samples.

## Rendering pipeline

- Official NASA/STScI positioning STL, comprising 737,170 triangles and four distinct cloud structures, supplies the 3D geometry; source model is preserved in `source-data/`.
- C++17 performs scanline voxelization and a separable Euclidean distance transform, then bakes a 256³ RGBA field (16,777,216 voxels) with signed-distance turbulence, multiscale fine detail, blue emission, dusty absorption and shadow-aware illuminated rims.
- Python compiles the generator, gzips the volume and splits it into parts of at most 16 MiB. A prebuilt dataset is included. Browsers load the chunks in parallel, decompress them locally, and upload a single 3D texture.
- WebGL2/GLSL integrate absorption and emissive light through the volume in real time, using an orbit camera. Adaptive quality, reduced-motion mode and pause are supported.
- Canvas provides decorative axis guides and deterministic star glints; these are illustrative, not calibrated astrophysical measurements.

### Regenerate the volume

Install a C++17 compiler if necessary (Xcode Command Line Tools or GCC), then run:

```sh
python3 bake_nasa.py
# alternative resolution / procedural seed:
python3 bake_nasa.py --size 240 --seed 42
```

The local source-data STL is included; if separately downloaded, use the **positioning reference** model (without the printing base) from the official NASA page below. V1's original, purely procedural generator (`generate.cpp`, `bake.py`) remains as a historical implementation, but is no longer required by the new renderer.

## Credits and scientific context

- Original reference animation: Denys Bondartsov.
- 3D positioning model: **Leah Hustak and Ralf Crawford (STScI)**, [NASA 3D Resources – Pillars of Creation](https://science.nasa.gov/3d-resources/pillars-of-creation/). NASA makes its 3D Resources assets available for download and use; follow [NASA image and media usage guidelines](https://www.nasa.gov/nasa-brand-center/images-and-media/).
- Astronomical position and context: [NASA Hubble and Webb comparison](https://science.nasa.gov/asset/webb/pillars-of-creation-hubble-and-webb-images-side-by-side/).
- New density, shading, camera, interactions, interface and rendering source are separately developed. The model shape is observationally inspired; the artistic gas density, color, stars and emissivity are not observed data. No affiliation with or endorsement by NASA or STScI is implied.

## Publish your own static build

```sh
python3 build.py
# Host the generated dist/ directory on your static hosting provider.
```

The build includes only the website's runtime assets and excludes source STL, test artifacts and compiled utilities. Individual volume chunks are below Cloudflare Pages' file-size ceiling. The local project includes all data needed to regenerate the volume.

## Developer validation

Optional: install Playwright with `npm install --no-save playwright`, then `npx playwright install chromium webkit`. With the local server running, use `node tests/smoke.cjs`. The test uses Google Chrome and Playwright WebKit. You may specify an existing Playwright install with `PLAYWRIGHT_MODULE=/path/to/playwright`.

Validated current renderer in Chrome and WebKit at 320×568, 390×844, 768×1024, 1024×600, 1440×900 and 1920×1080. Tests exercise genuine GPU rendering, camera, touch-responsive layout, keyboard, reduced motion, palette, quality, PNG capture and cinema mode. No copyrighted audio is included. All runtime rendering takes place locally.
