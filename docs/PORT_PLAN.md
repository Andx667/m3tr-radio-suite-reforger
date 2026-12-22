# Port plan

What of the Arma 3 M3TR Radio Suite (ACRE2) carries over to Reforger, and in which order.

## How Reforger radios work

- Voice goes through the character's `VoNComponent`; the server decides who hears it.
- A radio is a prefab with a `BaseRadioComponent`: power, encryption key and one or more `RadioTransceiver`s (frequency band in kHz, step, current frequency, range in metres).
- A transmission is heard by a powered radio that is in range, on the same frequency and with the same encryption key. Range is a plain distance: no terrain, no antenna height, unlike ACRE2's signal model.
- `SCR_RadioComponent` handles the radio as a gadget: holding it, on/off, tuning, animations.

## Mapping

| M3TRS (Arma 3) | Reforger | Status |
|---|---|---|
| Models (CC BY, ~D-Try~) | FBX from the Blender sources (`tools/`) | MR3000P exported, not imported |
| MR3000P, MR3000U, MR3000H | Radio prefabs, one transceiver (P) or two (U, H) | MR3000P prefab written |
| Swappable antennas set the range | Antenna items with a range; `M3TRS_RadioAntennaComponent` sets every transceiver's range | Written, untested |
| Channels with frequency and CTCSS | Channel list in script; CTCSS as the encryption key | Not started |
| Radio window: knobs, keys, LCD | Reforger layout and script | Not started |
| Batteries that drain | Script, `SetPower(false)` when empty | Not started |
| RX-only position | Block transmitting in the VoN controller | Not started |
| Vehicle racks (50 W) | Radio component on vehicle prefabs | Not started |
| Radio station | Prefab with radio component | Not started |
| GPS, LINK page | Script; last-heard needs the sender from the VoN receive event (unverified) | Not started |
| Headset or loudspeaker | Received radio plays only to the owner: loudspeaker needs a workaround | Unclear |
| ACRE2 signal model | Not available | Out of scope |

## Milestone 1: MR3000P minimal

- [x] Project, prefab on `Radio_base.et`, one transceiver 25 to 146 MHz, 200 kHz steps, US key
- [x] Antenna item and connector: range 1500 m with antenna, 150 m without; remove and attach actions
- [x] FBX and textures exported from the Arma 3 sources
- [x] Import models and textures in Workbench, material, switch the prefabs to them (CONTRIBUTING.md)
- [x] Antenna model as child entity, hidden without antenna (untested in game)
- [ ] Look at the model in game: normal map direction (green channel), material, size in hand
- [ ] Test: VoN menu, tuning, talking to an AN/PRC-68 on the same frequency, range with and without antenna
- [ ] Test on a dedicated server: antenna state after joining in progress
- [ ] English and German strings, inventory icon

## Decisions

- Parent is `Radio_base.et`, not `Radio_ANPRC68.et`: the AN/PRC-68's knob animations need its model's bones.
- Defaults from the vanilla radios: handheld 1300 m, manpack 2000 m. The MR3000P (5 W) gets 1500 m.
- The antenna's range lives on the antenna item, so other antennas (the manpacks' whip) need no script change.
- The frequency band is the real radio's (25 to 146 MHz). It covers every vanilla band, and with 200 kHz steps from 25 MHz every vanilla frequency can be tuned.

## Open questions

- Does `RplProp`'s change callback run for the initial state of a radio that a joining client streams in? If not, the antenna model shows the wrong state for clients who joined later. The range is unaffected (server side).
- The AN/PRC-68's animation graph is still referenced in the item's animation attachments. With the new model, check whether it warns, and drop it if so.
- Normal map green channel: inverted for Enfusion (DirectX style). Check the lighting after import.
