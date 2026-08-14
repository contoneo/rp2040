#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "M_potentiometer.hpp"

// The reading is quantized into equal buckets, so the only place a steady wiper
// can flip between two levels is within a few counts of a bucket edge. HYST is
// the deadband the reading must clear past that edge before a new level is
// accepted, which kills the jitter without costing a sample of latency.
static constexpr int ADC_RANGE   = 4096;
static constexpr int LEVELS      = 9;
static constexpr int DEAD_ZONE   = 500;                        // saturates to 1 / 9
static constexpr int USABLE_LO   = DEAD_ZONE;                  // 500
static constexpr int USABLE_SPAN = ADC_RANGE - 2 * DEAD_ZONE;  // 3096
static constexpr int STEP        = USABLE_SPAN / LEVELS;       // 344
static constexpr int HYST        = STEP / 4;                   // 86
static constexpr int OVERSAMPLE  = 16;

// Keeps level_of() and edge_below() agreeing on where every bucket starts.
static_assert(STEP * LEVELS == USABLE_SPAN,
              "DEAD_ZONE must leave a span divisible by LEVELS");

static int level_of(int raw) {
  if (raw < USABLE_LO) return 1;                          // bottom saturation
  if (raw >= USABLE_LO + USABLE_SPAN) return LEVELS;      // top saturation
  return 1 + ((raw - USABLE_LO) * LEVELS) / USABLE_SPAN;
}

// First raw count belonging to level `l` — i.e. the boundary between l-1 and l.
static int edge_below(int l) { return USABLE_LO + (l - 1) * STEP; }

M_potentiometer::M_potentiometer(int potPin) : set_pot(0) {
  adc_init();
  adc_gpio_init(potPin);
  adc_select_input(potPin - 26);
}

int M_potentiometer::get_pot_value(){
  int raw = 0;
  for (int i = 0; i < OVERSAMPLE; i++) raw += adc_read();
  raw /= OVERSAMPLE;

  int candidate = level_of(raw);
  if (set_pot == 0) {  // first sample: nothing to hold on to yet
    set_pot = candidate;
    return set_pot;
  }
  if (candidate == set_pot) return 0;

  // Accept the change only once raw is clear of the boundary by HYST.
  if (candidate > set_pot && raw <  edge_below(set_pot + 1) + HYST) return 0;
  if (candidate < set_pot && raw >= edge_below(set_pot)     - HYST) return 0;

  set_pot = candidate;
  return set_pot;
}
