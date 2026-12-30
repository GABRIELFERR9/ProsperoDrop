# QuestDrop — Third-party components

QuestDrop is **GPL-3.0-or-later**. The parts below come from elsewhere.

## ProsperoDrop PS5 (GPL-3.0-or-later)

QuestDrop is a modified fork of [ProsperoDrop PS5](https://github.com/G8Faelz/ProsperoDrop) (`v2.2.6`) by **G8Faelz**, licensed under GPL-3.0-or-later. Modifications in QuestDrop (2026): verified certificates for the debrid accounts, a PIN for phones and PCs, the Pixel Quest theme, fixes to resumed downloads, and its own identity (`QDRP00001`, port `8145`, `/data/questdrop`).

## PS5 Download Manager (GPL-3.0-or-later)

ProsperoDrop PS5 is a modified fork of [PS5 Download Manager](https://github.com/jpemendonca/PS5-Download-Manager) (`v2.1.1`) by **jpemendonca**, licensed under GPL-3.0-or-later. All core download, extraction, file manager, PKG installer, and dashboard architecture originates from that project. Modifications in ProsperoDrop PS5 (by G8Faelz, 2026) include PS5 firmware 14.00–14.42 SDK support, TorBox enhancements, automated PKG install/delete workflows, TV auto-focus, the Prospero default theme, custom icon/tile identity (`PDRP00001`), port `8135`, GitHub self-update pointing to `G8Faelz/ProsperoDrop`, and local-only diagnostics copy for GitHub Issues.

## BlueBird (GPL-3.0-or-later)

From BlueBird, the upstream author's sibling project, which took them from OmniPad CE:

- `src/log.c`, `src/log.h`: unchanged but for the kernel log tag.
- `src/util.c`, `src/launcher.c`, `src/ui_text.c`, `src/web.c`, `src/main.c`: adapted (names, paths, texts, routes).
- `tools/embed_web.py`, `tools/check_i18n.py`, `tools/mk/ps5.mk`, `Makefile`: adapted.

## Mozilla root certificates (MPL-2.0)

`assets/certs/mozilla-roots.pem` holds the root certificates Mozilla trusts for websites, as shipped by Ubuntu's `ca-certificates` package (version 20260601~26.04.1, 121 roots). The payload embeds them because the PS5 gives a payload no certificate store of its own. Refresh the file with each release from a current `ca-certificates`:

```bash
cat /usr/share/ca-certificates/mozilla/*.crt > assets/certs/mozilla-roots.pem
```

The certificate data is under the [Mozilla Public License 2.0](https://www.mozilla.org/MPL/2.0/).

## Jersey 10 (OFL-1.1)

`web/art/jersey10.ttf` is the lettering of the Pixel Quest theme: [Jersey 10](https://fonts.google.com/specimen/Jersey+10) 1.001, unmodified, as served by Google Fonts. Copyright 2023 The Soft Type Project Authors (https://github.com/scfried/soft-type-jersey), under the SIL Open Font License 1.1: see [JERSEY10-OFL.txt](JERSEY10-OFL.txt).

## Extraction libraries

Fetched by `tools/get-deps.sh` with fixed versions and checksums, and linked into the ELF:

| Library | Version | Licence |
|---|---|---|
| [libarchive](https://github.com/libarchive/libarchive) | 3.8.11, with the two changes in `tools/patch_libarchive.py` | BSD 2-clause |
| [mbedTLS](https://github.com/Mbed-TLS/mbedtls) | 3.6.8 | Apache-2.0 or GPL-2.0-or-later |
| [zlib](https://github.com/madler/zlib) | 1.3.2 | zlib |
| [liblzma (XZ Utils)](https://github.com/tukaani-project/xz) | 5.8.4 | 0BSD |
| [zstd](https://github.com/facebook/zstd) | 1.5.7 | BSD 3-clause |

## Torrent engine

Fetched by `tools/get-deps.sh` with fixed versions and checksums, and linked into the ELF:

| Library | Version | Licence |
|---|---|---|
| [libtorrent-rasterbar](https://github.com/arvidn/libtorrent) | 2.1.3, with the two changes in `tools/patch_libtorrent.py` | BSD 3-clause |
| [Boost](https://github.com/boostorg/boost), headers only | 1.93.0 | BSL-1.0 |
| [OpenSSL](https://github.com/openssl/openssl) | 3.5.10 | Apache-2.0 |
