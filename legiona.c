#include "legiona.h"

#include <stdio.h>
#include <string.h>

static void copy_text(char *dst, size_t n, const char *src) {
    if (n == 0) return;
    if (!src) src = "";
    snprintf(dst, n, "%s", src);
}

const char *legiona_action_label(LegionaAction action) {
    switch (action) {
        case LEGIONA_ACTION_NORMAL_USE: return "normal use";
        case LEGIONA_ACTION_FLUSH_BEFORE_USE: return "flush before use";
        case LEGIONA_ACTION_MAINTAIN_AND_FLUSH: return "maintain and flush";
        case LEGIONA_ACTION_AVOID_AEROSOL_UNTIL_ADDRESSED: return "avoid aerosol until addressed";
        case LEGIONA_ACTION_CALL_PROFESSIONAL: return "call professional/building manager";
        default: return "unknown";
    }
}

const char *legiona_fixture_type_label(LegionaFixtureType type) {
    switch (type) {
        case LEGIONA_FIXTURE_SINK: return "sink";
        case LEGIONA_FIXTURE_SHOWER: return "shower";
        case LEGIONA_FIXTURE_TUB: return "tub";
        case LEGIONA_FIXTURE_REFRIGERATOR_LINE: return "refrigerator line";
        case LEGIONA_FIXTURE_HUMIDIFIER: return "humidifier";
        case LEGIONA_FIXTURE_MISTER: return "mister";
        case LEGIONA_FIXTURE_FOUNTAIN: return "decorative fountain";
        case LEGIONA_FIXTURE_HOT_TUB: return "hot tub/spa";
        case LEGIONA_FIXTURE_HOSE_BIBB: return "hose bibb";
        case LEGIONA_FIXTURE_WATER_HEATER: return "water heater";
        default: return "other fixture";
    }
}

LegionaFixture legiona_fixture_default(const char *name, LegionaFixtureType type) {
    LegionaFixture f;
    memset(&f, 0, sizeof(f));
    copy_text(f.name, sizeof(f.name), name ? name : "fixture");
    f.type = type;
    f.use_frequency = LEGIONA_USE_DAILY;
    f.aerosol_class = LEGIONA_AEROSOL_LOW;
    f.temperature = LEGIONA_TEMP_MIXED;
    f.scale_clue = LEGIONA_CLUE_NONE;
    f.filter_status = LEGIONA_FILTER_NONE;
    f.days_unused = 0;
    f.indoor = 1;
    f.can_flush_safely = 1;
    if (type == LEGIONA_FIXTURE_SHOWER || type == LEGIONA_FIXTURE_HOT_TUB || type == LEGIONA_FIXTURE_MISTER || type == LEGIONA_FIXTURE_HUMIDIFIER) {
        f.aerosol_class = LEGIONA_AEROSOL_HIGH;
    }
    if (type == LEGIONA_FIXTURE_HOT_TUB) {
        f.temperature = LEGIONA_TEMP_WARM_NOT_HOT;
    }
    return f;
}

LegionaContext legiona_context_default(LegionaPropertyType property_type) {
    LegionaContext c;
    memset(&c, 0, sizeof(c));
    c.property_type = property_type;
    c.heater_setpoint_f = 0;
    return c;
}

static int frequency_points(LegionaUseFrequency f) {
    switch (f) {
        case LEGIONA_USE_DAILY: return 0;
        case LEGIONA_USE_WEEKLY: return 6;
        case LEGIONA_USE_MONTHLY: return 14;
        case LEGIONA_USE_SEASONAL: return 24;
        case LEGIONA_USE_UNKNOWN: return 18;
        case LEGIONA_USE_RECENTLY_UNUSED: return 20;
        case LEGIONA_USE_CAPPED_OR_ABANDONED: return 35;
        default: return 0;
    }
}

int legiona_stagnation_score(const LegionaFixture *fixture, const LegionaContext *context) {
    if (!fixture || !context) return 0;
    int days = fixture->days_unused;
    if (context->days_away > days) days = context->days_away;
    int score = days;
    if (score > 45) score = 45;
    score += frequency_points(fixture->use_frequency);
    if (fixture->low_flow_branch) score += 8;
    if (fixture->dead_leg_or_capped) score += 25;
    if (fixture->recently_remodeled_or_reconnected) score += 10;
    if (context->turnover_between_guests) score += 8;
    if (context->seasonal_opening) score += 15;
    if (context->utility_interruption) score += 12;
    return score;
}

int legiona_growth_score(const LegionaFixture *fixture, const LegionaContext *context) {
    if (!fixture || !context) return 0;
    int score = 0;
    switch (fixture->temperature) {
        case LEGIONA_TEMP_COLD: score += 0; break;
        case LEGIONA_TEMP_MIXED: score += 8; break;
        case LEGIONA_TEMP_WARM_NOT_HOT: score += 22; break;
        case LEGIONA_TEMP_HOT: score += 4; break;
        case LEGIONA_TEMP_UNKNOWN: score += 14; break;
    }
    if (context->heater_setpoint_f > 0 && context->heater_setpoint_f < 130) score += 12;
    if (context->heater_setpoint_f == 0 && (fixture->temperature == LEGIONA_TEMP_MIXED || fixture->temperature == LEGIONA_TEMP_UNKNOWN)) score += 6;
    switch (fixture->scale_clue) {
        case LEGIONA_CLUE_NONE: break;
        case LEGIONA_CLUE_LIGHT_SCALE: score += 6; break;
        case LEGIONA_CLUE_HEAVY_SCALE_OR_SEDIMENT: score += 14; break;
        case LEGIONA_CLUE_BIOFILM_OR_SLIME: score += 18; break;
        case LEGIONA_CLUE_UNKNOWN: score += 8; break;
    }
    if (fixture->filter_status == LEGIONA_FILTER_OLD || fixture->filter_status == LEGIONA_FILTER_UNKNOWN) score += 10;
    if (fixture->days_unused >= 7 || context->days_away >= 7) score += 8; /* residual-loss proxy */
    return score;
}

int legiona_exposure_score(const LegionaFixture *fixture, const LegionaContext *context) {
    if (!fixture || !context) return 0;
    int score = 0;
    switch (fixture->aerosol_class) {
        case LEGIONA_AEROSOL_NONE: score += 0; break;
        case LEGIONA_AEROSOL_LOW: score += 4; break;
        case LEGIONA_AEROSOL_MODERATE: score += 12; break;
        case LEGIONA_AEROSOL_HIGH: score += 24; break;
    }
    if (fixture->indoor) score += 5;
    if (fixture->poor_ventilation) score += 8;
    if (context->sensitive_occupants) score += 18;
    if (context->mobility_limits) score += 5;
    return score;
}

int legiona_fixture_hard_stop(const LegionaFixture *fixture, const LegionaContext *context) {
    if (!fixture || !context) return 0;
    if (context->known_exposure_or_symptoms) return 1;
    if (context->public_health_notice) return 1;
    if (context->multi_unit_system_issue) return 1;
    if (fixture->hot_tub_maintenance_uncertain) return 1;
    if (!fixture->can_flush_safely) return 1;
    if (fixture->dead_leg_or_capped && fixture->aerosol_class >= LEGIONA_AEROSOL_MODERATE) return 1;
    return 0;
}

static void build_reason(const LegionaFixture *f, const LegionaContext *c, LegionaCard *card) {
    snprintf(card->reason, sizeof(card->reason),
             "Evidence: %d unused day(s), %s use pattern, %s, %s, %s occupants%s%s%s.",
             f->days_unused > c->days_away ? f->days_unused : c->days_away,
             f->use_frequency >= LEGIONA_USE_MONTHLY ? "low/uncertain" : "regular",
             f->aerosol_class >= LEGIONA_AEROSOL_MODERATE ? "aerosolizing fixture" : "low aerosol fixture",
             f->temperature == LEGIONA_TEMP_WARM_NOT_HOT || f->temperature == LEGIONA_TEMP_UNKNOWN ? "warm/unknown temperature" : "known temperature",
             c->sensitive_occupants ? "sensitive" : "standard-risk",
             f->scale_clue >= LEGIONA_CLUE_HEAVY_SCALE_OR_SEDIMENT ? ", scale/sediment clue" : "",
             f->filter_status == LEGIONA_FILTER_OLD || f->filter_status == LEGIONA_FILTER_UNKNOWN ? ", filter maintenance uncertain" : "",
             c->burn_risk_occupants ? ", burn-risk tradeoff" : "");
}

static void build_recommendation(const LegionaFixture *f, const LegionaContext *c, LegionaCard *card) {
    if (card->hard_stop) {
        if (f->hot_tub_maintenance_uncertain) {
            copy_text(card->recommendation, sizeof(card->recommendation), "Avoid hot-tub/spa or mist exposure until maintenance and disinfectant control are verified; contact the operator, landlord, or qualified professional.");
        } else if (c->public_health_notice || c->known_exposure_or_symptoms) {
            copy_text(card->recommendation, sizeof(card->recommendation), "Do not treat this as a DIY flushing problem; follow public-health/clinician guidance and prepare fixture history for the professional handoff.");
        } else if (c->multi_unit_system_issue) {
            copy_text(card->recommendation, sizeof(card->recommendation), "Escalate to the building manager or landlord because multi-unit water systems are outside a resident-only checklist.");
        } else {
            copy_text(card->recommendation, sizeof(card->recommendation), "Avoid normal use until safe flushing or professional review is possible; do not create aerosols or scald hazards.");
        }
        return;
    }
    if (card->action == LEGIONA_ACTION_NORMAL_USE) {
        copy_text(card->recommendation, sizeof(card->recommendation), "Normal use is reasonable; keep the fixture in routine flow and watch for recurring scale, odor, discoloration, or disuse.");
    } else if (card->action == LEGIONA_ACTION_FLUSH_BEFORE_USE) {
        copy_text(card->recommendation, sizeof(card->recommendation), "Flush before normal use with ventilation and splash/aerosol caution; start gently, avoid inhaling spray, and log completion.");
    } else if (card->action == LEGIONA_ACTION_MAINTAIN_AND_FLUSH) {
        copy_text(card->recommendation, sizeof(card->recommendation), "Clean or replace aerator/showerhead/filter per manufacturer guidance, then flush and document the fixture as restored to regular flow.");
    } else if (card->action == LEGIONA_ACTION_AVOID_AEROSOL_UNTIL_ADDRESSED) {
        copy_text(card->recommendation, sizeof(card->recommendation), "Avoid showering, misting, humidifying, or spraying from this fixture until flushing/maintenance is complete; use a low-aerosol alternative first.");
    } else {
        copy_text(card->recommendation, sizeof(card->recommendation), "Contact a plumber, landlord, building manager, utility, clinician, or public-health office with the generated questions.");
    }
    if (c->heater_setpoint_f > 0 && c->heater_setpoint_f < 130 && c->sensitive_occupants) {
        strncat(card->recommendation, " Heater temperature is a professional/scald-control question, not a casual app instruction.", sizeof(card->recommendation) - strlen(card->recommendation) - 1);
    }
}

LegionaCard legiona_analyze_fixture(const LegionaFixture *fixture, const LegionaContext *context) {
    LegionaCard card;
    memset(&card, 0, sizeof(card));
    if (!fixture || !context) {
        copy_text(card.fixture_name, sizeof(card.fixture_name), "invalid");
        card.action = LEGIONA_ACTION_CALL_PROFESSIONAL;
        copy_text(card.reason, sizeof(card.reason), "Invalid input.");
        copy_text(card.recommendation, sizeof(card.recommendation), "Provide a fixture and context.");
        return card;
    }
    copy_text(card.fixture_name, sizeof(card.fixture_name), fixture->name);
    card.stagnation_score = legiona_stagnation_score(fixture, context);
    card.growth_score = legiona_growth_score(fixture, context);
    card.exposure_score = legiona_exposure_score(fixture, context);
    card.total_score = card.stagnation_score + card.growth_score + card.exposure_score;
    card.hard_stop = legiona_fixture_hard_stop(fixture, context);

    if (card.hard_stop) {
        card.action = LEGIONA_ACTION_CALL_PROFESSIONAL;
    } else if (card.exposure_score >= 35 && (card.stagnation_score >= 25 || card.growth_score >= 25)) {
        card.action = LEGIONA_ACTION_AVOID_AEROSOL_UNTIL_ADDRESSED;
    } else if (fixture->scale_clue >= LEGIONA_CLUE_HEAVY_SCALE_OR_SEDIMENT || fixture->filter_status == LEGIONA_FILTER_OLD || fixture->filter_status == LEGIONA_FILTER_UNKNOWN) {
        card.action = LEGIONA_ACTION_MAINTAIN_AND_FLUSH;
    } else if (card.stagnation_score >= 20 || card.growth_score >= 30 || context->days_away >= 7) {
        card.action = LEGIONA_ACTION_FLUSH_BEFORE_USE;
    } else {
        card.action = LEGIONA_ACTION_NORMAL_USE;
    }
    build_reason(fixture, context, &card);
    build_recommendation(fixture, context, &card);
    return card;
}

LegionaReport legiona_analyze_property(const LegionaFixture *fixtures, size_t fixture_count, const LegionaContext *context) {
    LegionaReport report;
    memset(&report, 0, sizeof(report));
    if (!fixtures || !context) {
        copy_text(report.summary, sizeof(report.summary), "Invalid property analysis input.");
        return report;
    }
    size_t n = fixture_count < LEGIONA_MAX_CARDS ? fixture_count : LEGIONA_MAX_CARDS;
    for (size_t i = 0; i < n; ++i) {
        LegionaCard card = legiona_analyze_fixture(&fixtures[i], context);
        report.cards[report.card_count++] = card;
        if (card.total_score > report.highest_total_score) report.highest_total_score = card.total_score;
        if (card.hard_stop) report.property_hard_stop = 1;
        if (card.action == LEGIONA_ACTION_FLUSH_BEFORE_USE || card.action == LEGIONA_ACTION_MAINTAIN_AND_FLUSH || card.action == LEGIONA_ACTION_AVOID_AEROSOL_UNTIL_ADDRESSED) report.flush_task_count++;
        if (card.action == LEGIONA_ACTION_CALL_PROFESSIONAL) report.professional_boundary_count++;
        if (card.action == LEGIONA_ACTION_AVOID_AEROSOL_UNTIL_ADDRESSED) report.aerosol_avoid_count++;
    }
    snprintf(report.summary, sizeof(report.summary),
             "%zu fixture(s) analyzed; %d flush/maintenance task(s), %d aerosol avoidance card(s), %d professional boundary card(s). Legiona never diagnoses illness, tests water, or certifies plumbing as safe.",
             report.card_count, report.flush_task_count, report.aerosol_avoid_count, report.professional_boundary_count);
    return report;
}

int legiona_export_markdown(const LegionaReport *report, char *buffer, size_t buffer_size) {
    if (!report || !buffer || buffer_size == 0) return -1;
    size_t used = 0;
    int n = snprintf(buffer + used, buffer_size - used, "# Legiona Water-Stagnation Safety Card\n\n%s\n\n", report->summary);
    if (n < 0) return -1;
    used += (size_t)n;
    if (used >= buffer_size) return -1;
    for (size_t i = 0; i < report->card_count; ++i) {
        const LegionaCard *c = &report->cards[i];
        n = snprintf(buffer + used, buffer_size - used,
                     "## %s\n- Action: **%s**\n- Scores: stagnation %d, growth %d, exposure %d, total %d\n- Why: %s\n- Recommendation: %s\n\n",
                     c->fixture_name, legiona_action_label(c->action), c->stagnation_score, c->growth_score, c->exposure_score, c->total_score, c->reason, c->recommendation);
        if (n < 0) return -1;
        used += (size_t)n;
        if (used >= buffer_size) return -1;
    }
    n = snprintf(buffer + used, buffer_size - used, "_Conservative boundary: this library provides household planning support, not medical advice, water testing, sanitization certification, or a substitute for professional water-management guidance._\n");
    if (n < 0) return -1;
    used += (size_t)n;
    return used < buffer_size ? (int)used : -1;
}

int legiona_professional_questions(const LegionaReport *report, char *buffer, size_t buffer_size) {
    if (!report || !buffer || buffer_size == 0) return -1;
    int n = snprintf(buffer, buffer_size,
        "Professional handoff questions:\n"
        "1. Which low-use or capped branches need plumber/building-manager review?\n"
        "2. Are heater temperature and thermostatic mixing controls appropriate for vulnerable or burn-risk occupants?\n"
        "3. Which aerosolizing fixtures should be avoided until maintenance is verified?\n"
        "4. Do any public-health notices, symptoms, or known exposures require clinician/public-health guidance?\n"
        "5. Can resident-level flushing address these %d task(s), or is system-level action required?\n",
        report->flush_task_count);
    if (n < 0 || (size_t)n >= buffer_size) return -1;
    return n;
}
