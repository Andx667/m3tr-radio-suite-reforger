# Port plan

What of the Arma 3 M3TR Radio Suite (ACRE2) carries over to Reforger, and in which order.

## How Reforger radios work

- Voice goes through the character's `VoNComponent`; the server decides who hears it.
- A radio is a prefab with a `BaseRadioComponent`: power, encryption key and one or more `RadioTransceiver`s (frequency band in kHz, step, current frequency, range in metres).
- A transmission is heard by a powered radio that is in range, on the same frequency and with the same encryption key. Range is a plain distance: no terrain, no antenna height, unlike ACRE2's signal model.
- `SCR_RadioComponent` handles the radio as a gadget: holding it, on/off, tuning, animations.

## Mapping

"Autotested": the logic passed the autotest on the host on 2026-12-23 (TEST_PLAN.md). Aiming at the actions, the look of things, voice and multiplayer are still to be tested by hand.

Effort: **S** a few hours to a day, **M** a few days, **L** a week or more, **—** not possible with the game's VoN.

| M3TRS (Arma 3) | Reforger route | Effort | Status |
|---|---|---|---|
| MR3000P | Radio prefab on `Radio_base.et`, one transceiver | S | Done, autotested; voice untested |
| Swappable antennas set the range | Antenna items with a range; `M3TRS_RadioAntennaComponent` sets the range of every transceiver | S | Done, autotested; range over voice untested |
| MR3000U, MR3000H manpacks | Manpack radio prefab (gadget type `RADIO_BACKPACK`, like the AN/PRC-77; listed in the VoN menu wherever it is in the inventory), carried inside a backpack for now, two transceivers, bands 25 to 512 and 1.6 to 108 MHz; models from the Arma 3 sources | S | Written, autotested; voice untested |
| GPS antenna for the manpacks | Same pattern as the radio antenna: item plus a flag on the radio | S | Written, autotested |
| Boot delay after switching on | The server switches a radio that was switched on off again, and back on after 3 s | S | Written, autotested |
| GPS page | Owner's position as a grid; for now a *Show GPS position* action with a hint, later on the radio's display | S | Written, position autotested; hint untested |
| Props and accessories | Static props (radio props without function, accessories) with `SCR_EditableEntityComponent`; their registry is appended to Game Master's edit mode by a modded `SCR_PlacingEditorComponentClass` | S | Written, spawning autotested; Game Master untested |
| 16 channels, presets per side | Channel table on the radio (replicated channel index), `SetTransceiverFrequency`; presets per faction from the mission header; channel actions next to the vanilla tuning actions; channel name in the VoN menu by modding `SCR_VONEntryRadio` | M | Deferred: frequency is changed directly (tune actions, VoN menu) |
| CTCSS tone | Tone off: faction key (talks to vanilla radios). Tone set: key `M3TRS_CTCSS_<tone>`. Unlike ACRE2 it works both ways: without the tone you don't hear them either. The key is per radio, so on the manpacks both transceivers share it | M | Not started |
| Batteries that drain | Battery items with their charge (`M3TRS_BatteryItemComponent`, not stackable); `M3TRS_RadioBatteryComponent` on the radio: the server drains every 5 s while on, switches off when empty, refuses power without charge; transmit time reported by the sender's player controller (RPC, once a second). Opt-in in the mission header | M | Written, autotested on the host; clients untested |
| RX-only position | Mod `SCR_VONController.ActivateVON` to refuse a radio set to RX. Client side only: there is no server check of who may transmit | M | Not started |
| LINK page: signal and last heard | Signal from `SCR_VoNComponent.OnReceive` (`quality`, on the receiving client). Last heard: at the start of a transmission the server sends a `ScriptedRadioMessage` with the sender's grid on the same transceiver; its `OnDelivery` runs on the server for every radio in range with the same key and frequency, and stores the grid on that radio. Transmissions without the message show FROM NO GPS | M | Not started |
| Radio window: knobs, keys, LCD | Not a window: a live display on the model (render target, as vanilla's ballistic table: `RTTextureWidget.SetRenderTarget`, material with `$rendertarget`), keys as action contexts on the model, knobs optionally as procedural animation | M | MR3000P home screen written, autotested; readability to be judged |
| FREQ and TONE typed on the keypad | Digit-key actions on the model's keypad, or stepping with the tune actions | (M) | Not started |
| Vehicle racks (50 W) | Radio component with a `RadioTransceiver` on the vehicle (vanilla vehicles only have an `IntercomTransceiver`). The VoN menu only lists carried radios (`SCR_GadgetManagerComponent`), so entering a seat has to add the vehicle's radio: mod the gadget manager or the VoN controller. Mounting a carried radio into the rack moves its channel, tone and battery onto the vehicle's radio. Charging in the rack follows from batteries | L | Not started |
| Radio station | Placeable prefab with the same radio as a rack, used by players within 10 m: same VoN menu work as the racks | M after racks | Not started |
| Ground spike and SATCOM antennas | Range is counted from the transmitting radio, so a mast can't move where it transmits from. Closest route: a placed mast with a `RelayTransceiver` (the vanilla command trucks have one, 2000 m), if relays pass voice on; to be tested | M | Unclear |
| Headset or loudspeaker | Received radio audio only reaches the clients the server picked, through their own `VoNComponent`; script can't play it again for anyone nearby. Only hack: a hidden receive-only radio for every character near the loudspeaker, heard in their headset, not from the radio's position | — | Drop, or try the hack later |
| ACRE2 signal model (terrain, power, antenna gain) | VoN range is a plain distance from the sender. Rough stand-in: set the range on each transmission from the antenna and the height above ground. Real terrain loss needs VoN outside the game (Lima Charlie: TeamSpeak plugin) | — | Out of scope |
| CBA settings | `m_M3TRS_Settings` in the mission header (as BCM Field Radio Relay does), read with `M3TRS_Settings.Get()` | S | Batteries on/off and life scale; rack charge time comes with the racks |
| ACE3 interaction | Action contexts on the radio model (as the antenna actions) | — | Done |

### Engine findings

- `BaseRadioComponent`: `SetPower`, `SetEncryptionKey`, `SetTransceiverFrequency`, invokers for power, frequency, range and key changes. `BaseTransceiver`: `SetFrequency`, `SetRange` (server only, 1 to 65535 m), `SetMuteState`, `BeginTransmission(BaseRadioMessage)`.
- Transceiver types: `RadioTransceiver` (handhelds and backpacks), `IntercomTransceiver` (vanilla vehicles), `RelayTransceiver` (vanilla command trucks, 2000 m; `Prefabs/Systems/Radio/TestingRadioRelay.et`).
- `SCR_VoNComponent`: `OnCapture(BaseTransceiver transmitter)` on the sender, `OnReceive(int playerId, bool isSenderEditor, BaseTransceiver receiver, int frequency, float quality)` on the receiver, with script invokers `m_OnCaptureVON` and `m_OnReceivedVON`.
- `ScriptedRadioMessage.OnDelivery(BaseTransceiver receiver, int freq, float quality)` runs on the server (Conflict's `SCR_CampaignRadioMsg` uses it to reach the players who carry a radio in range).
- VoN menu entries: `SCR_GadgetManagerComponent` adds one `SCR_VONEntryRadio` per transceiver of carried radios (gadget types `RADIO` and `RADIO_BACKPACK`), nothing else. Transmitting is chosen on the client: `SCR_VONController.ActivateVON` → `VoNComponent.SetTransmitRadio`.
- Vanilla scripts can be read from `addons/data/data007.pak` (zlib-compressed entries in the `FILE` chunk).
- Calling `SetPower` inside `m_OnPowerChanged` is a recursive invoke, which throws a script exception: do it a frame later.
- Switching off a collider (`SetGeomInteractionLayer`) under a resting body doesn't make it fall, even when woken: it keeps its contact until `ChangeSimulationState` takes it out of the simulation and back in.
- Inventory pictures: `PreviewRenderAttributes` in the item attributes' `CustomAttributes`. With `CameraPreset Front`, our models show their front at a yaw of about 155, and a negative pitch in `CameraOrbitAngles` looks from above; `FOV` and `CameraDistanceToItem` set the size in the slot.
- The 3D view is itself a top-level widget of the workspace (`RenderTargetWidget`): hiding all widgets to get rid of the HUD freezes the picture.

## Milestone 1: MR3000P minimal

- [x] Project, prefab on `Radio_base.et`, one transceiver 25 to 146 MHz, 200 kHz steps, US key
- [x] Antenna item and connector: range 1500 m with antenna, 150 m without; remove and attach actions
- [x] FBX and textures exported from the Arma 3 sources
- [x] Import models and textures in Workbench, material, switch the prefabs to them (CONTRIBUTING.md)
- [x] Antenna model as child entity, hidden without antenna
- [x] Look at the model in game: normal map direction (green channel), material, size in hand
- [x] Autotest: listed in the VoN menu, tuning and band ends, transmitting range set with and without antenna
- [ ] Test: changing the frequency in the VoN menu, talking to an AN/PRC-68 on the same frequency, heard range with and without antenna
- [ ] Test on a dedicated server: antenna state after joining in progress
- [x] English and German strings, inventory icon

## Milestone 2: manpacks and the small features

- [x] MR3000U and MR3000H prefabs on `M3TRS_M3TR_base.et`: backpack slot, two transceivers, US key
- [x] M3TR antenna (2500 m) and GPS antenna items; antenna and GPS antenna models as child entities, hidden while the radio is worn or stored
- [x] GPS component (built into the MR3000P), *Show GPS position* action
- [x] Boot delay component (3 s) on all radios
- [x] Props for Game Master: MR3000P, MR3000U, handset, speaker microphone, headset, headset stand
- [x] Mission header settings placeholder
- [x] Import the new models in Workbench, compile, check the prefabs open without errors
- [x] Own power and tuning actions (work on the ground and on manpacks), boot driven by the server, antennas only fit their radio
- [x] Autotest: manpack in and out of the backpack, power, tuning, antenna, GPS antenna and boot actions, cancelling the boot; props spawn
- [ ] Test in game: VoN on both channels, aiming at the actions on the ground, how a dropped manpack looks, props in Game Master (vanilla items still listed)
- [ ] Worn model of the M3TR, rigged to the character; then wearable on the back again (`BaseLoadoutClothComponent`, `m_SlotType SLOT_BACKPACK`)
- [x] Radios, antennas and batteries in the Arsenal: `M3TRS_InventoryItems.conf`, appended to the faction's item catalog by a modded `SCR_Faction` (autotested: offered once by the US box, not by the Soviet one)
- [x] Inventory pictures: manpacks from the front with their controls, M3TR battery with its label, GPS antenna and MR3000P battery filling their slots (checked in the inventory screen)
- [ ] Test the Arsenal: take items out, Conflict (supplies, saved loadouts), a client on a dedicated server

## Milestone 3: batteries

- [x] Battery items (MR3000P 10 h, M3TR 12 h; transmitting drains 5 and 8 times as fast), models exported from the Arma 3 sources
- [x] Radio battery component: drain on the server, empty switches off, no power without charge, swap actions on the radio's battery, charge in the action names, hint to the carrier when it runs out
- [x] Transmit time reported to the server by the transmitting player's controller
- [x] Mission settings: batteries on/off (default off, as in Arma 3), battery life scale
- [x] Autotest: drain with a small life scale, idle and transmitting on the host, empty radio switching off, swap, power refused without battery, battery collider
- [ ] Test: hint when the battery runs out, transmit drain on a dedicated server, battery collider on clients
- [x] Battery as its own child entity on the radio models, hidden while taken out: the radio models are exported without their battery (export script `DETACHED`), the battery item's model is the child (`M3TRS_BatteryVisualComponent`)
- [ ] Charging (vehicle racks, later)

## Milestone 4: live displays

- [x] MR3000P: copy of the display faces on LOD0 with a render target material (export script `DISPLAYS`), layout with the Arma 3 home screen fields, `M3TRS_RadioDisplayComponent` drawing it while the local player holds the radio (off, booting, RX/TX, frequency, battery bars blinking below 10%, OWN number from the RplId, CH "M" for manual mode, PWR LO without antenna; SIG NO, SEC NO, SQ OFF because Reforger has no receive state, encryption or tone squelch)
- [x] Autotest: off, booting and home screens, upright and not mirrored; redraws on tuning, power, boot, TX, battery and antenna; goes away when put away
- [ ] Test in game: every field readable in hand, bars blinking below 10%, printed display shows otherwise
- [ ] Menu pages (GPS, LINK, battery) and keys as actions on the keypad; GPS page replaces the hint
- [ ] M3TR display (MR3000U, MR3000H) on the ground, drawn while a player is close and looking at it
- [ ] An LCD font (vanilla has none; Roboto Condensed for now)

## Tools and pictures

- [x] Autotest in the dev project (`-m3trsAutotest`), covering the parts of TEST_PLAN.md that need no second player
- [x] Promo images taken in the running game without editor overlays: `python tools/take_photos.py` (dev project's photo mode, `-m3trsPhotos`)

## Decisions

- The Arma 3 radio window becomes a live display on the model (render target) with keys as interaction actions: Reforger's own way (vanilla ballistic table), no separate window.

- No channels or presets for now (decided 2026-12-22): the frequency is changed directly with the tune actions and the VoN menu. The Arma 3 mod's plan (16 channels 0.5 MHz apart, presets `default` to `default4` from 40 MHz, 8 MHz apart, sides as in ACRE2's Basic Mission Setup) is its own, not the real radio's, and can be the starting point if channels come later.

- Arsenal: only factions with the US radio key get the radios, since they can't talk to others. Costs as the vanilla US radios: MR3000P 0 like the AN/PRC-68, manpacks 50 like the AN/PRC-77; antennas and batteries 0. The batteries are listed with batteries off too, so the catalog is the same on every machine.

- Batteries follow the Arma 3 mod: opt-in, one battery type per radio, taking one out rounds its charge down, a radio that was on boots again when a charged battery goes in. Unlike Arma 3, the life is one scale for all radios instead of hours per radio.

- Parent is `Radio_base.et`, not `Radio_ANPRC68.et`: the AN/PRC-68's knob animations need its model's bones.
- Defaults from the vanilla radios: handheld 1300 m, manpack 2000 m. The MR3000P (5 W) gets 1500 m.
- The range of an antenna is set per radio (`M3TRS_RadioAntennaComponent.m_aAntennas`): the same antenna gives the 5 W handheld less range than the 10 W manpack. The antenna item's own range is only the fallback for a radio without that table.
- Manpacks can't be worn for now (decided 2026-12-22): worn, they showed the vanilla AN/PRC-77 model. They are ordinary items, 20 × 20 × 20 cm and volume 6000 so vanilla backpacks take them; vanilla lists a `RADIO_BACKPACK` radio in the VoN menu wherever it is in the inventory.
- Manpacks are built on `Radio_base.et`, not on the AN/PRC-77's `Radio_Deployable_Base.et`: that one makes the radio a Conflict respawn point.
- The M3TR antenna gives 2500 m (the vanilla manpacks have 2000 m; the M3TR sends with 10 W). All radios have the same antenna connector, so both antennas fit every radio (decided 2026-12-22): MR3000P 1500 m with its short antenna, 2000 m with the whip; MR3000U/H 2500 m with the whip, 1800 m with the short antenna. Each radio has a model of both antennas on its connector (`M3TRS_AntennaVisualComponent.m_sAntenna`); the fitted one shows.
- Power and tuning use our own actions (`M3TRS_RadioPowerAction`, `M3TRS_RadioTuneAction`): vanilla's only show while a radio is inspected in the hands, and the manpacks can't be held. Both switch and tune on the server only, which replicates the result.
- The MR3000P uses the AN/PRC-68's hand pose, moved 5 cm up in the hand (`HandAdditiveTranslation` in its `ItemAnimationAttributes`), so the thumb lies on the keypad, which has no function, not on the display. No own animation needed.
- The MR3000P's action spots are not on its knobs: those are 2 cm apart, too close to aim at. For a radio on the ground the engine takes the spot whose centre is nearest to where you aim, so the distance between centres counts, not the radius. For an inspected item, overlapping spots hide each other. So the centres are 9 to 10 cm apart and the top ones don't overlap (4 to 4.5 cm radius): tuning on the left edge of the top, power and GPS on the right edge, antenna on the antenna itself, picking up in the middle of the body. Measured in the game on 2026-12-23 by moving the radio under the crosshair.
- The boot delay runs on the server from the power action, with the booting state replicated; switching off while booting cancels the boot. Power switched on by anything else (scripts, other mods) is caught and boots too.
- The MR3000H starts at 1.6 MHz, not the real 1.5 MHz, so its 200 kHz steps land on the vanilla frequencies (multiples of 200 kHz).
- The manpacks' two channels start on 48 MHz (vanilla US platoon net) and 56 MHz (the Arma 3 mod's BLUFOR preset, channel 1).
- Game Master props are static, like vanilla small props, not physics objects as in Arma 3.
- The frequency band is the real radio's (25 to 146 MHz). It covers every vanilla band, and with 200 kHz steps from 25 MHz every vanilla frequency can be tuned.

## Open questions

- Battery: does transmitting on a manpack report its radio (`SCR_VoNComponent.GetTransmitRadio`) as it does for the MR3000P? The MR3000P works on the host: display `TX`, drain reported once a second by the modded `SCR_PlayerController.OnUpdate`.

- Does `BaseTransceiver.SetFrequency` on the server reach the clients (vanilla Conflict tunes base radios that way), and does a VoN menu frequency change on a manpack still work next to our tune action?
- Does the modded `SCR_PlacingEditorComponentClass` constructor run after the vanilla one, not instead of it? If instead, the content browser loses the vanilla prefabs. And does the edit mode prefab's `GetResourceName()` contain `EditorModeEdit`?
- Do parent slot changes fire on every machine, so the manpack's antenna hides for everyone when it is worn?
- Does `RplProp`'s change callback run for the initial state of a radio that a joining client streams in? If not, the antenna model shows the wrong state for clients who joined later. The range is unaffected (server side).
- The AN/PRC-68's animation graph is still referenced in the item's animation attachments. In game it logs no warning (autotest); the Prefab Editor is still to be checked. Drop it if it warns there.
- Normal map green channel: inverted for Enfusion (DirectX style). Check the lighting after import.
