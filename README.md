# Omarchy Carbon Black Theme

A carbon-black theme for [Omarchy](https://omarchy.org/) listed on the [Omarchy Theme Marketplace](https://themes.omarchy.org/themes/carbon-black), inspired by the Aston Martin Vanquish Carbon Black edition and DHH's [Zonda Zoom](https://github.com/dhh/omarchy-zonda-zoom-theme) theme. OLED-friendly pure-black primary surfaces are layered with near-black charcoal, soft gray text, and cool cyan accents.

This is the car the devil himself would drive. If he's not in the Batmobile, Bruce Wayne is in this — darkness and vengeance on four wheels, with menace sculpted into every line.

![Omarchy Carbon Black desktop with fastfetch, Neovim, and btop](preview.webp)

## Install

Requires Omarchy v4 with `colors.toml` theme support (Omarchy 4.5+ for motion intros and AC-power loops).

Install from the Omarchy Theme Marketplace:

```sh
omarchy theme install carbon-black
```

Or install directly from GitHub:

```sh
omarchy theme install https://github.com/willspiering/omarchy-carbon-black-theme
```

## Palette

| Role | Hex |
| --- | --- |
| Background | `#000000` |
| Dark background | `#060708` |
| Darker background | `#040505` |
| Lighter background | `#212223` |
| Foreground | `#D5D5D0` |
| Accent | `#61D6FF` |
| Selection | `#212223` |
| Muted | `#606468` |

Full palette in [colors.toml](colors.toml). Omarchy generates application colors, the boot splash, and the login screen from the palette using its built-in templates.

## Shell accents

When installed directly from GitHub, the included [shell.toml](shell.toml) carries cyan into active and selected shell states, including toggles, plugin controls, menus, notifications, and the image picker. User overrides in `~/.config/omarchy/shell.toml` still take precedence, and the theme does not set shell sizing, spacing, or typography.

## Wallpapers

Eight lossless PNG wallpapers are included in [backgrounds/](backgrounds/): four clear Carbon Black views and four static smoke variants, all at 1672 × 941.

### Motion intros and AC-power loops (Omarchy 4.5+)

Each of the four clear wallpapers (`carbon-black-wallpapers-1.png` through `carbon-black-wallpapers-4.png`) ships with matching motion companions following the [Omarchy theme guide](https://themes.omarchy.org/guide):

- **`backgrounds/intros/`** — 6.5-second one-shot reveals that play once at login or when the theme or wallpaper is selected, then hand off cleanly to the exact still image: deep night fog hides the dark silhouette, the LED lamps ignite with volumetric light shafts and wet-street reflections, and multi-layered turbulent fog dissipates to reveal the car.
- **`backgrounds/loops/`** — 16-second seamless loops played in place of the still wallpaper while on AC power. Both the first and last frames match the exact still image so transitions from the still or intro are seamless: night fog rolls back in, the lamps switch off briefly in the shadows, then ignite through dense swirling mist before the fog clears again.

Scenes 1, 2, and 4 use dual cool-white LED headlights aligned to the exact lamp optics in each photograph; rear-view scene 3 pairs crimson Aston Martin LED blade taillights and crimson wet-cobblestone reflections behind the car with occluded cool-white headlight illumination spilling forward down the wet street ahead of the nose.

All motion companions are silent 24 fps H.264 MP4 (`yuv420p`, `faststart`, 1672 × 942 with an edge-replicated bottom row to preserve every source pixel cleanly without banding). Neither `intros/` nor `loops/` clutters the background picker.

Cycle through wallpapers with:

```sh
omarchy theme bg next
```

### Rebuilding motion companions

Rebuild the intros and loops with `g++` (OpenMP), `ffmpeg` (`libx264`), and ImageMagick (`magick`):

```sh
python3 scripts/render-cinematic.py
# Or render a single scene or companion type:
python3 scripts/render-cinematic.py --number 3 --kind intro
python3 scripts/render-cinematic.py --number 1 --kind loop
```

## License

MIT — see [LICENSE](LICENSE).
