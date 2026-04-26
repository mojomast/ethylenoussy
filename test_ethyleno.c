#include "greatest.h"
#include "ethyleno.h"

#include <stdio.h>
#include <string.h>

TEST parse_stage_variants(void) {
    ASSERT_EQ(STAGE_UNRIPE, ethyleno_parse_stage("hard unripe"));
    ASSERT_EQ(STAGE_NEAR_PEAK, ethyleno_parse_stage("near-peak"));
    ASSERT_EQ(STAGE_BRUISED_CUT, ethyleno_parse_stage("bruised/cut"));
    ASSERT_EQ(STAGE_MOLD_OBSERVED, ethyleno_parse_stage("mold observed"));
    PASS();
}

TEST parse_zone_variants(void) {
    ASSERT_EQ(ZONE_CRISPER_HIGH, ethyleno_parse_zone("crisper high humidity"));
    ASSERT_EQ(ZONE_FRUIT_BOWL, ethyleno_parse_zone("bowl with other fruit"));
    ASSERT_EQ(ZONE_FRIDGE_SHELF, ethyleno_parse_zone("refrigerator shelf"));
    ASSERT_EQ(ZONE_DARK_PANTRY, ethyleno_parse_zone("dark pantry"));
    PASS();
}

TEST csv_parse_required_and_optional_columns(void) {
    ProduceItem item;
    char err[128];
    ASSERT(ethyleno_csv_parse_line("Bananas,fruit,6,near-peak,4,bowl with other fruit,5,1,counter,ambient,no,no,yes,today", &item, err, sizeof(err)));
    ASSERT_STR_EQ("Bananas", item.name);
    ASSERT_EQ(STAGE_NEAR_PEAK, item.stage);
    ASSERT_EQ(ZONE_FRUIT_BOWL, item.zone);
    ASSERT_EQ(5, item.ethylene_production);
    ASSERT_EQ(1, item.chilling_sensitive);
    PASS();
}

TEST profile_defaults_identify_leafy_greens(void) {
    ProduceItem item;
    char err[128];
    ASSERT(ethyleno_csv_parse_line("Spinach,leafy greens,1,peak,2,counter", &item, err, sizeof(err)));
    ASSERT_EQ(0, item.ethylene_production);
    ASSERT_EQ(5, item.ethylene_sensitivity);
    ASSERT(strstr(item.humidity_pref, "high") != NULL);
    ASSERT(ethyleno_csv_parse_line("Kale,leafy greens,1,peak,2,counter", &item, err, sizeof(err)));
    ASSERT_EQ(0, item.ethylene_production);
    ASSERT_EQ(5, item.ethylene_sensitivity);
    PASS();
}

TEST urgency_prioritizes_mold_over_use(void) {
    ProduceItem item;
    char err[128];
    ASSERT(ethyleno_csv_parse_line("Berries,berries,1,mold observed,3,refrigerator shelf,0,1,refrigerator,vented,no,yes,no,today", &item, err, sizeof(err)));
    ASSERT_EQ(10, ethyleno_item_urgency(&item));
    PASS();
}

TEST urgency_scores_peak_bruised_tomatoes(void) {
    ProduceItem item;
    char err[128];
    ASSERT(ethyleno_csv_parse_line("Tomatoes,fruit,5,bruised,5,counter", &item, err, sizeof(err)));
    ASSERT(ethyleno_item_urgency(&item) >= 6);
    PASS();
}

TEST conflict_detects_banana_and_spinach_same_bowl(void) {
    ProduceItem banana, spinach;
    char err[128];
    ASSERT(ethyleno_csv_parse_line("Bananas,fruit,6,near-peak,4,bowl with other fruit", &banana, err, sizeof(err)));
    ASSERT(ethyleno_csv_parse_line("Spinach,leafy greens,1,peak,3,bowl with other fruit", &spinach, err, sizeof(err)));
    ASSERT(ethyleno_pair_conflict_score(&banana, &spinach) >= 6);
    PASS();
}

TEST conflict_detects_onion_potato_pantry_rule(void) {
    ProduceItem onion, potato;
    char err[128];
    ASSERT(ethyleno_csv_parse_line("Onions,allium,3,firm,12,dark pantry", &onion, err, sizeof(err)));
    ASSERT(ethyleno_csv_parse_line("Potatoes,tuber,4,firm,14,dark pantry", &potato, err, sizeof(err)));
    ASSERT(ethyleno_pair_conflict_score(&onion, &potato) >= 6);
    PASS();
}

TEST acceleration_identifies_firm_avocado_near_banana(void) {
    ProduceItem banana, avocado;
    char err[128];
    ASSERT(ethyleno_csv_parse_line("Bananas,fruit,6,near-peak,4,counter", &banana, err, sizeof(err)));
    ASSERT(ethyleno_csv_parse_line("Avocados,fruit,3,firm,2,counter", &avocado, err, sizeof(err)));
    ASSERT(ethyleno_can_accelerate(&banana, &avocado));
    PASS();
}

TEST analyze_sample_has_real_recommendations(void) {
    Inventory inv = ethyleno_sample_inventory();
    Analysis analysis;
    ethyleno_analyze(&inv, &analysis);
    ASSERT(inv.count >= 10);
    ASSERT(analysis.rec_count >= 8);
    ASSERT(analysis.urgent_count >= 2);
    ASSERT(analysis.conflict_count >= 1);
    PASS();
}

TEST load_csv_with_header_from_file(void) {
    FILE *f = fopen("test_inventory.csv", "w");
    Inventory inv;
    char err[128];
    ASSERT(f != NULL);
    fprintf(f, "name,category,quantity,stage,days_held,zone\n");
    fprintf(f, "Bananas,fruit,6,near-peak,4,bowl with other fruit\n");
    fprintf(f, "Spinach,leafy greens,1,peak,3,bowl with other fruit\n");
    fclose(f);
    ASSERT(ethyleno_load_csv("test_inventory.csv", &inv, err, sizeof(err)));
    ASSERT_EQ(2, (int)inv.count);
    remove("test_inventory.csv");
    PASS();
}

TEST analyze_adds_humidity_and_ventilation_guidance(void) {
    Inventory inv;
    Analysis analysis;
    char err[128];
    int saw_humid = 0, saw_vent = 0;
    size_t i;
    memset(&inv, 0, sizeof(inv));
    ASSERT(ethyleno_csv_parse_line("Basil,herb,1,wilted,2,refrigerator shelf", &inv.items[inv.count++], err, sizeof(err)));
    ASSERT(ethyleno_csv_parse_line("Strawberries,berries,1,near-peak,2,sealed bag", &inv.items[inv.count++], err, sizeof(err)));
    ethyleno_analyze(&inv, &analysis);
    for (i = 0; i < analysis.rec_count; i++) {
        if (analysis.recs[i].action == ACTION_HUMIDIFY) saw_humid = 1;
        if (analysis.recs[i].action == ACTION_VENTILATE) saw_vent = 1;
    }
    ASSERT(saw_humid);
    ASSERT(saw_vent);
    PASS();
}

SUITE(ethyleno_suite) {
    RUN_TEST(parse_stage_variants);
    RUN_TEST(parse_zone_variants);
    RUN_TEST(csv_parse_required_and_optional_columns);
    RUN_TEST(profile_defaults_identify_leafy_greens);
    RUN_TEST(urgency_prioritizes_mold_over_use);
    RUN_TEST(urgency_scores_peak_bruised_tomatoes);
    RUN_TEST(conflict_detects_banana_and_spinach_same_bowl);
    RUN_TEST(conflict_detects_onion_potato_pantry_rule);
    RUN_TEST(acceleration_identifies_firm_avocado_near_banana);
    RUN_TEST(analyze_sample_has_real_recommendations);
    RUN_TEST(load_csv_with_header_from_file);
    RUN_TEST(analyze_adds_humidity_and_ventilation_guidance);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
    GREATEST_MAIN_BEGIN();
    RUN_SUITE(ethyleno_suite);
    GREATEST_MAIN_END();
}
