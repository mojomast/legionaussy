# Legiona C Library Recipe

This project was adapted from a household water-safety PWA concept into the required tournament slot: C library.

## Build

```bash
make
```

## Test

```bash
make test
```

## Smoke test

```bash
./legiona --help
./legiona --demo
```

## Primary artifacts

- `legiona.h` public API
- `legiona.c` deterministic scoring and recommendation engine
- `liblegiona.a` static library
- `main.c` thin demo wrapper
- `test_legiona.c` Greatest test suite
