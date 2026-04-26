#include "ethyleno.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void trim(char *s) {
    size_t len;
    char *p = s;
    while (*p && isspace((unsigned char)*p)) p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
    len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) s[--len] = '\0';
    if (len >= 2 && ((s[0] == '"' && s[len - 1] == '"') || (s[0] == '\'' && s[len - 1] == '\''))) {
        memmove(s, s + 1, len - 2);
        s[len - 2] = '\0';
    }
}

static void lower_copy(char *dst, const char *src, size_t n) {
    size_t i;
    if (n == 0) return;
    for (i = 0; i + 1 < n && src && src[i]; i++) dst[i] = (char)tolower((unsigned char)src[i]);
    dst[i] = '\0';
}

static int contains_ci(const char *hay, const char *needle) {
    char h[256], n[128];
    lower_copy(h, hay ? hay : "", sizeof(h));
    lower_copy(n, needle ? needle : "", sizeof(n));
    return strstr(h, n) != NULL;
}

static int clamp(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static int same_zone(StorageZone a, StorageZone b) {
    return a != ZONE_UNKNOWN && a == b;
}

static int zone_enclosure_multiplier(StorageZone z) {
    switch (z) {
        case ZONE_SEALED_BAG: return 3;
        case ZONE_FRUIT_BOWL: return 2;
        case ZONE_SUNNY_COUNTER: return 2;
        case ZONE_VENTED_BAG: return 1;
        case ZONE_CRISPER_HIGH: return 2;
        case ZONE_CRISPER_LOW: return 1;
        default: return 1;
    }
}

const char *ethyleno_stage_name(RipenessStage stage) {
    switch (stage) {
        case STAGE_UNRIPE: return "unripe";
        case STAGE_FIRM: return "firm";
        case STAGE_NEAR_PEAK: return "near-peak";
        case STAGE_PEAK: return "peak";
        case STAGE_OVERRIPE: return "overripe";
        case STAGE_WILTED: return "wilted";
        case STAGE_BRUISED_CUT: return "bruised/cut";
        case STAGE_MOLD_OBSERVED: return "mold observed";
        default: return "unknown";
    }
}

const char *ethyleno_zone_name(StorageZone zone) {
    switch (zone) {
        case ZONE_COUNTER: return "counter";
        case ZONE_SUNNY_COUNTER: return "sunny counter";
        case ZONE_DARK_PANTRY: return "dark pantry";
        case ZONE_FRIDGE_SHELF: return "refrigerator shelf";
        case ZONE_CRISPER_HIGH: return "crisper high humidity";
        case ZONE_CRISPER_LOW: return "crisper low humidity";
        case ZONE_SEALED_BAG: return "sealed bag";
        case ZONE_VENTED_BAG: return "vented bag";
        case ZONE_FRUIT_BOWL: return "bowl with other fruit";
        default: return "unknown";
    }
}

const char *ethyleno_action_name(ActionType action) {
    switch (action) {
        case ACTION_EAT_NOW: return "EAT NOW";
        case ACTION_ISOLATE: return "ISOLATE";
        case ACTION_ACCELERATE: return "ACCELERATE";
        case ACTION_REFRIGERATE: return "REFRIGERATE";
        case ACTION_KEEP_WARM: return "KEEP OUT OF FRIDGE";
        case ACTION_HUMIDIFY: return "HUMIDIFY";
        case ACTION_VENTILATE: return "VENTILATE";
        case ACTION_CHECK_SAFETY: return "CHECK SAFETY";
        case ACTION_HOLD: return "HOLD";
        case ACTION_MEAL_TIMING: return "MEAL TIMING";
        default: return "ACTION";
    }
}

RipenessStage ethyleno_parse_stage(const char *s) {
    if (!s || !*s) return STAGE_UNKNOWN;
    if (contains_ci(s, "mold")) return STAGE_MOLD_OBSERVED;
    if (contains_ci(s, "bruise") || contains_ci(s, "cut") || contains_ci(s, "damage")) return STAGE_BRUISED_CUT;
    if (contains_ci(s, "wilt")) return STAGE_WILTED;
    if (contains_ci(s, "over")) return STAGE_OVERRIPE;
    if (contains_ci(s, "near")) return STAGE_NEAR_PEAK;
    if (contains_ci(s, "unripe") || contains_ci(s, "hard")) return STAGE_UNRIPE;
    if (contains_ci(s, "peak") || contains_ci(s, "ripe")) return STAGE_PEAK;
    if (contains_ci(s, "firm")) return STAGE_FIRM;
    return STAGE_UNKNOWN;
}

StorageZone ethyleno_parse_zone(const char *s) {
    if (!s || !*s) return ZONE_UNKNOWN;
    if (contains_ci(s, "sun")) return ZONE_SUNNY_COUNTER;
    if (contains_ci(s, "pantry") || contains_ci(s, "dark")) return ZONE_DARK_PANTRY;
    if (contains_ci(s, "high") || contains_ci(s, "humid")) return ZONE_CRISPER_HIGH;
    if (contains_ci(s, "low")) return ZONE_CRISPER_LOW;
    if (contains_ci(s, "shelf") || contains_ci(s, "fridge") || contains_ci(s, "refrigerator")) return ZONE_FRIDGE_SHELF;
    if (contains_ci(s, "sealed")) return ZONE_SEALED_BAG;
    if (contains_ci(s, "vent")) return ZONE_VENTED_BAG;
    if (contains_ci(s, "bowl") || contains_ci(s, "fruit")) return ZONE_FRUIT_BOWL;
    if (contains_ci(s, "counter")) return ZONE_COUNTER;
    return ZONE_UNKNOWN;
}

int ethyleno_parse_bool(const char *s) {
    if (!s) return 0;
    return contains_ci(s, "yes") || contains_ci(s, "true") || contains_ci(s, "1") || contains_ci(s, "y");
}

static void set_profile(ProduceItem *i, int prod, int sens, const char *temp, const char *humid, int chill) {
    if (i->ethylene_production < 0) i->ethylene_production = prod;
    if (i->ethylene_sensitivity < 0) i->ethylene_sensitivity = sens;
    if (i->temp_pref[0] == '\0') snprintf(i->temp_pref, sizeof(i->temp_pref), "%s", temp);
    if (i->humidity_pref[0] == '\0') snprintf(i->humidity_pref, sizeof(i->humidity_pref), "%s", humid);
    if (i->chilling_sensitive < 0) i->chilling_sensitive = chill;
}

void ethyleno_apply_profile_defaults(ProduceItem *i) {
    if (!i) return;
    if (contains_ci(i->name, "banana")) set_profile(i, 5, 1, "counter until ripe", "ambient", 1);
    else if (contains_ci(i->name, "apple")) set_profile(i, 4, 2, "refrigerator", "moderate", 0);
    else if (contains_ci(i->name, "avocado")) set_profile(i, 4, 1, "counter then refrigerate", "ambient", 1);
    else if (contains_ci(i->name, "pear") || contains_ci(i->name, "peach")) set_profile(i, 4, 1, "counter then refrigerate", "ambient", 1);
    else if (contains_ci(i->name, "tomato")) set_profile(i, 3, 1, "counter", "ambient", 1);
    else if (contains_ci(i->name, "green") || contains_ci(i->name, "lettuce") || contains_ci(i->name, "spinach") || contains_ci(i->name, "kale") || contains_ci(i->category, "leaf")) set_profile(i, 0, 5, "refrigerator", "high humidity", 0);
    else if (contains_ci(i->name, "herb") || contains_ci(i->name, "basil") || contains_ci(i->name, "cilantro") || contains_ci(i->name, "parsley") || contains_ci(i->category, "herb")) set_profile(i, 0, 4, "cool", "high humidity", contains_ci(i->name, "basil") ? 1 : 0);
    else if (contains_ci(i->name, "cucumber") || contains_ci(i->name, "broccoli") || contains_ci(i->name, "carrot")) set_profile(i, 0, 4, "refrigerator", "high humidity", contains_ci(i->name, "cucumber"));
    else if (contains_ci(i->name, "berry") || contains_ci(i->name, "strawber") || contains_ci(i->name, "raspber") || contains_ci(i->category, "berr")) set_profile(i, 0, 1, "refrigerator", "vented low moisture", 0);
    else if (contains_ci(i->name, "potato")) set_profile(i, 1, 2, "dark pantry", "dry ventilated", 0);
    else if (contains_ci(i->name, "onion")) set_profile(i, 1, 1, "dark pantry", "dry ventilated", 0);
    if (i->ethylene_production < 0) i->ethylene_production = 1;
    if (i->ethylene_sensitivity < 0) i->ethylene_sensitivity = 1;
    if (i->chilling_sensitive < 0) i->chilling_sensitive = 0;
    i->ethylene_production = clamp(i->ethylene_production, 0, 5);
    i->ethylene_sensitivity = clamp(i->ethylene_sensitivity, 0, 5);
    if (i->temp_pref[0] == '\0') snprintf(i->temp_pref, sizeof(i->temp_pref), "moderate");
    if (i->humidity_pref[0] == '\0') snprintf(i->humidity_pref, sizeof(i->humidity_pref), "moderate");
}

int ethyleno_csv_parse_line(const char *line, ProduceItem *out, char *err, size_t err_len) {
    char buf[1024];
    char *fields[16];
    size_t n = 0;
    char *tok;
    if (!line || !out) return 0;
    memset(out, 0, sizeof(*out));
    out->ethylene_production = -1;
    out->ethylene_sensitivity = -1;
    out->chilling_sensitive = -1;
    snprintf(buf, sizeof(buf), "%s", line);
    tok = strtok(buf, ",");
    while (tok && n < 16) {
        trim(tok);
        fields[n++] = tok;
        tok = strtok(NULL, ",");
    }
    if (n < 6) {
        if (err && err_len) snprintf(err, err_len, "CSV row needs at least 6 columns: name,category,quantity,stage,days_held,zone");
        return 0;
    }
    snprintf(out->name, sizeof(out->name), "%s", fields[0]);
    snprintf(out->category, sizeof(out->category), "%s", fields[1]);
    out->quantity = atof(fields[2]);
    if (out->quantity <= 0) out->quantity = 1;
    out->stage = ethyleno_parse_stage(fields[3]);
    out->days_held = atoi(fields[4]);
    out->zone = ethyleno_parse_zone(fields[5]);
    if (n > 6 && fields[6][0]) out->ethylene_production = atoi(fields[6]);
    if (n > 7 && fields[7][0]) out->ethylene_sensitivity = atoi(fields[7]);
    if (n > 8) snprintf(out->temp_pref, sizeof(out->temp_pref), "%s", fields[8]);
    if (n > 9) snprintf(out->humidity_pref, sizeof(out->humidity_pref), "%s", fields[9]);
    if (n > 10) out->bruised = ethyleno_parse_bool(fields[10]);
    if (n > 11) out->mold = ethyleno_parse_bool(fields[11]);
    if (n > 12 && fields[12][0]) out->chilling_sensitive = ethyleno_parse_bool(fields[12]);
    if (n > 13) snprintf(out->use_window, sizeof(out->use_window), "%s", fields[13]);
    ethyleno_apply_profile_defaults(out);
    if (out->name[0] == '\0') {
        if (err && err_len) snprintf(err, err_len, "CSV row has empty item name");
        return 0;
    }
    return 1;
}

int ethyleno_load_csv(const char *path, Inventory *inv, char *err, size_t err_len) {
    FILE *f;
    char line[1024];
    int line_no = 0;
    if (!path || !inv) return 0;
    memset(inv, 0, sizeof(*inv));
    f = fopen(path, "r");
    if (!f) {
        if (err && err_len) snprintf(err, err_len, "Could not open %s", path);
        return 0;
    }
    while (fgets(line, sizeof(line), f)) {
        char local_err[256] = {0};
        char probe[1024];
        line_no++;
        snprintf(probe, sizeof(probe), "%s", line);
        trim(probe);
        if (probe[0] == '\0' || probe[0] == '#') continue;
        if (line_no == 1 && contains_ci(probe, "name") && contains_ci(probe, "stage")) continue;
        if (inv->count >= ETHYLENO_MAX_ITEMS) break;
        if (!ethyleno_csv_parse_line(probe, &inv->items[inv->count], local_err, sizeof(local_err))) {
            fclose(f);
            if (err && err_len) snprintf(err, err_len, "line %d: %s", line_no, local_err);
            return 0;
        }
        inv->count++;
    }
    fclose(f);
    if (inv->count == 0) {
        if (err && err_len) snprintf(err, err_len, "No produce rows found in %s", path);
        return 0;
    }
    return 1;
}

Inventory ethyleno_sample_inventory(void) {
    Inventory inv;
    const char *rows[] = {
        "Bananas,fruit,6,near-peak,4,bowl with other fruit,5,1,counter,ambient,no,no,yes,today",
        "Avocados,fruit,3,firm,2,counter,4,1,counter then refrigerate,ambient,no,no,yes,1-2 days",
        "Spinach,leafy greens,1,peak,3,bowl with other fruit,0,5,refrigerator,high humidity,no,no,no,today",
        "Cucumbers,vegetable,2,firm,5,crisper high humidity,0,4,refrigerator,high humidity,no,no,yes,this week",
        "Tomatoes,fruit,5,bruised,5,counter,3,1,counter,ambient,yes,no,yes,today",
        "Strawberries,berries,1,near-peak,2,sealed bag,0,1,refrigerator,vented low moisture,no,no,no,today",
        "Potatoes,tuber,4,firm,14,dark pantry,1,2,dark pantry,dry ventilated,no,no,no,later",
        "Onions,allium,3,firm,12,dark pantry,1,1,dark pantry,dry ventilated,no,no,no,later",
        "Basil,herb,1,wilted,2,refrigerator shelf,0,4,cool,high humidity,no,no,yes,today",
        "Apples,fruit,4,firm,8,crisper high humidity,4,2,refrigerator,moderate,no,no,no,this week"
    };
    size_t i;
    memset(&inv, 0, sizeof(inv));
    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        ethyleno_csv_parse_line(rows[i], &inv.items[inv.count], NULL, 0);
        inv.count++;
    }
    return inv;
}

int ethyleno_item_urgency(const ProduceItem *i) {
    int score = 0;
    if (!i) return 0;
    switch (i->stage) {
        case STAGE_MOLD_OBSERVED: return 10;
        case STAGE_OVERRIPE: score += 7; break;
        case STAGE_WILTED: score += 6; break;
        case STAGE_BRUISED_CUT: score += 6; break;
        case STAGE_PEAK: score += 5; break;
        case STAGE_NEAR_PEAK: score += 3; break;
        case STAGE_FIRM: score += 1; break;
        default: break;
    }
    if (i->mold) score += 10;
    if (i->bruised) score += 3;
    if (i->days_held > 7) score += 2;
    if (i->days_held > 14) score += 2;
    if (contains_ci(i->use_window, "today")) score += 2;
    if (contains_ci(i->category, "berr") || contains_ci(i->category, "leaf") || contains_ci(i->name, "herb")) score += 1;
    return clamp(score, 0, 10);
}

int ethyleno_pair_conflict_score(const ProduceItem *a, const ProduceItem *b) {
    int s1, s2;
    if (!a || !b) return 0;
    s1 = a->ethylene_production * b->ethylene_sensitivity;
    s2 = b->ethylene_production * a->ethylene_sensitivity;
    if (s1 < s2) s1 = s2;
    if (!same_zone(a->zone, b->zone)) s1 /= 2;
    else s1 *= zone_enclosure_multiplier(a->zone);
    if (contains_ci(a->name, "onion") && contains_ci(b->name, "potato")) s1 = 18;
    if (contains_ci(b->name, "onion") && contains_ci(a->name, "potato")) s1 = 18;
    return clamp((s1 + 2) / 3, 0, 10);
}

int ethyleno_can_accelerate(const ProduceItem *producer, const ProduceItem *target) {
    if (!producer || !target) return 0;
    if (producer->ethylene_production < 3) return 0;
    if (!(contains_ci(target->name, "avocado") || contains_ci(target->name, "pear") || contains_ci(target->name, "banana") || contains_ci(target->name, "tomato") || contains_ci(target->name, "peach"))) return 0;
    return target->stage == STAGE_UNRIPE || target->stage == STAGE_FIRM;
}

static void add_rec(Analysis *a, ActionType action, int idx, int other, int severity, const char *msg, const char *why) {
    Recommendation *r;
    if (!a || a->rec_count >= ETHYLENO_MAX_RECS) return;
    r = &a->recs[a->rec_count++];
    r->action = action;
    r->item_index = idx;
    r->other_index = other;
    r->severity = clamp(severity, 1, 10);
    snprintf(r->message, sizeof(r->message), "%s", msg ? msg : "");
    snprintf(r->rationale, sizeof(r->rationale), "%s", why ? why : "");
}

void ethyleno_analyze(const Inventory *inv, Analysis *a) {
    size_t i, j;
    if (!a) return;
    memset(a, 0, sizeof(*a));
    if (!inv) return;
    for (i = 0; i < inv->count; i++) {
        const ProduceItem *it = &inv->items[i];
        int urg = ethyleno_item_urgency(it);
        char msg[256], why[256];
        a->ethylene_pressure += it->ethylene_production * zone_enclosure_multiplier(it->zone);
        if (urg >= 8) {
            a->urgent_count++;
            snprintf(msg, sizeof(msg), "%s is a same-day rescue item; inspect and use/cook/freeze now.", it->name);
            snprintf(why, sizeof(why), "Urgency %d/10 from stage %s, days held %d, damage/mold flags.", urg, ethyleno_stage_name(it->stage), it->days_held);
            add_rec(a, it->mold || it->stage == STAGE_MOLD_OBSERVED ? ACTION_CHECK_SAFETY : ACTION_EAT_NOW, (int)i, -1, urg, msg, why);
        } else if (urg >= 6) {
            a->urgent_count++;
            snprintf(msg, sizeof(msg), "Plan %s for the next meal window; prioritize before hardier produce.", it->name);
            snprintf(why, sizeof(why), "Ripeness/water-loss score %d/10 suggests limited freshness budget.", urg);
            add_rec(a, ACTION_MEAL_TIMING, (int)i, -1, urg, msg, why);
        }
        if (it->chilling_sensitive && (it->zone == ZONE_FRIDGE_SHELF || it->zone == ZONE_CRISPER_HIGH || it->zone == ZONE_CRISPER_LOW)) {
            snprintf(msg, sizeof(msg), "%s may suffer chilling injury in the refrigerator; use cold only after ripe or briefly.", it->name);
            snprintf(why, sizeof(why), "Chilling-sensitive profile plus current zone %s can damage texture/flavor.", ethyleno_zone_name(it->zone));
            add_rec(a, ACTION_KEEP_WARM, (int)i, -1, 6, msg, why);
        }
        if ((contains_ci(it->humidity_pref, "high") || contains_ci(it->category, "leaf") || contains_ci(it->name, "herb")) && it->zone != ZONE_CRISPER_HIGH && it->zone != ZONE_VENTED_BAG) {
            snprintf(msg, sizeof(msg), "Move %s to a high-humidity crisper or loose damp towel/vented bag.", it->name);
            snprintf(why, sizeof(why), "High transpiration produce loses water fast when exposed or in low humidity.");
            add_rec(a, ACTION_HUMIDIFY, (int)i, -1, 5, msg, why);
        }
        if ((contains_ci(it->name, "berry") || contains_ci(it->humidity_pref, "vent")) && it->zone == ZONE_SEALED_BAG) {
            snprintf(msg, sizeof(msg), "Vent %s and remove condensation; do not trap moisture.", it->name);
            snprintf(why, sizeof(why), "Mold-prone produce needs cold, dry-ish airflow rather than sealed humidity.");
            add_rec(a, ACTION_VENTILATE, (int)i, -1, 6, msg, why);
        }
        if (it->stage == STAGE_PEAK && it->ethylene_production >= 3 && it->zone != ZONE_FRIDGE_SHELF && !it->chilling_sensitive) {
            snprintf(msg, sizeof(msg), "Refrigerate %s to slow respiration after peak ripeness.", it->name);
            snprintf(why, sizeof(why), "Cooling lowers respiration and ethylene-driven senescence.");
            add_rec(a, ACTION_REFRIGERATE, (int)i, -1, 5, msg, why);
        }
    }
    for (i = 0; i < inv->count; i++) {
        for (j = i + 1; j < inv->count; j++) {
            int c = ethyleno_pair_conflict_score(&inv->items[i], &inv->items[j]);
            if (c >= 6) {
                char msg[256], why[256];
                a->conflict_count++;
                snprintf(msg, sizeof(msg), "Separate %s and %s; do not share the same bowl/drawer.", inv->items[i].name, inv->items[j].name);
                snprintf(why, sizeof(why), "Compatibility score %d/10 from ethylene production/sensitivity, enclosure, or pantry sprouting conflict.", c);
                add_rec(a, ACTION_ISOLATE, (int)i, (int)j, c, msg, why);
            }
            if (ethyleno_can_accelerate(&inv->items[i], &inv->items[j])) {
                char msg[256], why[256];
                snprintf(msg, sizeof(msg), "To ripen %s faster, place near %s for 12-24h, then reassess.", inv->items[j].name, inv->items[i].name);
                snprintf(why, sizeof(why), "%s emits ethylene; %s is climacteric and still firm/unripe.", inv->items[i].name, inv->items[j].name);
                add_rec(a, ACTION_ACCELERATE, (int)j, (int)i, 4, msg, why);
            }
            if (ethyleno_can_accelerate(&inv->items[j], &inv->items[i])) {
                char msg[256], why[256];
                snprintf(msg, sizeof(msg), "To ripen %s faster, place near %s for 12-24h, then reassess.", inv->items[i].name, inv->items[j].name);
                snprintf(why, sizeof(why), "%s emits ethylene; %s is climacteric and still firm/unripe.", inv->items[j].name, inv->items[i].name);
                add_rec(a, ACTION_ACCELERATE, (int)i, (int)j, 4, msg, why);
            }
        }
    }
}

static const char *color_for_action(ActionType a) {
    switch (a) {
        case ACTION_EAT_NOW: return "\033[31;1m";
        case ACTION_CHECK_SAFETY: return "\033[35;1m";
        case ACTION_ISOLATE: return "\033[33;1m";
        case ACTION_ACCELERATE: return "\033[36;1m";
        case ACTION_HUMIDIFY: return "\033[34;1m";
        default: return "\033[32;1m";
    }
}

void ethyleno_render_report(const Inventory *inv, const Analysis *analysis, int ansi) {
    size_t i;
    const char *reset = ansi ? "\033[0m" : "";
    printf("%s", ansi ? "\033[2J\033[H" : "");
    printf("Ethyleno Produce Ripening Board\n");
    printf("================================\n\n");
    if (!inv || !analysis) return;
    printf("Inventory: %zu items | ethylene pressure: %d | urgent: %d | conflicts: %d\n\n", inv->count, analysis->ethylene_pressure, analysis->urgent_count, analysis->conflict_count);
    printf("%-3s %-16s %-12s %-11s %-22s %-5s %-5s %-7s\n", "#", "Item", "Category", "Stage", "Zone", "Eprod", "Esens", "Urgency");
    printf("--- ---------------- ------------ ----------- ---------------------- ----- ----- -------\n");
    for (i = 0; i < inv->count; i++) {
        const ProduceItem *it = &inv->items[i];
        printf("%-3zu %-16.16s %-12.12s %-11.11s %-22.22s %-5d %-5d %-7d\n", i + 1, it->name, it->category, ethyleno_stage_name(it->stage), ethyleno_zone_name(it->zone), it->ethylene_production, it->ethylene_sensitivity, ethyleno_item_urgency(it));
    }
    printf("\nRecommendations\n---------------\n");
    if (analysis->rec_count == 0) printf("No urgent conflicts found. Keep monitoring ripeness and moisture.\n");
    for (i = 0; i < analysis->rec_count; i++) {
        const Recommendation *r = &analysis->recs[i];
        printf("%s[%s %d/10]%s %s\n", ansi ? color_for_action(r->action) : "", ethyleno_action_name(r->action), r->severity, reset, r->message);
        printf("    Biology: %s\n", r->rationale);
    }
    printf("\nCSV columns: name,category,quantity,stage,days_held,zone,ethylene_production,ethylene_sensitivity,temp_pref,humidity_pref,bruised,mold,chilling_sensitive,use_window\n");
}

void ethyleno_print_csv_help(void) {
    printf("CSV format (header optional):\n");
    printf("name,category,quantity,stage,days_held,zone,ethylene_production,ethylene_sensitivity,temp_pref,humidity_pref,bruised,mold,chilling_sensitive,use_window\n");
    printf("Required first 6 columns; later columns may be blank for built-in profile defaults.\n");
    printf("Stages: unripe, firm, near-peak, peak, overripe, wilted, bruised/cut, mold observed.\n");
    printf("Zones: counter, sunny counter, dark pantry, refrigerator shelf, crisper high humidity, crisper low humidity, sealed bag, vented bag, bowl with other fruit.\n");
}

void ethyleno_print_help(const char *prog) {
    printf("Ethyleno — terminal produce ripening planner\n\n");
    printf("Usage:\n");
    printf("  %s --sample              Show demo inventory and ripening board\n", prog);
    printf("  %s --analyze FILE.csv    Analyze your produce CSV\n", prog);
    printf("  %s --interactive         Paste CSV rows, blank line to analyze\n", prog);
    printf("  %s --format              Document CSV columns\n", prog);
    printf("  %s --help                Show this help\n\n", prog);
    ethyleno_print_csv_help();
}
