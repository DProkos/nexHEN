// SPDX-License-Identifier: GPL-3.0-or-later
// c++ -std=c++17 tests/fgng.cpp -o /tmp/fgng-test && /tmp/fgng-test

#include "../source/common/headers/fgng.h"
#include <assert.h>

int main() {
  FgngStatus status;
  const auto sample = [&](int app, int second, int flips, const char *rates,
                          const char *state = "running") {
    char text[256];
    snprintf(text, sizeof(text),
             "version=1.0.0\nstate=%s\nflips_seen=%d\ngame_fps=%s", state,
             flips, rates);
    return status.sample(app, second, text);
  };

  const char *twice = "59.8 shown_fps=119.5\n";
  const char *triple = "39.8 shown_fps=119.5\n";

  // A file left behind by another session must never establish a reading.
  assert(!sample(1, 1, 100, twice).shown);
  assert(!sample(1, 2, 100, twice).shown);
  auto fps = sample(1, 3, 220, twice);
  assert(fps.shown == 119.5f && fps.native == 59.8f);
  assert(sample(1, 4, 220, twice).native == 59.8f);
  fps = sample(1, 6, 330, "47.9 shown_fps=95.7\n");
  assert(fps.shown == 95.7f && fps.native == 47.9f);
  fps = sample(1, 8, 410, triple);
  assert(fps.shown == 119.5f && fps.native == 39.8f);

  assert(!sample(2, 9, 510, triple).shown);
  assert(sample(2, 10, 550, triple).shown);
  assert(!sample(2, 11, 10, twice).shown);
  assert(sample(2, 12, 70, twice).shown);
  assert(sample(2, 16, 70, twice).shown);
  assert(!sample(2, 18, 70, twice).shown);
  assert(sample(2, 19, 100, twice).shown);
  assert(!sample(2, 60, 180, twice).shown);
  assert(!sample(2, 61, 240, twice, "paused").shown);
  assert(!sample(2, 62, 300, twice).shown);
  assert(!sample(2, 63, 360, twice, "unlocked").shown);
  assert(
      !status.sample(2, 64, "version=1.0.0\nstate=waiting-for-game\n").shown);
  assert(!status.sample(2, 65, "").shown);

  const char *invalid[] = {"0.0 shown_fps=60.0\n",
                           "59.8 shown_fps=59.8\n",
                           "60.0 shown_fps=30.0\n",
                           "35.0 shown_fps=245.1\n",
                           "nan shown_fps=60.0\n",
                           "40.0 shown_fps=inf\n",
                           "39.8 shown_fps=11",
                           "59.8 shown_fps=119.5x\n",
                           "59.8\n",
                           "bad\n"};
  for (const char *rates : invalid) {
    status = {};
    assert(!sample(1, 1, 30, twice).shown);
    assert(!sample(1, 2, 60, rates).shown);
    assert(!sample(1, 3, 90, twice).shown);
  }
}
