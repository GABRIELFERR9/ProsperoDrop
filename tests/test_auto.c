/* What auto.c decides, with everything it hands work to standing in here */
#include "auto.h"
#include "dl.h"
#include "easysetup.h"
#include "exhistory.h"
#include "extract.h"
#include "fs.h"
#include "pkg.h"
#include "platform.h"
#include "settings.h"
#include "torbox.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int g_checks, g_failures;
static int g_dl_active, g_dl_busy, g_job, g_extracts, g_extract_ok, g_installs, g_base_installed;
static int g_subfolder;
static char g_order[512], g_extracted[256], g_state[24];

static void check(int ok, const char *what)
{
    g_checks++;
    if (!ok) {
        g_failures++;
        printf("FAIL: %s\n", what);
    }
}

int dl_is_active(void) { return g_dl_active; }
int dl_busy_path(const char *path) { (void)path; return g_dl_busy; }
int tb_is_active(void) { return 0; }
int easysetup_is_active(void) { return 0; }
int fs_job_running(void) { return g_job; }
int pkg_is_active(void) { return 0; }
int settings_pkg_auto_delete(void) { return 1; }
int settings_arc_auto_delete(void) { return 0; }

int extract_start_managed(const char *path, const char *to, const char *password, int subfolder, int delete_after, int managed,
                          char *err, size_t errn)
{
    g_subfolder = subfolder;
    (void)to; (void)password; (void)delete_after; (void)managed; (void)err; (void)errn;
    snprintf(g_extracted, sizeof(g_extracted), "%s", path);
    g_extracts++;
    g_job = 1;
    return 1;
}

int exhist_last_pkgs(const char *archive_path, int *ok_out, char *out_dir, size_t out_n, char pkgs[][1024], int max_pkgs,
                     int *npkgs_out, char *err_out, size_t en)
{
    (void)archive_path; (void)max_pkgs;
    snprintf(out_dir, out_n, "/data/out");
    snprintf(err_out, en, "%s", g_extract_ok ? "" : "damaged");
    *ok_out = g_extract_ok;
    *npkgs_out = g_extract_ok;
    snprintf(pkgs[0], 1024, "/data/out/base.pkg");
    return 1;
}

/* The name of the file says what the package is */
int pkg_read(const char *path, pkg_info_t *info, char *err, size_t errn)
{
    if (strstr(path, "broken")) {
        snprintf(err, errn, "not a package");
        return 0;
    }
    snprintf(info->title_id, sizeof(info->title_id), "PPSA00001");
    snprintf(info->kind, sizeof(info->kind), "%s", strstr(path, "update") ? "update" : strstr(path, "dlc") ? "dlc" : "game");
    return 1;
}

int pkg_is_title_installed(const char *title_id, char *ver_out, size_t vn)
{
    (void)title_id; (void)ver_out; (void)vn;
    return g_base_installed;
}

int pkg_install_ex(const char *path, int delete_after, int skip_installed, int *skipped_out, char *err, size_t errn)
{
    (void)delete_after; (void)skip_installed; (void)err; (void)errn;
    *skipped_out = 0;
    g_installs++;
    strncat(g_order, strrchr(path, '/') + 1, sizeof(g_order) - strlen(g_order) - 2);
    strcat(g_order, " ");
    return 1;
}

int pkg_install_status(const char *path, char *state_out, size_t sn, char *err_out, size_t en)
{
    (void)path;
    snprintf(state_out, sn, "%s", g_state);
    snprintf(err_out, en, "%s", "");
    return 1;
}

static void ticks(int n)
{
    while (n-- > 0) auto_tick();
}

static int night(void)
{
    jb_t b;
    jb_init(&b);
    auto_json(&b);
    int on = b.buf && strstr(b.buf, "\"night\":true") != NULL;
    jb_free(&b);
    return on;
}

static void start(void)
{
    g_dl_active = g_dl_busy = g_job = g_extracts = g_installs = g_base_installed = 0;
    g_extract_ok = 1;
    g_order[0] = g_extracted[0] = 0;
    snprintf(g_state, sizeof(g_state), "installing");
    auto_set_night(0);
}

static void test_auto_file_done_page_or_easy_setup_file_is_left_alone(void)
{
    /* arrange */
    start();
    /* act */
    auto_file_done("/data/base.pkg", 0);
    auto_set_night(1);
    auto_file_done("/data/base2.pkg", MANAGED_EASYSETUP);
    ticks(2);
    /* assert */
    check(g_installs == 0, "auto: only its own files are installed");
}

static void test_auto_tick_update_before_game_waits_for_it(void)
{
    /* arrange */
    start();
    g_dl_active = 1;
    /* act */
    auto_file_done("/data/dlc.pkg", MANAGED_AUTO);
    auto_file_done("/data/update.pkg", MANAGED_AUTO);
    ticks(2);
    int early = g_installs;
    auto_file_done("/data/base.pkg", MANAGED_AUTO);
    g_dl_active = 0;
    ticks(2);
    int only_base = g_installs == 1;
    snprintf(g_state, sizeof(g_state), "done");
    g_base_installed = 1;
    ticks(3);
    /* assert */
    check(early == 0, "auto: an update waits while its game may still come");
    check(only_base && !strncmp(g_order, "base.pkg ", 9), "auto: the game goes first, alone");
    check(g_installs == 3 && !auto_is_active(), "auto: then the update and the DLC");
}

static void test_auto_tick_update_without_game_fails(void)
{
    /* arrange */
    start();
    /* act */
    auto_file_done("/data/update.pkg", MANAGED_AUTO);
    ticks(1);
    /* assert */
    check(g_installs == 0 && !auto_is_active(), "auto: an update whose game never came is given up");
}

static void test_auto_tick_parts_wait_for_the_folder(void)
{
    /* arrange */
    start();
    g_dl_busy = 1;
    auto_set_night(1);
    /* act */
    auto_file_done("/data/game.part2.rar", 0);
    auto_file_done("/data/game.part01.rar", 0);
    ticks(1);
    int early = g_extracts;
    g_dl_busy = 0;
    ticks(1);
    int started = g_extracts;
    g_job = 0;
    ticks(1);
    /* assert */
    check(early == 0, "auto: parts still on the way are waited for");
    check(started == 1 && !strcmp(g_extracted, "/data/game.part01.rar"), "auto: only the first part is opened");
    check(g_installs == 1 && !strcmp(g_order, "base.pkg "), "auto: the package that came out is installed");
    snprintf(g_state, sizeof(g_state), "done");
    ticks(1);
}

static void test_auto_tick_failed_files_do_not_stop_the_others(void)
{
    /* arrange */
    start();
    auto_set_night(1);
    g_extract_ok = 0;
    /* act */
    auto_file_done("/data/broken.pkg", 0);
    auto_file_done("/data/bad.zip", 0);
    auto_file_done("/data/base.pkg", 0);
    ticks(1);
    g_job = 0;
    snprintf(g_state, sizeof(g_state), "done");
    ticks(2);
    /* assert */
    check(g_installs == 1 && !auto_is_active(), "auto: the good one is installed and nothing is stuck");
}

/* 1 when the zip on the disk is opened, its author having published this sum */
static int homebrew_opens(const char *sha)
{
    char path[] = "/tmp/questdrop_auto_XXXXXX";
    int fd = mkstemp(path), before = g_extracts;
    check(fd >= 0 && write(fd, "abc", 3) == 3, "auto: a file to check");
    close(fd);
    auto_expect(strrchr(path, '/') + 1, sha);
    int early = auto_is_active();
    auto_file_done(path, MANAGED_HOMEBREW);
    ticks(1);
    unlink(path);
    return !early && g_extracts == before + 1;
}

static void test_auto_tick_homebrew_keeps_its_own_folder(void)
{
    /* arrange */
    start();
    g_extract_ok = 0;
    /* act */
    int home = homebrew_opens("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");  /* of "abc" */
    int folder = g_subfolder;
    g_job = 0;
    ticks(1);
    int wrong = homebrew_opens("0000000000000000000000000000000000000000000000000000000000000000");
    auto_file_done("/data/game.zip", MANAGED_AUTO);
    ticks(1);
    int game = g_subfolder;
    g_job = 0;
    ticks(1);
    /* assert */
    check(home && !folder && game, "auto: a homebrew goes into the folder it brings");
    check(!wrong && !auto_expect("App.zip", "abc"), "auto: one that is not what its author published is not opened");
}

static void test_auto_night_ends_by_itself(void)
{
    /* arrange */
    start();
    auto_set_night(1);
    /* act */
    ticks(10);
    int idle = night();
    g_dl_active = 1;
    ticks(1);
    g_dl_active = 0;
    ticks(3);
    int soon = night();
    ticks(3);
    /* assert */
    check(idle, "auto: a night with nothing yet goes on waiting");
    check(soon && !night(), "auto: it ends once all is done");
}

static void test_auto_init_restart_keeps_what_was_left(void)
{
    /* arrange */
    char dir[] = "/tmp/questdrop_auto_XXXXXX", file[64];
    check(mkdtemp(dir) != NULL, "auto: a folder for the state");
    snprintf(file, sizeof(file), "%s/auto.json", dir);
    FILE *f = fopen(file, "wb");
    if (f) {
        fputs("{\"night\":true,\"items\":[{\"state\":2,\"path\":\"/data/half.zip\"}]}", f);
        fclose(f);
    }
    start();
    /* act */
    int ok = auto_init(dir);
    auto_stop();
    ticks(1);
    /* assert */
    check(ok && night(), "auto: the night goes on after a restart");
    check(g_extracts == 1 && !strcmp(g_extracted, "/data/half.zip"), "auto: a half extraction starts over");
    unlink(file);
    rmdir(dir);
}

int main(void)
{
    test_auto_file_done_page_or_easy_setup_file_is_left_alone();
    test_auto_tick_update_before_game_waits_for_it();
    test_auto_tick_update_without_game_fails();
    test_auto_tick_parts_wait_for_the_folder();
    test_auto_tick_failed_files_do_not_stop_the_others();
    test_auto_tick_homebrew_keeps_its_own_folder();
    test_auto_night_ends_by_itself();
    test_auto_init_restart_keeps_what_was_left();
    printf("test_auto: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
