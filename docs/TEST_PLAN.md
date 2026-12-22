# Test plan: Workbench

Tests for everything that is written but untested (see PORT_PLAN.md), run in Workbench: first without play mode, then in play mode alone, then with Peer Tool for the multiplayer parts. Tick a box when the result matches; otherwise note what happened, with the log lines.

Log: `Documents/My Games/ArmaReforgerWorkbench/logs/<session>/console.log`, or the Log Console in Workbench. Search it for `M3TRS` and `SCRIPT (E)`.

## Setup

1. Open the mod in Workbench and check the scripts compile without errors (Script Editor, Build; only vanilla warnings).
2. Open a small vanilla world with a player spawn in the World Editor (any world you can play in from the editor).
3. Place on the ground next to the spawn point:
   - 2 × `M3TRS_MR3000P`, `M3TRS_MR3000U`, `M3TRS_MR3000H`
   - 1 × each antenna: `M3TRS_MR3000P_Antenna`, `M3TRS_M3TR_Antenna`, `M3TRS_M3TR_GpsAntenna`
   - 2 × each battery: `M3TRS_MR3000P_Battery`, `M3TRS_M3TR_Battery`
   - 1 × a vanilla AN/PRC-68 (`Radio_ANPRC68`) to talk to
4. Save it as a test world in the mod (not in the vanilla world).
5. Batteries are off by default. For section 6, turn them on with a mission header that sets `"m_M3TRS_Settings": { "m_bBatteries": 1, "m_fBatteryLifeScale": 0.01 }` (MR3000P empty after 6 minutes, M3TR after 7). If the World Editor's play mode doesn't use your mission header, temporarily make `M3TRS_Settings.AreBatteriesEnabled()` return true and the life scale 0.01, and don't commit that.

## 1. Without play mode

- [ ] Each prefab opens in the Prefab Editor without errors in the log: the three radios, `M3TRS_M3TR_base`, the three antennas, both batteries, the five props.
- [ ] MR3000P in the Prefab Editor: the model, its antenna child and the battery look right; no warning about the AN/PRC-68 animation graph (open question in PORT_PLAN).
- [ ] MR3000P display material: `Data/M3TRS_MR3000P_Display.emat` loads without errors. Outside play mode the display copy is invisible, so the printed display of the texture shows.
- [ ] Lighting: the normal maps aren't inverted (bumps look raised, not dented, under a moving light).

## 2. MR3000P alone (play mode)

Look at the radio on the ground for the F actions, then pick it up and take it in hand.

- [ ] Picking up and dropping works; on the ground the radio rests on the surface, not floating or sunk in.
- [ ] Held in hand: size and grip look right; the antenna points up.
- [ ] Actions on the ground: *Turn on*, *Tune* up and down, *Remove antenna*, *Show GPS position*, and with batteries on *Remove battery (100%)*.
- [ ] *Turn on*: the action reads *Turn off (booting)* for 3 seconds, then *Turn off*. The radio transmits only after the boot.
- [ ] *Turn off (booting)* during those 3 seconds cancels the boot: the radio stays off.
- [ ] Tuning: each step changes the frequency by 0.2 MHz; the action names the new frequency. Tuning is refused while off ("Radio is off") and at 25 and 146 MHz ("End of band").
- [ ] The VoN menu lists the MR3000P with its frequency; changing it there and with the action shows the same value.
- [ ] *Remove antenna*: the antenna goes into the inventory and disappears from the model. *Attach antenna* puts it back. With only the M3TR antenna in the inventory, *Attach antenna* is refused ("No fitting antenna in inventory").
- [ ] *Show GPS position* shows a hint with a grid that matches the map; while the radio is off it is refused ("Radio is off").

## 3. MR3000P display

Hold the radio in hand and look at the display (inspect it if needed).

- [ ] Off: the display is dark and blank.
- [ ] Booting: the display is lit and shows `M3TR`.
- [ ] On: the home screen, upright and not mirrored, every field inside the glass and readable:
  `C   RX   OWN:nn` / `CH   FREQUENCY   MHz` / `M  FM   <frequency>` / rule / battery bars, `NO NO OFF 5W` / `BAT SIG SEC SQ PWR`.
- [ ] Tuning updates the frequency within a moment.
- [ ] Transmitting on this radio (radio VoN key) shows `TX`, back to `RX` on release.
- [ ] Without the antenna PWR shows `LO`, with it `5W`.
- [ ] OWN shows the same number every time you take the same radio in hand; the second MR3000P shows another number (not guaranteed: two of 100).
- [ ] Putting the radio away or dropping it makes the display copy invisible again: the printed display shows. No leftover image when you take it again.
- [ ] No errors in the log while taking it in hand and away a few times. Note the frame rate in hand compared to without.
- [ ] Note anything that looks off: font size, field positions, colours of the lit and unlit backlight.

## 4. Manpacks alone

For MR3000U and MR3000H:

- [ ] Picking up puts it on the back (backpack slot); while worn the antenna and GPS antenna aren't visible (the worn model is the AN/PRC-77's for now).
- [ ] Dropped on the ground: the M3TR model with antenna; it stands upright.
- [ ] Actions on the ground: power, tune (first channel only), *Remove antenna*, *Attach GPS antenna* / *Remove GPS antenna*, *Show GPS position*.
- [ ] *Show GPS position* shows a grid with the GPS antenna fitted and `NO FIX` without it.
- [ ] The VoN menu lists both channels of a worn manpack: 48 MHz and 56 MHz by default.
- [ ] Band ends: MR3000U 25 to 512 MHz, MR3000H 1.6 to 108 MHz.
- [ ] The MR3000P antenna doesn't fit a manpack; the M3TR antenna doesn't fit the MR3000P.
- [ ] Boot delay as on the MR3000P.

## 5. Props in Game Master

Needs a world with Game Master (or a GM game mode in the test world).

- [ ] Content browser lists the M3TRS props (MR3000P, MR3000U, handset, speaker microphone, headset, headset stand) and still all vanilla entries.
- [ ] Each prop places, rotates and deletes without errors; they have no actions (decoration only).

## 6. Batteries alone

With batteries on and life scale 0.01 (see Setup).

- [ ] *Remove battery (n%)* on a radio that is on: the battery goes into the inventory with its charge (rounded down), the radio switches off.
- [ ] *Turn on* without a battery is refused with the reason.
- [ ] *Insert battery* puts in the fullest fitting battery you carry; a radio that was on boots again.
- [ ] An M3TR battery doesn't fit the MR3000P and the other way round.
- [ ] The charge drops while on (check the action name every minute): the MR3000P loses about 17% a minute.
- [ ] Transmitting drains faster (MR3000P 5×, M3TR 8×): hold the radio VoN key for a minute and compare.
- [ ] At 0% the radio switches off, you get the hint "<radio> battery empty", and it can't be switched on.
- [ ] MR3000P display: the bars go down with the charge and blink below 10%.
- [ ] With batteries off (default): no battery actions, the radio works without a battery, the display shows 4 bars.

## 7. Multiplayer (Peer Tool)

Start one or two clients with Peer Tool, with Workbench as the server.

- [ ] Two players with an MR3000P on the same frequency hear each other; on another frequency they don't.
- [ ] MR3000P and the AN/PRC-68 on the same frequency hear each other.
- [ ] Range: with the antenna they hear each other at 1400 m and not at 1600 m; without it at 140 m and not at 160 m. Manpacks with the antenna: 2500 m.
- [ ] Tuning on one machine: the other player's VoN menu and display show the new frequency (SetFrequency replicates).
- [ ] Power and boot: the other player sees the same state in the action names.
- [ ] Antenna removed on one machine: the model shows it removed on the other.
- [ ] A worn manpack's antenna is hidden for the other player too.
- [ ] Join in progress: remove an antenna, then start a new client; it sees the radio without the antenna.
- [ ] Display: `TX` shows only on the transmitting player's radio, and only for them.
- [ ] Batteries on a dedicated-like setup: transmitting from a client drains faster on the server (the action name's charge for both players).
- [ ] No script errors on the server or the clients.

## Results

Note for each failed box: what you did, what you saw, the log lines around it, and a screenshot for anything visual (display, models, lighting). Fixes go into PORT_PLAN's milestones; boxes that pass can be ticked there too.
