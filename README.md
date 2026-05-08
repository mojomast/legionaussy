# Legiona

Legiona is a small dependency-free C library for household premise-plumbing stagnation planning. It turns fixture-level evidence — disuse days, low-use branches, warm-not-hot water, scale/sediment clues, old or unknown filters, aerosolizing outlets, sensitive occupants, burn-risk tradeoffs, public-health notices, and multi-unit boundaries — into conservative water-safety action cards.

Legiona does **not** diagnose disease, test water, certify plumbing as safe, sanitize a building, or replace clinician, landlord, plumber, utility, or public-health guidance. It is a deterministic planning engine for ordinary households returning from travel, opening seasonal cabins, managing guest bathrooms, preparing for vulnerable visitors, or turning over small rentals.

## What the library provides

- Public C structs for properties, fixtures, water-use patterns, temperature context, filter status, and risk context.
- Pure scoring functions:
  - `legiona_stagnation_score()`
  - `legiona_growth_score()`
  - `legiona_exposure_score()`
- Fixture action-card generation with five action levels:
  - normal use
  - flush before use
  - maintain and flush
  - avoid aerosol until addressed
  - call professional/building manager
- Property-level reports that count flush tasks, aerosol-avoidance cards, and professional-boundary cards.
- Markdown export and professional handoff question generation.
- A tiny demo binary for smoke testing the library.

## Build

```bash
make
```

This builds:

- `liblegiona.a` — static library
- `legiona` — demo executable

## Test

```bash
make test
```

The test suite uses the bundled Greatest header and covers fixture creation, stagnation scoring, growth scoring, exposure scoring, hard stops, hot-tub uncertainty, public-health notices, property reports, Markdown export, professional questions, and buffer handling.

## Demo

```bash
./legiona --help
./legiona --demo
```

The demo creates a return-from-travel scenario with a guest shower, kitchen sink, refrigerator line, uncertain spa, vulnerable occupant, and low heater setpoint, then prints a Markdown water-stagnation safety card and professional handoff questions.

## Minimal API example

```c
#include "legiona.h"
#include <stdio.h>

int main(void) {
    LegionaContext ctx = legiona_context_default(LEGIONA_PROPERTY_HOME);
    ctx.days_away = 21;
    ctx.sensitive_occupants = 1;
    ctx.heater_setpoint_f = 120;

    LegionaFixture shower = legiona_fixture_default("Guest shower", LEGIONA_FIXTURE_SHOWER);
    shower.days_unused = 35;
    shower.use_frequency = LEGIONA_USE_MONTHLY;
    shower.temperature = LEGIONA_TEMP_WARM_NOT_HOT;
    shower.scale_clue = LEGIONA_CLUE_HEAVY_SCALE_OR_SEDIMENT;

    LegionaCard card = legiona_analyze_fixture(&shower, &ctx);
    printf("%s: %s\n%s\n", card.fixture_name, legiona_action_label(card.action), card.recommendation);
    return 0;
}
```

## Design notes

The original concept described a mobile PWA. This tournament slot required a **C library**, so Legiona extracts the deterministic engine and leaves persistence, browser UI, maps, and printable design to downstream applications. The C code is intentionally conservative, caller-owned, fixed-buffer, and dependency-free so it can be embedded in CLI tools, PWAs via native bindings, property-management systems, or offline inspection workflows.

## Safety boundary

Legiona is educational planning software. If anyone has symptoms, a known Legionella exposure, an active public-health notice, a hot tub/spa with uncertain maintenance, a multi-unit building system problem, or a fixture that cannot be flushed without aerosol/scald/fall hazards, the library routes to professional or public-health guidance rather than DIY reassurance.
