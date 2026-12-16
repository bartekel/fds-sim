#include <stdio.h>
#include <string.h>
#include "image.h"

int image_save(const struct image *img, const char *path)
{
    FILE *f = fopen(path, "w");
    if (!f) { perror(path); return -1; }
    fprintf(f, "# fds-sim memory image: W addr word / R addr type (relocation) / V addr (variable)\n");
    for (int a = 0; a < MEM_WORDS; a++) {
        if (img->used[a])  fprintf(f, "W %04X %04X\n", a, img->word[a]);
        if (img->reloc[a]) fprintf(f, "R %04X %d\n", a, img->reloc[a]);
        if (img->var[a])   fprintf(f, "V %04X\n", a);
    }
    fclose(f);
    return 0;
}

int image_load(struct image *img, const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) { perror(path); return -1; }
    memset(img, 0, sizeof *img);
    char line[128];
    unsigned a, w;
    while (fgets(line, sizeof line, f)) {
        if (sscanf(line, "W %x %x", &a, &w) == 2 && a < MEM_WORDS) {
            img->word[a] = (uint16_t)w;
            img->used[a] = 1;
        } else if (sscanf(line, "R %x %u", &a, &w) == 2 && a < MEM_WORDS) {
            img->reloc[a] = (uint8_t)w;
        } else if (sscanf(line, "V %x", &a) == 1 && a < MEM_WORDS) {
            img->var[a] = 1;
        }
    }
    fclose(f);
    return 0;
}
