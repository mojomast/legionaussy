#include "legiona.h"

#include <stdio.h>
#include <string.h>

static void print_help(const char *argv0) {
    printf("Legiona — C library demo for household premise-plumbing stagnation safety\n");
    printf("Usage: %s [--help|--demo]\n", argv0);
    printf("The library exposes deterministic fixture scoring, action cards, Markdown export, and professional handoff questions.\n");
}

static int run_demo(void) {
    LegionaContext ctx = legiona_context_default(LEGIONA_PROPERTY_HOME);
    ctx.days_away = 21;
    ctx.sensitive_occupants = 1;
    ctx.burn_risk_occupants = 1;
    ctx.heater_setpoint_f = 120;

    LegionaFixture fixtures[4];
    fixtures[0] = legiona_fixture_default("Guest shower", LEGIONA_FIXTURE_SHOWER);
    fixtures[0].days_unused = 35;
    fixtures[0].use_frequency = LEGIONA_USE_MONTHLY;
    fixtures[0].temperature = LEGIONA_TEMP_WARM_NOT_HOT;
    fixtures[0].scale_clue = LEGIONA_CLUE_HEAVY_SCALE_OR_SEDIMENT;
    fixtures[0].poor_ventilation = 1;

    fixtures[1] = legiona_fixture_default("Kitchen sink", LEGIONA_FIXTURE_SINK);
    fixtures[1].days_unused = 21;
    fixtures[1].use_frequency = LEGIONA_USE_DAILY;

    fixtures[2] = legiona_fixture_default("Refrigerator line", LEGIONA_FIXTURE_REFRIGERATOR_LINE);
    fixtures[2].days_unused = 21;
    fixtures[2].use_frequency = LEGIONA_USE_UNKNOWN;
    fixtures[2].filter_status = LEGIONA_FILTER_UNKNOWN;
    fixtures[2].aerosol_class = LEGIONA_AEROSOL_LOW;

    fixtures[3] = legiona_fixture_default("Spa", LEGIONA_FIXTURE_HOT_TUB);
    fixtures[3].days_unused = 21;
    fixtures[3].hot_tub_maintenance_uncertain = 1;

    LegionaReport report = legiona_analyze_property(fixtures, 4, &ctx);
    char markdown[8192];
    if (legiona_export_markdown(&report, markdown, sizeof(markdown)) < 0) {
        fprintf(stderr, "failed to export report\n");
        return 1;
    }
    puts(markdown);

    char questions[2048];
    if (legiona_professional_questions(&report, questions, sizeof(questions)) > 0) {
        puts(questions);
    }
    return 0;
}

int main(int argc, char **argv) {
    if (argc > 1 && (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0)) {
        print_help(argv[0]);
        return 0;
    }
    if (argc > 1 && strcmp(argv[1], "--demo") != 0) {
        fprintf(stderr, "unknown option: %s\n", argv[1]);
        print_help(argv[0]);
        return 2;
    }
    return run_demo();
}
