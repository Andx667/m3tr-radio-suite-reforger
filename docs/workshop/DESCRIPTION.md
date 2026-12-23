# Workshop text

Copy the two blocks into the publish dialog. Keep the text in step with the [README](../../README.md). Before each release, check the claims against the [test plan](../TEST_PLAN.md) and remove every claim that does not hold. Check these in particular, they are not tested by hand yet: talking to the vanilla US radios, both manpack channels in the voice menu, the ranges, and multiplayer. Once they are, change the first note in the description.

Preview image: [preview.jpg](../images/preview.jpg). Screenshots: [screenshots](screenshots), JPG copies of the pictures in `docs/images/promo`, below the 2 MB limit of the publish dialog.

## Summary

```text
MR3000P handheld and MR3000U/H manpack radios with swappable antennas, GPS and a live display. Works with the vanilla US radios.
```

## Description

```text
Bring the M3TR radio family to Arma Reforger: one handheld for the squad and two manpacks for the long distance, running on the game's own radio system.

They use the voice menu you already know and talk to the vanilla US radios on the same frequency. What you do with the radio matters, too: pick the right antenna, plug in GPS and, if the mission asks for it, keep an eye on the battery.

RADIOS
- MR3000P: handheld, VHF 25 to 146 MHz, one channel, 1.5 km range, GPS built in
- MR3000U: manpack, VHF/UHF 25 to 512 MHz, two channels, 2.5 km range
- MR3000H: manpack, HF/VHF 1.6 to 108 MHz, two channels, 2.5 km range

FEATURES
- Removable antennas: every radio takes the short antenna and the long whip, and the choice changes its range. Without an antenna it reaches only 150 m
- GPS: shows your grid and altitude. The manpacks need the GPS antenna plugged in
- Live display on the MR3000P: frequency, RX/TX, battery and boot state, while you hold it
- Switch on, off and tune directly on the radio's panel, also on radios lying on the ground
- Radios need 3 seconds to boot after you switch them on
- Optional batteries that drain while the radio is on, and faster while you transmit
- Game Master props: radios, handset, speaker microphone, headset and headset stand

HOW TO USE
1. Take a radio from the US arsenal. The manpacks go inside a backpack.
2. Talk and change the frequency with the voice menu, like on the vanilla radios.
3. Look at the antenna socket, the panel or the battery of a radio to use them. On the MR3000P: left half of the top for tuning, right half for power and GPS, and the antenna just above the radio.

FOR MISSION MAKERS
- The radios, antennas and batteries are added to the arsenal of the US and of mod factions with the US radio key. Arsenal boxes with a fixed item list do not have them.
- Batteries are off by default. To turn them on, add this to the mission header:
"m_M3TRS_Settings": { "m_bBatteries": 1, "m_fBatteryLifeScale": 1 }

NOTES
- Test release: checked with automated tests in the game. Voice and dedicated servers have not been fully tested yet, so please report problems.
- The radios talk to US radios only, not to Soviet ones.
- The manpacks can not be worn on the back yet, only carried in a backpack.
- The mod has no dependencies other than the base game.
- English only
- The preview image is a render of the models, not a picture from the game.

CREDITS AND LICENSE
Radio, antenna and accessory models and textures based on "R&S Military radio" by ~D-Try~, modified, licensed under CC BY 4.0:
https://sketchfab.com/3d-models/rs-military-radio-e47a8919a7ae432eb91cc744a287e9f8
https://creativecommons.org/licenses/by/4.0/
Everything else: MIT License.

Source and bug reports: https://github.com/Andx667/m3tr-radio-suite-reforger

Created by Andx. Not affiliated with Rohde & Schwarz.
```
