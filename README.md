<h1 align="center">QuestDrop</h1>

<p align="center">
  <a href="https://github.com/GABRIELFERR9/ProsperoDrop/releases/latest"><img src="https://img.shields.io/github/v/release/GABRIELFERR9/ProsperoDrop?style=flat-square&color=0ea5e9&label=Release" alt="Latest Release"></a>
  <img src="https://img.shields.io/badge/PS5_Firmware-13.00--14.42-2563eb?style=flat-square" alt="PS5 Firmware 13.00-14.42">
  <img src="https://img.shields.io/badge/PS4_Edition-Planned-64748b?style=flat-square" alt="PS4 Edition Planned">
  <img src="https://img.shields.io/badge/Debrid-TorBox_%2B_Real--Debrid_%2B_AllDebrid-10b981?style=flat-square" alt="TorBox + Real-Debrid + AllDebrid">
  <img src="https://img.shields.io/badge/Easy_Setup-Base_%E2%86%92_Update_%E2%86%92_DLC-38bdf8?style=flat-square" alt="Easy Setup">
  <img src="https://img.shields.io/badge/Direct_Stream-1%C3%97_Space-38bdf8?style=flat-square" alt="1x Direct Streaming">
  <img src="https://img.shields.io/badge/Languages-7-38bdf8?style=flat-square" alt="7 Languages">
  <a href="https://t.me/ProsperoDrop"><img src="https://img.shields.io/badge/Telegram-Community-26A5E4?style=flat-square&logo=telegram&logoColor=white" alt="Telegram Community"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-GPL--3.0--or--later-34d399?style=flat-square" alt="GPL-3.0-or-later"></a>
</p>

<p align="center">
  A fast, multi-connection download manager, <strong>Easy Setup guided installer</strong>, <strong>TorBox · Real-Debrid · AllDebrid</strong> client, <strong>1× direct HTTP streaming PKG installer</strong>, native BitTorrent client, archive extractor, and file manager for jailbroken PlayStation 5 consoles — built for <strong>PS5 firmware 13.00–14.42 (13.x &amp; 14.x)</strong>.
</p>

<p align="center">
  <a href="https://github.com/GABRIELFERR9/ProsperoDrop/releases/latest"><strong>Download Latest Release (<code>QuestDrop-v2.2.6.elf</code>)</strong></a> ·
  <a href="https://t.me/ProsperoDrop"><strong>Telegram Community</strong></a> ·
  <a href="#whats-new-in-v226">What's New in v2.2.6</a> ·
  <a href="#telegram-community--automated-support-pd-xxxx">Telegram &amp; Support Bot</a> ·
  <a href="#changes-from-upstream-v211-to-questdrop-v226">Full Changelog vs v2.1.1</a> ·
  <a href="#step-by-step-installation--setup">Installation Guide</a> ·
  <a href="#support">Support</a>
</p>

> **GPL-3.0 Fork Notice:** QuestDrop is a modified fork of [ProsperoDrop PS5](https://github.com/G8Faelz/ProsperoDrop) (`v2.2.6`) by **G8Faelz**, itself a modified fork of [PS5 Download Manager](https://github.com/jpemendonca/PS5-Download-Manager) (`v2.1.1`) by **jpemendonca**. All are under the **GNU General Public License v3.0 or later** ([`LICENSE`](LICENSE)). QuestDrop adds verified certificates for the debrid accounts, a PIN for phones and PCs, the Pixel Quest theme and fixes to resumed downloads (2026). It is not made or supported by the authors of those projects. **The console tests and live-tested firmwares listed below were made with ProsperoDrop PS5; QuestDrop itself has not been validated on a PS5 yet.**

---

## Platforms & Roadmap

| Platform | Edition | Status | Release Asset |
|---|---|---|---|
| **PlayStation 5** | **QuestDrop** | Available now (`13.00–14.42`, live-tested on `14.42`, `14.23`, `14.10` & PS5 Pro `14.00`) | `QuestDrop-v2.2.6.elf` |
| **PlayStation 4** | **QuestDrop PS4** | Planned / coming soon | Future release |

---

## Supported Firmwares (`13.00–14.42`)

Compiled with updated [`ps5-payload-sdk`](https://github.com/ps5-payload-dev/sdk) kernel offsets covering **all released `13.x` and `14.x` firmwares**:

- **`13.x` series:** **`13.00`, `13.20`, `13.40`, `13.42`, `13.60`**
- **`14.x` series:** **`14.00`, `14.10`, `14.20`, `14.22`, `14.23`, `14.40`, `14.42`** (plus earlier firmwares supported by the SDK).
- **Live hardware verified:** **`14.42`** (full end-to-end validation), **`14.23`** (`PykcKeksas`), **`14.10`** (`danABQ`), and **PS5 Pro `14.00`** (`jonathan-gomes`). Versions `13.00–13.60` and `14.20–14.40` share the compiled `ps5-payload-sdk` kernel offsets — feedback from users on those firmwares is welcome on GitHub Issues!

---

## Telegram Community & Automated Support (`PD-XXXX`)

These are the channels of the original project. Join the official **ProsperoDrop PS5** Telegram community at **[t.me/ProsperoDrop](https://t.me/ProsperoDrop)** for release announcements, setup help, firmware reports, and instant automated ticket tracking in **English, Portuguese, and Spanish**.

### Community Topics
- **`📢 Novidades / Releases`** — Official releases, changelogs, and direct `.elf` download links.
- **`🇺🇸 English`** · **`🇧🇷 Português`** · **`🇪🇸 Español`** — Language-specific support and chat topics, all monitored by **`@ProsperoDropBot`**.

### How to Report an Issue & Track Your Ticket (`PD-XXXX`)
Nothing is ever sent automatically — diagnostics are **100% voluntary** and **passwords, tokens, and API keys are stripped automatically** before sending:

1. **Open the report dialog:** click **Diagnostics / Report** in the QuestDrop footer (from your phone, PC, or PS5 TV browser).
2. **Describe what happened (optional):** add a short note about the link, game, or error you hit and confirm **Send to Support**.
3. **Save your ticket ID (`PD-XXXX`):** QuestDrop immediately displays your unique tracking code (for example, **`PD-4821`**).
4. **Track your report in Telegram:** open **[t.me/ProsperoDrop](https://t.me/ProsperoDrop)**, enter your language topic (`🇺🇸 English`, `🇧🇷 Português`, or `🇪🇸 Español`), and simply type your code — e.g. **`PD-4821`** (or **`/status PD-4821`**).
5. **Instant automated reply:** **`@ProsperoDropBot`** checks the live Cloudflare ticket database and replies right in your language with:
   - Whether your report is **Open / Under Investigation** or **Fixed** (and which release version includes the fix),
   - Any developer notes or workarounds attached to your ticket, and
   - A direct download link when a fix is live.

> **Bot commands available in any topic:** type `PD-XXXX` or `/status PD-XXXX` to check a ticket · `/ajuda` / `/help` / `/ayuda` to see the quick guide · `/versao` / `/version` to get the latest release download link.

---

## Changes from Upstream (`v2.1.1`) to QuestDrop (`v2.2.6`)

| Area | Upstream `v2.1.1` | QuestDrop `v2.2.6` |
|---|---|---|
| **PS5 Firmware** | Older SDK offsets | Full **`13.00–14.42`** (`13.x` & `14.x`) support (live-tested on `14.42`, `14.23`, `14.10` & PS5 Pro `14.00`) |
| **Easy Setup & Pre-Check** | Manual single-link download | **Guided Easy Setup Wizard** (`Base → Update → DLC(s)`), **automated HTTP Range PKG Pre-Check** (Title ID, region, version, min FW, validity, duplicate DLC guard), **Installed PS5 Games Update/DLC Gallery**, `1×`/`2×` mode picker, persistent queue, **hoster password prompt**, & **Debrid cloud pre-caching** of the next queued item |
| **Debrid Services** | TorBox only | **TorBox + Real-Debrid + AllDebrid** (3-provider hub with PIN/device QR auth, official inline SVG icons, live hoster advisor, pre-selected fastest provider with clear reason, **universal 15s stall recovery**, **live mid-stream & paused provider hot-swap**, and cross-provider exact-byte resume) |
| **Direct Streaming (`1×` Space)** | `2×` space (download to SSD, then install) | **Direct HTTP Streaming (`1×` space)** through a `256 MiB` RAM ring directly into `sceAppInstUtil` with **Head-of-Line (HOL) slow-socket hedging**, slow Keep-Alive socket discard, adaptive workers, **live manual connections (`Auto / 1–32`)**, **live Mbps speed limit**, **real-time dual-line 60s speed graph**, **Pause & Resume**, and automatic partial-install uninstall on cancel |
| **Native BitTorrent** | Not available | **Built-in `libtorrent-rasterbar 2.1.3` + OpenSSL 3.5.10** — download magnets & `.torrent` files directly on PS5 with **no Debrid required**, UPnP/NAT-PMP (`28135`), **live Mbps speed limit**, **real-time 60s speed graph**, auto-stop seeding & hands-free PKG auto-install/auto-delete |
| **Safe Archive Extraction** | Basic libarchive | **Pinned archive format detection (`arc_format`)**, **`< 90%` completeness safety guard** (prevents silent data loss on truncated/multi-part archives), and **auto-delete archives OFF by default** |
| **Cloud Libraries ("My Files")** | Not available | Browse **TorBox, Real-Debrid & AllDebrid Libraries**, search, 1-click install, **inline-confirmed delete** (with persistent AllDebrid hidden filter), and **Real-Debrid duplicate collapsing (`×N`)** |
| **TV Mode & DualSense** | Basic browser view | **Dedicated PS5 TV Mode** with **DualSense bottom shortcut dock** (`×` Select, `○` Back, `△` Settings, `□` Theme, `L1/R1` Tabs), **Gamepad API spatial navigation**, theme-colored focus ring, **Telegram Community QR card**, and enlarged IP access badge |
| **Diagnostics & Telegram Support** | Basic local log | **One-click sanitized report to Telegram Support** returning a trackable **`PD-XXXX`** ticket ID, **`@ProsperoDropBot`** automated status lookup in EN/PT/ES, **GitHub Diagnostics** (`< 65,536` chars), **Stable + opt-in Beta update channel**, and SHA-256 verification |
| **Identity & Themes** | PS5 Download Manager (`:8130`) | **QuestDrop** (`:8145`, `/data/questdrop`, tile `QDRP00001`), glowing hexagon app icon, **8 themes** (`Pixel Quest`, whose robot walks as the bytes arrive, `Prospero`, `Vice VI`, `Astro Sky`, `Yotei Blade`, `GT Apex`, `Neon Web`, `Last Outbreak`), squared modern UI, and default `/data/homebrew` folder |

---

## Step-by-Step Installation & Setup

### 1. Prerequisites
- A jailbroken PlayStation 5 running firmware **`13.00–14.42`** (`13.x` or `14.x`).
- A payload loader (such as **PLDMGR / Payload Manager**, **elfldr**, or **elnino-autoloader**).
- *(Recommended for best speeds & zero hoster limits)* A **[TorBox](https://torbox.app)** and/or **[Real-Debrid](https://real-debrid.com)** account.

### 2. Download & Launch
1. Download **`QuestDrop-v2.2.6.elf`** from the [latest release](https://github.com/GABRIELFERR9/ProsperoDrop/releases/latest).
2. Send it to your PS5 using your payload loader (or copy it to your USB/PLDMGR folder) and launch it.
   - In **PLDMGR**, it displays cleanly as **`QuestDrop`** with badge **`v2.2.6`**.
3. Wait for the PS5 notification confirming: `QuestDrop 2.2.6 running — http://<PS5_IP>:8145`.

### 3. Open the Dashboard
- **On the PS5 TV:** open the **QuestDrop** tile in the **Media** tab (`QDRP00001`).
- **On your phone or PC (easiest for pasting links):** scan the QR code shown on the TV, or open **`http://<PS5_IP>:8145`** in your browser and type the PIN shown on the TV (only once per device).
- The page automatically scrolls to **Downloads** when active work is present or after adding a new link. Click the **QuestDrop** logo anytime to jump back up.

### 4. Connect TorBox and/or Real-Debrid (10 seconds)
> **Why Debrid?** Free file hosters enforce speed caps, countdowns, captchas, and cooldowns (e.g., `1Fichier` free tier, `VikingFile` captchas). With **TorBox** and/or **Real-Debrid**, QuestDrop uses fast multi-connection CDN downloads, instant cloud caching, magnet links, `.torrent` uploads, and `1×` direct streaming PKG installs.

- **TorBox:** expand the **TorBox** panel → **Connect with code** → enter the code at **[tor.box/link](https://tor.box/link)** (or paste your API key). Displays plan badge (`Essential` / `Standard` / `Pro`) and remaining days.
- **Real-Debrid:** expand the **Real-Debrid** panel → **Connect with code** → scan the QR or enter the code at **[real-debrid.com/device](https://real-debrid.com/device)** (or paste your private API token). Automatic OAuth2 token refresh is built in; displays `Premium`, username, remaining days, and CDN/port info.
- **Official Brand Icons:** TorBox and Real-Debrid official SVG marks appear cleanly across the header status indicator, cards, summary pills, library buttons, modals, and streaming source badges (100% offline/inline).

### 5. Download, Direct Stream Install, Pause/Resume & Hands-Free Mode
1. Paste your link (direct URL, hoster, or magnet link) — or click **Upload `.torrent`** / drag and drop a **`.torrent`** file into **New download**. Click **Has password?** if needed.
   - The **Live Hoster Status Advisor** checks both TorBox and Real-Debrid hoster status in real time, recommends the working provider, and offers automatic/1-click cross-debrid failover if one fails.
2. Press **Download**:
   - **Smart Debrid Picker (3s auto-countdown):** when both TorBox and Real-Debrid are licensed and eligible, a clean picker lets you choose — or waits **3 seconds** and automatically picks the fastest available service (respecting hoster health and measured streaming speed).
   - **Install Mode Picker (5s auto-countdown):** for `.pkg`/`.fpkg` files, compare **Direct Install (`1× space`, streaming)** vs **Traditional Download (`2× space`, full speed to SSD then install)** with instant **time-to-playable** and SSD capacity calculations — or wait **5 seconds** to auto-select the fastest viable option.
   - **Pause & Resume on Direct Streaming:** click **Pause** anytime (or restart the payload) to free RAM and preserve state in `stream.json`. Click **Resume** later to fetch a fresh TorBox/Real-Debrid link and continue seamlessly.
   - **Classic Archive Pipeline:** `.rar`, `.7z`, `.zip`, and split-part archives automatically use download → extract → auto-install PKG.
   - **Keep in TorBox, download later:** sends a link or magnet to TorBox only. TorBox downloads it on its side, and you get it on the PS5 whenever you want from the **TorBox Library**, which shows the progress.
   - **My Files (TorBox & Real-Debrid Libraries):** browse completed cloud items, search, install/download in one click, check torrent seeds/peers, and **delete directly from your account** with inline confirmation (`Delete from account?`). Real-Debrid duplicates sharing the same original hoster link are automatically collapsed (`×N`) and cleaned together on delete.

### Using Direct Links Without Debrid
You can still use QuestDrop without TorBox or Real-Debrid:
- **Works great natively:** direct HTTP/HTTPS file links, **PixelDrain**, **MediaFire**, **Google Drive**, **Dropbox**, and **GitHub** (including LFS).
- **Captcha pages:** the built-in PS5 browser catcher opens supported pages so you can solve the check and hand the file link to QuestDrop.

---

## Optional Beta Update Channel

Starting with **`v2.2.3`**, you can control both automatic checks and Beta participation right from **Settings** (gear icon in the header):

- **Check for updates automatically** (ON by default): toggle off if you prefer staying on your current version.
- **Download beta / test versions** (**OFF by default**): enable this to opt into future **GitHub pre-release Beta builds** alongside stable releases. Beta updates display an amber **`BETA`** pill in the update banner and verify SHA-256 against GitHub's release digest before launching.

---

## What's new in `v2.2.6`

- **Official Telegram Community & Automated Support Bot (`@ProsperoDropBot`):** one-click sanitized diagnostics now return a trackable **`PD-XXXX`** ticket ID directly inside QuestDrop. Type `PD-XXXX` in any language topic on **[t.me/ProsperoDrop](https://t.me/ProsperoDrop)** (`🇺🇸 English`, `🇧🇷 Português`, `🇪🇸 Español`) to get live ticket status, fix notes, and release links automatically.
- **Safe Multi-Part Archive Extraction (PR #2 Fix + Completeness Guard):** pins the detected libarchive format via `arc_format(a)` instead of enabling all readers, adds a **`< 90%` extraction completeness safety guard** before deleting source archives, and sets **auto-delete archives after extraction to OFF by default** so archives are never lost on interrupted or multi-part runs.
- **Universal 15s Debrid Stall Recovery:** Real-Debrid and AllDebrid streams now detect stalled sockets after `15 s`, reset stale Keep-Alive sessions (`sess_gen`), re-resolve fresh upstream CDN links (`resolve_upstream()`), proactively refresh links every 20 minutes, and use a safer `8 → 16` auto worker cap.
- **Live Mbps Speed Limit Across All Engines:** adjust speed limits in real time on **Direct Streaming (`1×`)**, **Disk Downloads (`2×`)**, **Easy Setup**, and **Native BitTorrent**, with a fixed amber **Speed Limit Active** alert banner and 1-click remove button so a forgotten cap never looks like a slow server.
- **Real-Time 60-Second Dual-Line Speed Graph:** smooth HiDPI Canvas chart showing live **Download** (theme color), **Write** (emerald green), and **Peak Mbps** across Direct Streaming, Disk Downloads, and Native BitTorrent.
- **7 Exclusive Custom PS5 Themes & Visual Overhaul:** brand-new glowing hexagon app icon (`assets/launcher/icon0.png` & header `.logo`), 7 exclusive themes (**Prospero**, **Vice VI**, **Astro Sky**, **Yotei Blade**, **GT Apex**, **Neon Web**, **Last Outbreak**) with per-theme progress bar effects (preserved even when paused), unified modern squared corners (`7–10px`), theme-colored Technical Details & modal highlights, and standardized bordered error boxes.
- **PS5 TV Mode Upgrade & DualSense Navigation:** fixed bottom DualSense shortcut dock (`×`, `○`, `△`, `□`, `L1/R1`) with full Gamepad API spatial navigation, compact top-right **Telegram Community QR card**, enlarged standalone IP access badge, opaque Support popup with dual LivePix + Ko-fi QR codes (`25s` countdown), and no more forced tab jump to *Install PKG* during automatic installs.
- **Hoster Password Prompt & Mobile Polish:** optional password prompt when pasting hoster links that commonly require passwords, 3-Debrid promo card (`TorBox · Real-Debrid · AllDebrid`), and smooth mobile nav swipe-peek hint.

## What's new in `v2.2.5`

- **Easy Setup Guided Installer (`Base → Update → DLC(s)`):** paste your link once and follow a beginner-friendly step-by-step choice modal (*Download this link only* / *Full Package: Base → Update → DLC* / *Update or add DLC to an installed game*), with per-item passwords, Skip on any step, persistent queue across restarts, automatic Debrid failover, and synchronized 1-click Cancel across Easy Setup, Streaming, and Disk Downloads.
- **Automated Remote PKG Pre-Check & Installed Games Gallery:** clicking **Download** automatically probes the remote PKG header (`HTTP Range`, zero full download) for validity, Title ID, region, version, minimum firmware vs. console firmware, and already-installed DLCs — auto-proceeding when clean or showing clear warnings. Pick any game installed on your PS5 to verify Update/DLC compatibility before downloading.
- **Full AllDebrid Integration (3-Provider Debrid Hub):** complete **AllDebrid** support alongside **TorBox** and **Real-Debrid** — PIN linking (`alldebrid.com/pin`), API key, official brand SVG icon, 106+ live hosters, **My Files** library with persistent delete, `.torrent` upload, magnet & `1×` direct streaming, and 3-provider recommendations.
- **Direct Streaming Speed Overhaul (Head-of-Line Hedging + Live Controls):** parallel `1.8 s` Head-of-Line slow-socket hedging + slow Keep-Alive socket discard, `4 MiB` immediate-window chunks, unlocked adaptive workers (`TorBox 8–16`, `RD/AD 8–24`), live **Connections (`Auto / 1–32`)** selector on Direct Streaming (`Auto / 1–64` on Disk), and **1-click Live Provider Hot-Swap** mid-stream without interrupting the PS5 installer.
- **Easy Setup `1×` vs `2×` Mode Picker, Smart Pre-Selection & Cloud Pre-Caching:** choose between `1× Direct Streaming` and `2× Traditional Disk` right inside **Confirm Easy Setup** with live SSD peak recalculation, see the exact recommended provider with the reason why it was chosen, and automatically pre-cache the next queued Update/DLC in Debrid cloud (`☁️ Cloud cache ready`) while the Base game installs.
- **Cross-Provider Exact-Byte Resume & Smart Cleanup:** resume paused/failed disk downloads from the exact byte offset on another Debrid provider (or mirror), auto-uninstall cancelled partial streaming installs (`sceAppInstUtilAppUnInstall`), auto-remove empty extraction subfolders, default download folder `/data/homebrew`, and configurable history retention pruning.
- **UI Polish & GitHub Diagnostics Fix:** responsive desktop/mobile/TV header with horizontally scrollable mobile nav and swipe hint, centered Debrid QR/PIN cards, single-row hero stat pills, full-card `.torrent` drag-and-drop, and **GitHub Diagnostics** auto-trimmed to today's log under GitHub's `65,536`-character limit.

## What's new in `v2.2.4`

- **Native BitTorrent Engine (No Debrid Required):** built-in `libtorrent-rasterbar 2.1.3` + `OpenSSL 3.5.10` runs magnets and `.torrent` files directly on the PS5 (`380–446 Mbps` live-tested), with UPnP/NAT-PMP port forwarding (`28135`), selective file picking, PKG stage badges, auto-stop seeding, and hands-free PKG auto-install + auto-delete.
- **TorBox CDN Cache-Warming Detection & Auto-Failover:** detects `X-Range-Cache` / `X-Head-Cache: warming` and truncated Nexus CDN responses, enforces expected Debrid file size on disk & stream downloads, waits for CDN propagation (`1.2 s`), and automatically switches regions.
- **Configurable Hands-Free Countdowns:** every automatic countdown (`cd_debrid`, `cd_mode`, `cd_torrent`, `cd_action`) can now be customized or disabled directly in **Settings**.
- **Force Resume on Rotated CDNs:** allows resuming interrupted downloads when a mirror rotates `ETag`/`Last-Modified`, while keeping exact byte-size protection enabled.
- **Faster Beta Update Polling:** polls the Beta update channel every 5 minutes when enabled.

## What's new in `v2.2.3`

- **Full Real-Debrid Integration:** OAuth2 device-code linking (`real-debrid.com/device`) with automatic token refresh + private API token support, instant hoster unrestrict, magnet & `.torrent` upload, `1×` direct PKG streaming, dual-debrid picker, and unified account status badges (`Premium`, username, remaining days, CDN/port info).
- **Live Hoster Advisor & Cross-Debrid Failover:** real-time hoster status checks across both TorBox and Real-Debrid, smart recommendations while typing/pasting, and automatic/1-click switching between providers when a hoster is down or unsupported.
- **Pause & Resume on Direct Streaming (TorBox & Real-Debrid):** new `ST_PAUSED` state persisted in `stream.json` (survives restarts), releases RAM ring while paused, responds `HTTP 503` on loopback to keep partial PS5 progress, and requests a fresh upstream link on resume.
- **Hands-Free Picker Countdowns & Time Comparison:** **3-second** auto-countdown on the Debrid picker (chooses fastest healthy provider) and **5-second** auto-countdown on the Install Mode picker with instant `1×` vs `2×` time-to-playable and SSD space comparison.
- **Cloud Libraries Delete & Real-Debrid Deduplication:** inline-confirmed **Delete** button in both **TorBox Library** and **Real-Debrid Library** (keeps modal open for bulk cleanup); Real-Debrid `/downloads` deduplicated by original link (`×N` badge) and removes all matching duplicate copies on delete.
- **Torrent Seeds, Peers & Cloud Cache Badges:** shows `Finding seeds…` while fetching metadata, `seeds` / `peers` during active swarm downloads, and **`Cloud Cache`** / **`seeds`** right beside the server host badge on the streaming card and in the library views.
- **Dual Real-Time Speeds & Telemetry:** live **Download** + **Write** speeds on both direct streaming and disk downloads, 4 single-line hero stat cards (`Download`, `Write`, `Progress`, `ETA`), file-type stage steppers, Real-Debrid adaptive `8–24` worker scaling with front-of-window interleaving & automatic step-back, and TorBox `v2.2.2` steady worker loop with `4 → 6` ramp-up.
- **Official TorBox & Real-Debrid Brand SVGs:** crisp inline SVG brand marks (100% offline/self-contained) across the header, cards, summary pills, library buttons, modals, and streaming badges.
- **Optional Beta Update Channel & Rest-Mode Warning:** opt-in **`Download beta / test versions`** toggle (OFF by default), toggleable **`Check for updates automatically`**, upgraded glowing update banner with `BETA` badge, restored amber rest-mode warning during active jobs, and auto-scroll to **Downloads** when opening the page.
- **UI & Stream Fixes:** added **Delete** button on cancelled/failed/finished stream cards, removed stray `OK` button in card-picker modals, and improved Real-Debrid route tracking (`cloud` vs `cf` vs `hoster`).

---

## Tested Environment & Jailbreak Stack (PS5 14.42)

Tested and validated live on **PS5 Firmware `14.42`** using **TorBox** and **Real-Debrid** with the following open-source jailbreak stack:

| Component | Repository / Service | Role |
|---|---|---|
| **elnino** | [BreadJS/elnino](https://github.com/BreadJS/elnino) | PS5 `14.x` jailbreak |
| **elnino-autoloader** | [amrly02/elnino-autoloader](https://github.com/amrly02/elnino-autoloader/releases) | Autoloader for `14.x` payloads |
| **elnino-autoloader (fork)** | [eymenhuda/elnino-autoloader](https://github.com/eymenhuda/elnino-autoloader/releases) | Updated autoloader releases |
| **kstuff-ng-fastrace** | [eymenhuda/kstuff-ng-fastrace](https://github.com/eymenhuda/kstuff-ng-fastrace) | Kernel patches / FPKG support |
| **nexHEN** | [ItsJokerZz/nexHEN](https://github.com/ItsJokerZz/nexHEN/releases) | Homebrew enabler (`14.x`) |
| **TorBox** | [torbox.app](https://torbox.app) | Debrid / web-download & magnet acceleration (`tor.box/link` device code, CDN failover) |
| **Real-Debrid** | [real-debrid.com](https://real-debrid.com) | Debrid / OAuth2 device linking, instant hoster unrestrict, magnet & `.torrent` cloud caching |

### Live PS5 Validation Highlights

- **Easy Setup, 3-Provider Hub & HOL Streaming `v2.2.5` Validation (PS5 `14.42`):** verified end-to-end on PS5 `14.42` across **TorBox**, **Real-Debrid**, and **AllDebrid**: *ASTRO BOT* (`34.9 GB` Base PKG + `2.57 MB` DLC `.rar`) and *Resident Evil Requiem* (`71.5 GB` Base + DLCs), automated remote PKG Pre-Check, Installed Games Gallery compatibility check, duplicate DLC skip, AllDebrid PIN auth + library delete, HOL-hedged Direct Streaming (**47.2 MB/s / ~380 Mbps** sustained on TorBox, **13× faster** than before HOL hedging), `☁️ Cloud cache ready` pre-caching of DLC while Base streams, live connections & provider hot-swap, automatic partial-install uninstall on cancel (`0x00000000`), and Beta auto-updater (`v2.2.4` → `v2.2.5-beta.20`).
- **Native BitTorrent & Beta Channel `v2.2.4` Validation (PS5 `14.42` & `14.23`):** verified native BitTorrent end-to-end on PS5 `14.42` (*Kirby and the Forgotten Land* downloaded at `380–446 Mbps`, stopped seeding, auto-installed `0x00000000`, auto-deleted PKG, UPnP port `28135` open, engine closed cleanly in `93 ms`), Beta auto-updater (`v2.2.3` → `beta.1` → `beta.2` → `beta.3`), TorBox 1× Direct Streaming (`94.7 MB/s` / `757 Mbps` peak), and community confirmation on PS5 `14.23` (`PykcKeksas` — `v2.2.4-beta.1` auto-update + live TorBox `Nexus/1.0` truncated cache detection & automatic CDN failover across `hare`/`ceur`/`weur`/`nord`/`neur`).
- **Real-Debrid + TorBox `v2.2.3` Validation (PS5 `14.42`):** verified Real-Debrid OAuth2 linking, dual-debrid picker with 3s countdown, install-mode picker with 5s countdown & 1×/2× comparison, `.torrent` upload & direct streaming (`Kirby and the Forgotten Land.pkg` — `7.01 GB` cached on `rd_cloud` via `sao1-4.download.real-debrid.com`), official inline SVG icons, Pause & Resume on direct streaming, Library delete with inline confirmation, RD duplicate collapsing, torrent seeds/Cloud Cache badges alongside server host, and Beta update channel toggle.
- **Direct HTTP Streaming PKG Install — `60.13 GiB` (`v2.2.2` Build 98, PS5 `14.42`, BunnyCDN):** *Assassin's Creed Black Flag Resynced* (`64,568,544,593` bytes) streamed & installed directly in **`21m 12s`** at **`50.2 MB/s` (`~402 Mbps`)** sustained (peak **`81.8 MB/s` / `~654 Mbps`**), `0` retries, `0` HTTP 429s, `6,435` Keep-Alive reuses, `0 bytes` temp `.pkg` saved to `/data`, and 3/3 seamless proactive 7-minute TorBox link refreshes.
- **`.torrent` File Upload + Direct Streaming Install — `7.01 GB` (`v2.2.2` Build 104, PS5 `14.42`):** *Kirby and the Forgotten Land.pkg* (`7,010,153,258` bytes) uploaded as a `.torrent` file, resolved through TorBox, and stream-installed in **`1m 49s` (`~515 Mbps` average)**.
- **Community Confirmation — PS5 Pro FW `14.00` (ElNino):** confirmed running really well by **`jonathan-gomes`** on GitHub Issues.
- **Full hands-free flow & self-update:** verified `3.3 s` auto-install, `6 s` playable confirmation, automatic post-install PKG deletion, and live GitHub self-update (`v2.1.4` → `v2.1.5` via SHA-256 verification and `elfldr` hand-over).
- **Multi-connection TorBox disk downloads:** `1.9 GB` at **`82.45 MB/s`**, `4.8 GB` at **`85.30 MB/s`**, and `34.9 GB` at **`89.97 MB/s`** average with `0` refused connections.

---

## Features

- **Downloads & Direct Streaming:** `1×` space direct HTTP streaming PKG install (`256 MiB` RAM ring, Keep-Alive batches, **Pause & Resume across restarts**, auto link refresh & CDN failover), `.torrent` file upload & drag-and-drop, up to 64 parallel connections (TorBox adaptive `8–16`, RD adaptive `8–24`), queue, retry, speed limit, favourite folders, saved links, dual live speeds (Download + Write in Mbps), smoothed ETA, and download history with install duration.
- **TorBox & Real-Debrid:** official brand SVG icons, OAuth2/device-code linking, live hoster advisor, cross-debrid failover, **My Files** libraries with search, inline-confirmed cloud delete, RD duplicate collapsing (`×N`), and torrent seeds/peers/Cloud Cache badges.
- **Archives:** extracts `zip`, `rar` (RAR5 and non-solid RAR4), `7z`, `tar`, `tar.gz`, and `tar.xz`, including passwords and split parts, with optional auto-extract & auto-delete.
- **PKGs:** scans `/data` and external drives, shows game icons and installation order (base game → update → DLC), checks console free space, installs via `sceAppInstUtilInstallByPackage`, and optionally auto-deletes the `.pkg` after confirmation.
- **File Manager:** browse, create folders, rename, copy, move, and delete inside `/data`, `/mnt/usb0`–`/mnt/usb7`, `/mnt/ext0`, and `/mnt/ext1`. Manual deletes always ask first.
- **7 Languages:** English, Portuguese, Spanish, French, German, Russian, and Japanese (follows console language with a manual selector).
- **Themes:** **Pixel Quest** (default, a platform level whose robot walks as the download advances), **Prospero**, **Vice VI**, **Astro Sky**, **Yotei Blade**, **GT Apex**, **Neon Web**, and **Last Outbreak**.

---

## Good to know

- **Phones and PCs are paired with a PIN:** the TV shows a 6-digit PIN, also in the notification at start. Scanning the TV's QR code pairs the phone by itself; otherwise type the PIN once. **Settings → Forget all phones and PCs** undoes it. The page is plain `http://`, so still use it only on a network you trust. (Port `8146` is used strictly on `127.0.0.1` loopback for direct streaming PKG installation.)
- **Can't open the page on your phone or PC?** Make sure the address starts with **`http://`** (not `https://`), verify the port is **`:8145`**, keep both devices on the same network/subnet (disable **Guest Wi-Fi / AP isolation**), turn off any **VPN**, and allow **Local Network** permission on iOS browsers.
- **Account keys:** requests to TorBox, Real-Debrid and AllDebrid always check the site's certificate and stop if it is not valid. If they fail with a certificate message, check the PS5's date and time.
- **Self-update:** checks `https://api.github.com/repos/GABRIELFERR9/ProsperoDrop/releases/latest` (or `/releases?per_page=10` when **Download beta / test versions** is enabled) at startup and every 6 hours, matches `QuestDrop*.elf`, verifies SHA-256 against the GitHub release digest, saves to `/data/questdrop/update/QuestDrop.elf`, and hands over via `elfldr` (port `9021`).
- **Diagnostics & Support Reports:** clicking **Diagnostics** in the footer lets you either copy scrubbed diagnostics locally or voluntarily send a sanitized report to **[t.me/ProsperoDrop](https://t.me/ProsperoDrop)** support and receive a trackable **`PD-XXXX`** ticket ID. Nothing is ever sent automatically — passwords, query strings, tokens, and API keys are stripped before sending.
- **Log file:** stored at `/data/questdrop/questdrop.txt` and viewable under the Help tab.

---

## Support

QuestDrop is built on ProsperoDrop PS5. To support its author, **G8Faelz**:

- **Pix (Brazil):** [livepix.gg/g8faelz](https://livepix.gg/g8faelz)
- **International (Card / PayPal):** [ko-fi.com/g8faelz](https://ko-fi.com/g8faelz)

Please also consider supporting the original creator of *PS5 Download Manager*, **jpemendonca**.

---

## Building

Fetch the extraction libraries once with `bash tools/get-deps.sh`. In Linux/WSL with [ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk) in `/opt/ps5-payload-sdk`:

```bash
make test
export PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk && make
```

To preview the web dashboard on a PC without a PS5:

```bash
python tools/mock_server.py
```

Then open `http://localhost:8145` (or `http://127.0.0.1:8145` for the TV layout).

---

## Credits

- [**PS5 Download Manager**](https://github.com/jpemendonca/PS5-Download-Manager) by **jpemendonca** — the original project this fork is built upon.
- **PS5 `14.x` Jailbreak Community** — **BreadJS** ([elnino](https://github.com/BreadJS/elnino)), **amrly02** ([elnino-autoloader](https://github.com/amrly02/elnino-autoloader/releases)), **eymenhuda** ([elnino-autoloader](https://github.com/eymenhuda/elnino-autoloader/releases) & [kstuff-ng-fastrace](https://github.com/eymenhuda/kstuff-ng-fastrace)), and **ItsJokerZz** ([nexHEN](https://github.com/ItsJokerZz/nexHEN/releases)).
- [**ProsperoMgr**](https://github.com/notmaj0r/ProsperoMgr) by **notmaj0r** — reference for file management, GitHub updates, and package review UX.
- [**OmniPad CE**](https://github.com/jpemendonca/OmniPad-CE) and **BlueBird** — original payload shell, logging, notifications, and tile setup.
- [**ps5-payload-sdk**](https://github.com/ps5-payload-dev/sdk) — PS5 firmware `13.00`–`14.42` toolchain support.
- [libarchive](https://github.com/libarchive/libarchive), [mbedTLS](https://github.com/Mbed-TLS/mbedtls), [zlib](https://github.com/madler/zlib), [XZ Utils](https://github.com/tukaani-project/xz), [zstd](https://github.com/facebook/zstd), and Mozilla root certificates.

---

## License

Licensed under the **GNU General Public License v3.0 or later** ([`LICENSE`](LICENSE)). Third-party notices are listed in [`docs/THIRD_PARTY.md`](docs/THIRD_PARTY.md).
