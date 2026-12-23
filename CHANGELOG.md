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
- Both antennas fit every radio (one shared connector), with ranges per radio: MR3000P 1500 m with its short antenna, 2000 m with the M3TR whip; MR3000U/H 2500 m with the whip, 1800 m with the short antenna. The radio model shows the fitted antenna
- Items taken off a radio (antennas, batteries) go into pockets, vest or backpack, not into hidden slots
- Attaching an antenna: one action per antenna type you carry, so you choose which one goes on
- MR3000P held with its front (display, keypad) towards you; action spots on its own knobs (channel: tune, volume: power), antenna connector and battery
- MR3000P: sits higher in the hand, so the thumb no longer covers the display
- MR3000P: larger action spots, further apart: tuning on the left half of the radio's top, power and GPS on the right half, the antenna's on the antenna itself
- MR3000P model: the body beside the battery is black like the battery, not green
- Taking the battery out removes it from the radio model, putting one in shows it again; the battery's collider switches with it, so a manpack without battery rests on its body instead of floating
- Mission header settings `m_M3TRS_Settings` are read again: the test setup modded the settings class, which kept the config reader from reading it. `M3TRS_SettingsFallback` supplies settings for missions without them in the header (mod it, don't mod `M3TRS_Settings`), and the log says where the settings came from
- Manpacks are no longer worn on the back (that showed the vanilla AN/PRC-77 model) but carried inside a backpack; the voice menu still lists both channels
- Inventory sizes for antennas and batteries: they fit uniform pockets (the M3TR battery needs a vest pouch or backpack) instead of being too big for any storage
- Batteries (opt-in in the mission settings): MR3000P and M3TR battery items with their own charge, drain while on and faster while transmitting, empty radios switch off, remove and insert actions on the radio
- Mission settings `m_M3TRS_Settings`: batteries on/off, battery life scale
- MR3000P live display: its LCD shows frequency, RX/TX, battery and boot/off states on the model while you hold the radio. Fields as the Arma 3 home screen: OWN with the radio's number, CH "M" (manual frequency, as the real radio's manual mode), PWR LO without an antenna, battery blinking below 10%
- Game Master props: MR3000P, MR3000U, radio handset, speaker microphone, headset, headset stand
- Mission header settings `m_M3TRS_Settings` (empty placeholder)
- Fixed: a manpack lying on the ground kept floating after its battery was taken out
- Fixed: script error when something other than the radio's own power action (vanilla scripts, other mods) switched a radio on
- Arsenal: radios, antennas and batteries for the US and every faction with the US radio key; manpacks 50 supplies, the rest free. Added to the factions by script, so it doesn't clash with mods that change the US item catalog
- M3TR battery: inventory picture from an angle that shows its label, not its plain lid
- Inventory pictures: the manpacks show their front and controls instead of their back; the GPS antenna and the MR3000P battery are larger in their slots
