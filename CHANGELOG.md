# Changelog

## Unreleased

- MR3000P handheld radio on Reforger's radio system: VHF 25 to 146 MHz, one channel, US encryption key
- Removable MR3000P antenna: 1500 m range with it, 150 m without, remove and attach actions on the radio
- MR3000P and antenna models and textures from the Arma 3 mod's sources, imported in Workbench; the antenna shows on the radio only while fitted
- MR3000U and MR3000H manpack radios: backpack slot, two channels, 25 to 512 and 1.6 to 108 MHz; worn, they still show the AN/PRC-77 model
- M3TR antenna (2500 m) and M3TR GPS antenna items
- GPS: built into the MR3000P, the manpacks need the GPS antenna plugged in; *Show GPS position* action shows grid and altitude
- 3-second boot time after switching a radio on; switching off while it boots cancels it
- Own power and tuning actions on the radio's panel: they work on manpacks and on radios on the ground, not only when inspecting a radio in your hands
- Antennas fit only their own radio
- Batteries (opt-in in the mission settings): MR3000P and M3TR battery items with their own charge, drain while on and faster while transmitting, empty radios switch off, remove and insert actions on the radio
- Mission settings `m_M3TRS_Settings`: batteries on/off, battery life scale
- MR3000P live display: its LCD shows frequency, RX/TX, battery and boot/off states on the model while you hold the radio. Fields as the Arma 3 home screen: OWN with the radio's number, CH "M" (manual frequency, as the real radio's manual mode), PWR LO without an antenna, battery blinking below 10%
- Game Master props: MR3000P, MR3000U, radio handset, speaker microphone, headset, headset stand
- Mission header settings `m_M3TRS_Settings` (empty placeholder)
