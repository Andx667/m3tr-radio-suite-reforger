# Test plan: Workbench

Tests for everything that is written but untested (see PORT_PLAN.md), run in Workbench: first without play mode, then in play mode alone, then with Peer Tool for the multiplayer parts. Tick a box when the result matches; otherwise note what happened, with the log lines.

Log: `Documents/My Games/ArmaReforgerWorkbench/logs/<session>/console.log`, or the Log Console in Workbench. Search it for `M3TRS` and `SCRIPT (E)`.

## Setup

The test world lives in the dev project `dev/` (*M3TR Radio Suite Dev (do not publish)*), which depends on the addon, so it never ships with the mod.

1. Open Workbench on the dev project with `tools/open_dev_workbench.ps1`. It passes the addon's folder with `-addonsDir`; opening `dev/dev.gproj` from the launcher alone fails with "dependency can't be added". Check the scripts compile without errors (only vanilla warnings).
2. Open `Worlds/M3TRS_Test/M3TRS_Test.ent`: a sub-scene of the vanilla `MpTest_Basic`, with a radio manager, the Plain game mode and one US spawn point.
3. Play. In the spawn menu pick the loadout *M3TRS tester* and the spawn point. The character carries:
   - an ALICE backpack with the MR3000U inside
   - in the pants an MR3000P and an MR3000P battery
   - in the vest's buttpack an M3TR battery (too big for a uniform pocket)
   - in the jacket an M3TR antenna (the whip, to fit to the MR3000P) and the GPS antenna
4. In a row 3 m north of the spawn point lie: 2 × MR3000P, MR3000U, MR3000H, one of each antenna, 2 × each battery and a vanilla AN/PRC-68 to talk to.
5. Batteries are on in the test world, with a short life (life scale 0.01: MR3000P empty after 6 minutes, M3TR after 7), set in `dev/Missions/M3TRS_Test.conf`. Play mode in the World Editor runs without a mission header, so the dev script `dev/Scripts/Game/M3TRS_Test/M3TRS_TestSettings.c` reads that file's header through `M3TRS_SettingsFallback`. The log shows the source once per mission: "[M3TRS] Settings from fallback …" in Workbench, "from mission header" on a real mission start. To test with batteries off ("With batteries off" in section 6), set `m_bBatteries 0` in the .conf and recompile scripts (the settings are cached until then).

## Autotest

`dev/Scripts/Game/M3TRS_Test/M3TRS_AutoTest.c` checks the logic of sections 2 to 6 and 8 in about 50 seconds, on the diag game (one run at a time, both use port 2001):

```powershell
& "E:\SteamLibrary\steamapps\common\Arma Reforger\ArmaReforgerSteamDiag.exe" -server "Worlds/M3TRS_Test/M3TRS_Test.ent" -gproj "$PWD/dev/dev.gproj" -addonsDir "$PWD/addon,E:/SteamLibrary/steamapps/common/Arma Reforger/addons" -addons 1662F4601C8915EA -window -noThrow -m3trsAutotest
```

Add `-m3trsNoBatteries` for the second, short run with batteries off. The log has one `[M3TRS test] PASS` or `FAIL` line per check and ends with `DONE`; screenshots of the display go to `M3TRS_AutoTest/` in the profile folder.

Ticked boxes below passed in it on 2026-12-23. It runs the actions by script, so aiming at them, the look of things and multiplayer stay manual: an *Autotest* note on an open box says what it covered.

## 1. Without play mode

- [ ] Each prefab opens in the Prefab Editor without errors in the log: the three radios, `M3TRS_M3TR_base`, the three antennas, both batteries, the five props. *Autotest: all spawn in game without errors; not opened in the Prefab Editor.*
- [ ] MR3000P in the Prefab Editor: the model, its antenna child and the battery look right; no warning about the AN/PRC-68 animation graph (open question in PORT_PLAN). *Autotest: no animation graph warning in the game log; looks not judged.*
- [ ] MR3000P display material: `Data/M3TRS_MR3000P_Display.emat` loads without errors. Outside play mode the display copy is invisible, so the printed display of the texture shows.
- [ ] Lighting: the normal maps aren't inverted (bumps look raised, not dented, under a moving light).

## 2. MR3000P alone (play mode)

Look at the radio on the ground for the F actions, then pick it up and take it in hand.

- [x] Antennas, the GPS antenna and the MR3000P battery fit a uniform pocket; the M3TR battery only fits the vest's buttpack or a backpack.
- [ ] Picking up and dropping works; on the ground the radio rests on the surface, not floating or sunk in. *Autotest: inventory in and out works, and a falling radio settles on the ground. Left: the pick-up action itself and a radio dropped by hand.*
- [ ] Held in hand: size and grip look right; the front (display and keypad) faces you, the antenna points up. *Autotest: front faces you, antenna up. Left: judge size and grip; the thumb covers the display's left edge.*
- [ ] Actions on the ground: *Turn on*, *Tune* up and down, *Remove antenna*, *Show GPS position*, and with batteries on *Remove battery (100%)*. *Autotest: the actions work when run by script. Left: aiming at them with F.*
- [ ] Aiming, on the ground and inspected in hand, with and without antenna: tuning (left half of the top), power and GPS (right half) and the antenna (about 9 cm above its connector) are each easy to hit and don't flip to their neighbour; picking up still works from the middle of the body. *Measured by script on the host: each spot is picked over its own area. Left: how it feels by hand.*
- [x] *Turn on*: the action reads *Turn off (booting)* for 3 seconds, then *Turn off*. The radio transmits only after the boot.
- [x] *Turn off (booting)* during those 3 seconds cancels the boot: the radio stays off.
- [x] Tuning: each step changes the frequency by 0.2 MHz; the action names the new frequency. Tuning is refused while off ("Radio is off") and at 25 and 146 MHz ("End of band").
- [ ] The VoN menu lists the MR3000P with its frequency; changing it there and with the action shows the same value. *Autotest: listed, and follows our tune action. Left: changing it in the menu.*
- [x] *Remove antenna*: the antenna goes into a pocket, the vest or the backpack (not a hidden slot) and disappears from the model. One attach action per antenna type you carry, named after it (*Attach MR3000P Antenna*, *Attach M3TR Antenna*): carrying both, you choose which one goes on. Without any antenna in the inventory, no attach action shows.
- [ ] The M3TR whip fits the MR3000P: the model shows the whip standing on the MR3000P's connector (check it sits on the socket, not floating or sunk in), and the range is 2000 m (section 7). *Autotest: whip shown, range set to 2000 m. Left: does it sit on the socket.*
- [ ] *Show GPS position* shows a hint with a grid that matches the map; while the radio is off it is refused ("Radio is off"). *Autotest: position right, refused while off. Left: the hint and the comparison with the map.*

## 3. MR3000P display

Hold the radio in hand and look at the display (inspect it if needed).

- [x] Off: the display is dark and blank.
- [x] Booting: the display is lit and shows `M3TR`.
- [ ] On: the home screen, upright and not mirrored, every field inside the glass and readable: *Autotest: upright, not mirrored, values right. Left: readability of every field (the thumb covers the left ones).*
  `C   RX   OWN:nn` / `CH   FREQUENCY   MHz` / `M  FM   <frequency>` / rule / battery bars, `NO NO OFF 5W` / `BAT SIG SEC SQ PWR`.
- [x] Tuning updates the frequency within a moment.
- [x] Transmitting on this radio (radio VoN key) shows `TX`, back to `RX` on release.
- [x] Without the antenna PWR shows `LO`, with it `5W`.
- [ ] OWN shows the same number every time you take the same radio in hand; the second MR3000P shows another number (not guaranteed: two of 100). *Autotest: same number when taken in hand again. Left: the second radio.*
- [ ] Putting the radio away or dropping it makes the display copy invisible again: the printed display shows. No leftover image when you take it again. *Autotest: goes away when put away. Left: dropping it, and the look of the printed display.*
- [ ] No errors in the log while taking it in hand and away a few times. Note the frame rate in hand compared to without. *Autotest: no display errors in the log when taken in hand twice. Left: frame rate.*
- [ ] Note anything that looks off: font size, field positions, colours of the lit and unlit backlight. *Autotest: the thumb covers the display's left edge.*

## 4. Manpacks alone

For MR3000U and MR3000H:

- [x] It can't be worn on the back; picking it up puts it into a backpack (it is too big for uniform and vest pouches). In the backpack its antenna, GPS antenna and battery models don't show beside the soldier.
- [ ] Dropped on the ground: the M3TR model with antenna; it stands upright. *Autotest: dropped, the antenna and battery models show again; a falling one lands upright. Left: the look, and one dropped by hand.*
- [ ] Actions on the ground: power, tune (first channel only), *Remove antenna*, *Attach GPS antenna* / *Remove GPS antenna*, *Show GPS position*. *Autotest: the actions work when run by script. Left: aiming at them with F.*
- [ ] *Show GPS position* shows a grid with the GPS antenna fitted and `NO FIX` without it. *Autotest: fix only with the GPS antenna. Left: the hint.*
- [ ] The VoN menu lists both channels of a manpack in the backpack: 48 MHz and 56 MHz by default; transmitting on them works. *Autotest: MR3000U: both channels listed. Left: MR3000H, and transmitting on them.*
- [x] Band ends: MR3000U 25 to 512 MHz, MR3000H 1.6 to 108 MHz.
- [ ] The MR3000P's short antenna fits a manpack: the model shows it on the ANT socket, range 1800 m (section 7). *Autotest: antenna shown, range set to 1800 m. Left: does it sit on the socket.*
- [x] Boot delay as on the MR3000P.

## 5. Props in Game Master

Needs a world with Game Master (or a GM game mode in the test world).

- [ ] Content browser lists the M3TRS props (MR3000P, MR3000U, handset, speaker microphone, headset, headset stand) and still all vanilla entries.
- [ ] Each prop places, rotates and deletes without errors; they have no actions (decoration only). *Autotest: all spawn and delete without errors, no actions. Left: placing and rotating in Game Master.*

## 6. Batteries alone

With batteries on and life scale 0.01 (see Setup).

- [x] Taking the battery out removes it from the radio model (MR3000P and manpacks on the ground); putting one in shows it again. Without a battery, a manpack lying on the ground drops onto its body (its battery collider switches off) instead of floating 12 cm above the ground; no "[M3TRS] … no collider" warning in the log.
- [x] *Remove battery (n%)* on a radio that is on: the battery goes into the inventory with its charge (rounded down), the radio switches off.
- [x] *Turn on* without a battery is refused with the reason.
- [x] *Insert battery* puts in the fullest fitting battery you carry; a radio that was on boots again.
- [x] An M3TR battery doesn't fit the MR3000P and the other way round.
- [x] The charge drops while on (check the action name every minute): the MR3000P loses about 17% a minute.
- [x] Transmitting drains faster (MR3000P 5×, M3TR 8×): hold the radio VoN key for a minute and compare.
- [ ] At 0% the radio switches off, you get the hint "<radio> battery empty", and it can't be switched on. *Autotest: switches off and can't be switched on ("Battery empty"). Left: the hint.*
- [ ] MR3000P display: the bars go down with the charge and blink below 10%. *Autotest: 4 bars full, 2 at 45%. Left: blinking below 10%.*
- [x] With batteries off (default): no battery actions, the radio works without a battery, the display shows 4 bars.

## 7. Multiplayer (Peer Tool)

Start one or two clients with Peer Tool, with Workbench as the server.

- [ ] Two players with an MR3000P on the same frequency hear each other; on another frequency they don't.
- [ ] MR3000P and the AN/PRC-68 on the same frequency hear each other.
- [ ] Range: with the antenna they hear each other at 1400 m and not at 1600 m; without it at 140 m and not at 160 m. Manpacks with the whip: 2500 m. Swapped antennas: MR3000P with the whip 2000 m, manpack with the short antenna 1800 m.
- [ ] Tuning on one machine: the other player's VoN menu and display show the new frequency (SetFrequency replicates).
- [ ] Power and boot: the other player sees the same state in the action names.
- [ ] Antenna removed on one machine: the model shows it removed on the other.
- [ ] A manpack's antenna is hidden for the other player too while it is in a backpack.
- [ ] Join in progress: remove an antenna, then start a new client; it sees the radio without the antenna.
- [ ] Display: `TX` shows only on the transmitting player's radio, and only for them.
- [ ] Batteries on a dedicated-like setup: transmitting from a client drains faster on the server (the action name's charge for both players).
- [ ] No script errors on the server or the clients.

## 8. Arsenal

The test world has a US and a Soviet equipment box 4 and 6 m east of the spawn point.

- [x] The US box offers the three radios, three antenna items and two batteries, once each, next to the vanilla items; the Soviet box offers none of them.
- [ ] Taking each item out of the US box works: small items into pockets, a manpack into the backpack. The box has no supplies, so the manpacks (50) need some first, or supplies turned off.
- [ ] The previews of all eight items look right. *Autotest: all eight are recognisable in the inventory screen. The manpacks show their front and controls; the GPS antenna and the MR3000P battery fill their slots.*
- [ ] Conflict: the items show in a US base's equipment box, cost supplies, and a saved loadout with an MR3000P spawns with it.
- [ ] On a client of a dedicated server the box shows the same items, and you get the one you pick.

## Photo scene (promo screenshots)

`dev/Worlds/M3TRS_Photo/M3TRS_Photo.ent` is an Arland sub-scene with a radio table at 3000, 3000: the M3TR and the MR3000P (on a map) on a US field table, with compass, binoculars and a spare battery, a second M3TR on the ground, chair, ammo and MRE boxes, generator, sandbags and a small tent. Radio fronts face -z, so put the camera south of the table. Double-click `M3TRS_Photo_Table` in the entity list to jump there.

- Item shots: World Editor viewport; time of day and weather from Arland's TimeAndWeatherManager (the World Editor's time and weather tools).
- Character shots: play mode spawns the test loadout next to the table (MR3000P in the pocket, MR3000U in the backpack).
- Preset shots: *Plugins > M3TRS > M3TRS Photo Shot* (dev project, World Editor) alternates between aiming the camera at the next of five shots (table, MR3000P, M3TR, scene, M3TR on the ground) and saving it, so run it twice per shot with a few seconds between. Pictures go to `Documents/My Games/ArmaReforgerWorkbench/profile/M3TRS_Photos/` at the viewport's size (maximise the viewport for bigger ones); `python tools/crop_photos.py` crops the editor overlays off into `cropped/`. Turn off place names in the viewport, they show in the 3D view.
- Rebuild or move the scene with `tools/make_photo_scene.py` (centre and terrain slope at the top of the script). It overwrites the layer, so edits made in the World Editor are lost.

## Results

Autotest 2026-12-23: all checks pass, 121 with batteries on and 20 with batteries off. It found two bugs, both fixed:

1. A manpack lying on the ground stayed floating 12 cm up after its battery was taken out: it kept its contact with the ground through the switched-off battery collider. `UpdateCollider` now takes it out of the simulation and back in.
2. "ScriptInvoker: Recursive call of Invoke!" when anything but our power action switched a radio on: the boot and battery components switched it off inside the power event. They now do it one frame later.

Also: the row of items in the test world hovers about 10 cm above the ground until something moves it (placed at y 1.1, ground at 1.0).

Note for each failed box: what you did, what you saw, the log lines around it, and a screenshot for anything visual (display, models, lighting). Fixes go into PORT_PLAN's milestones; boxes that pass can be ticked there too.
