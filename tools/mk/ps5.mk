# ProsperoDrop PS5: PS5 payload build (ps5-payload-sdk)

include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk

DEPS_CC := $(CC)
DEPS_CXX := $(CXX)
DEPS_AR := $(AR)
DEPS_FLAGS := $(CFLAGS)
DEPS_BUILD := build/ps5/deps
all:
include tools/mk/deps.mk
include tools/mk/torrent.mk

VERSION   := $(shell sed -E -n 's/.*define PSDM_VERSION[[:space:]]+"([^"]+)".*/\1/p' src/version.h | tr -d '\r')
BUILD_NUM := $(shell sed -E -n 's/.*define PSDM_BUILD[[:space:]]+([0-9]+).*/\1/p' src/version.h | tr -d '\r')
ELF       := dist/ProsperoDrop-$(VERSION)-b$(BUILD_NUM).elf
BUILD     := build/ps5
GEN       := $(BUILD)/gen

CFLAGS    := -std=c11 -Wall -Wextra -Wframe-larger-than=8192 -O2 -Isrc -I$(GEN)
CFLAGS    += -DPSDM_VERSION='"$(VERSION)"' -DPSDM_BUILD=$(BUILD_NUM)
CFLAGS    += $(DEPS_INC) -DHAVE_CONFIG_H -D__LIBARCHIVE_BUILD
LDLIBS    += -lSceHttp -lSceSsl -lSceNet -lSceSystemService -lSceAppInstUtil

SRCS := src/util.c src/log.c src/json.c src/ui_text.c src/platform_ps5.c src/http.c src/tls.c src/pair.c src/fs.c src/history.c src/saved.c src/update.c src/exhistory.c src/settings.c src/resolve.c src/torbox.c src/realdebrid.c src/alldebrid.c src/tor_rules.c src/dl.c src/arc.c src/arc_rar.c src/arc_7z.c src/arc_zip.c src/extract.c src/pkg.c src/stream.c src/precheck.c src/easysetup.c src/catch.c src/web.c src/launcher.c src/main.c

OBJS := $(patsubst src/%.c,$(BUILD)/%.o,$(SRCS)) $(BUILD)/torrent.o
HEADERS := $(wildcard src/*.h)

all: $(ELF)

$(ELF): $(OBJS) $(DEPS_O) $(TORRENT_A)
	@mkdir -p dist
	$(CXX) $(LDFLAGS) $(TORRENT_LD) -o $@ $(OBJS) $(DEPS_O) -Wl,--start-group $(TORRENT_A) -Wl,--end-group $(LDLIBS)
	@cp $@ dist/ProsperoDrop-PS5-v$(VERSION).elf
	@echo "[+] Built $@ (and dist/ProsperoDrop-PS5-v$(VERSION).elf)"

$(BUILD)/%.o: src/%.c $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/torrent.o: src/torrent.cpp $(HEADERS) $(GEN)/certs_pem.h | $(TORRENT_A)
	@mkdir -p $(dir $@)
	$(CXX) $(TORRENT_CXX) -Wall -Wextra -Werror -Wframe-larger-than=8192 -O2 -Isrc -I$(GEN) -c -o $@ $<

# Embedded at build time: the page, the tile's icon and the root certificates
$(GEN)/web_index.h: web/index.html tools/embed_web.py
	@mkdir -p $(GEN)
	python3 tools/embed_web.py $< $@ HTML_INDEX
$(GEN)/web_start.h: web/start.html tools/embed_web.py
	@mkdir -p $(GEN)
	python3 tools/embed_web.py $< $@ HTML_START
# The themes' art, one picture each: web/art/sky.jpg gives art_sky_jpg.h with ART_sky and ART_SKY_LEN
ART_H := $(patsubst web/art/%,$(GEN)/art_%.h,$(subst .,_,$(wildcard web/art/*)))
$(GEN)/art_%_jpg.h: web/art/%.jpg tools/embed_web.py
	@mkdir -p $(GEN)
	python3 tools/embed_web.py $< $@ ART_$*
$(GEN)/art_%_png.h: web/art/%.png tools/embed_web.py
	@mkdir -p $(GEN)
	python3 tools/embed_web.py $< $@ ART_$*
$(GEN)/art_%_ttf.h: web/art/%.ttf tools/embed_web.py
	@mkdir -p $(@D)
	python3 tools/embed_web.py $< $@ ART_$*
$(BUILD)/web.o: $(GEN)/web_index.h $(GEN)/web_start.h $(ART_H)

$(GEN)/launcher_icon.h: assets/launcher/icon0.png tools/embed_web.py
	@mkdir -p $(GEN)
	python3 tools/embed_web.py $< $@ LAUNCHER_ICON
$(BUILD)/launcher.o: $(GEN)/launcher_icon.h

$(GEN)/certs_pem.h: assets/certs/mozilla-roots.pem tools/embed_web.py
	@mkdir -p $(GEN)
	python3 tools/embed_web.py $< $@ CERTS_PEM
$(BUILD)/http.o $(BUILD)/tls.o: $(GEN)/certs_pem.h
# The OpenSSL of the torrent engine; its headers are made by its own build
$(BUILD)/tls.o $(BUILD)/pair.o: CFLAGS += -isystem $(OSSL_B)/include -isystem $(OSSL)/include
$(BUILD)/tls.o $(BUILD)/pair.o: | $(OSSL_A)

# The label and number are compiled in: a stamp rebuilds every file that includes version.h when they change.
# update.o was left out once, and a 1.1.99 test build compared GitHub's 1.2.0 with 1.2.0 (PS5, 10 Dec).
$(GEN)/version.stamp: FORCE
	@mkdir -p $(GEN)
	@echo '$(VERSION) $(BUILD_NUM)' | cmp -s - $@ || echo '$(VERSION) $(BUILD_NUM)' > $@
FORCE:
$(BUILD)/main.o $(BUILD)/web.o $(BUILD)/update.o: $(GEN)/version.stamp

clean:
	rm -rf $(BUILD)

.PHONY: clean FORCE
