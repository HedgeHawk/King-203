// Host test helper: renders the composite to stdout as raw int16.
// render <mode 0|1> <radial> <dots> <a> <b> <level> <cal>
#include <cstdio>
#include <cstdlib>
#include "../signal_gen.h"
int main(int, char **v) {
  static CompositeGen g; g.begin();
  NavSignal s;
  s.mode = (NavMode)atoi(v[1]); s.radial = atof(v[2]); s.dots = atof(v[3]);
  s.toneA = atoi(v[4]); s.toneB = atoi(v[5]); s.level = atof(v[6]); s.calTone = atoi(v[7]);
  const Mix m = CompositeGen::makeMix(s, 2.97f, 1.0f, 0.0f);
  static int16_t buf[240];
  for (int i = 0; i < 400; i++) { g.render(m, buf, 240, 1); fwrite(buf, 2, 240, stdout); }  // 2 s
}
