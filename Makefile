# QuestDrop
#   make test   host tests (clang)
#   make        the PS5 payload (needs PS5_PAYLOAD_SDK)

BUILD := build/host
GEN := $(BUILD)/gen
CC_HOST := clang
HFLAGS := -std=c11 -Wall -Wextra -Werror -Wframe-larger-than=8192 -O1 -g -Isrc -I$(GEN) -D_DEFAULT_SOURCE

CORE := src/util.c src/log.c src/json.c src/ui_text.c src/http.c src/fs.c src/history.c src/exhistory.c src/settings.c src/resolve.c src/torbox.c src/realdebrid.c src/alldebrid.c src/tor_rules.c src/dl.c

.PHONY: all ps5 test test-tls clean

all: ps5

DEPS_CC := $(CC_HOST)
DEPS_BUILD := $(BUILD)/deps
include tools/mk/deps.mk
ARC := src/arc.c src/arc_rar.c src/arc_7z.c src/arc_zip.c src/extract.c
HDEPS := $(DEPS_INC) -DHAVE_CONFIG_H -D__LIBARCHIVE_BUILD

ps5:
ifndef PS5_PAYLOAD_SDK
	$(error PS5_PAYLOAD_SDK is undefined: export PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk)
endif
	$(MAKE) -f tools/mk/ps5.mk

test: $(DEPS_O)
	@mkdir -p $(GEN)
	python3 tools/embed_web.py web/index.html $(GEN)/web_index.h HTML_INDEX
	python3 tools/embed_web.py web/start.html $(GEN)/web_start.h HTML_START
	$(CC_HOST) $(HFLAGS) src/tls.c tests/test_tls.c -o $(BUILD)/test_tls
	./$(BUILD)/test_tls
	$(CC_HOST) $(HFLAGS) $(HDEPS) src/util.c src/log.c src/json.c src/pair.c tests/test_pair.c $(DEPS_O) -lpthread -o $(BUILD)/test_pair
	./$(BUILD)/test_pair
	$(CC_HOST) $(HFLAGS) src/json.c src/http.c src/log.c tests/test_parse.c -lpthread -o $(BUILD)/test_parse
	./$(BUILD)/test_parse
	$(CC_HOST) $(HFLAGS) src/http.c src/log.c src/resolve.c tests/test_resolve.c -lpthread -o $(BUILD)/test_resolve
	./$(BUILD)/test_resolve
	$(CC_HOST) $(HFLAGS) src/util.c src/log.c src/json.c src/fs.c tests/test_fs.c -lpthread -o $(BUILD)/test_fs
	./$(BUILD)/test_fs > $(BUILD)/test_fs.out || (cat $(BUILD)/test_fs.out; false)
	grep checks $(BUILD)/test_fs.out
	$(CC_HOST) $(HFLAGS) $(CORE) tests/stub_stream.c tests/test_dl_local.c -lpthread -o $(BUILD)/test_dl_local
	./$(BUILD)/test_dl_local > $(BUILD)/test_dl_local.out || (grep -E "FAIL|checks" $(BUILD)/test_dl_local.out; false)
	grep checks $(BUILD)/test_dl_local.out
	$(CC_HOST) $(HFLAGS) $(HDEPS) $(CORE) $(ARC) src/platform_ps5.c src/pkg.c src/stream.c src/precheck.c src/cover.c src/easysetup.c src/auto.c src/catch.c src/saved.c src/update.c src/pair.c src/web.c src/launcher.c src/main.c tests/stub_torrent.c $(DEPS_O) -lpthread -o $(BUILD)/ps5dm_host
	$(CC_HOST) $(HFLAGS) $(HDEPS) $(CORE) $(ARC) src/pkg.c tests/stub_stream.c tests/test_extract.c $(DEPS_O) -lpthread -o $(BUILD)/test_extract
ifdef SKIP_ARCHIVES
	@echo 'test_extract: SKIPPED, SKIP_ARCHIVES is set'
else
	./$(BUILD)/test_extract tests/archives > $(BUILD)/test_extract.out || (grep -E "FAIL|checks" $(BUILD)/test_extract.out; false)
	grep checks $(BUILD)/test_extract.out
endif
	$(CC_HOST) $(HFLAGS) src/util.c src/log.c src/json.c src/fs.c src/settings.c tests/test_settings.c -lpthread -o $(BUILD)/test_settings
	./$(BUILD)/test_settings
	$(CC_HOST) $(HFLAGS) $(CORE) src/pkg.c tests/stub_stream.c tests/test_pkg.c -lpthread -o $(BUILD)/test_pkg
	./$(BUILD)/test_pkg
	$(CC_HOST) $(HFLAGS) $(CORE) src/catch.c src/saved.c tests/stub_stream.c tests/test_catch.c -lpthread -o $(BUILD)/test_catch
	./$(BUILD)/test_catch
	$(CC_HOST) $(HFLAGS) $(CORE) tests/stub_stream.c tests/test_torbox.c -lpthread -o $(BUILD)/test_torbox
	./$(BUILD)/test_torbox
	$(CC_HOST) $(HFLAGS) $(CORE) src/cover.c tests/stub_stream.c tests/test_cover.c -lpthread -o $(BUILD)/test_cover
	./$(BUILD)/test_cover
	$(CC_HOST) $(HFLAGS) $(HDEPS) src/util.c src/log.c src/json.c src/ui_text.c src/auto.c tests/test_auto.c $(DEPS_O) -lpthread -o $(BUILD)/test_auto
	./$(BUILD)/test_auto
	$(CC_HOST) $(HFLAGS) src/util.c src/log.c src/json.c src/http.c src/fs.c src/saved.c tests/test_saved.c -lpthread -o $(BUILD)/test_saved
	./$(BUILD)/test_saved
	$(CC_HOST) $(HFLAGS) $(HDEPS) src/util.c src/log.c src/json.c src/ui_text.c src/http.c src/fs.c src/update.c tests/test_update.c $(DEPS_O) -lpthread -o $(BUILD)/test_update
	./$(BUILD)/test_update
	@if command -v node > /dev/null; then node tests/test_curl.js; else echo 'test_curl: skipped, no node here'; fi
	python3 tools/check_i18n.py

# tls.c against real servers on this machine. Needs the system's OpenSSL (libssl-dev).
test-tls:
	@mkdir -p $(BUILD)/tls
	openssl req -x509 -newkey rsa:2048 -nodes -keyout $(BUILD)/tls/ca.key -out $(BUILD)/tls/ca.pem -days 2 -subj "/CN=Test CA" 2> /dev/null
	python3 tools/embed_web.py $(BUILD)/tls/ca.pem $(BUILD)/tls/certs_pem.h CERTS_PEM
	$(CC_HOST) $(HFLAGS) -DTLS_LIVE -I$(BUILD)/tls src/util.c src/log.c src/tls.c tests/test_tls_live.c -lssl -lcrypto -lpthread -o $(BUILD)/tls/test_tls_live
	bash tests/tls_live.sh $(BUILD)/tls

clean:
	rm -rf build
