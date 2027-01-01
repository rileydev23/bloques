// Arma los sets paso a paso con el motor de la app:  test_armado.exe [set...]   (sin nombres: todos los de sets/)
//  1) Cuentas: lo que piden los pasos es lo que trae la caja, y cada pieza se puede enganchar a otra distinta del set.
//  2) Posición real: con tests/armado/<set>.tsv se pone cada pieza donde dice el manual. No puede chocar, debe quedar unida y la app debe
//     ofrecer justo ese encaje al señalarlo. Al final todo es un solo conjunto y todos los pasos están completos.
//     Los <set>_<nombre>.tsv son conjuntos sueltos: lo delicado de un set grande, también en su posición real.
//  3) Sin ese archivo: cada pieza busca un encaje legal con lo ya puesto, en el orden del manual. Demuestra que piezas y conectores bastan
//     para montarlo todo sin choques, no que la forma final sea la del manual.
#include "../src/intro.h"
#include "../src/mundo.h"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <random>
#include <sstream>
using namespace bl; using std::string; using std::vector;
static string guarda; static int mal = 0; static bool medio = false;  // medio: probar también encajes a medio meter
#define FALLA(...) do { mal++; printf("  FALLA "); printf(__VA_ARGS__); puts(""); } while (0)
static vec3 eje(const string& s) {  // "+x", "-z"... o tres números con comas
  if (s.find(',') != string::npos) { vec3 v; sscanf(s.c_str(), "%f,%f,%f", &v.x, &v.y, &v.z); return normalize(v); }
  float v = s[0] == '-' ? -1.f : 1.f; return {s[1] == 'x' ? v : 0, s[1] == 'y' ? v : 0, s[1] == 'z' ? v : 0}; }
static quat marco(vec3 X, vec3 Y) {  // giro que lleva los ejes de la pieza a X, Y, X×Y
  vec3 Z = cross(X, Y); float m[3][3] = {{X.x, Y.x, Z.x}, {X.y, Y.y, Z.y}, {X.z, Y.z, Z.z}}, t = m[0][0] + m[1][1] + m[2][2]; quat q;
  if (t > 0) { float s = sqrtf(t + 1) * 2; q = {(m[2][1] - m[1][2]) / s, (m[0][2] - m[2][0]) / s, (m[1][0] - m[0][1]) / s, s / 4}; }
  else { int i = m[1][1] > m[0][0] ? 1 : 0; if (m[2][2] > m[i][i]) i = 2; int j = (i + 1) % 3, k = (i + 2) % 3; float s = sqrtf(m[i][i] - m[j][j] - m[k][k] + 1) * 2, v[3]; v[i] = s / 4; v[j] = (m[j][i] + m[i][j]) / s; v[k] = (m[k][i] + m[i][k]) / s; q = {v[0], v[1], v[2], (m[k][j] - m[j][k]) / s}; }
  return norma(q);
}
static bool par(int a, int b) { static const int M[][2] = {{STUD, ANTI}, {PIN, HOLE}, {AXLE, AXHOLE}, {AXLE, HOLE}, {BAR, BARHOLE}, {TUBE, TUBEHOLE}, {SCREW, SCREWHOLE}, {HINGE, HINGEHOLE}, {PERNO, HUECO}, {VIDRIO, RANURA}}; for (auto& m : M) if ((a == m[0] && b == m[1]) || (a == m[1] && b == m[0])) return true; return false; }
static bool punto(int t) { return t <= ANTI || t >= PERNO; }
static quat minrot(vec3 a, vec3 b) { float d = dot(a, b); if (d < -.9999f) { vec3 e = fabsf(a.y) < .9f ? vec3(0, 1, 0) : vec3(1, 0, 0); return quat::axis_angle(normalize(e - a * dot(a, e)), PI); } vec3 c = cross(a, b); return norma({c.x, c.y, c.z, 1 + d}); }
static const char* clave(Mundo& W, int i) { return W.formas[W.elems[W.piezas[i].elem].forma].clave.c_str(); }
static int saca(Mundo& W, int e) { for (size_t i = 0; i < W.piezas.size(); i++) if (W.piezas[i].elem == e && W.piezas[i].est == BOLSA) return (int)i; return -1; }

static void cuentas(Mundo& W, const string& s) {
  vector<int> n(W.elems.size()), b(W.elems.size()); for (auto& p : W.pasos) for (auto& [e, c] : p.piezas) n[e] += c; for (auto& p : W.piezas) b[p.elem]++;
  int dif = 0; for (size_t e = 0; e < n.size(); e++) { if (b[e] != W.elems[e].total) FALLA("%s: piezas.tsv trae %d y el inventario %d", W.elems[e].id.c_str(), b[e], W.elems[e].total); if (n[e] > b[e]) FALLA("%s: los pasos piden %d y hay %d", W.elems[e].id.c_str(), n[e], b[e]); dif += b[e] - n[e]; }
  for (size_t f = 0; f < W.formas.size(); f++) { bool ok = W.formas[f].con.empty(); for (auto& c : W.formas[f].con) for (size_t g = 0; g < W.formas.size() && !ok; g++) for (auto& d : W.formas[g].con) if (par(c.t, d.t)) { ok = true; break; } if (!ok) FALLA("%s no engancha con nada del set", W.formas[f].clave.c_str()); }
  printf("%s: %zu piezas, %zu pasos, %d de repuesto\n", s.c_str(), W.piezas.size(), W.pasos.size(), dif);
}
static bool alcanzable(Mundo& W, int i, const Pose& g) {  // ¿la ofrece la app señalando ese sitio desde algún lado?
  auto& F = W.formas[W.elems[W.piezas[i].elem].forma]; W.piezas[i].est = CAJA; W.tomar(i, false); W.mano.q = g.q; bool ok = false;
  for (int v = 0; v < 26 && !ok; v++) { vec3 d(float(v % 3 - 1), float(v / 3 % 3 - 1), float(v / 9 - 1)); if (v >= 13) d = vec3(float((v + 1) % 3 - 1), float((v + 1) / 3 % 3 - 1), float((v + 1) / 9 - 1)); d = normalize(d + vec3(.13f, .07f, .21f));
    for (int k = 0; k < 2 && !ok; k++) { vec3 c = k ? g.t : g.en(F.c); Rayo r{c + d * 900, d * -1.f}; Propuesta p0 = W.proponer(r, 0, false); int m = std::min(std::max(p0.opciones, 1), 4); for (int t = 0; t < m && !ok; t++) for (int ab = 0; ab < 2 && !ok; ab++) { auto p = t || ab ? W.proponer(r, t, false, ab) : p0; ok = p.valida && length(p.g.t - g.t) < .6f && fabsf(p.g.q.x * g.q.x + p.g.q.y * g.q.y + p.g.q.z * g.q.z + p.g.q.w * g.q.w) > .999f; } } }
  W.cancelar(); return ok;
}
static void real(Mundo& W, const string& f, bool todo) {
  std::ifstream i(f); string l; int n = 0, enc = 0, pr = -1; vector<int> puestas;
  while (std::getline(i, l)) { if (l.empty() || l[0] == '#') continue; std::istringstream q(l); int paso; string el, u, x; vec3 t; q >> paso >> el >> t.x >> t.y >> t.z >> u >> x; auto it = W.idElem.find(el); int id = it == W.idElem.end() ? -1 : saca(W, it->second); if (id < 0) { FALLA("paso %d: no queda %s", paso, el.c_str()); continue; }
    if (paso != pr) { if (todo && pr > 0 && !W.pasoCompleto(pr - 1)) FALLA("paso %d incompleto", pr); pr = paso; }
    Pose g{marco(eje(x), eje(u)), t}; n++;
    if (W.choca({id}, {Pose{}}, g)) { string con; for (int j : puestas) { vector<int> ap; for (int k : puestas) if (k != j && W.piezas[k].est == ESCENA) { W.piezas[k].est = BOLSA; ap.push_back(k); } if (W.choca({id}, {Pose{}}, g)) con += string(" ") + clave(W, j) + "#" + std::to_string(j); for (int k : ap) W.piezas[k].est = ESCENA; } FALLA("paso %d: %s choca en %.0f %.0f %.0f con%s", paso, clave(W, id), t.x, t.y, t.z, con.c_str()); }
    else if (n > 1) { if (alcanzable(W, id, g)) enc++; else FALLA("paso %d: la app no ofrece %s en %.0f %.0f %.0f", paso, clave(W, id), t.x, t.y, t.z); }
    W.piezas[id].est = ESCENA; W.piezas[id].p = g; puestas.push_back(id); }
  if (puestas.empty()) { FALLA("sin posiciones"); return; }
  for (int j : puestas) { bool u = false; for (int k : puestas) if (k != j && W.unidas(j, k)) { u = true; break; } if (!u) FALLA("%s queda suelta", clave(W, j)); }
  auto g = W.grupo(puestas[0]); if (g.size() != puestas.size()) FALLA("quedan %zu piezas fuera del conjunto", puestas.size() - g.size());
  if (guarda.size()) W.guardar(guarda + "/" + std::filesystem::path(f).stem().string() + ".sav");
  if (todo) for (size_t p = 0; p < W.pasos.size(); p++) if (!W.pasoCompleto((int)p)) FALLA("paso %zu incompleto al final", p + 1);
  printf("  posición real%s: %d de %zu piezas puestas, %d ofrecidas por la app, un conjunto de %zu\n", todo ? "" : (" (" + std::filesystem::path(f).stem().string() + ")").c_str(), n, W.piezas.size(), enc, g.size());
}
// Primer encaje legal de la pieza i con alguna de las puestas (las últimas primero)
static bool busca(Mundo& W, int i, const vector<int>& orden, std::mt19937& az, Pose& out, int tope = 40000, int con = -1, Pose rc = {}) {  // con: otra pieza ya unida a i, en la postura rc respecto a ella
  vector<int> ids{i}; vector<Pose> rel{Pose{}}; if (con >= 0) { ids.push_back(con); rel.push_back(rc); }
  auto& F = W.formas[W.elems[W.piezas[i].elem].forma]; vector<int> cf(F.con.size()); for (size_t k = 0; k < cf.size(); k++) cf[k] = (int)k; int prob = 0, hay = 0; float mejor = -1;  // entre los primeros encajes legales, el más despejado: así no se tapa a los siguientes
  vec3 cen; for (int j : orden) cen += W.piezas[j].p.t * (1.f / orden.size());
  bool tec = false; for (auto& c : F.con) tec |= c.t >= PIN && c.t <= AXHOLE;  // las Technic no gastan studs si tienen otro enganche
  for (int vuelta = 0; vuelta < 2 && !(vuelta && hay); vuelta++) for (int j : orden) { auto& P = W.piezas[j]; auto& G = W.formas[W.elems[P.elem].forma]; std::shuffle(cf.begin(), cf.end(), az);
    for (auto& s : G.con) for (int k : cf) { auto& m = F.con[k]; if (!par(m.t, s.t)) continue; if (vuelta == 0 && (m.t >= PERNO || (m.t == AXLE && s.t == HOLE) || (m.t == HOLE && s.t == AXLE) || (tec && m.t <= ANTI))) continue;
      vec3 p = P.p.en(s.p), e = P.p.q.rotate(s.a); bool pt = punto(m.t); float cor = fminf(m.l, s.l), des = fabsf(m.l - s.l) / 2; float of[40]; int nof = 0;  // de las puntas hacia el centro y, si no es un pin, también a medio meter como deja la app
      if (pt || cor < 1) of[nof++] = 0; else { for (float x = des; x > -.1f && nof < 30; x -= 10) { of[nof++] = x; if (x > .5f) of[nof++] = -x; } if (medio && m.t != PIN && s.t != PIN) for (float x = des + 10; (m.l + s.l) / 2 - x >= .45f * cor && nof < 38; x += 10) { of[nof++] = x; of[nof++] = -x; } }
      for (int sg = 0; sg < (pt ? 1 : 2); sg++) for (int r = 0; r < 4; r++) for (int o = 0; o < nof; o++) { vec3 d = pt || sg ? -e : e; quat q = norma(quat::axis_angle(d, r * PI / 2) * minrot(m.a, d)); q = norma(q); Pose g{q, p - q.rotate(m.p) + e * of[o]}; if (++prob > tope) return hay > 0; if (!W.choca(ids, rel, g)) { float d = length(g.en(F.c) - cen); if (d > mejor) { mejor = d; out = g; } if (++hay >= 10) return true; } } } }
  return hay > 0;
}
// Sin sitio para i: se quita una pieza colgante ya puesta, entra i y la quitada busca otro encaje
static bool recoloca(Mundo& W, int i, vector<int>& puestas, std::mt19937& az, Pose& out) {
  vector<int> o(puestas.rbegin(), puestas.rend()); int in = 0;
  auto sirve = [&](int j) { for (auto& a : W.formas[W.elems[W.piezas[i].elem].forma].con) for (int k : o) if (k != j && W.unidas(j, k)) for (auto& b : W.formas[W.elems[W.piezas[k].elem].forma].con) if (par(a.t, b.t)) return true; return false; };
  for (int j : o) { int gr = 0; for (int k : o) if (k != j && W.unidas(j, k) && ++gr > 1) break; if (gr != 1 || !sirve(j)) continue; if (++in > 60) break;
    Pose vieja = W.piezas[j].p; W.piezas[j].est = MANO; vector<int> r; for (int k : o) if (k != j && W.unidas(j, k)) r.push_back(k); for (int k : r) if (busca(W, i, {k}, az, out, 1500)) {
      W.piezas[i].p = out; W.piezas[i].est = ESCENA; vector<int> q; for (int k : o) if (k != j) q.push_back(k); Pose g; bool ok = busca(W, j, q, az, g, 12000); W.piezas[i].est = MANO; if (ok) { W.piezas[j].p = g; W.piezas[j].est = ESCENA; return true; } }
    W.piezas[j].p = vieja; W.piezas[j].est = ESCENA; }
  return false;
}
// Se arma aparte: i se une a una pieza colgante j fuera del escenario y el par entra junto
static bool aparte(Mundo& W, int i, vector<int>& puestas, std::mt19937& az, Pose& out) {
  vector<int> o(puestas.rbegin(), puestas.rend()); int in = 0; auto casan = [&](int a, int b) { for (auto& x : W.formas[W.elems[W.piezas[a].elem].forma].con) for (auto& y : W.formas[W.elems[W.piezas[b].elem].forma].con) if (par(x.t, y.t)) return true; return false; };
  for (int j : o) { if (!casan(i, j)) continue; int gr = 0; for (int k : o) if (k != j && W.unidas(j, k) && ++gr > 1) break; if (gr > 1) continue; if (++in > 30) break;
    Pose vieja = W.piezas[j].p; for (int k : o) if (k != j) W.piezas[k].est = MANO; W.piezas[j].p = {}; Pose r[6]; int nr = 0; for (int t = 0; t < 6; t++) { Pose g; if (busca(W, i, {j}, az, g, 1500)) r[nr++] = g; } W.piezas[j].est = MANO; vector<int> q; for (int k : o) if (k != j) { W.piezas[k].est = ESCENA; q.push_back(k); }
    for (int t = 0; t < nr; t++) { Pose g; if (busca(W, j, q, az, g, 3000, i, r[t])) { W.piezas[j].p = g; W.piezas[j].est = ESCENA; out = g * r[t]; return true; } }
    W.piezas[j].p = vieja; W.piezas[j].est = ESCENA; }
  return false;
}
static int simula(Mundo& W, const string& s, int sem, bool cuenta) {  // devuelve cuántas quedan sin sitio
  std::mt19937 az(sem); medio = sem % 2; vector<int> puestas; int sueltas = 0, rec = 0; std::map<string, int> cuales;
  auto pon = [&](int i, const Pose& g) { W.piezas[i].p = g; W.piezas[i].est = ESCENA; puestas.push_back(i); };
  for (size_t p = 0; p < W.pasos.size(); p++) { vector<int> cola; for (auto& [e, c] : W.pasos[p].piezas) for (int k = 0; k < c; k++) { int i = saca(W, e); if (i < 0) break; W.piezas[i].est = MANO; cola.push_back(i); }
    std::stable_sort(cola.begin(), cola.end(), [&](int a, int b) { auto n = [&](int i) { return W.formas[W.elems[W.piezas[i].elem].forma].con.size(); }; return n(a) > n(b); });
    bool avanza = true; while (!cola.empty() && avanza) { avanza = false; for (size_t k = 0; k < cola.size(); k++) { int i = cola[k]; Pose g; if (puestas.empty()) { pon(i, {{}, {0, 0, 0}}); avanza = true; cola.erase(cola.begin() + k); break; }
          if (W.formas[W.elems[W.piezas[i].elem].forma].con.empty()) continue;  // láminas y gomas: van por contacto, sin encaje
          vector<int> o(puestas.rbegin(), puestas.rend()); if (busca(W, i, o, az, g)) { pon(i, g); avanza = true; cola.erase(cola.begin() + k); break; } }
      if (!avanza) for (size_t k = 0; k < cola.size(); k++) { int i = cola[k]; Pose g; if (!W.formas[W.elems[W.piezas[i].elem].forma].con.empty() && !puestas.empty() && (aparte(W, i, puestas, az, g) || recoloca(W, i, puestas, az, g))) { rec++; pon(i, g); avanza = true; cola.erase(cola.begin() + k); break; } } }
    for (int i : cola) { W.piezas[i].est = BOLSA; bool lam = W.formas[W.elems[W.piezas[i].elem].forma].con.empty() || string(clave(W, i)) == "mf_pelo";  // el pelo es la alternativa al casco: con él puesto se queda al lado
      cuales[clave(W, i)]++; if (!lam) { sueltas++; if (cuenta) FALLA("paso %zu: %s no encuentra encaje", p + 1, clave(W, i)); } W.piezas[i].est = MANO; } }
  auto g = W.grupo(puestas[0]); if (g.size() != puestas.size()) { sueltas++; if (cuenta) FALLA("quedan %zu piezas fuera del conjunto", puestas.size() - g.size()); }
  if (!sueltas || cuenta) printf("  simulado (orden %d): %zu de %zu piezas encajadas sin choques, un conjunto de %zu, %d armadas aparte o recolocadas;", sem, puestas.size(), W.piezas.size(), g.size(), rec); if (!sueltas || cuenta) { for (auto& [k, c] : cuales) printf(" %dx %s sin encaje propio", c, k.c_str()); puts(""); } (void)s; return sueltas;
}
int main(int n, char** v) {  // --orden k: sólo ese intento de la simulación (para repartirlos en procesos) | --guarda carpeta: deja como partida lo puesto en posición real
  vector<string> sets; int uno = 0; for (int k = 1; k < n; k++) if (string(v[k]) == "--orden" && k + 1 < n) uno = atoi(v[++k]); else if (string(v[k]) == "--guarda" && k + 1 < n) guarda = v[++k]; else sets.push_back(v[k]); if (sets.empty()) for (auto& d : std::filesystem::directory_iterator(BL_RAIZ "/sets")) sets.push_back(d.path().filename().string()); std::sort(sets.begin(), sets.end());
  for (auto& s : sets) { Mundo W; if (!W.cargar(BL_RAIZ, s)) { FALLA("%s: %s", s.c_str(), W.error.c_str()); continue; } cuentas(W, s);
    if (uno < 2) for (auto& d : std::filesystem::directory_iterator(BL_RAIZ "/tests/armado")) if (d.path().filename().string().rfind(s + "_", 0) == 0) { for (auto& P : W.piezas) P.est = BOLSA; real(W, d.path().string(), false); }  // conjuntos sueltos
    for (auto& P : W.piezas) P.est = BOLSA;
    string f = string(BL_RAIZ "/tests/armado/") + s + ".tsv"; if (std::filesystem::exists(f)) real(W, f, true); else { bool ok = false; const int N = 6; for (int v = 1; v <= (uno ? 1 : N) && !ok; v++) { int k = uno ? uno : v * 2 > N ? v * 2 - N - 1 : v * 2; for (auto& P : W.piezas) P.est = BOLSA; ok = !simula(W, s, k, v == N || uno); } } }
  printf("%s armado: %d fallos\n", mal ? "MAL" : "OK", mal); return mal != 0;
}
