// Pantalla de inicio: la palabra BLOQUES se arma con ladrillos de la biblioteca, que caen fila a fila. Sin SDL ni GL.
#pragma once
#include <string>
#include <vector>
#include "mundo.h"
namespace bl {
struct Intro {
  struct Bloque { int forma; quat q; vec3 t, rgb; float cae; int letra, x, z, fila, an, fo; };  // cae: instante en que empieza a caer; celda, ancho y fondo en studs
  static constexpr float VUELO = .42f, PAUSA = .75f, TELON = .55f;
  std::vector<Bloque> b; float fin = 0;  // fin: cuando se posa el último
  static const std::vector<std::string>& formas() { static const std::vector<std::string> F{"ladrillo 2 1", "ladrillo 2 2", "ladrillo 3 1", "ladrillo 4 2"}; return F; }
  void armar() {
    // de arriba abajo; cada tramo se apoya en la fila de debajo, así que las letras podrían montarse de verdad
    static const std::vector<std::vector<std::string>> L{{"####.", "##.##", "##.##", "####.", "##.##", "##.##", "####."}, {"##..", "##..", "##..", "##..", "##..", "##..", "####"}, {".###.", "##.##", "##.##", "##.##", "##.##", "##.##", ".###."}, {".###..", "##.##.", "##.##.", "##.##.", "##.##.", "##.##.", ".#####"},
      {"##.##", "##.##", "##.##", "##.##", "##.##", "##.##", ".###."}, {"####", "##..", "##..", "###.", "##..", "##..", "####"}, {".####", "##...", "##...", ".###.", "...##", "...##", "####."}};
    static const vec3 C[7] = {{.75f, .03f, .03f}, {.98f, .77f, .04f}, {.10f, .35f, .70f}, {.03f, .52f, .20f}, {.90f, .45f, .08f}, {.30f, .70f, .85f}, {.75f, .03f, .03f}};
    b.clear(); fin = 0; int tot = -1; for (auto& l : L) tot += (int)l[0].size() + 1; int x0 = 0; unsigned r = 11;
    for (int k = 0; k < 7; k++) { int n = (int)L[k].size();
      for (int f = 0; f < n; f++) { const std::string& s = L[k][n - 1 - f];
        for (int i = 0; i < (int)s.size();) { if (s[i] != '#') { i++; continue; } int j = i; while (j < (int)s.size() && s[j] == '#') j++;
          while (i < j) { int an = j - i >= 4 ? 4 : j - i; auto pon = [&](int fo, quat q, int z, int fondo) { r = r * 1664525 + 1013904223; Bloque B{fo, q, {(x0 + i + an / 2.f - tot / 2.f) * 20, f * 24.f, fondo == 2 ? 0 : z * 20 - 10.f}, C[k], .25f + f * .19f + k * .075f + (r >> 24) / 255.f * .07f, k, x0 + i, z, f, an, fondo}; fin = fmaxf(fin, B.cae + VUELO); b.push_back(B); };
            if (an == 3) { pon(2, {}, 0, 1); pon(2, {}, 1, 1); } else pon(an == 4 ? 3 : an == 2 ? 1 : 0, an == 1 ? quat::axis_angle({0, 1, 0}, PI / 2) : quat{}, 0, 2);
            i += an; } } }
      x0 += (int)L[k][0].size() + 1; }
  }
  static Pose pose(const Bloque& B, float t) {  // caída con gravedad, un rebote corto y la inclinación que se endereza al posarse
    float u = (t - B.cae) / VUELO; if (u >= 1.35f) return {B.q, B.t}; if (u <= 0) return {B.q, B.t + vec3(0, 5000, 0)};
    float h, g; if (u < 1) { h = 620 * (1 - u * u); g = 1 - u; } else { float w = (u - 1) / .35f; h = 7 * 4 * w * (1 - w); g = 0; }
    float s = (B.letra + B.fila) % 2 ? 1.f : -1.f; return {norma(quat::axis_angle({0, 0, 1}, s * g * .55f) * quat::axis_angle({1, 0, 0}, g * .35f) * B.q), B.t + vec3(s * g * 26, h, 0)};
  }
};
}
