# Changelog

All notable changes to this project are documented in this file. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/); the versioning policy (what
changes the first, second and third number, and what a `-rc.N` pre-release is) is in
[docs/releasing.md](docs/releasing.md).

## [1.3.0] - 2026-12-19

Promoted from `1.3.0-rc.1` (the same build with a new version string) after the owner tested it end to end on their
device against Status-Portal 2.2.0. Needs Status-Portal 2.2.0 or newer for the marker; against an older portal it
behaves exactly as 1.2.0.

### Added
- See 1.3.0-rc.1 below: the violet `~` marker for services that a maintenance impacts.

## [1.3.0-rc.1] - 2026-12-19

Release candidate, not yet tested on the device. **Needs Status-Portal 2.2.0 or newer for the new marker** (release the
portal first); against an older portal the firmware behaves exactly as 1.2.0.

### Added
- **A marker for services that a maintenance impacts.** Status-Portal 2.2.0 reports the services that depend, directly
  or through other services, on something in maintenance (their own status is unchanged). The Status-Portal screen
  now draws a violet `~` ahead of the name of each of them, while the dot and the tag keep the service's own status
  colour. The request gains `impact=1` and the parser reads the one optional `"imp":[0,3,7]` field of the `services`
  section (positions in its list), storing one bit per service. An older portal ignores the parameter and sends no
  `imp`; a missing, empty, out-of-range or malformed `imp` is ignored. Covered by new PC tests (parser, the worst
  case at the answer ceiling, a fuzzer, and the screen: marker, redraw of one row, no marker, widest name).
  Size: `firmware.bin` 513,712 bytes (+608), static RAM 42,756 (+20).

## [1.2.0] - 2026-11-16

Promoted from `1.2.0-rc.1` (the same build with a new version string) after the owner installed it on their device and
found it good. Install it through the device's `/update` page like any release; the stock firmware stays one upload
away. It contains everything in 1.1.2. Works with the same Status-Portal as 1.1.x (1.11.1 for everything).

### Added
- **Night mode: a night theme.** In Settings, Night mode, "Theme at night" shows the chosen theme (for example the
  clock) for as long as the night window lasts and pauses the auto-switch; when the window ends the screen goes
  back to the theme or the rotation of the settings. "No change" (the default) keeps today's behaviour: night
  mode only dims. A Status-Portal alert in "switch" mode still takes the screen first. A theme you choose during the
  night (the "Try" button included) stays until the window ends, so the two never fight. New setting `night_theme`
  (a theme name, or ""), in the settings file, the API and the export.
- **Night mode: from sunset to sunrise.** The new "From sunset to sunrise" box makes the night window the one of the
  weather city (the times above are used until the weather is known, and when the sun does not rise or set). The
  comparison is made in the city's own time, so a manual time zone does not shift it. New setting `night_sun` (0 or
  1, off by default). The window logic (`night.h`) is tested on the PC (`tests/host/test_night.cpp`).
- **The weather screens say when their data is old.** When the weather cannot be refreshed (the network or
  Open-Meteo is down), the last answer used to stay on screen as if it were fresh. Now, once it is older than twice
  the refresh interval and at least 90 minutes, a yellow hint appears: "Weather 3 h old" in the sun row of the
  weather clock (it replaces the sunrise and sunset times meanwhile; the GIF is not touched), and " - 3 h old"
  after the city on the forecast and the hourly forecast. The age is in whole hours, then whole days ("2 d old"),
  and the screen repaints only when that text changes (once an hour), never on every pass. The rule is one
  function, `weather::staleMinutes()`, tested on the PC with the three screens (safe area, overlaps, longest city,
  12-hour format, a GIF playing, `millis()` wrapping).
- **Pictures are prepared in your browser before they go to the album.** Choose any picture (JPG, PNG, WebP...) in
  the Pictures tab: the page decodes it, applies its rotation (EXIF), draws it on a 240 x 240 canvas and uploads
  that as a baseline JPEG under the same name with a `.jpg` ending. A selector next to the file field picks "Fill
  the screen (crop)" (the default), "Fit (black bars)" or "Do not resize", which sends the file untouched exactly as
  before. GIFs are always sent untouched so they keep their animation. If the browser cannot read the picture the
  original is sent when it is a JPG, with a message; otherwise the upload is refused. This lifts, for pictures
  uploaded this way, the album's progressive-JPEG, rotation and size limits, and makes big photos load faster. The
  firmware is unchanged by it; only the page grew.
- **"Check for updates" in Settings, Firmware.** One click asks GitHub whether a newer release exists (stable only,
  or the newest pre-release too when "include pre-releases" is ticked) and shows either "You have the latest
  version", or the new version with links to its release page and its `.bin`, and a reminder to upload that file on
  the Firmware update page. It is your browser that contacts github.com, only when you click: the device still
  cannot do TLS and sends nothing. GitHub limits anonymous requests; the page says so if you hit that. The version
  comparison (`-rc.N` older than the same stable) is tested on the PC (`tests/web/test_cmp_ver.js`, run by
  `tools/test_host.sh` when Node is installed).
- **"Try" a theme without saving it.** Next to the theme selector in Settings, "Try" puts the chosen theme on the
  screen right now (with auto-switch off) and the page shows "Showing <theme> - not saved" with a "Go back" button.
  Nothing is written to the device's flash: a reboot always brings back the saved theme. While a try is active,
  every other save on the page (night mode, brightness, a password, a settings import...) first carries the saved
  theme and auto-switch back, so the tried theme can never be saved by accident; the Theme card's own Save keeps
  what the form shows; and leaving or reloading the page puts the saved theme back too.

## [1.1.2] - 2026-11-16

Mostly fixes and security hardening, with one small addition the owner asked for (the conditions icon on the weather
clock, below). Promoted from `1.1.2-rc.1` (the same build with a new version string) after the owner tested it on
their device and found it good. Install it through the device's `/update` page like any release; the stock firmware
stays one upload away. Works with the same Status-Portal as 1.1.1 (1.11.1 for everything).

### Security
- **The device now refuses requests sent by other web sites.** Until now any page you opened in a browser on your
  home network could, without you seeing anything, make the device reboot, factory-reset, change its settings or
  its web password, or point the Status-Portal address at another machine (so the portal key would be sent there);
  the web password did not help, because the browser attaches its saved login to such a request. Every request that
  changes something (every POST: the API, `/wifi`, `/update`, the picture upload and the backup restore) is now
  answered with 403 when the browser says it comes from a page whose address is not the device's own. The device's
  own pages always pass, whether you reach it by its IP address, `status-esp.local` or any other name, and tools
  that send no such header (`curl`, `tools/upload.sh`, `tools/upload.ps1`) are unaffected. The rescue access point
  is exempt, like the password, so `/update` stays reachable there. Not covered: DNS rebinding (ROADMAP).
- **`/set` and `/reboot` (the 0.1.0 routes) now act on POST only.** On a plain GET they changed things, so an image
  tag on any web page could reboot the device; a GET now answers 405 with a hint.

### Added
- **The weather clock shows the icon of the current conditions even when a GIF is chosen.** The left box holds your
  GIF, so until now the conditions were only words ("Rain"). When a GIF is set, a 36 px icon of the conditions (sun,
  cloud, rain, snow, thunder; the moon at night) now sits at the right end of the temperature row, 8 px from the edge.
  To make room the temperature's unit is drawn smaller in that case (the widest value, 122 F, ends 2 px before the
  icon). With no GIF chosen nothing changes: the big icon is still in the left box.

### Changed
- `POST /update` is now handled by the firmware's own code in normal Wi-Fi mode (the same steps as the library:
  begin, write, end, restart) so that the check above can run before anything is written; the "filesystem" field is
  not accepted there. In the rescue access point the library's own update handler, the one proven on the device,
  still serves `/update` with no password and no Origin check, as a safety net: it is the only way back.
- The PC tests now also cover the mDNS question parser (`status-esp.local`): valid and other-name questions, every
  truncation, looping and out-of-range name pointers, lying counts and lengths, and 60,000 mutated packets under the
  sanitizers. They found no bug; the firmware code is unchanged.
- The PC tests now also run the backup writer and the restore side of `backup.cpp` (the code that reads an archive
  uploaded by a browser) unchanged, against an in-memory file system: a round trip of the firmware's own archive, an
  archive without the marker, unsafe names (`..`, empty parts, over 31 characters, absolute), lying or non-octal
  sizes, bad checksums, truncation at every length, the archive fed in chunks of 1, 7, 512, 513 and 1460 bytes, a
  full or failing storage, and 30,000 mutated archives. Every run is checked against rule 2 (nothing formatted,
  nothing deleted, only clean paths written). They found no bug; `backup.cpp` is unchanged.

### Fixed
- **The weather clock no longer draws into the part of the glass the plastic hides.** Humidity, wind and pressure were
  at y 190..232 and are now at y 182..224 (caption 182..198, value 198..224); the rows above moved up by 2 to 4 px to
  make room (GIF box and temperature y 84, conditions 134, "Feels" 150, sunrise and sunset 166). The three columns
  moved to x 44, 120 and 196 so that "Press mmHg" and "Press inHg" keep 8 px from the right edge.
- **The forecast and the clock no longer draw into the part of the glass the plastic hides.** The forecast's legend
  ("High  Low  C") was at y 214..230 and is now at y 206..222. The clock's hint ("Syncing the time...", "UTC - set a
  city or an offset") moved from y 214..230 to y 206..222 in both layouts; in the Large layout the date moved up from
  y 184 to y 178 to make room, and AM/PM now stops 8 px from the right edge. The forecast's city name is also kept 8 px
  from both sides.
- **The red or orange alert dot** (Status-Portal alerts set to "indicator") sat 5 px from the right edge and 6 px from
  the top; it is now 8 px from both.
- **The forecast's city name no longer runs under the alert dot.** A long name could reach x 224 and sit under the red
  or orange dot in the top-right corner; it is now at most 200 px wide, centred (x 20 to 220), and shortened with
  "..." as before. Names that already fit are not affected.
- The PC tests now hold the forecast, the clock (all three fonts, 12 and 24 hours, every hint) and the weather clock to the same safe area
  as the other screens, and the test display knows the digit fonts 6, 7 and 8 with their real sizes.

## [1.1.1] - 2026-11-08

Bug fixes only. Promoted from `1.1.1-rc.1` (the same build with a new version string) after the owner tested it on
their device and found it stable. Install it through the device's `/update` page like any release; the stock firmware
stays one upload away. Works with the same Status-Portal as 1.1.0 (1.11.1 for everything).

### Fixed
- **The announcements on the Status-Portal screen were partly hidden by the plastic over the glass.** The ticker was
  drawn at y 220..236, in the last 16 px that the plastic over a SmallTV-Ultra's glass covers (the hourly, VM and
  Resources screens were moved out of it in 1.1.0). It is now at y 206..222, right under the seven rows it shares the
  screen with, and the scrolling text keeps 8 px from both sides (a line that fits is centred within the same
  margins). When the announcements go away, the ticker's band is now cleared before the rows are drawn, since the
  eighth row takes its place. The PC tests now hold the Status-Portal screen to the same safe area as the others.

## [1.1.0] - 2026-10-08

Promoted from `1.1.0-rc.3` (the same build with a new version string) after the owner tested the release candidates on
their device and found them stable. Install it through the device's `/update` page like any release; the stock firmware
stays one upload away. Needs **Status-Portal 1.11.1** for the VM screen (everything else works with 1.11.0).

### Added
- **The hourly forecast theme** (`hourly`): the next 24 hours on one screen. The top half shows the next six
  hours side by side (hour, icon, temperature, chance of rain); the bottom half draws the 24 hours as a
  temperature curve with the highest and lowest marked, the chance of rain of each hour as bars underneath, and
  the hour of every sixth point. It uses the city, units and 12 or 24-hour format already set, goes by the
  city's own hour (so a fetch that is an hour old still starts at the current hour, and a long outage says "No
  hourly forecast" instead of showing the past), and is skipped in the rotation until a city is set. It keeps
  16 px clear of the bottom and its chart 24 px from the sides, because the plastic over a SmallTV-Ultra's glass
  hides the edge (on the owner's, half of the hour labels). The weather request now also asks Open-Meteo for the
  hours (`forecast_hours=24`): the answer grows from about 1.1 KB to about 2.3 KB, and an answer without hours is
  still a good one. Costs 4,016 bytes of firmware.
- **The virtual machines theme** (`vms`, "Virtual machines (Status-Portal)"): the Hyper-V VMs of the machine the
  portal runs on, five per page (two lines each: a dot in the colour of the state, the name and Hyper-V's own
  state word on the right, and "up 3d 4h" under it while it runs), turning every `portal_page` seconds, with
  "3 of 5 running" in the footer (above the plastic, at y 206..222) and the same Jellyfin band as the Resources
  screen. A new "virtual machines" switch in the Status-Portal tab (`portal_vms`, on by default) decides whether
  the device asks for them. Each of its empty states says why: switched off, a portal older than 1.11.1, or none
  to show - and the rotation skips the theme while the portal is known to have none. The request now names the
  `vms` section, and the device's cap on an answer goes from 8 to 9 KB (the portal's largest possible answer
  with it measures 8.9 KB). Costs 2,736 bytes of firmware.

### Changed
- **The Resources screen's last line moved up.** The network rates and "Page 2/3" were at y 218..234, where the
  plastic hides half a line; they are now at y 206..222. The blocks (CPU, RAM, GPUs, disks) are 28 px instead of
  30, with the bar a pixel thinner, and there are still six to a page.
- The PC tests know a "safe area" (nothing below y 224, and the hourly chart's labels 8 px from the sides) and fail
  when the hourly, VM or Resources screen draws outside it. The Status-Portal screen's announcement band
  (y 220..236) is not held to it yet and is not moved.

### Removed
- **The countdown theme**, its web form (label, date, time) and its `cd_date`, `cd_time` and `cd_label`
  settings, to make room in flash (2,784 bytes). A saved choice of the theme falls back to the default theme,
  and the three old settings in a settings file or backup are ignored.
- **The analog clock theme**, for the same reason (6,976 bytes: it was the only user of the trigonometry
  functions). A saved choice falls back to the default theme; the hour, minute and second colours stay, the
  other clocks use them.

### Not verified
- The VM screen with data from a real Hyper-V host was never produced by the author's tests: their sandbox has no
  Hyper-V, so the VM list was a stand-in's. The screens were otherwise checked on a PC (layout bounds, no redraw when
  nothing changed, the parsers against garbage, pictures rendered from the real drawing calls) and on the device
  (boots, keeps its Wi-Fi, weather and portal link, heap about 31 KB at rest).
- A device that was already set up does not get the new themes in its rotation by itself: tick **Hourly
  forecast** and **Virtual machines** under Settings.

## [1.0.0] - 2026-10-07

The first stable release. It is the 0.4.0-rc.5 build with a new version string, and it rolls up
everything from 0.3.0 and 0.4.0; the candidates below have the details. Install it through the device's
`/update` page like any release; the stock firmware stays one upload away. Needs **Status-Portal 1.11.0**
for the Status-Portal screens at their best (1.10.0 works, with less to show).

### Added
- **A full web interface** (six tabs) and JSON API, **Open-Meteo weather** with diagnostics, **NTP time**
  with automatic or manual time zone, the `status-esp.local` name, settings export and import, an optional
  web password, a night mode, and a **full backup and restore** of the device's files.
- **Eight display themes**, chosen manually or rotated: weather clock, forecast, photo album (baseline JPEGs
  and animated GIFs), clock, analog clock, countdown, word clock and binary clock.
- **Status-Portal on the display**: the `portal` screen (overall status banner, counts, every service with
  its latency, open incidents, maintenance, a ticker for announcements, paged when it does not fit) and the
  `resources` screen (CPU, RAM, every GPU, up to eight disks, network, paged every `portal_page` seconds),
  an alert mode (`switch` takes the screen over while the portal reports a problem, `indicator` draws a
  dot, `off`), and a blue band while Jellyfin transcodes or runs a task.

### Fixed
- GIFs no longer fail with "not enough memory" when the heap has drifted a little: the decoder needs 2 KB
  to stay free after it, and yields to a web request that would be short of memory.
- The weather arrives (0.3.0-rc.3 fixed a fetch that read only part of the answer).

### Changed
- The big-digits, simple-weather and rings themes were removed to save flash; a saved choice of one of
  them falls back to the default theme.
- The firmware is 509,456 bytes against the 520,000-byte limit: there is not much flash left.

### Not verified
- How the new screens look on the real display with real data from a portal on 1.11.0: they were checked on
  a PC against a stand-in for the display, and the device's link to a portal on an older version.

## [0.4.0-rc.5] - 2026-10-07

### Added
- **Jellyfin band on the Status-Portal screen.** While Jellyfin is transcoding or running a scheduled task
  (trickplay generation, a library scan), the status banner is split: the status keeps the top half in a
  smaller font and a blue band under it says "Jellyfin  2 transcodes", or the name of the task. It goes
  back to the one big word when Jellyfin is idle. Needs Status-Portal **1.11.0-rc.4**.
- The same band on the **Resources** screen: the header grows from 28 to 32 px and is split in two (the
  site name or HIGH LOAD on top, the blue Jellyfin band under it) while Jellyfin is busy.

### Changed
- On the Status-Portal screen the latency now comes before the status word ("45ms OK", "1.8s SLOW").
- Jellyfin's activity is no longer listed on the Resources screen (the lines were easy to miss). The
  device now asks for it with `jellyfin=1` and reads it from the header of the answer, so it arrives
  whichever sections are switched on. Needs Status-Portal **1.11.0-rc.4**.

## [0.4.0-rc.4] - 2026-10-07

### Fixed
- **GIFs no longer fail with "not enough memory" when the heap has drifted a little.** The decoder
  (about 24.3 KB) used to be refused unless 6 KB stayed free after it, which left half a kilobyte of
  slack on an idle heap of about 31 KB: a web request, a backup download or a larger Status-Portal
  answer was enough to make every GIF fail. It now needs 2 KB, and a web request that finds less than
  4 KB free closes the GIF for as long as it takes, then the screen starts it again. `/update` is
  unaffected (it was already served with a playing GIF; it still is).

### Added
- `/api/status` gains `req_heap` (free heap when the last request started), `gif` (0 no GIF, 1 playing
  and kept, 2 closed to make room for that request) and `media_err` (the last picture error, when
  there is one), so "why did my GIF stop" can be answered from the web interface.

## [0.4.0-rc.3] - 2026-10-07

### Changed
- The Resources screen no longer cuts what does not fit. CPU, RAM, every GPU (its load, then its
  video memory) and up to eight disks are split evenly over pages that change every `portal_page`
  seconds, the same setting the Status-Portal screen uses (2 to 60, default 6), with "Page n/m" in the
  footer next to the network rates. The disks and the GPUs come from Status-Portal **1.11.0-rc.2** or
  newer (`resources=all`); an older portal still works and shows its four fullest disks and no GPU. The
  answer may now be up to 8 KB.
- The Status-Portal screen shows the latency of the last check beside a healthy or slow service
  ("45ms OK", "1.2s SLOW"), as the portal measured it. Needs Status-Portal **1.11.0-rc.3**; with an older
  one, or for a service that was never measured, the tag is just the word.

### Added
- **Jellyfin's activity on the Resources screen**: while Jellyfin is transcoding, or running a scheduled
  task such as trickplay generation or a library scan, a line says so ("Jellyfin   2 transcodes", then the
  name of each task) between the GPUs and the disks, and pages with the rest. Nothing is shown while it is
  idle. The portal sends names only, so there is no progress bar. Needs Status-Portal **1.11.0-rc.3**,
  and follows the existing "server's CPU, memory, GPUs, disks and Jellyfin activity" switch.

## [0.4.0-rc.2] - 2026-10-06

### Changed
- The Status-Portal screen lists **every** service, OK ones included (worst first), then the open
  incidents and the maintenance. When that does not fit the screen it is split into pages that change
  every `portal_page` seconds (2 to 60, default 6, set in the Status-Portal tab), with a "Page n/m" line.
  Needs Status-Portal **1.11.0** or newer for the OK services (`services=all`); an older portal still
  works and shows only the services with a problem. The answer may now be up to 7 KB.

### Removed
- The big digits (stacked), simple weather clock and rings themes, to save flash. A saved choice of
  one of them falls back to the default theme.

## [0.4.0-rc.1] - 2026-10-06

### Added
- **Status-Portal client** (`portal.cpp`). The device asks a Status-Portal 1.10.0 or newer how its
  services are doing (`GET /api/device/summary`, key in the `X-Api-Key` header, plain `http://` on the
  local network: the ESP8266 has no TLS) and keeps the answer for the screens and the alert. It
  asks only for the sections that are switched on, every 30 to 600 seconds (60 by default), checks
  the status code before it reads anything (a 404 or 405 answers with a 2.4 KB HTML page that is
  dropped unread), reads the body through `HTTPClient` into a String capped at 4 KB, and never
  runs while a GIF decoder is alive or right after a weather request. Failures say why in words:
  `bad key (HTTP 401)`, `HTTP 404: endpoint off or portal too old`, `connection failed`, `no answer
  (timeout)`, `bad JSON: IncompleteInput (812 B)`, `answer cut short (700 of 1168 B)`... and the
  retry gets later after each one (30 s, 60 s, ... at most the interval), so a portal that is down
  does not stall the display every few seconds. `/api/status` gains `portal_on`, `portal_ok`,
  `portal_age`, `portal_overall`, `portal_err`, `portal_try_age`, `portal_fails` and `portal_http`,
  like the weather's.
- **Status-Portal settings** (`portal_url`, `portal_key`, `portal_interval`, `portal_alert` and the
  five section switches `portal_services`, `portal_incidents`, `portal_maintenance`,
  `portal_resources`, `portal_announcements`). The address is checked when it is saved, with a
  sentence for each way it can be wrong (`https://` cannot work, no path, no credentials, port 1 to
  65535); a bare `192.0.2.10:5000` gets its `http://`. The key is write-only like the web
  password: `GET /api/settings` only says whether one is set (`portal_key_set`), the export never
  has it and an import never touches it.
- **Two new themes**: `portal` (overall status in a coloured banner, counts, services down or
  degraded, open incidents, maintenance in progress or upcoming, announcements as a ticker) and
  `resources` (CPU, RAM and disk bars of the portal's server, with the high-load flag). Blocks that
  are switched off or empty are hidden; "not configured" and "unreachable: <reason>" are said in
  words. Both can be chosen or added to the auto-switch rotation.
- **Alert mode** (`portal_alert`): `switch` shows the Status-Portal screen with a red or orange
  banner as long as the portal reports a problem, then the normal rotation resumes; `indicator`
  draws a small red or orange dot in the top-right corner of every other screen; `off` does
  nothing.
- `POST /api/portal/refresh` asks Status-Portal again at the next loop pass (for the "Test
  connection" button).
- **The Status-Portal tab** replaces the "Coming soon" placeholder: portal address, API key
  (a password field that is never filled in again, with a "Remove the key" button), refresh
  interval, the five switches for what to show, what to do when something is wrong (switch to the
  screen, a dot in the corner, or nothing), a **Test connection** button that saves the form, asks
  the portal at once and shows the answer within seconds, and a status line (also in the Status
  table at the bottom of Settings) saying what the portal reports or why it does not answer.
- **Host tests** (`tools/test_host.sh`, run by CI): the answer parser, the address checker and the
  UTF-8 fold are built with the PC's g++ and the address and undefined-behaviour sanitizers, and
  checked against the contract's example, a worst-case 2.7 KB answer made of quotes, backslashes,
  accents and emoji, every truncation of the example, null and missing fields, a newer schema
  version, the portal's HTML 404 page, and 20,000 randomly damaged answers.

### Changed
- The UTF-8 to ASCII fold moved out of `geocode.cpp` into `ascii.cpp`, and the capped String that
  collects an HTTP answer into `http_body.h`, so the weather and Status-Portal clients share them.

## [0.3.0-rc.3] - 2026-10-06

### Fixed
- **The weather never arrived** ("No weather data" for ever, with a city set and the network fine).
  Two bugs, one behind the other. First, `HTTPClient::begin(client, url)` keeps a *clone* of the
  `WiFiClient` it is given and connects that clone; `weather.cpp` read the body from its own,
  never-connected `client`, got zero bytes, and every fetch ended in `EmptyInput` (which was only
  printed on the serial port). Reading through `http.getStreamPtr()` fixed that on a PC, but on
  the real device the second bug showed up at once, thanks to the new diagnostics: a
  hand-written `available()` / `read()` loop saw the transfer end after one or two TCP segments
  (414 or 950 body bytes of about 1,120), so the JSON ended in `IncompleteInput`. The answer is now
  read whole by `HTTPClient` itself (capped at 4 KB) and parsed from memory. Confirmed on the
  device: the weather and the automatic time-zone offset arrive about 8 seconds after boot.

### Added
- **Full backup and restore** (Settings tab). *Download backup* streams one uncompressed `.tar`
  of every file on the device (settings, pictures, GIFs, the stock firmware's own files) plus the
  Wi-Fi network stored in the SDK's flash area (`status-esp-wifi.json`), generated on the fly:
  no buffer is as big as a file and nothing is written to flash. The file holds the Wi-Fi password
  (and the web password if one is set) in clear text, which the page says; the download is
  refused in rescue mode, where the hotspot is open. *Restore backup* takes such a file back:
  it must start with the marker entry `status-esp-backup.json` (any other file is refused before
  anything is written), each file goes to a temporary name and is renamed over its destination
  when complete, names are sanitised (no `..`, no absolute escape), a file that does not fit is
  skipped, nothing is deleted and the file system is never formatted. The Wi-Fi network is stored
  and the device reboots.
- **Three more display themes**, drawn from scratch like the others: *Word clock* (`words`: the
  time spelled out by lighting words in a grid of letters, to the nearest five minutes, with
  four dots for the minutes in between), *Rings* (`rings`: three concentric rings, seconds
  outside, minutes, then hours, filling clockwise in the hour, minute and second colours around
  the digital time, the date and the weekday) and *Binary clock* (`binary`: six columns of dots
  showing HH MM SS in binary-coded decimal, with the plain time and date below). All three
  repaint only what changed (no full-screen clear, no flicker), follow the Time settings
  (colours, 12/24 hour) and can be chosen manually or taken into the automatic rotation
  (`theme`, `auto_themes`). `auto_themes` is stored as a 16-bit mask now, so up to 16 themes fit.
- **Weather diagnostics.** The last failure (HTTP code, network error, "bad JSON: ...",
  "unexpected answer", "heap too low (N B)", "no city", "no Wi-Fi"), the number of failures in a
  row and the age of the last attempt are kept, returned by `/api/status`
  (`weather_err`, `weather_fails`, `weather_http`, `weather_try_age`), shown in the Weather tab
  (with a "Check now" button, `POST /api/weather/refresh`) and on the "No weather data" screen.

### Changed
- **The firmware is 19 KB smaller** (495,056 -> 476,096 bytes before the new features) so that
  the next features still fit under the 520,000-byte limit: the core's forced floating-point
  `printf` / `scanf` (and `strtod`) are no longer linked (`tools/linkflags.py`; the few decimals
  that were printed with `%f` now go through `units::formatFixed()`), and ArduinoJson is built
  with 32-bit floats and integers. With the backup and the three themes added, the firmware is
  489,488 bytes.
- **The default NTP server is `time.cloudflare.com`** (then `pool.ntp.org` and `time.google.com`).
  A custom server is still tried first, followed by `time.cloudflare.com` and `pool.ntp.org`.

## [0.3.0-rc.2] - 2026-10-06

### Added
- **Three more display themes**, all drawn from scratch (nothing is copied from the stock
  firmware): *Analog clock* (a face with hour, minute and second hands and the date below it),
  *Big digits* (the hour stacked over the minutes in 75 px digits, a bar that fills as the
  seconds pass, and the date) and *Simple weather clock* (a big time, the weather icon and
  the current temperature). They are in the theme list and in the auto-switch checkboxes.
  TFT_eSPI's Font 8 (narrow build) is now compiled in for the big digits.
- **Countdown theme**: pick a date (and optionally a time) and a short label in the Time tab; the
  screen shows the whole days left, switches to HH:MM:SS during the last 24 hours and says
  "Reached!" (and how long ago) afterwards. The target is local time as the device's clock shows
  it. A countdown without a date is skipped by the auto-switch.
- **Sunrise and sunset** on the weather clock screen (in the city's own time, 24 or 12 hours
  like the clock), from the same Open-Meteo request. A polar day or night, where Open-Meteo
  reports no time, simply shows no line. The "feels like" line and the three statistics moved
  a few pixels to make room.
- **A "Large" clock font** (Time tab, next to Digital and Plain): TFT_eSPI's Font 8, 75 px digits.
  The Clock theme then shows HH:MM in it with the seconds below and AM/PM beside them
  (HH:MM:SS cannot fit in 240 px at that size). The other themes show it as Digital.
- **`status-esp.local`**: once connected to Wi-Fi the device answers to that name over mDNS, so
  the IP address is not needed. It is shown on the "Connected" screen, in the Network tab and
  in the status block. It is a small responder of our own (about 4.7 KB; the ESP8266mDNS
  library costs about 21 KB, which the size limit cannot afford): it answers address
  questions only, so the device does not show up in a network browser and two devices with the
  same name are not detected. It does not run in rescue mode.
- **Export and import of the settings** (Settings tab): `GET /api/settings/export` downloads the
  same JSON that `/custom.json` holds, and `POST /api/settings/import` restores such a file
  with exactly the validation `POST /api/settings` applies (a file with no recognisable
  setting is refused). The Wi-Fi network and the uploaded pictures are not part of it.
- **Optional password** (Settings tab, off by default): HTTP Basic authentication, user `admin`,
  for the web interface, the API and `POST /update`. The password is stored in
  `/custom.json` and never returned by any GET or by the export (the API only says whether one
  is set). **It is never enforced in rescue access-point mode**, so `/update` always stays
  reachable: if you forget it, switch the router off until the `Status-ESP` hotspot appears,
  connect to it and remove the password (or factory-reset). A factory reset clears it.
  `/v.json` stays open. `tools/upload.sh` and `upload.ps1` read it from
  `STATUS_ESP_PASSWORD`. See `docs/recovery.md`.

## [0.3.0-rc.1] - 2026-10-05

### Added
- `VERSION` file at the repository root as the single source of truth for the firmware
  version, read at build time by `tools/version.py`.
- `version.json` release asset: a machine-readable description of the release (version,
  size, checksums, download URL). Groundwork for a future on-device auto-updater.
- `tools/release.sh`: publishes a release in one command from the development machine,
  with a `--dry-run` mode that does everything locally and nothing remote.
- `tools/upload.sh`: Linux counterpart of `tools/upload.ps1`.
- `.gitignore`, `.gitattributes` and the CI workflow (`.github/workflows/build.yml`), which
  earlier documentation referred to but which were missing from the repository.
- `docs/releasing.md`: versioning policy and release procedure.
- **A new web interface with six tabs** (Status-Portal, Network, Weather, Time, Pictures,
  Settings). It is one gzipped page embedded in the firmware, generated at build time from
  `web/index.html` by `tools/embed_web.py`; it needs no internet access and also works at
  `http://192.168.4.1/` in rescue mode. Every save shows a "Saved" or error message.
  The Status-Portal tab is a placeholder: the integration is planned (see `ROADMAP.md`).
- A JSON API behind it: `/api/status`, `/api/settings` (partial updates, every value
  validated and clamped, applied live), `/api/wifi/scan`, `/api/wifi`, `/api/files`,
  `/api/upload`, `/api/delete`, `/api/geocode`, `/api/reboot` and `/api/factory-reset`.
  The old `/set`, `/wifi`, `/reboot` and `/v.json` still answer.
- **Weather from Open-Meteo** (no API key, plain HTTP): search for a city from the web
  interface, current conditions and the next three days. Units are chosen separately for
  wind (km/h, m/s, mph), temperature (C, F) and pressure (hPa, kPa, mmHg, inHg); the update
  interval is 10 to 180 minutes. Weather icons are drawn with graphics primitives.
- **Time over NTP** (your own server first, then pool.ntp.org, time.google.com and
  time.cloudflare.com). The time zone is either automatic (the UTC offset Open-Meteo reports
  for the chosen city, so daylight saving follows) or a manual offset in 15-minute steps.
  Colours for hours, minutes and seconds, 12 or 24 hours, three date formats, colon blink and
  a "Digital" or "Plain" font.
- **Four display themes**: weather clock (time, date, conditions, temperature, humidity, wind,
  pressure and a small GIF), forecast (next three days), photo album and a big clock. Choose
  one, or let the device rotate through the ones you tick every 5 to 3600 seconds.
- **Photo album** from the stock `/image` folder: baseline JPEGs and animated GIFs, each shown
  for a configurable time, or one fixed picture. Pictures larger than the screen are reduced
  to fit; a picture that cannot be shown is skipped instead of stopping the album.
- **A GIF on the weather screen**, picked from the stock `/gif` folder (80x80 pixels).
- Uploading and deleting files in `/image` and `/gif` from the Pictures and Weather tabs.
  These are the only two folders the firmware ever writes to or deletes from.
- **Night mode**: a second, lower brightness between two times of day (the window may cross
  midnight).
- A delay before connecting to Wi-Fi after boot (0 to 120 s) for routers that start slower
  than the display, and a **factory reset** that deletes only `/custom.json`.

### Changed
- The firmware is no longer a single `src/main.cpp`: it is split into modules (settings, net,
  web, timekeeping, weather, media, display and one file per theme). `main.cpp` only calls them.
- The old status page is replaced by the new web interface. Brightness and backlight polarity
  keep their `brt` and `blinv` keys in `/custom.json`.
- Libraries added, pinned to exact versions: ArduinoJson 7.4.3, TJpg_Decoder 1.1.0 (only its
  `tjpgd` decoder is used, see `CLAUDE.md`) and AnimatedGIF 2.2.3.
- `firmware.bin` grew from 375,504 to 472,048 bytes (limit 520,000).
- Everything is now in English: documentation, code comments, scripts, the device's web
  interface and the on-screen text.
- Renamed to **Status-ESP** (previously "SmallTV-Custom"): the rescue access point is now
  `Status-ESP`, the hostname is `status-esp`, and `/v.json` now reports
  `Status-ESP-<version>`. The target device is still the SmallTV-Ultra, so the PlatformIO
  environment, the build output path and the `/v.json` model field are unchanged.
- Release assets are now the raw `Status-ESP-<version>.bin`, `version.json` and
  `checksums.txt` instead of a zip file.
- CI builds and validates on every push and pull request, but no longer publishes releases.
- The settings file stays `/custom.json`, so brightness and backlight-polarity settings
  saved by earlier versions survive the update.

## [0.2.0] - unreleased
Tagged (`v0.2.0`) but never published as a binary release and never installed on a device.

### Changed
- Removed the "button" code: the SmallTV-Ultra has neither a button nor a touch area.
- Clean `/update` page: firmware only (the "FileSystem" form, which would erase the whole
  file area, is no longer offered).
- Updated the text about going back to the stock firmware.
- Pinned versions: espressif8266 4.2.1 (Arduino core 3.1.2), TFT_eSPI 2.5.43.

### Added
- Tooling: Windows and Linux scripts (setup, build), upload through `/update`, release zip
  builder, CRC check of a `.bin`, analysis of the stock firmware.
- GitHub Actions: build on every push, automatic release on a `vX.Y.Z` tag. (This workflow
  was never actually committed; see 0.3.0-rc.1.)

## [0.1.0] - installed and validated on the device
First working version, installed and validated on a real device (release date not recorded).

### Added
- ST7789 display (SPI mode 3): colours and backlight (inverted GPIO5) validated.
- Wi-Fi: SDK-stored credentials first, then the stock `/config.json`, then a rescue access
  point.
- Web interface: status, brightness, backlight polarity, Wi-Fi network choice, reboot.
- `/update` (ESP8266HTTPUpdateServer), LittleFS mounted without auto-format.
