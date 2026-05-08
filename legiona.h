#ifndef LEGIONA_H
#define LEGIONA_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define LEGIONA_NAME_MAX 64
#define LEGIONA_REASON_MAX 256
#define LEGIONA_RECOMMENDATION_MAX 512
#define LEGIONA_MAX_FIXTURES 32
#define LEGIONA_MAX_CARDS 32

typedef enum {
    LEGIONA_PROPERTY_HOME,
    LEGIONA_PROPERTY_APARTMENT,
    LEGIONA_PROPERTY_RENTAL,
    LEGIONA_PROPERTY_CABIN,
    LEGIONA_PROPERTY_RV,
    LEGIONA_PROPERTY_SMALL_OFFICE
} LegionaPropertyType;

typedef enum {
    LEGIONA_FIXTURE_SINK,
    LEGIONA_FIXTURE_SHOWER,
    LEGIONA_FIXTURE_TUB,
    LEGIONA_FIXTURE_REFRIGERATOR_LINE,
    LEGIONA_FIXTURE_HUMIDIFIER,
    LEGIONA_FIXTURE_MISTER,
    LEGIONA_FIXTURE_FOUNTAIN,
    LEGIONA_FIXTURE_HOT_TUB,
    LEGIONA_FIXTURE_HOSE_BIBB,
    LEGIONA_FIXTURE_WATER_HEATER,
    LEGIONA_FIXTURE_OTHER
} LegionaFixtureType;

typedef enum {
    LEGIONA_USE_DAILY,
    LEGIONA_USE_WEEKLY,
    LEGIONA_USE_MONTHLY,
    LEGIONA_USE_SEASONAL,
    LEGIONA_USE_UNKNOWN,
    LEGIONA_USE_RECENTLY_UNUSED,
    LEGIONA_USE_CAPPED_OR_ABANDONED
} LegionaUseFrequency;

typedef enum {
    LEGIONA_AEROSOL_NONE,
    LEGIONA_AEROSOL_LOW,
    LEGIONA_AEROSOL_MODERATE,
    LEGIONA_AEROSOL_HIGH
} LegionaAerosolClass;

typedef enum {
    LEGIONA_TEMP_COLD,
    LEGIONA_TEMP_MIXED,
    LEGIONA_TEMP_WARM_NOT_HOT,
    LEGIONA_TEMP_HOT,
    LEGIONA_TEMP_UNKNOWN
} LegionaTemperatureContext;

typedef enum {
    LEGIONA_CLUE_NONE,
    LEGIONA_CLUE_LIGHT_SCALE,
    LEGIONA_CLUE_HEAVY_SCALE_OR_SEDIMENT,
    LEGIONA_CLUE_BIOFILM_OR_SLIME,
    LEGIONA_CLUE_UNKNOWN
} LegionaScaleBiofilmClue;

typedef enum {
    LEGIONA_FILTER_NONE,
    LEGIONA_FILTER_CURRENT,
    LEGIONA_FILTER_OLD,
    LEGIONA_FILTER_UNKNOWN
} LegionaFilterStatus;

typedef enum {
    LEGIONA_ACTION_NORMAL_USE,
    LEGIONA_ACTION_FLUSH_BEFORE_USE,
    LEGIONA_ACTION_MAINTAIN_AND_FLUSH,
    LEGIONA_ACTION_AVOID_AEROSOL_UNTIL_ADDRESSED,
    LEGIONA_ACTION_CALL_PROFESSIONAL
} LegionaAction;

typedef struct {
    char name[LEGIONA_NAME_MAX];
    LegionaFixtureType type;
    LegionaUseFrequency use_frequency;
    LegionaAerosolClass aerosol_class;
    LegionaTemperatureContext temperature;
    LegionaScaleBiofilmClue scale_clue;
    LegionaFilterStatus filter_status;
    int days_unused;
    int indoor;
    int poor_ventilation;
    int low_flow_branch;
    int dead_leg_or_capped;
    int recently_remodeled_or_reconnected;
    int hot_tub_maintenance_uncertain;
    int can_flush_safely;
} LegionaFixture;

typedef struct {
    LegionaPropertyType property_type;
    int days_away;
    int turnover_between_guests;
    int seasonal_opening;
    int utility_interruption;
    int public_health_notice;
    int known_exposure_or_symptoms;
    int multi_unit_system_issue;
    int sensitive_occupants;
    int burn_risk_occupants;
    int mobility_limits;
    int heater_setpoint_f; /* 0 if unknown */
} LegionaContext;

typedef struct {
    char fixture_name[LEGIONA_NAME_MAX];
    LegionaAction action;
    int stagnation_score;
    int growth_score;
    int exposure_score;
    int total_score;
    int hard_stop;
    char reason[LEGIONA_REASON_MAX];
    char recommendation[LEGIONA_RECOMMENDATION_MAX];
} LegionaCard;

typedef struct {
    LegionaCard cards[LEGIONA_MAX_CARDS];
    size_t card_count;
    int property_hard_stop;
    int highest_total_score;
    int flush_task_count;
    int professional_boundary_count;
    int aerosol_avoid_count;
    char summary[LEGIONA_RECOMMENDATION_MAX];
} LegionaReport;

const char *legiona_action_label(LegionaAction action);
const char *legiona_fixture_type_label(LegionaFixtureType type);
LegionaFixture legiona_fixture_default(const char *name, LegionaFixtureType type);
LegionaContext legiona_context_default(LegionaPropertyType property_type);
int legiona_stagnation_score(const LegionaFixture *fixture, const LegionaContext *context);
int legiona_growth_score(const LegionaFixture *fixture, const LegionaContext *context);
int legiona_exposure_score(const LegionaFixture *fixture, const LegionaContext *context);
int legiona_fixture_hard_stop(const LegionaFixture *fixture, const LegionaContext *context);
LegionaCard legiona_analyze_fixture(const LegionaFixture *fixture, const LegionaContext *context);
LegionaReport legiona_analyze_property(const LegionaFixture *fixtures, size_t fixture_count, const LegionaContext *context);
int legiona_export_markdown(const LegionaReport *report, char *buffer, size_t buffer_size);
int legiona_professional_questions(const LegionaReport *report, char *buffer, size_t buffer_size);

#ifdef __cplusplus
}
#endif

#endif
