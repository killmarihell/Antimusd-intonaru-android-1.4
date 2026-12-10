#include <stdio.h>
#include <string.h>
#include "skin.h"
#include "app.h"
int main(void) {
    int bad = skin_count() != 2 || APP_N_SKINS != 2;
    skin_set(1);
    for (int i = 0; i < 30; i++) { char a[40], b[40]; skin_short_name(i, a, sizeof a); int n = 0; for (char *p = a; *p; p++) n += ((unsigned char)*p & 0xC0) != 0x80; bad |= !a[0] || n > 10;
        for (int j = 0; j < i; j++) { skin_short_name(j, b, sizeof b); bad |= !strcmp(a, b); } }
    puts(bad ? "FALHOU skin" : "TUDO OK (skin)"); return bad;
}
