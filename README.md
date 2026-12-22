# M3TR Radio Suite (Arma Reforger)

The R&S M3TR radio family for Arma Reforger, ported from the [M3TR Radio Suite](https://github.com/Andx667/m3tr-radio-suite) for Arma 3 and ACRE2.

> **Status: early port, not released.** First item: the **MR3000P** handheld, running on Reforger's own radio system. Nothing has been tested in game yet.

## Features

- **MR3000P** handheld radio: VHF 25 to 146 MHz, one channel, about 1.5 km range
- Works with the vanilla radios: same controls (VoN menu, tuning and on/off on the radio), and players with a vanilla US radio hear it on the same frequency
- **Removable antenna**: without it the radio reaches only 150 m. Taking it off puts it in your inventory; fitting it takes it from there. Look at the antenna to get the actions

## Notes

- The radio uses the US encryption key, so it talks to US radios (AN/PRC-68, AN/PRC-77) only.
- The frequency steps by 200 kHz like the vanilla radios. The real radio's 25 kHz steps come with the radio window.
- No dependencies other than the base game.

## Credits

Radio and antenna models and textures: [R&S Military radio](https://sketchfab.com/3d-models/rs-military-radio-e47a8919a7ae432eb91cc744a287e9f8) by ~D-Try~, licensed [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

## License

[GNU General Public License v3.0](LICENSE), like the Arma 3 mod. The models and textures are based on assets licensed CC BY 4.0, see [Credits](#credits).

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). The port plan and status are in [docs/PORT_PLAN.md](docs/PORT_PLAN.md).
