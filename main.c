#include "ethyleno.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int run_sample(void) {
    Inventory inv = ethyleno_sample_inventory();
    Analysis analysis;
    ethyleno_analyze(&inv, &analysis);
    ethyleno_render_report(&inv, &analysis, 1);
    return 0;
}

static int run_analyze(const char *path) {
    Inventory inv;
    Analysis analysis;
    char err[256] = {0};
    if (!ethyleno_load_csv(path, &inv, err, sizeof(err))) {
        fprintf(stderr, "Ethyleno: %s\n", err);
        return 1;
    }
    ethyleno_analyze(&inv, &analysis);
    ethyleno_render_report(&inv, &analysis, 1);
    return 0;
}

static int run_interactive(void) {
    Inventory inv;
    Analysis analysis;
    char line[1024];
    char err[256];
    memset(&inv, 0, sizeof(inv));
    printf("Ethyleno interactive intake\n");
    printf("Paste one CSV row per produce item. Blank line analyzes. Type 'format' for columns.\n");
    while (inv.count < ETHYLENO_MAX_ITEMS) {
        printf("item %zu> ", inv.count + 1);
        fflush(stdout);
        if (!fgets(line, sizeof(line), stdin)) break;
        if (line[0] == '\n' || line[0] == '\r' || line[0] == '\0') break;
        if (strncmp(line, "format", 6) == 0) {
            ethyleno_print_csv_help();
            continue;
        }
        err[0] = '\0';
        if (!ethyleno_csv_parse_line(line, &inv.items[inv.count], err, sizeof(err))) {
            printf("Could not parse: %s\n", err);
            continue;
        }
        printf("added: %s (%s, %s)\n", inv.items[inv.count].name, ethyleno_stage_name(inv.items[inv.count].stage), ethyleno_zone_name(inv.items[inv.count].zone));
        inv.count++;
    }
    if (inv.count == 0) {
        printf("No rows entered; showing sample instead.\n");
        inv = ethyleno_sample_inventory();
    }
    ethyleno_analyze(&inv, &analysis);
    ethyleno_render_report(&inv, &analysis, 1);
    return 0;
}

int main(int argc, char **argv) {
    if (argc <= 1) {
        ethyleno_print_help(argv[0]);
        printf("\nTip: run `%s --sample` for a complete demo report.\n", argv[0]);
        return 0;
    }
    if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        ethyleno_print_help(argv[0]);
        return 0;
    }
    if (strcmp(argv[1], "--sample") == 0 || strcmp(argv[1], "demo") == 0) {
        return run_sample();
    }
    if (strcmp(argv[1], "--format") == 0) {
        ethyleno_print_csv_help();
        return 0;
    }
    if (strcmp(argv[1], "--interactive") == 0 || strcmp(argv[1], "-i") == 0) {
        return run_interactive();
    }
    if (strcmp(argv[1], "--analyze") == 0) {
        if (argc < 3) {
            fprintf(stderr, "--analyze requires a CSV path\n");
            return 2;
        }
        return run_analyze(argv[2]);
    }
    fprintf(stderr, "Unknown option: %s\n", argv[1]);
    ethyleno_print_help(argv[0]);
    return 2;
}
