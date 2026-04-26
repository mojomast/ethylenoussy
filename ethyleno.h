#ifndef ETHYLENO_H
#define ETHYLENO_H

#include <stddef.h>

#define ETHYLENO_MAX_ITEMS 128
#define ETHYLENO_MAX_RECS 512
#define ETHYLENO_TEXT 128

typedef enum {
    STAGE_UNKNOWN = 0,
    STAGE_UNRIPE,
    STAGE_FIRM,
    STAGE_NEAR_PEAK,
    STAGE_PEAK,
    STAGE_OVERRIPE,
    STAGE_WILTED,
    STAGE_BRUISED_CUT,
    STAGE_MOLD_OBSERVED
} RipenessStage;

typedef enum {
    ZONE_UNKNOWN = 0,
    ZONE_COUNTER,
    ZONE_SUNNY_COUNTER,
    ZONE_DARK_PANTRY,
    ZONE_FRIDGE_SHELF,
    ZONE_CRISPER_HIGH,
    ZONE_CRISPER_LOW,
    ZONE_SEALED_BAG,
    ZONE_VENTED_BAG,
    ZONE_FRUIT_BOWL
} StorageZone;

typedef enum {
    ACTION_EAT_NOW = 0,
    ACTION_ISOLATE,
    ACTION_ACCELERATE,
    ACTION_REFRIGERATE,
    ACTION_KEEP_WARM,
    ACTION_HUMIDIFY,
    ACTION_VENTILATE,
    ACTION_CHECK_SAFETY,
    ACTION_HOLD,
    ACTION_MEAL_TIMING
} ActionType;

typedef struct {
    char name[ETHYLENO_TEXT];
    char category[ETHYLENO_TEXT];
    double quantity;
    RipenessStage stage;
    int days_held;
    StorageZone zone;
    int ethylene_production;   /* 0 none, 5 high */
    int ethylene_sensitivity;  /* 0 none, 5 high */
    char temp_pref[ETHYLENO_TEXT];
    char humidity_pref[ETHYLENO_TEXT];
    int bruised;
    int mold;
    int chilling_sensitive;
    char use_window[ETHYLENO_TEXT];
} ProduceItem;

typedef struct {
    ActionType action;
    int item_index;
    int other_index;
    int severity; /* 1-10 */
    char message[256];
    char rationale[256];
} Recommendation;

typedef struct {
    ProduceItem items[ETHYLENO_MAX_ITEMS];
    size_t count;
} Inventory;

typedef struct {
    Recommendation recs[ETHYLENO_MAX_RECS];
    size_t rec_count;
    int ethylene_pressure;
    int urgent_count;
    int conflict_count;
} Analysis;

const char *ethyleno_stage_name(RipenessStage stage);
const char *ethyleno_zone_name(StorageZone zone);
const char *ethyleno_action_name(ActionType action);
RipenessStage ethyleno_parse_stage(const char *s);
StorageZone ethyleno_parse_zone(const char *s);
int ethyleno_parse_bool(const char *s);
void ethyleno_apply_profile_defaults(ProduceItem *item);
int ethyleno_csv_parse_line(const char *line, ProduceItem *out, char *err, size_t err_len);
int ethyleno_load_csv(const char *path, Inventory *inv, char *err, size_t err_len);
Inventory ethyleno_sample_inventory(void);
int ethyleno_item_urgency(const ProduceItem *item);
int ethyleno_pair_conflict_score(const ProduceItem *a, const ProduceItem *b);
int ethyleno_can_accelerate(const ProduceItem *producer, const ProduceItem *target);
void ethyleno_analyze(const Inventory *inv, Analysis *analysis);
void ethyleno_render_report(const Inventory *inv, const Analysis *analysis, int ansi);
void ethyleno_print_help(const char *prog);
void ethyleno_print_csv_help(void);

#endif
