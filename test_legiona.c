#include "greatest.h"
#include "legiona.h"

#include <string.h>

TEST default_shower_is_high_aerosol(void) {
    LegionaFixture f = legiona_fixture_default("guest shower", LEGIONA_FIXTURE_SHOWER);
    ASSERT_EQ(LEGIONA_AEROSOL_HIGH, f.aerosol_class);
    ASSERT_EQ(1, f.can_flush_safely);
    PASS();
}

TEST daily_sink_scores_low_stagnation(void) {
    LegionaContext c = legiona_context_default(LEGIONA_PROPERTY_HOME);
    LegionaFixture f = legiona_fixture_default("kitchen", LEGIONA_FIXTURE_SINK);
    ASSERT(legiona_stagnation_score(&f, &c) < 10);
    PASS();
}

TEST vacation_days_drive_stagnation_score(void) {
    LegionaContext c = legiona_context_default(LEGIONA_PROPERTY_HOME);
    c.days_away = 21;
    LegionaFixture f = legiona_fixture_default("sink", LEGIONA_FIXTURE_SINK);
    ASSERT(legiona_stagnation_score(&f, &c) >= 21);
    PASS();
}

TEST capped_dead_leg_is_high_stagnation(void) {
    LegionaContext c = legiona_context_default(LEGIONA_PROPERTY_HOME);
    LegionaFixture f = legiona_fixture_default("abandoned bar sink", LEGIONA_FIXTURE_SINK);
    f.use_frequency = LEGIONA_USE_CAPPED_OR_ABANDONED;
    f.dead_leg_or_capped = 1;
    ASSERT(legiona_stagnation_score(&f, &c) >= 60);
    PASS();
}

TEST warm_not_hot_and_low_heater_increase_growth(void) {
    LegionaContext c = legiona_context_default(LEGIONA_PROPERTY_HOME);
    c.heater_setpoint_f = 120;
    LegionaFixture f = legiona_fixture_default("guest shower", LEGIONA_FIXTURE_SHOWER);
    f.temperature = LEGIONA_TEMP_WARM_NOT_HOT;
    ASSERT(legiona_growth_score(&f, &c) >= 34);
    PASS();
}

TEST scale_and_unknown_filter_trigger_maintenance(void) {
    LegionaContext c = legiona_context_default(LEGIONA_PROPERTY_HOME);
    LegionaFixture f = legiona_fixture_default("fridge", LEGIONA_FIXTURE_REFRIGERATOR_LINE);
    f.filter_status = LEGIONA_FILTER_UNKNOWN;
    f.scale_clue = LEGIONA_CLUE_HEAVY_SCALE_OR_SEDIMENT;
    LegionaCard card = legiona_analyze_fixture(&f, &c);
    ASSERT_EQ(LEGIONA_ACTION_MAINTAIN_AND_FLUSH, card.action);
    ASSERT(strstr(card.recommendation, "Clean or replace") != NULL);
    PASS();
}

TEST sensitive_occupant_increases_exposure(void) {
    LegionaContext low = legiona_context_default(LEGIONA_PROPERTY_HOME);
    LegionaContext high = legiona_context_default(LEGIONA_PROPERTY_HOME);
    high.sensitive_occupants = 1;
    LegionaFixture f = legiona_fixture_default("shower", LEGIONA_FIXTURE_SHOWER);
    ASSERT(legiona_exposure_score(&f, &high) > legiona_exposure_score(&f, &low));
    PASS();
}

TEST high_aerosol_stagnant_fixture_gets_avoid_card(void) {
    LegionaContext c = legiona_context_default(LEGIONA_PROPERTY_HOME);
    c.days_away = 21;
    c.sensitive_occupants = 1;
    LegionaFixture f = legiona_fixture_default("guest shower", LEGIONA_FIXTURE_SHOWER);
    f.days_unused = 30;
    f.temperature = LEGIONA_TEMP_WARM_NOT_HOT;
    LegionaCard card = legiona_analyze_fixture(&f, &c);
    ASSERT_EQ(LEGIONA_ACTION_AVOID_AEROSOL_UNTIL_ADDRESSED, card.action);
    ASSERT(strstr(card.recommendation, "Avoid showering") != NULL);
    PASS();
}

TEST public_health_notice_is_hard_stop(void) {
    LegionaContext c = legiona_context_default(LEGIONA_PROPERTY_APARTMENT);
    c.public_health_notice = 1;
    LegionaFixture f = legiona_fixture_default("bath sink", LEGIONA_FIXTURE_SINK);
    LegionaCard card = legiona_analyze_fixture(&f, &c);
    ASSERT_EQ(1, card.hard_stop);
    ASSERT_EQ(LEGIONA_ACTION_CALL_PROFESSIONAL, card.action);
    ASSERT(strstr(card.recommendation, "public-health") != NULL);
    PASS();
}

TEST uncertain_hot_tub_is_hard_stop(void) {
    LegionaContext c = legiona_context_default(LEGIONA_PROPERTY_RENTAL);
    LegionaFixture f = legiona_fixture_default("spa", LEGIONA_FIXTURE_HOT_TUB);
    f.hot_tub_maintenance_uncertain = 1;
    LegionaCard card = legiona_analyze_fixture(&f, &c);
    ASSERT_EQ(LEGIONA_ACTION_CALL_PROFESSIONAL, card.action);
    ASSERT(strstr(card.recommendation, "Avoid hot-tub") != NULL);
    PASS();
}

TEST property_report_counts_cards_and_boundaries(void) {
    LegionaContext c = legiona_context_default(LEGIONA_PROPERTY_HOME);
    c.days_away = 21;
    c.sensitive_occupants = 1;
    LegionaFixture fixtures[3];
    fixtures[0] = legiona_fixture_default("guest shower", LEGIONA_FIXTURE_SHOWER);
    fixtures[0].days_unused = 30;
    fixtures[1] = legiona_fixture_default("kitchen sink", LEGIONA_FIXTURE_SINK);
    fixtures[2] = legiona_fixture_default("spa", LEGIONA_FIXTURE_HOT_TUB);
    fixtures[2].hot_tub_maintenance_uncertain = 1;
    LegionaReport report = legiona_analyze_property(fixtures, 3, &c);
    ASSERT_EQ(3, report.card_count);
    ASSERT_EQ(1, report.professional_boundary_count);
    ASSERT(report.flush_task_count >= 1);
    PASS();
}

TEST markdown_export_contains_disclaimer_and_fixture(void) {
    LegionaContext c = legiona_context_default(LEGIONA_PROPERTY_HOME);
    LegionaFixture f = legiona_fixture_default("Guest shower", LEGIONA_FIXTURE_SHOWER);
    LegionaReport report = legiona_analyze_property(&f, 1, &c);
    char buffer[4096];
    int n = legiona_export_markdown(&report, buffer, sizeof(buffer));
    ASSERT(n > 0);
    ASSERT(strstr(buffer, "Guest shower") != NULL);
    ASSERT(strstr(buffer, "never diagnoses") != NULL || strstr(buffer, "not medical advice") != NULL);
    PASS();
}

TEST professional_questions_include_heater_and_system_boundary(void) {
    LegionaReport report;
    memset(&report, 0, sizeof(report));
    report.flush_task_count = 4;
    char buffer[2048];
    int n = legiona_professional_questions(&report, buffer, sizeof(buffer));
    ASSERT(n > 0);
    ASSERT(strstr(buffer, "heater temperature") != NULL);
    ASSERT(strstr(buffer, "system-level") != NULL);
    PASS();
}

TEST buffer_too_small_fails_markdown_export(void) {
    LegionaContext c = legiona_context_default(LEGIONA_PROPERTY_HOME);
    LegionaFixture f = legiona_fixture_default("Guest shower", LEGIONA_FIXTURE_SHOWER);
    LegionaReport report = legiona_analyze_property(&f, 1, &c);
    char tiny[8];
    ASSERT_EQ(-1, legiona_export_markdown(&report, tiny, sizeof(tiny)));
    PASS();
}

SUITE(the_suite) {
    RUN_TEST(default_shower_is_high_aerosol);
    RUN_TEST(daily_sink_scores_low_stagnation);
    RUN_TEST(vacation_days_drive_stagnation_score);
    RUN_TEST(capped_dead_leg_is_high_stagnation);
    RUN_TEST(warm_not_hot_and_low_heater_increase_growth);
    RUN_TEST(scale_and_unknown_filter_trigger_maintenance);
    RUN_TEST(sensitive_occupant_increases_exposure);
    RUN_TEST(high_aerosol_stagnant_fixture_gets_avoid_card);
    RUN_TEST(public_health_notice_is_hard_stop);
    RUN_TEST(uncertain_hot_tub_is_hard_stop);
    RUN_TEST(property_report_counts_cards_and_boundaries);
    RUN_TEST(markdown_export_contains_disclaimer_and_fixture);
    RUN_TEST(professional_questions_include_heater_and_system_boundary);
    RUN_TEST(buffer_too_small_fails_markdown_export);
}

GREATEST_MAIN_DEFS();

int main(int argc, char **argv) {
    GREATEST_MAIN_BEGIN();
    RUN_SUITE(the_suite);
    GREATEST_MAIN_END();
}
