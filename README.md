# Tondo

**Tondo** is firmware that turns Waveshare's **round 3.4" ESP32‑P4 touch
display** into a local controller for a **La Marzocco Micra** espresso
machine — over Bluetooth, with no cloud dependency for day‑to‑day use. (A
*tondo* is Italian for something round, and the name of the round paintings of
Renaissance Florence — La Marzocco's home town.)

Set your brew temperature on a dial, flip the steam boiler, put the machine on
standby, watch both boilers come up to temperature around the edge of the
glass, and (with a supported Bluetooth scale) run a live shot timer, flow graph
and brew‑by‑weight — all from a dedicated little screen next to the machine
instead of a phone app.

Tondo is a fork of **[Apollo 2](https://github.com/mlsorensen/Apollo2)** by
Marcus, adapted to the round
**[ESP32‑P4‑WIFI6‑Touch‑LCD‑3.4C](https://www.waveshare.com/esp32-p4-wifi6-touch-lcd-3.4c.htm)**
with an interface designed for the circle. Everything Apollo 2 does works
here; the screens are new.

<p align="center">
  <img src="docs/img/home-shot.png" width="45%"
       alt="The round display during a shot: weight, timer, flow graph and progress ring">
</p>

> The focus is on local control via Bluetooth. The internet is only used for
> optional time sync and firmware updates.

**Contents:**
[Features](#features) ·
[Getting started](#getting-started) ·
[Screenshots](#screenshots) ·
[Hardware](#supported-hardware) ·
[3D prints](#3d-prints) ·
[Developer documentation](#developer-documentation) ·
[Credits](#credits) ·
[License](#license)

---

## Features

- **Local Micra control over Bluetooth** — brew temperature on a dial, steam
  boiler on/off and level, standby, and live machine status. No cloud, no
  phone app.
- **Bluetooth scales** — Bookoo Themis, Acaia (Umbra, Lunar, Prochef, Pyxis)
  and Varia Aku: live weight, shot timer, flow graph, tare, and the scale's
  own settings from the screen.
- **Brew by weight** — stop the shot at a target weight with the paddle wired
  in, or detect shots from the weight stream alone with no wiring at all.
  Finished shots freeze into a review graph.
- **Milk by weight** — pick a drink and a milk (whole, 2 %, skim, oat, soy,
  almond) and pour into the pitcher on the scale until the ring turns green;
  the target weight accounts for each milk's density.
- **Group care** — auto‑flush after the cup lifts, flush on demand, and a
  backflush cleaning cycle, with the paddle wired in.
- **Warm‑up chime** — the built‑in speaker plays a tune when the machine is
  ready, so you can start it and walk away.
- **Shot history** — every shot is saved to a microSD card as CSV, browsable on
  the device's Stats tab.
- **Phone page at `http://tondo.local`** — Tondo serves its own web page on
  your WiFi: the machine live (power, brew and steam temperature, the running
  shot's graph), the shot history with notes, ratings, comparisons and
  exports, trends over the weeks, settings, updates and backups. Changes need
  a PIN shown on the device, and it never starts a shot. Add it to your home
  screen to open it like an app.
- **Grind‑by‑Sync with a Mahlkönig E64 WS** — Tondo stands in for the
  espresso machine the grinder expects, so it adjusts its grind from your
  shots. Its drink weight becomes Tondo's target, and pressing its knob
  after a grind brings up a **Start shot** button on the screen.
- **Settings backup** — preferences copy to the same card and restore onto
  replacement hardware.
- **Over‑the‑air updates** — the device checks this fork's releases for new
  firmware and installs it on request, with an optional beta channel.
- **Setup from your phone, no app** — pairing and Wi‑Fi credentials go in
  through a page the device serves itself; scan the QR code on its screen.
- **Automatic time** — NTP over your Wi‑Fi with a timezone picker.
- **Made for the round glass** — a glass‑style interface laid out for the
  circle, °C/°F, 12/24‑hour clock, brightness, and idle screens including a
  round clock face.

Everything keeps working if the machine, the scale, or Wi‑Fi is absent — the
UI just shows that part as offline.

---

## Getting started

> [!IMPORTANT]
> **Before buying any hardware, confirm you can get your machine's Bluetooth
> token.** Tondo authenticates to the Micra with a token issued by the La
> Marzocco cloud. Grab it first with the **[LM Token](tools/lmtoken/)** app — sign
> in with your La Marzocco account and copy the token. If it comes back blank, the
> same tool can provision one over Bluetooth. Checking now avoids a nasty surprise
> after a board is already on your bench.

### 1. Get the hardware

The firmware runs on one board: the
**[Waveshare ESP32‑P4‑WIFI6‑Touch‑LCD‑3.4C](https://www.waveshare.com/esp32-p4-wifi6-touch-lcd-3.4c.htm)**
(see [Hardware](#supported-hardware) below). Add a USB‑C power supply and,
for shot history, a small microSD card. A Bluetooth scale is optional but
unlocks the shot timer, flow graph, and brew‑by‑weight. Wiring the machine's
paddle (for Auto shot) is optional too, and can always be added later — see
the [wiring guide](docs/WIRING.md).

### 2. Flash the firmware

**No-toolchain option:** the [web flasher](https://jeewanghuman.github.io/Tondo/)
flashes the board straight from Chrome, Edge, or Firefox over USB — click
Install. Upgrading this way keeps your paired machine, Wi‑Fi and settings
(unless you choose "Erase device"). Prebuilt images also live on the
[Releases](https://github.com/jeewanghuman/Tondo/releases) page — those
are full images, so flashing one with `esptool` *does* clear saved settings.

After the first flash Tondo updates itself over WiFi: it checks for new
firmware, shows what changed, and installs on a tap. Tick **Include
pre-releases** on the flasher (or turn on **Settings → Tondo → WiFi → Beta
updates** on the device) to run beta builds instead — testing welcome, and a
build that won't boot rolls back on its own.

Building from source requires [PlatformIO](https://platformio.org/) (`pio`) and
a USB cable.

```sh
make flash-p4-3-4c    # build + flash the 3.4C
make monitor          # open the serial console (115200 baud)
```

The published image is for boards whose ESP32‑P4 is the **rev v1.x** chip
(the one this port was developed on). Waveshare is moving its P4 boards to a
newer rev v3 chip, which needs a different image: build it with
`make flash-p4-3-4c-rev3` — there's no published rev v3 image yet. Not sure
which you have? `esptool chip-id` prints it. A wrong image won't damage
anything — the screen just stays dark until the right one is flashed.

<a id="2-pair-the-machine"></a>

### 3. Pair the machine

**Settings → Micra → Bluetooth → Scan**, then pick your machine. The device saves
it, then asks for the machine's **Bluetooth token** (step 4) — the token is issued
by the La Marzocco cloud and can't be read off the machine, so there's a short
one‑time step to fetch it.

<a id="3-enter-your-token"></a>

### 4. Enter your token

Tap **Enter token** on the prompt (or **Settings → Micra → Bluetooth → Setup**)
to start the device's own Wi‑Fi access point, **`Micra-Setup`**. Scan the QR
code on the device's screen with your phone's camera — it joins the access
point and the setup page pops up on its own. (Or join `Micra-Setup` manually and
open **http://192.168.4.1**.) Paste your token and Save — the device connects
and the access point closes on its own.

Where to get the token:

- Download the **LM Token** app for your OS from the upstream project's
  [Releases](https://github.com/mlsorensen/Apollo2/releases) page, unzip, and
  double-click it. Sign in with your La Marzocco account, pick your machine, and
  hit **Copy token**. This is the only step that uses the internet, and it runs
  on your computer. (Prefer a terminal? The `lmtoken` CLI is on the same page.)

> Prefer to build **LM Token** / `lmtoken` from source (Go), or script it? See
> [`tools/lmtoken/README.md`](tools/lmtoken/README.md).

### 5. (Optional) Wi‑Fi + automatic time

On the same setup page you can enter your home Wi‑Fi name and password. The
device then joins your network, gets an IP, and syncs the clock over NTP. Pick
your city under **Settings → Tondo → Time & date → Timezone**. Auto‑sync can be
turned off under **Settings → Tondo → WiFi → Auto time (NTP)**.

Because the setup page is always reachable from **Set up WiFi**, you can never be
locked out if your network changes.

### 6. Find your way around

The three buttons at the bottom of the circle switch between the tabs:

- **Home** shows the machine: status, the brew temperature (tap it for a dial
  to change the set‑point), the steam boiler (tap it for on/off and the steam
  levels), and **Standby** / **Flush**. With a scale paired it adds the weight,
  **Tare** and the shot‑mode pill — **Auto shot** (wired paddle) / **Shot
  detect** / **Manual** — and switches to a shot view with a progress ring and
  flow graph while a shot runs.
- **Settings** groups everything under Micra, Scale, and Tondo (display,
  sound, time, Wi‑Fi, backup).
- **Stats** shows brew and steam temperature history, the shot **History**
  log, and device info.

Every screen and setting is described in the **[user manual](MANUAL.md)** —
it opens with a **map of every screen and setting** if you're looking for
where something lives.

---

## Screenshots

<p align="center">
  <img src="docs/img/home-scale.png" width="45%" alt="Home with a scale paired: brew temperature, steam, weight and the shot-mode pill">
  <img src="docs/img/home-noscale.png" width="45%" alt="Home without a scale">
</p>
<p align="center">
  <img src="docs/img/settings-device.png" width="45%" alt="Display settings: brightness, screen timeout, idle screen, Fahrenheit">
  <img src="docs/img/stats.png" width="45%" alt="Brew temperature history">
</p>

<!-- These come from the simulator's renders via `make docs-img` — see "The
     simulator" under Developer documentation for the refresh convention. -->

---

<a id="supported-hardware"></a>

## Hardware

| | |
|---|---|
| **Board** | [Waveshare ESP32‑P4‑WIFI6‑Touch‑LCD‑3.4C](https://www.waveshare.com/esp32-p4-wifi6-touch-lcd-3.4c.htm) ([wiki](https://www.waveshare.com/wiki/ESP32-P4-WIFI6-Touch-LCD-3.4C)) |
| **Screen** | 3.4" round, 800×800, capacitive touch |
| **Inside** | ESP32‑P4 (32 MB flash, 32 MB PSRAM); Wi‑Fi 6 + Bluetooth LE via an on‑board ESP32‑C6 |
| **Also used** | speaker (warm‑up chime, button clicks), microSD slot (shot history, settings backup), 40‑pin header (paddle wiring) |
| **Power** | USB‑C. There's no battery circuit on this board. |
| **Enclosure** | [3D‑printed gauge case and stand](#3d-prints) — the board has none |
| **Auto‑shot wiring** *(optional)* | DIY cable with an external opto module — see the [wiring guide](docs/WIRING.md) |

The 3.4C is the same electronics as Waveshare's rectangular
ESP32‑P4‑WIFI6‑Touch‑LCD‑4.3 — the board upstream Apollo 2 supports — behind
round glass. Power, clock and pin details live in
**[docs/HARDWARE.md](docs/HARDWARE.md)**.

<a id="3d-prints"></a>

### 3D‑printed case and stand

The case dresses the round display as an espresso machine's pressure gauge: a
fluted bezel, a deep can with a domed back, a fitting underneath, and a curved
stem rising from a round flanged base that sits on the Micra's top, toward
the back, held by magnets. The can and the base's rim carry a diamond knurl,
like a machine's knob or a tamper's grip; it prints without supports
(`knurl_d = 0` in the `.scad` gives a plain finish). The gauge leans back 20° so the glass faces you.
The base houses a small cavity speaker, which plays up through rings of holes
laid out like a group head's shower screen. The stem is the conduit: the USB‑C cable, the paddle cable and
the speaker's wire all run up inside it, so no cable shows.

![The gauge case on its stem and round base, from the front](docs/img/3d-gauge.png)

![From behind: the domed back with its vents, and the cable exit low on the base](docs/img/3d-gauge-back.png)

Print files live in [`hardware/3d-prints/`](hardware/3d-prints/):

| File | What it is |
|------|------------|
| [`esp32-p4-3.4c-shell.scad`](hardware/3d-prints/esp32-p4-3.4c-shell.scad) | The whole design as an editable [OpenSCAD](https://openscad.org/) model — the board's depth, the speaker's size, the lean and the height are settings at the top. |
| [`esp32-p4-3.4c-shell.3mf`](hardware/3d-prints/esp32-p4-3.4c-shell.3mf) | The gauge's **shell** (bezel and can) and its domed **cover**. Both load the way they print: the shell back edge down, so the bezel's face is a smooth top surface with no plate texture — turn on supports (tree, *on build plate only*) for the glass lip, the one overhang; their marks sit behind the glass's black border. The cover prints dome‑up. |
| [`esp32-p4-3.4c-springs.3mf`](hardware/3d-prints/esp32-p4-3.4c-springs.3mf) | A small loose **spring ring** that sits between the cover and the board and holds the glass firmly against the front lip — print it flat, no supports (about 10 minutes). |
| [`esp32-p4-3.4c-stem.3mf`](hardware/3d-prints/esp32-p4-3.4c-stem.3mf) | The **base, stem and collar**, in one piece — print it standing up, no supports. PETG rather than PLA: the Micra's top gets warm (ASA can warp on the solid base without a heated chamber). |
| [`esp32-p4-3.4c-shell-multicolor.3mf`](hardware/3d-prints/esp32-p4-3.4c-shell-multicolor.3mf), [`esp32-p4-3.4c-cover-multicolor.3mf`](hardware/3d-prints/esp32-p4-3.4c-cover-multicolor.3mf), [`esp32-p4-3.4c-stem-multicolor.3mf`](hardware/3d-prints/esp32-p4-3.4c-stem-multicolor.3mf) | The same shell, cover and stem, for a **multi‑colour printer** (Bambu AMS and the like): one file per part, each part two pieces that arrive already coloured — see *Printing in colour* below. |
| [`esp32-p4-3.4c-fit-gauge.3mf`](hardware/3d-prints/esp32-p4-3.4c-fit-gauge.3mf) | A 4 mm slice of the case front — print it first (about 10 minutes) to check how the glass fits. |
| [`tondo-wiring-gasket.3mf`](hardware/3d-prints/tondo-wiring-gasket.3mf) | Optional **wiring gasket** (designed for Apollo 2) — spaces the Micra's cover so the wiring can run underneath it. |
| [`tondo-stand.3mf`](hardware/3d-prints/tondo-stand.3mf), [`tondo-magnet-mount.3mf`](hardware/3d-prints/tondo-magnet-mount.3mf) | Apollo 2's counter‑top stand and magnet mount, kept for its rectangular shells. They don't fit the gauge case, which has no flat back. |

> [!NOTE]
> **Sized from a real unit.** The case is drawn for a board 30 mm deep from
> the front of the glass to the tips of its connectors; the gauge's head is
> then about 43 mm deep, bezel to dome. The speaker is a 28 × 31 × 15 mm
> cavity speaker with two screw ears (43 mm across them) and a 160 mm lead,
> lying face‑up — check that its plug fits the board's 2‑pin PH2.0 speaker
> header. If yours differ, set `body_depth` and `spk_w`, `spk_h`,
> `spk_depth`, `spk_ear_l`, `spk_ear_w`, `spk_ear_z` (face to the ears'
> middle: 7.5, halfway down) and `spk_screw_sp` (between the ears' holes:
> 36 mm, an estimate; each pilot is a slot that takes ±2 mm, `spk_screw_tol`)
> at the top of the `.scad` file (or
> `spk_shape = "round"` and `spk_d`) and rebuild the print files with
> `tools/case_3mf.py` (needs [OpenSCAD](https://openscad.org/); it renders
> every part and writes the `.3mf` files, the multi‑colour ones included).
> The crown carries the idle screen's lion: set `logo` to another SVG of
> filled shapes (and `logo_size`), or to `""` for the name instead, or pass
> it without editing anything:
> `tools/case_3mf.py -D 'logo=""' --out ~/my-case`. The slot under the can runs nearly its
> whole depth and the collar below it is a funnel into the stem, so the USB‑C
> plug can hang down anywhere along it; if your board's port faces the back
> rather than down, use a right‑angle USB‑C cable.

**Printing in colour**

The `-multicolor` files split each part where a second colour can start on
a single layer, so the printer swaps filament once per part, not on every
layer:

| Part | Its two pieces | Colours for a white Micra (the pictures above) |
|------|----------------|------------------|
| Shell | **bezel**: the front 9 mm: the fluted ring, the glass lip and the front of the fitting · **can**: the rest | silver · white |
| Cover | **cover** · **lion**: an inlay that fills the debossed ring and lion, flush with the crown (the top 0.6 mm) | white · black |
| Stem | **base** · **column**: the flare, stem and collar above the base | white · silver |

The colours match the white Micra: white like its body, silver like its
steel, and a black lion that matches the screen's glass, so three AMS slots
(a silk or metallic silver looks most like steel). They're only
suggestions; on a coloured Micra, use its colour for the white parts.

The colours are in the files, and every file numbers them the same way:
**filament 1 white, 2 silver, 3 black**. Load the three filaments into the
AMS, then in Bambu Studio set filaments 1–3 to those three slots (the
*Filament* list in the left panel). Each file opens as one object made of
its two parts, already on their filaments; expand the object in the
*Objects* list to check, or to change one. (Newer Bambu Studio versions may
ask instead how to map the file's colours onto your filaments: pick the
matching ones.) If a slicer shows a part's two pieces as separate objects,
select both and use right‑click → *Assemble*; they're already in place.
Keep the support filament at *Default*, so the glass lip's supports print in whichever
colour is loaded and add no swaps. The springs print in one colour; PETG is better for them
than silk or metallic PLA. Only the lion inlay prints two colours on the same
layer, for its last three layers.

**Putting it together**

1. Turn the base over. Push the speaker up into its pocket, face first, its
   ears in the cross slot and its wire toward the stem, until its ears meet
   the top of the slot (its face then sits just under the holes; the base
   allows the ears to be up to 1 mm higher or lower than halfway down). Drive
   an M2 self‑tapping screw up through each ear into the pilot hole above
   it — snug, not tight. Lay
   its wire along the short channel to the middle and up the stem.
2. Thread the USB‑C cable and the paddle cable up the stem from underneath,
   board end first, and lay them in the channel that leaves the back of the
   base.
3. Set the empty shell on the collar, all three cables coming up through the
   slot in the fitting: the two round bosses on the collar's top drop into
   sockets under the fitting, which square the gauge up. From inside the can,
   drive the 2 countersunk screws down through the fitting into the collar
   (a 2 mm hex key, or a short screwdriver). Their heads sit flush in the
   can's floor and the board hides them, so no screw shows on the stem.
4. Plug all three cables into the board and slide it into the shell from
   behind, the cables folding into the slot. Lay the spring ring in the
   middle of the board's back, arms up, keeping any loose wires out from
   under its three pads. The cover twist‑locks, with no
   screws: hold it with the lion turned a twelfth of a turn anticlockwise
   (seen from behind), push it in until its rim meets the can, and turn it
   clockwise until the lion stands upright — it tightens over the last few
   degrees, as it squashes the springs. Turn it back the same way to open
   the case.
5. Stand it on the machine's top, toward the back; the magnets hold it, and the
   machine's top closes the speaker pocket and the channels. The base is
   116 mm across and 19 mm tall. If the magnets
   don't hold on your machine, fit 10 mm rubber feet in the same pockets.

As drawn, the top of the bezel stands 185 mm above the machine — check that
against any cupboard above it. `tilt` changes the lean; `head_h` sets the
stem's height (58 as drawn) and can come down about 1 mm more before the stem
has no straight run left, or go up for a taller stem. The speaker's 160 mm
lead has about 85 mm to spare once it reaches the head; if it
doesn't reach the board's speaker header, add a PH2.0 extension.

This [short video](https://youtube.com/shorts/Ea0IaJ7hjvQ) shows how the
wiring gasket fits on the machine (with upstream's rectangular display and its
magnet mount).

Fasteners:

- **Case to stem**: 2 × **M3×16 mm countersunk** (flat‑head) screws, down
  from inside the can into the collar.
- **Speaker**: 2 × **M2×6 mm self‑tapping** screws, up through its ears.
- **Base**: 6 × **10 mm × 3 mm** neodymium disc magnets.

---

## Developer documentation

### Architecture

The code is layered so the same UI runs on a real board and on a laptop:

```
include/core/        Pure interfaces (ports) + domain types. No LVGL, Arduino,
                     BLE, or SDL — just C++ and structs. e.g. IMachine, IScale,
                     IClock, INetwork, IProvisioner, IBrewController, IShotStore
                     (SD shot history), and the BLE central port (ble::ICentral).

src/core/            Portable protocol logic: the La Marzocco Micra link and
                     the Bookoo scale driver, written only against ble::ICentral
                     — so a new platform (Linux/BlueZ, Pico/btstack) reuses the
                     Bluetooth protocol code unchanged and implements only the
                     transport. Also the device-independent decisions: which
                     event makes which sound (sound.cpp), when a warm-up counts
                     as finished (ready_chime.h).

src/ui/              The LVGL user interface. Depends ONLY on core/ interfaces,
                     never on a concrete platform. Portable. The round screens
                     live beside the rectangular ones (round_home.cpp, glass.cpp,
                     and round branches in the other tabs).

src/platform_esp32/  Device implementations of the core ports: the NimBLE GATT
                     transport, NVS config, display/touch drivers, Wi-Fi
                     station + NTP + mDNS (tondo.local), the one web server
                     (setup portal and the phone page's API).

src/platform_host/   "Fake" implementations that feed canned data, so the UI can
                     be built and rendered on a host with no hardware.

src/device/main.cpp  Device entry: wires the real implementations to ui::App.
src/sim/main.cpp     Simulator entry: wires the fakes, renders frames to PNG.
```

The UI is written against the `core::` ports and is injected with concrete
implementations at startup (`App::build(...)`). Swapping the real BLE machine for
a `FakeMachine` is all that separates a board build from a laptop render — the UI
code is byte‑for‑byte identical.

### The simulator

No hardware needed. Builds a native executable that renders each screen/layout
to `renders/*.png`:

```sh
make sim              # build + run, writes renders/*.png
```

This is the fastest way to iterate on UI: change code, `make sim`, look at the
PNGs. The round screens are the `renders/round_*_800x800.png` files: they're
masked to the circle (the glass edge drawn in red, everything off the glass
dimmed) so anything the panel would hide stands out. A clean copy of each goes
to `renders/glass/`.

The `renders/` folder is git‑ignored build output; the screenshots in
`docs/img/` and the annotated manual images in `docs/img/manual/` are generated
from the clean round renders by `make docs-img` (`tools/annotate_docs.py` + its
manifest). **When the UI changes, run `make sim` and `make docs-img` as part of
the same change** so the README and manual stay accurate.

### Prerequisites

**PlatformIO** (`pip install platformio`) builds everything, and **node** (any
recent LTS — `brew install node`) builds the phone page (tools/webapp) the device
serves. That page is embedded in the firmware as a generated header,
`include/platform_esp32/webapp_dist.h`, which is **not committed**: every
`make build`/`make flash` target rebuilds it when anything under
[`tools/webapp/`](tools/webapp) changes, and the release workflow does the same,
so a board can never serve a page that has drifted from the source. `make sim`
needs no node — the simulator has no web server.

### Building directly

`pio run` does *not* generate the web-app header (that dependency lives in the
Makefile), so run `make webapp` first — or just use the `make` targets, which
handle it.

```sh
pio run -e esp32-p4-micra-3-4c        # the round 3.4C, rev v1.x chip (the published image)
pio run -e esp32-p4-micra-3-4c-rev3   # the same board with a rev v3 chip
pio run -e sim                        # native simulator
```

`platformio.ini` also carries upstream's boards (the rectangular P4 and S3
displays). They still build — `make build-all` compiles every env — but this
fork publishes only the 3.4C image; `make build-release` compiles that and the
simulator.

Build environments and per‑board flags live in
[`platformio.ini`](platformio.ini); the pin/panel definitions for each board are
in [`include/platform_esp32/board_config.h`](include/platform_esp32/board_config.h).

### Releases

Releases are tagged `vX.Y.Z`; a `vX.Y.Z-beta.N` tag publishes the image as a
pre-release, listed only in `releases-beta.json` (the stable `releases.json`
every device reads stays releases-only) — promoting one to stable is a rebuild
at the real tag, never a copy of the artifacts, because `fw::kVersion` is
compiled into the image. The release workflow (`firmware-release.yml`) builds
the 3.4C image, and the self‑updater fetches
`<site>/<tag>/firmware/app/<slug>.bin` from this fork's GitHub Pages site.
Publishing is gated: the workflow builds unattended, but the jobs that create
the Release and push `gh-pages` (the update origin) run in a protected
environment that holds the only write credential and waits for the owner's
approval.

### Repository layout

```
include/core/          Domain interfaces + types
src/core/              Portable protocol implementations (Micra BLE, scales,
                       audio cues)
include/platform_esp32/ Device driver headers + board_config.h
include/platform_host/  Host fakes
include/ui/             UI headers (widgets, screen profiles, timezones)
include/vendor/         Vendored third-party headers (stb_image_write)
src/                    Implementations (see Architecture above)
hardware/3d-prints/     The gauge case and stand (OpenSCAD + 3MF), Apollo 2's mounts
tools/                  sim.sh, flash.sh, lmtoken (Go), annotate_docs.py,
                        PlatformIO helper scripts
renders/                Simulator output (PNG)
```

---

<a id="credits"></a>

## Credits & third‑party

This project stands on the work of others. Grateful thanks to:

- **[Apollo 2](https://github.com/mlsorensen/Apollo2)** by Marcus (MIT) — the
  firmware this fork is built on: the Micra and scale protocols, brew‑by‑weight,
  shot history, updates, and the rest.
- **[pylamarzocco](https://github.com/zweckj/pylamarzocco)** by Josef Zweck
  (MIT) — the reference for La Marzocco's Bluetooth protocol (GATT
  characteristic UUIDs, the JSON command/state payloads, machine name prefix) and
  the cloud auth flow that `tools/lmtoken` re‑implements in Go.
- **[goscale](https://github.com/mlsorensen/goscale)** (Apache‑2.0) — the model
  for the scale interface and the Bookoo Themis notification decode.
- **[apollo](https://github.com/mlsorensen/apollo)** — brew‑by‑weight /
  paddle‑stop approach that inspires the brew controller.
- **[gbs-anywhere](https://github.com/Skamba/gbs-anywhere)** by Skamba,
  **[e64ws-scale-bridge](https://github.com/MaxRink/e64ws-scale-bridge)** by
  Max Rink and **[mahlkoenig-e64-ws](https://github.com/ressl/mahlkoenig-e64-ws)**
  by Robert Ressl — what the E64 WS expects from its espresso machine (the
  routes, the status codes, how it tells a finished shot from a cancelled
  one), which the grinder link is built on. No code was copied; the protocol
  was then confirmed against a real grinder.
- **Waveshare** — board bring‑up details, panel init tables and pin maps from
  their published demos and schematics.
- **[Outfit](https://fonts.google.com/specimen/Outfit)** (SIL Open Font
  License 1.1, see `src/ui/fonts/OFL-Outfit.txt`) — the round display's
  typeface, from the large numerals to the smallest label.
- **[Lucide](https://lucide.dev)** (ISC, with icons derived from Feather under
  MIT — see `src/ui/fonts/LICENSE-Lucide.txt`) — the thin-line icons on Home,
  in the tab bar and on the temperature dial.
- **[stb_image_write](https://github.com/nothings/stb)** by Sean Barrett (public
  domain / MIT) — vendored in `include/vendor/` for PNG output in the simulator;
  its license is retained in the file.

Library dependencies (fetched by PlatformIO): **LVGL** (MIT), **esp‑nimble‑cpp**
(Apache‑2.0), **Arduino‑ESP32** (LGPL‑2.1 / Apache‑2.0), **GFX Library for
Arduino** (BSD‑style), and **ArduinoJson** (MIT). Each retains its own license.

---

## License

[MIT](LICENSE) © 2026 Marcus.

Not affiliated with or endorsed by La Marzocco or Waveshare. "La Marzocco" and
"Micra" are trademarks of their respective owner; used here only to describe
compatibility.
