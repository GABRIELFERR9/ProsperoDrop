/* Pairing: the PIN, the tokens and the wait after wrong ones, on a temporary folder */
#include "pair.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_checks, g_failures;
static char g_root[256];

static void check(int ok, const char *what)
{
    g_checks++;
    if (!ok) {
        g_failures++;
        printf("FAIL: %s\n", what);
    }
}

static const char *wrong_pin(void)
{
    return strcmp(pair_pin(), "000000") ? "000000" : "000001";
}

static void test_pair_try_right_pin_gives_a_token_that_survives_a_restart(void)
{
    /* arrange */
    char a[PAIR_TOKEN_MAX], b[PAIR_TOKEN_MAX], path[300], file[400] = "";
    int wait;
    pair_init(g_root);
    /* act */
    int ok = pair_try(pair_pin(), 1000, a, sizeof(a), &wait) && pair_try(pair_pin(), 1000, b, sizeof(b), &wait);
    pair_init(g_root);
    /* assert */
    check(strlen(pair_pin()) == 6 && strspn(pair_pin(), "0123456789") == 6, "the PIN is six digits");
    check(ok && strcmp(a, b) != 0, "each device gets its own token");
    check(pair_count() == 2 && pair_ok(a) && pair_ok(b), "both are known after a restart");
    a[0] = a[0] == '0' ? '1' : '0';
    check(!pair_ok(a) && !pair_ok("") && !pair_ok("x"), "other tokens are not");
    snprintf(path, sizeof(path), "%s/pair.json", g_root);
    FILE *f = fopen(path, "rb");
    if (f) {
        file[fread(file, 1, sizeof(file) - 1, f)] = 0;
        fclose(f);
    }
    check(file[0] && !strstr(file, b), "the file does not hold the token itself");
}

static void test_pair_try_five_wrong_pins_close_it_for_a_minute(void)
{
    /* arrange */
    char t[PAIR_TOKEN_MAX];
    int wait = 0;
    pair_init(g_root);
    /* act, assert */
    for (int i = 0; i < 4; i++) check(!pair_try(wrong_pin(), 1000, t, sizeof(t), &wait) && !wait && !t[0], "a wrong PIN is refused");
    check(!pair_try(wrong_pin(), 1000, t, sizeof(t), &wait) && wait == 60, "the fifth closes it");
    check(!pair_try(pair_pin(), 60999, t, sizeof(t), &wait) && wait == 1, "the right PIN waits too");
    check(pair_try(pair_pin(), 61000, t, sizeof(t), &wait) && !wait, "and works after the minute");
}

static void test_pair_forget_all_and_the_oldest_device_leaves(void)
{
    /* arrange */
    char first[PAIR_TOKEN_MAX], t[PAIR_TOKEN_MAX];
    int wait;
    pair_init(g_root);
    pair_forget_all();
    check(pair_count() == 0, "every device was forgotten");
    /* act */
    pair_try(pair_pin(), 0, first, sizeof(first), &wait);
    for (int i = 0; i < 15; i++) pair_try(pair_pin(), 0, t, sizeof(t), &wait);
    check(pair_ok(first), "sixteen devices fit");
    pair_try(pair_pin(), 0, t, sizeof(t), &wait);
    /* assert */
    check(pair_count() == 16 && !pair_ok(first) && pair_ok(t), "the seventeenth takes the oldest one's place");
}

int main(void)
{
    char tmp[] = "/tmp/qdrop_pair_XXXXXX";
    if (!mkdtemp(tmp)) return 1;
    snprintf(g_root, sizeof(g_root), "%s", tmp);
    test_pair_try_right_pin_gives_a_token_that_survives_a_restart();
    test_pair_try_five_wrong_pins_close_it_for_a_minute();
    test_pair_forget_all_and_the_oldest_device_leaves();
    printf("test_pair: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures != 0;
}
