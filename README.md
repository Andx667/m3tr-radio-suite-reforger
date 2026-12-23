<img src="docs/images/preview.jpg" alt="M3TR Radio Suite: MR3000P, MR3000U and MR3000H radios for Arma Reforger" width="100%">

# M3TR Radio Suite (Arma Reforger)

The R&S M3TR radio family for Arma Reforger, ported from the [M3TR Radio Suite](https://github.com/Andx667/m3tr-radio-suite) for Arma 3 and ACRE2.

> **Status: early port, test release 0.1.1 on the [Workshop](https://reforger.armaplatform.com/workshop/13810433C6B3A4ED).** The **MR3000P** handheld and the **MR3000U** and **MR3000H** manpacks, running on Reforger's own radio system. The radios' logic passes automated tests in game; voice and multiplayer are untested.

## Features

- **MR3000P** handheld radio: VHF 25 to 146 MHz, one channel, about 1.5 km range, GPS built in
- **MR3000U** (VHF/UHF 25 to 512 MHz) and **MR3000H** (HF/VHF 1.6 to 108 MHz) manpack radios: carried in a backpack, two channels, about 2.5 km range
- Works with the vanilla radios: same VoN menu, plus on/off and tuning on the radio's panel (also on manpacks and radios on the ground), and players with a vanilla US radio hear it on the same frequency
- **Removable antennas**: without one a radio reaches only 150 m. Taking it off puts it in your inventory; fitting it takes it from there. Look at the antenna socket to get the actions (on the MR3000P at the antenna, a hand's width above the socket). Every radio takes both antennas: the M3TR whip gives the MR3000P more range (2000 m instead of 1500 m), the short antenna gives the manpacks less (1800 m instead of 2500 m)
- **GPS**: *Show GPS position* on the radio shows its grid and altitude. The manpacks need the M3TR GPS antenna plugged in (radios come without one)
- **Live display** (MR3000P): held in your hand, the radio's LCD shows its frequency, RX/TX, battery and boot state
- **Boot time**: a radio switched on sends and receives after 3 seconds
- **Batteries** (opt-in): radios drain their battery while on, faster while transmitting, and switch off when it's empty. Look at the radio's battery to take it out or put the fullest one from your inventory in. Turn them on in the mission header: `"m_M3TRS_Settings": { "m_bBatteries": 1, "m_fBatteryLifeScale": 1 }`
- **Game Master props**: MR3000P and MR3000U props (decoration, not working radios), radio handset, speaker microphone, headset and headset stand

## Notes

- The radio uses the US encryption key, so it talks to US radios (AN/PRC-68, AN/PRC-77) only.
- The frequency steps by 200 kHz like the vanilla radios. The real radio's 25 kHz steps come with the radio window.
- The manpacks can't be worn on the back yet, only carried in a backpack (vanilla backpacks take them): a worn model needs the M3TR model rigged to the character first.
- Arsenal: the radios, antennas and batteries are in the arsenal of the US and of mod factions using the US radio key. The manpacks cost 50 supplies like the AN/PRC-77, everything else is free. Arsenal boxes with their own fixed item list (such as the Conflict HQ tent's) don't have them.
- No dependencies other than the base game.

## Credits

Radio, antenna and accessory models and textures: [R&S Military radio](https://sketchfab.com/3d-models/rs-military-radio-e47a8919a7ae432eb91cc744a287e9f8) by ~D-Try~, licensed [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

## License

[MIT License](LICENSE), except the models and textures: they are based on ~D-Try~'s model, were modified for this mod and stay under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), see [Credits](#credits).

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). The port plan and status are in [docs/PORT_PLAN.md](docs/PORT_PLAN.md).
