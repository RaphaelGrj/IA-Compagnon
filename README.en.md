# Porthole Pal

A character of your own, living in a small round screen on your desk. It breathes, blinks, reacts to touch and talks with the personality you give it.

![Boot animation: the porthole slides and the name Porthole Pal comes out](docs/images/demarrage.gif)

![The case opening](docs/images/boitier.gif)

**[Website](https://raphaelgrj.github.io/IA-Compagnon/en.html)** · **[Install from your browser](https://raphaelgrj.github.io/IA-Compagnon/installer-en.html)** (0.9.2 beta) · [Send your companion](https://raphaelgrj.github.io/IA-Compagnon/proposer.html?en) · [Version française](README.md)

## What it is

- **Hardware:** Waveshare ESP32-S3-Touch-AMOLED-1.75 (-G version for GPS), LiPo battery, speaker, 3D-printed case
- **Studio:** create your companion (face, portrait or full body) without writing code, on Windows, macOS, Linux or Android
- **Features:** moods, games, alarm, timer, phone notifications, Home Assistant, optional AI chat

The board and the Studio are available in English and French (the detailed guides are in French). Beta: not everything has been checked on the board yet.

## Frame by frame or 2D animation

The same character, Lumo, rendered by the Studio's simulated screen: 4 to 8 images per animation on the left, 20 images per second on the right, built by the 2D rig from a few views. The rig is still in development and has not been tried on the board yet (it needs a microSD card).

![Frame by frame versus 2D animation: wave, surprise, jump and sadness](docs/images/comparaison-animation-en.gif)

## Get started

1. Print the case and gather the parts ([list](https://raphaelgrj.github.io/IA-Compagnon/en.html#bom)).
2. Install the firmware from your browser (Chrome or Edge on a computer).
3. Assemble ([steps](https://raphaelgrj.github.io/IA-Compagnon/en.html#montage)). Read the LiPo warning first.
4. Make your own companion with the Studio. To generate the images on your computer, use the [ComfyUI kit](site/sprites/porthole-pal-sprites-comfyui.zip) (steps on the [website](https://raphaelgrj.github.io/IA-Compagnon/en.html)).

## Licence

© 2026 RaphaelGrj - R-Bot. All rights reserved. Personal, non-commercial use only; redistribution requires written permission. See [LICENSE.md](LICENSE.md).
