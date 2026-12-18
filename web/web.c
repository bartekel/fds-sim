/*
 * web.c - fds-sim console compiled to WebAssembly (see web/build.py).
 *
 * Reuses main.c as is: its main() is renamed and never called. The memory
 * image is linked in as text (fds_img.h, generated from prog/fds.img), so
 * the page needs no files. JavaScript writes a command line into the
 * buffer from fds_buffer() and calls fds_command(); output goes to stdout.
 */
#define main fds_cli_main
#include "../src/main.c"
#undef main
#include "fds_img.h"

#define EXPORT(name) __attribute__((export_name(name)))

static char cmdline[256];

static void image_from_text(struct image *img, const char *s)
{
    char line[128];
    unsigned a, w;
    memset(img, 0, sizeof *img);
    while (*s) {
        int n = 0;
        while (s[n] && s[n] != '\n' && n < (int)sizeof line - 1) { line[n] = s[n]; n++; }
        line[n] = 0;
        s += n; if (*s == '\n') s++;
        if (sscanf(line, "W %x %x", &a, &w) == 2 && a < MEM_WORDS) { img->word[a] = (uint16_t)w; img->used[a] = 1; }
        else if (sscanf(line, "R %x %u", &a, &w) == 2 && a < MEM_WORDS) img->reloc[a] = (uint8_t)w;
        else if (sscanf(line, "V %x", &a) == 1 && a < MEM_WORDS) img->var[a] = 1;
    }
}

EXPORT("fds_init") void fds_init(void)
{
    struct ground fresh = { 0.0, 0, 1977 };
    gnd = fresh;
    cpu_init(&cpu);
    image_from_text(&ref, fds_img_txt);
    load_into_cpu();
    cpu_reset(&cpu);
    puts("fds-sim: toy Voyager-style Flight Data Subsystem. Type 'help'.");
    fflush(stdout);
}

EXPORT("fds_buffer") char *fds_buffer(void) { return cmdline; }

/* returns 0 after "quit" */
EXPORT("fds_command") int fds_command(void)
{
    cmdline[sizeof cmdline - 1] = 0;
    int r = command(cmdline, 1);
    fflush(stdout);
    return r;
}
