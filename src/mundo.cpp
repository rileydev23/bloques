#include "mundo.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <unordered_map>
namespace bl {
using std::string; using std::vector;
static vector<vector<string>> tsv(const string& f) {
  vector<vector<string>> r; std::ifstream in(f); string l;
  while (std::getline(in, l)) { if (!l.empty() && l.back() == '\r') l.pop_back(); if (l.empty() || l[0] == '#') continue;
    vector<string> c; std::stringstream s(l); string x; while (std::getline(s, x, '\t')) c.push_back(x); r.push_back(c); }
  return r;
}
static bool leePza(const string& f, Forma& o) {
  std::ifstream in(f, std::ios::binary); char m[4]; uint32_t n[5]; if (!in.read(m, 4) || memcmp(m, "PZA2", 4) || !in.read((char*)n, 20)) return false;
  if (n[0] > 4000000 || n[1] > 9000000 || n[2] > 9999 || n[3] > 9999 || n[4] > 999999 || !n[0]) return false;
  o.v.resize(n[0]); o.i.resize(n[1]); in.read((char*)o.v.data(), n[0] * 28); in.read((char*)o.i.data(), n[1] * 4);
  for (uint32_t k = 0; k < n[2]; k++) { float c[8]; in.read((char*)c, 32); o.con.push_back({(int)c[0], {c[1], c[2], c[3]}, {c[4], c[5], c[6]}, c[7]}); }
  for (uint32_t k = 0; k < n[3]; k++) { float c[6]; in.read((char*)c, 24); o.cajas.push_back({{c[0], c[1], c[2]}, {c[3], c[4], c[5]}}); }
  o.ar.resize(n[4] * 2); in.read((char*)o.ar.data(), n[4] * 24);
  if (!in) return false;
  for (uint32_t k : o.i) if (k >= n[0]) return false;
  o.bb = {o.v[0].p, o.v[0].p}; for (auto& v : o.v) o.bb.expand(v.p);
  o.c = o.bb.center(); o.r = 0; for (auto& v : o.v) o.r = fmaxf(o.r, length(v.p - o.c)); return true;
}
bool Mundo::cargar(const string& raiz, const string& set) {
  dirSet = raiz + "/sets/" + set; string B = raiz + "/biblioteca/"; std::map<string, int> ic, fo; std::map<string, string> nom;
  for (auto& c : tsv(B + "colores.tsv")) { ic[c[0]] = (int)colores.size(); colores.push_back({c[0], c[1], vec3(stof(c[2]), stof(c[3]), stof(c[4])) / 255.f, stof(c[5]), stof(c[6])}); }
  for (auto& c : tsv(B + "mallas/indice.tsv")) nom[c[0]] = c[1];
  std::map<string, std::pair<string, string>> el; for (auto& c : tsv(B + "elementos.tsv")) el[c[0]] = {c[1], c[2]};
  for (auto& c : tsv(dirSet + "/inventario.tsv")) {
    if (!el.count(c[0])) { error = "elemento sin forma: " + c[0]; return false; }
    auto [f, k] = el[c[0]];
    if (!fo.count(f)) { Forma F; F.clave = f; F.nombre = nom[f]; string a = f; std::replace(a.begin(), a.end(), ' ', '_'); if (!leePza(B + "mallas/" + a + ".pza", F)) { error = "falta la malla: " + a; return false; } fo[f] = (int)formas.size(); formas.push_back(std::move(F)); }
    idElem[c[0]] = (int)elems.size(); elems.push_back({c[0], fo[f], ic.at(k), stoi(c[1])});
  }
  for (auto& c : tsv(dirSet + "/pasos.tsv")) { Paso p{stoi(c[1]), stoi(c[2]), {}}; if (c.size() > 3) { std::stringstream s(c[3]); string x; while (s >> x) { size_t k = x.find(':'); p.piezas.push_back({idElem.at(x.substr(0, k)), stoi(x.substr(k + 1))}); } } p.impreso = c.size() > 4 ? stoi(c[4]) : (int)pasos.size() + 1; pasos.push_back(p); }
  for (auto& c : tsv(dirSet + "/piezas.tsv")) { piezas.push_back({idElem.at(c[1]), stoi(c[2]), BOLSA, {}}); nBolsas = std::max(nBolsas, stoi(c[2])); }
  if (piezas.empty() || pasos.empty()) { error = "set vacio: " + dirSet; return false; }
  return true;
}
bool Mundo::cargarFormas(const string& raiz, const vector<string>& claves) {
  for (auto& f : claves) { Forma F; F.clave = f; string a = f; std::replace(a.begin(), a.end(), ' ', '_'); if (!leePza(raiz + "/biblioteca/mallas/" + a + ".pza", F)) { error = "falta la malla: " + a; return false; } formas.push_back(std::move(F)); }
  return true;
}

// ---------------------------------------------------------------- caja
std::map<int, Pose> Mundo::monton(int b, int sem) const {
  std::map<int, Pose> r; for (auto& c : tsv(dirSet + "/monton/" + std::to_string(b) + "_" + std::to_string(sem) + ".tsv")) if (c.size() == 8) { float f[7]; for (int k = 0; k < 7; k++) f[k] = stof(c[k + 1]); r[stoi(c[0])] = {norma({f[0], f[1], f[2], f[3]}), {f[4], f[5], f[6]}}; }
  return r;
}
// Mapa de alturas: deja caer cada pieza (de abajo arriba) sobre lo que ya hay, para que nada flote ni se cruce.
void Mundo::asentar(const vector<int>& ids, int kc) {
  const vec3 caja = posCaja(kc);  const int G = 8, NX = int(2 * CX) / G, NZ = int(2 * CZ) / G; vector<float> alto(NX * NZ, 0.f); vector<char> nueva(piezas.size(), 0); for (int i : ids) nueva[i] = 1;
  auto huella = [&](int i, vector<std::pair<int, vec2>>& h) {  // celda -> (min, max) y
    auto& P = piezas[i]; auto& F = formas[elems[P.elem].forma]; std::unordered_map<int, vec2> m;
    auto pt = [&](vec3 l) { vec3 w = P.p.en(l) - caja; int x = std::clamp(int((w.x + CX) / G), 0, NX - 1), z = std::clamp(int((w.z + CZ) / G), 0, NZ - 1); auto it = m.find(z * NX + x); if (it == m.end()) m[z * NX + x] = {w.y, w.y}; else { it->second.x = fminf(it->second.x, w.y); it->second.y = fmaxf(it->second.y, w.y); } };
    for (auto& b : F.cajas) { vec3 e = b.max - b.min; int a = 1 + int(e.x / 7), c = 1 + int(e.y / 7), d = 1 + int(e.z / 7); for (int x = 0; x <= a; x++) for (int y = 0; y <= c; y++) for (int z = 0; z <= d; z++) if (!x || !y || !z || x == a || y == c || z == d) pt(b.min + e * vec3(float(x) / a, float(y) / c, float(z) / d)); }
    for (size_t k = 0; k < F.v.size(); k += 1 + F.v.size() / 160) pt(F.v[k].p);
    h.assign(m.begin(), m.end());
  };
  vector<int> o; for (size_t i = 0; i < piezas.size(); i++) if (piezas[i].est == CAJA && (nueva[i] || cajaDe((int)i) == kc)) o.push_back((int)i);
  std::sort(o.begin(), o.end(), [&](int a, int b) { if (nueva[a] != nueva[b]) return nueva[a] < nueva[b]; return piezas[a].p.t.y < piezas[b].p.t.y; });
  vector<std::pair<int, vec2>> h;
  for (int i : o) { huella(i, h); if (nueva[i]) {  // mantener dentro de las paredes
      vec3 mn(1e9f, 0, 1e9f), mx(-1e9f, 0, -1e9f); auto& F = formas[elems[piezas[i].elem].forma]; for (int k = 0; k < 8; k++) { vec3 w = piezas[i].p.en({k & 1 ? F.bb.min.x : F.bb.max.x, k & 2 ? F.bb.min.y : F.bb.max.y, k & 4 ? F.bb.min.z : F.bb.max.z}) - caja; mn = vmin(mn, w); mx = vmax(mx, w); }
      vec3 d; if (mn.x < -CX) d.x = -CX - mn.x; if (mx.x > CX) d.x = CX - mx.x; if (mn.z < -CZ) d.z = -CZ - mn.z; if (mx.z > CZ) d.z = CZ - mx.z; if (d.x || d.z) { piezas[i].p.t += d; huella(i, h); } }
    float sube = -1e9f, base = 1e9f; vector<float> hu; for (auto& [c, m] : h) { hu.push_back(alto[c] - m.x); base = fminf(base, m.x); }
    if (nueva[i]) { std::sort(hu.begin(), hu.end()); sube = fmaxf(hu[size_t((hu.size() - 1) * .78f)], -base); piezas[i].p.t.y += sube; } else sube = 0;
    for (auto& [c, m] : h) alto[c] = fmaxf(alto[c], m.y + sube); }
}
void Mundo::abrirBolsa(int b, int k) {
  if (b < 1 || b > nBolsas || (bolsas >> b & 1) || k < 0 || k >= MAXC || !(cajas >> k & 1)) return;
  bolsas |= 1u << b; auto m = monton(b, 1 + b % 2); vector<int> n;
  for (size_t i = 0; i < piezas.size(); i++) if (piezas[i].bolsa == b && piezas[i].est == BOLSA) { auto it = m.find((int)i); Pose p = it != m.end() ? it->second : Pose{}; p.t += posCaja(k); piezas[i].p = p; piezas[i].est = CAJA; n.push_back((int)i); }
  asentar(n, k);
}
void Mundo::remover(int k) {
  vector<int> ids, n; int b = 0; for (size_t i = 0; i < piezas.size(); i++) if (cajaDe((int)i) == k) { b = ids.empty() || b == piezas[i].bolsa ? piezas[i].bolsa : 0; if (!b) b = -1; ids.push_back((int)i); }
  if (ids.empty()) return;
  b = std::max(b, 0); semilla++; auto m = monton(b, 1 + semilla % 2); quat g = quat::axis_angle({0, 1, 0}, semilla % 4 > 1 ? PI : 0);
  for (int i : ids) { auto it = m.find(i); if (it == m.end()) continue; Pose p = Pose{g, {}} * it->second; p.t += posCaja(k); piezas[i].p = p; n.push_back(i); }
  if (n.size() < m.size() * 9 / 10) asentar(n, k);  // con el montón casi entero la simulación ya es buena tal cual
}
void Mundo::aCaja(int id, vec3 d) { int k = cajaEn(d, 60); if (k < 0) k = primeraCaja(); vec3 c = posCaja(k); auto& P = piezas[id]; P.est = CAJA; bolsas |= 1u << P.bolsa; d.x = clampf(d.x, c.x - CX + 30, c.x + CX - 30); d.z = clampf(d.z, c.z - CZ + 30, c.z + CZ - 30); P.p.t = {d.x, 0, d.z}; asentar({id}, k); }
int Mundo::ponerCaja() { for (int k = 0; k < MAXC; k++) if (!(cajas >> k & 1)) { cajas |= 1u << k; return k; } return -1; }
int Mundo::quitarCaja(int k) {
  unsigned q = cajas & ~(1u << k); if (!q) return -1; vector<int> ids; for (size_t i = 0; i < piezas.size(); i++) if (cajaDe((int)i) == k) ids.push_back((int)i);
  cajas = q; int d = primeraCaja(); cajas |= 1u << k; mover(ids, d); cajas = q; return d;
}
void Mundo::mover(const vector<int>& ids, int k) {
  vector<int> n; for (int i : ids) { int o = cajaDe(i); if (o < 0 || o == k) continue; piezas[i].p.t += posCaja(k) - posCaja(o); n.push_back(i); } if (!n.empty()) asentar(n, k);
}

// ---------------------------------------------------------------- mano
void Mundo::tomar(int id, bool gr) {
  if (!mano.vacia()) return;
  antes_ = {piezas, bolsas, cajas}; mano = {}; vector<int> ids{id}; if (gr && piezas[id].est == ESCENA) ids = grupo(id);
  Pose b = piezas[id].p; if (piezas[id].est == CAJA) b.q = {};
  mano.q = b.q; Pose bi = inv(piezas[id].est == CAJA ? piezas[id].p : b);
  for (int i : ids) { mano.ids.push_back(i); mano.rel.push_back(bi * piezas[i].p); piezas[i].est = MANO; }
  // conectores en el marco de la mano; en un conjunto, sin los que ya están ocupados por dentro
  std::unordered_map<long long, vector<int>> celda; auto clave = [](vec3 p, int x, int y, int z) { return ((long long)(floorf(p.x / 8) + x) + 4096) << 40 | ((long long)(floorf(p.y / 8) + y) + 4096) << 20 | ((long long)(floorf(p.z / 8) + z) + 4096); };
  vector<ConMano> t; for (size_t k = 0; k < mano.ids.size(); k++) for (auto& c : formas[elems[piezas[mano.ids[k]].elem].forma].con) t.push_back({{c.t, mano.rel[k].en(c.p), mano.rel[k].q.rotate(c.a), c.l}, mano.rel[k].q});
  if (mano.ids.size() > 1) for (size_t k = 0; k < t.size(); k++) if (t[k].c.t <= ANTI) celda[clave(t[k].c.p, 0, 0, 0)].push_back((int)k);
  for (auto& a : t) { bool oc = false; if (mano.ids.size() > 1 && a.c.t <= ANTI) for (int k = 0; k < 27 && !oc; k++) { auto it = celda.find(clave(a.c.p, k % 3 - 1, k / 3 % 3 - 1, k / 9 - 1)); if (it != celda.end()) for (int j : it->second) if (t[j].c.t == 1 - a.c.t && length(t[j].c.p - a.c.p) < 2) { oc = true; break; } } if (!oc) mano.con.push_back(a); }
}
void Mundo::cancelar() { if (mano.vacia()) return; piezas = antes_.z; bolsas = antes_.b; cajas = antes_.c; mano = {}; }
void Mundo::soltar(const Propuesta& p) {
  if (mano.vacia()) return;
  hist.push_back(antes_); if (hist.size() > 400) hist.erase(hist.begin()); fut.clear();
  for (size_t k = 0; k < mano.ids.size(); k++) { auto& P = piezas[mano.ids[k]]; P.p = p.g * mano.rel[k]; P.est = ESCENA; }
  int a = mano.ids[0]; mano = {}; auto g = grupo(a); float y = 0;  // si algo queda bajo el suelo, sube todo lo unido
  for (int i : g) { auto& F = formas[elems[piezas[i].elem].forma]; for (int k = 0; k < 8; k++) y = fminf(y, piezas[i].p.en({k & 1 ? F.bb.min.x : F.bb.max.x, k & 2 ? F.bb.min.y : F.bb.max.y, k & 4 ? F.bb.min.z : F.bb.max.z}).y); }
  if (y < -.6f) for (int i : g) piezas[i].p.t.y -= y;
}
void Mundo::manoACaja(vec3 d) { if (mano.vacia()) return; hist.push_back(antes_); fut.clear(); auto ids = mano.ids; mano = {}; for (int i : ids) piezas[i].est = MANO; for (int i : ids) aCaja(i, d); }
void Mundo::girar(vec3 e, float a) { mano.q = norma(quat::axis_angle(e, a) * mano.q); float r = fmodf(fabsf(a) + .001f, PI / 2); if (r > .01f) mano.fino = true; }
void Mundo::foto() { hist.push_back({piezas, bolsas, cajas}); fut.clear(); }
bool Mundo::deshacer() { cancelar(); if (hist.empty()) return false; fut.push_back({piezas, bolsas, cajas}); piezas = hist.back().z; bolsas = hist.back().b; cajas = hist.back().c; hist.pop_back(); return true; }
bool Mundo::rehacer() { cancelar(); if (fut.empty()) return false; hist.push_back({piezas, bolsas, cajas}); piezas = fut.back().z; bolsas = fut.back().b; cajas = fut.back().c; fut.pop_back(); return true; }

// ---------------------------------------------------------------- consultas
Golpe Mundo::rayo(const Rayo& r, int est) const {
  Golpe g;
  for (size_t k = 0; k < piezas.size(); k++) { auto& P = piezas[k]; if (P.est != est) continue; auto& F = formas[elems[P.elem].forma];
    vec3 c = P.p.en(F.c) - r.o; float b = dot(c, r.d); if (dot(c, c) - b * b > F.r * F.r || b + F.r < 0 || b - F.r > g.t) continue;
    quat q = conj(P.p.q); vec3 o = q.rotate(r.o - P.p.t), d = q.rotate(r.d); float t0 = 0, t1 = 1e30f; bool fuera = false;
    for (int a = 0; a < 3; a++) { float iv = 1 / (fabsf(d[a]) < 1e-9f ? 1e-9f : d[a]), u = (F.bb.min[a] - .01f - o[a]) * iv, v = (F.bb.max[a] + .01f - o[a]) * iv; if (u > v) std::swap(u, v); t0 = fmaxf(t0, u); t1 = fminf(t1, v); if (t0 > t1) { fuera = true; break; } }
    if (fuera || t0 > g.t) continue;
    for (size_t i = 0; i < F.i.size(); i += 3) { vec3 A = F.v[F.i[i]].p, e1 = F.v[F.i[i + 1]].p - A, e2 = F.v[F.i[i + 2]].p - A, h = cross(d, e2); float a = dot(e1, h); if (fabsf(a) < 1e-9f) continue; float f = 1 / a; vec3 s = o - A; float u = f * dot(s, h); if (u < 0 || u > 1) continue; vec3 Q = cross(s, e1); float v = f * dot(d, Q); if (v < 0 || u + v > 1) continue; float t = f * dot(e2, Q); if (t > 1e-3f && t < g.t) { g.t = t; g.pieza = (int)k; g.n = P.p.q.rotate(normalize(cross(e1, e2))); } } }
  if (g.pieza >= 0) { g.p = r.o + r.d * g.t; if (dot(g.n, r.d) > 0) g.n = -g.n; }
  return g;
}
static bool obb(const Pose& A, const AABB& a, const Pose& B, const AABB& b) {
  const float T = .8f; vec3 ea = a.extents(), eb = b.extents(); for (int i = 0; i < 3; i++) { ea[i] = fmaxf(ea[i] - T, .1f); eb[i] = fmaxf(eb[i] - T, .1f); }
  Pose r = inv(A) * B; vec3 t = r.en(b.center()) - a.center(); mat4 m = r.q.to_mat4(); float R[3][3], S[3][3]; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { R[i][j] = m(i, j); S[i][j] = fabsf(R[i][j]) + 1e-5f; }
  for (int i = 0; i < 3; i++) if (fabsf(t[i]) > ea[i] + eb.x * S[i][0] + eb.y * S[i][1] + eb.z * S[i][2]) return false;
  for (int j = 0; j < 3; j++) if (fabsf(t.x * R[0][j] + t.y * R[1][j] + t.z * R[2][j]) > eb[j] + ea.x * S[0][j] + ea.y * S[1][j] + ea.z * S[2][j]) return false;
  for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { int u = (i + 1) % 3, v = (i + 2) % 3, p = (j + 1) % 3, q = (j + 2) % 3; if (fabsf(t[v] * R[u][j] - t[u] * R[v][j]) > ea[u] * S[v][j] + ea[v] * S[u][j] + eb[p] * S[i][q] + eb[q] * S[i][p] + 1e-3f) return false; }
  return true;
}
static bool punto(int t) { return t <= ANTI || t >= PERNO; }  // conexiones que casan cara con cara
static bool macho(int t) { return t == PIN || t == AXLE || t == BAR; }
static bool hembra(int t) { return t == HOLE || t == AXHOLE || t == BARHOLE; }
static bool casa(int m, int h) { switch (m) { case STUD: return h == ANTI; case PIN: return h == HOLE; case AXLE: return h == AXHOLE || h == HOLE; case BAR: return h == BARHOLE; case TUBE: return h == TUBEHOLE; case SCREW: return h == SCREWHOLE; case HINGE: return h == HINGEHOLE; case PERNO: return h == HUECO; case VIDRIO: return h == RANURA; } return false; }
static float segseg(vec3 p, vec3 u, float a, vec3 q, vec3 v, float b) {  // centros, ejes unitarios, semilargos
  vec3 w = p - q; float c = dot(u, v), d = dot(u, w), e = dot(v, w), D = 1 - c * c, s, t; s = D < 1e-4f ? clampf(-d, -a, a) : clampf((c * e - d) / D, -a, a); t = clampf(e + s * c, -b, b); s = clampf(t * c - d, -a, a); return length(w + u * s - v * t);
}
static bool interior(const Pose& P, const Forma& F, vec3 w, float m) { vec3 l = inv(P).en(w); for (auto& b : F.cajas) if (l.x > b.min.x + m && l.x < b.max.x - m && l.y > b.min.y + m && l.y < b.max.y - m && l.z > b.min.z + m && l.z < b.max.z - m) return true; return false; }
// ¿Los machos (barras, ejes, pins, studs) de A atraviesan material de B sin un hueco que los reciba?
static bool atraviesa(const Pose& A, const Forma& a, const Pose& B, const Forma& b) {
  for (auto& c : a.con) {
    vec3 p = A.en(c.p), d = A.q.rotate(c.a);
    if (c.t == STUD) { vec3 s = p + d * 2; if (length(s - B.en(b.c)) > b.r || !interior(B, b, s, .8f)) continue; bool ok = false; for (auto& h : b.con) { if (h.t == ANTI && length(B.en(h.p) - p) < 1.5f && dot(B.q.rotate(h.a), d) < -.95f) ok = true; if (h.t == PERNO && length(B.en(h.p) - p) < 1.5f && dot(B.q.rotate(h.a), d) < -.95f) for (auto& u : a.con) if (u.t == HUECO && length(u.p - c.p) < 1) ok = true; } if (!ok) return true; }
    else if (macho(c.t)) { int n = std::max(1, int(c.l / 5)); for (int k = 0; k <= n; k++) { vec3 s = p + d * ((float(k) / n - .5f) * (c.l - 3)); if (length(s - B.en(b.c)) > b.r || !interior(B, b, s, 1.2f)) continue; bool ok = false;
        for (auto& h : b.con) if (hembra(h.t) && !(c.t == PIN && h.t == AXHOLE)) { vec3 w = s - B.en(h.p), e = B.q.rotate(h.a); float x = dot(w, e); if (fabsf(x) < h.l / 2 + 1.5f && length(w - e * x) < 1.2f && fabsf(dot(e, d)) > .98f) { ok = true; break; } }
        if (!ok) return true; } }
  }
  return false;
}
static bool chocan(const Pose& A, const Forma& a, const Pose& B, const Forma& b) {
  if (length(A.en(a.c) - B.en(b.c)) > a.r + b.r) return false;
  for (auto& c : a.con) for (auto& d : b.con) if ((c.t >= TUBE || d.t >= TUBE) && !punto(c.t) && !punto(d.t) && (casa(c.t, d.t) || casa(d.t, c.t))) { vec3 w = B.en(d.p) - A.en(c.p), e = A.q.rotate(c.a); float x = dot(w, e); if (fabsf(dot(e, B.q.rotate(d.a))) > .98f && length(w - e * x) < 1.5f && fabsf(x) < (c.l + d.l) / 2 - 1) return false; }  // embrague, sinfín y bisagra
  for (auto& x : a.cajas) for (auto& y : b.cajas) if (obb(A, x, B, y)) return true;
  if (atraviesa(A, a, B, b) || atraviesa(B, b, A, a)) return true;
  for (auto& c : a.con) if (macho(c.t)) for (auto& d : b.con) if (macho(d.t) && segseg(A.en(c.p), A.q.rotate(c.a), c.l / 2 - 1, B.en(d.p), B.q.rotate(d.a), d.l / 2 - 1) < (c.t == BAR && d.t == BAR ? 6.5f : 7.f) - (fabsf(dot(A.q.rotate(c.a), B.q.rotate(d.a))) > .98f ? 5.5f : 0)) return true;
  return false;
}
bool Mundo::choca(const vector<int>& ids, const vector<Pose>& rel, const Pose& g, bool) const {
  // sólo se comparan las piezas del escenario que caen en la caja que envuelve lo que se mueve
  vector<vec3> ce(ids.size()); vec3 mn(1e9f, 1e9f, 1e9f), mx = mn * -1.f; for (size_t k = 0; k < ids.size(); k++) { auto& a = formas[elems[piezas[ids[k]].elem].forma]; ce[k] = (g * rel[k]).en(a.c); vec3 e(a.r, a.r, a.r); mn = vmin(mn, ce[k] - e); mx = vmax(mx, ce[k] + e); }
  for (auto& P : piezas) { if (P.est != ESCENA) continue; auto& b = formas[elems[P.elem].forma]; vec3 c = P.p.en(b.c); if (c.x + b.r < mn.x || c.x - b.r > mx.x || c.y + b.r < mn.y || c.y - b.r > mx.y || c.z + b.r < mn.z || c.z - b.r > mx.z) continue;
    for (size_t k = 0; k < ids.size(); k++) { auto& a = formas[elems[piezas[ids[k]].elem].forma]; vec3 d = ce[k] - c; float rr = a.r + b.r; if (dot(d, d) <= rr * rr && chocan(g * rel[k], a, P.p, b)) return true; } }
  return false;
}
bool Mundo::unidas(int i, int j) const {
  auto &P = piezas[i], &Q = piezas[j]; auto &a = formas[elems[P.elem].forma], &b = formas[elems[Q.elem].forma]; if (length(P.p.en(a.c) - Q.p.en(b.c)) > a.r + b.r + 1) return false;
  if (a.con.empty() || b.con.empty()) { for (auto x : a.cajas) for (auto& y : b.cajas) { x.min = x.min - vec3(2, 2, 2); x.max = x.max + vec3(2, 2, 2); if (obb(P.p, x, Q.p, y)) return true; } return false; }  // láminas y gomas: por contacto
  for (auto& c : a.con) { vec3 p = P.p.en(c.p), d = P.p.q.rotate(c.a); for (auto& h : b.con) { bool m = casa(c.t, h.t); if (!m && !casa(h.t, c.t)) continue; vec3 w = Q.p.en(h.p) - p, e = Q.p.q.rotate(h.a);
      if (punto(c.t)) { if (dot(w, w) < 4 && dot(d, e) < -.95f) return true; } else { float x = dot(w, d); if (fabsf(dot(d, e)) > .98f && length(w - d * x) < 1.5f && fabsf(x) < (c.l + h.l) / 2 - 1) return true; } } }
  return false;
}
vector<int> Mundo::grupo(int id) const {
  struct C { int i; vec3 c; float r; }; auto cen = [&](int i) { auto& F = formas[elems[piezas[i].elem].forma]; return C{i, piezas[i].p.en(F.c), F.r}; };
  vector<int> r{id}; vector<C> q{cen(id)}, resto; for (size_t i = 0; i < piezas.size(); i++) if (piezas[i].est == ESCENA && (int)i != id) resto.push_back(cen((int)i));
  for (size_t k = 0; k < q.size(); k++) for (size_t i = 0; i < resto.size();) { vec3 d = q[k].c - resto[i].c; float rr = q[k].r + resto[i].r + 1; if (dot(d, d) <= rr * rr && unidas(q[k].i, resto[i].i)) { r.push_back(resto[i].i); q.push_back(resto[i]); resto[i] = resto.back(); resto.pop_back(); } else i++; }
  return r;
}

// ---------------------------------------------------------------- encaje
static quat minrot(vec3 a, vec3 b) { float d = dot(a, b); if (d < -.99999f) { vec3 e = fabsf(a.y) < .9f ? vec3(0, 1, 0) : vec3(1, 0, 0); return quat::axis_angle(e - a * dot(a, e), PI); } vec3 c = cross(a, b); return norma({c.x, c.y, c.z, 1 + d}); }
// Los giros a menos de ~1° de una de las 24 posturas rectas se ajustan a ella: así no se acumula error pieza tras pieza.
static quat recta(quat q) { float v[4] = {q.x, q.y, q.z, q.w}; for (float& c : v) { float m = 9; for (float k : {0.f, .5f, .70710678f, 1.f}) if (fabsf(fabsf(c) - k) < fabsf(m)) m = k - fabsf(c); if (fabsf(m) > .008f) return q; c = copysignf(fabsf(c) + m, c); } return norma({v[0], v[1], v[2], v[3]}); }
Propuesta Mundo::proponer(const Rayo& r, int tab, bool libre, bool abajo) const {
  Propuesta out; if (mano.vacia()) return out;
  Golpe h = rayo(r, ESCENA); vec3 hit; bool suelo = false;
  if (h.pieza >= 0) hit = h.p;
  if (fabsf(r.d.y) > 1e-4f) { float t = -r.o.y / r.d.y; if (t > 0 && t < h.t && r.d.y < 0) { hit = r.o + r.d * t; suelo = true; } }
  if (!suelo && h.pieza < 0) hit = r.o + r.d * 900;
  size_t n = mano.ids.size(); bool uno = n == 1;
  // postura libre: sobre el suelo (rejilla de medio stud) o apoyada en lo señalado
  float y = 1e9f; for (size_t k = 0; k < n; k++) { auto& F = formas[elems[piezas[mano.ids[k]].elem].forma]; Pose p = Pose{mano.q, {}} * mano.rel[k]; for (int c = 0; c < 8; c++) y = fminf(y, p.en({c & 1 ? F.bb.min.x : F.bb.max.x, c & 2 ? F.bb.min.y : F.bb.max.y, c & 4 ? F.bb.min.z : F.bb.max.z}).y); }
  Pose base{mano.q, {hit.x, hit.y - y, hit.z}}; if (suelo && !libre) { base.t.x = roundf(hit.x / 10) * 10; base.t.z = roundf(hit.z / 10) * 10; }
  out.g = base; if (libre) { out.valida = true; return out; }
  // conectores en mano (en el marco del grupo) y de la escena cerca del cursor
  const auto& km = mano.con; float R = 0; if (uno) for (auto& k : km) R = fmaxf(R, length(k.c.p));
  struct Cand { float coste; Pose g; }; vector<Cand> cs; const float LIM = 34; float radio = uno ? R + LIM : LIM;
  for (auto& P : piezas) { if (P.est != ESCENA) continue; auto& F = formas[elems[P.elem].forma]; vec3 w = P.p.en(F.c) - r.o; float b = dot(w, r.d); if (length(w - r.d * b) > F.r + radio) continue;
    for (auto& s : F.con) { vec3 p = P.p.en(s.p), e = P.p.q.rotate(s.a); vec3 v = p - r.o; float dr = length(v - r.d * dot(v, r.d)); if (dr > radio + (s.t >= VIDRIO ? 110 : punto(s.t) ? 0 : s.l / 2)) continue;
      float oculto = punto(s.t) && (abajo ? dot(e, r.d) < .05f : dot(e, r.d) > .05f) ? (abajo ? 60.f : 26.f) : 0;
      for (auto& m : km) { bool mm = casa(m.c.t, s.t); if (!mm && !casa(s.t, m.c.t)) continue; vec3 a = mano.q.rotate(m.c.a); bool pl = punto(s.t); vec3 obj = pl ? -e : (dot(a, e) < 0 ? -e : e);
        float giro = acosf(clampf(dot(a, obj), -1, 1)) / (PI / 2); float c0 = oculto + giro * 7 + (pl && !abajo && h.pieza >= 0 && !suelo ? (1 - dot(e, h.n)) * 9 : 0); if (c0 > 70) continue;
        quat q = norma(minrot(a, obj) * mano.q); int mt = mm ? m.c.t : s.t, ht = mm ? s.t : m.c.t;
        if (((mt == STUD || mt == PERNO || mt == VIDRIO) && !mano.fino) || mt == AXLE ? ht != HOLE : false) {  // alinear el giro propio con la pieza que recibe
          quat qm = q * m.q; vec3 u, x; for (int i = 0; i < 3; i++) { vec3 B(i == 0, i == 1, i == 2); vec3 t = qm.rotate(B); if (fabsf(dot(t, obj)) < .5f) { u = normalize(t - obj * dot(t, obj)); break; } }
          for (int i = 0; i < 3; i++) { vec3 B(i == 0, i == 1, i == 2); vec3 t = P.p.q.rotate(B); if (fabsf(dot(t, obj)) < .5f) { x = normalize(t - obj * dot(t, obj)); break; } }
          float an = atan2f(dot(cross(u, x), obj), dot(u, x)); an -= roundf(an / (PI / 2)) * (PI / 2); if (fabsf(an) > 1e-6f) { q = norma(quat::axis_angle(obj, an) * q); c0 += fabsf(an) * 4; } }
        q = recta(q); vec3 t0 = p - q.rotate(m.c.p); float La = m.c.l, Lb = s.l, corto = fminf(La, Lb); int kmx = 0; float fase = 0;
        if (!pl && mt != HINGE) { fase = fmodf(fabsf(La - Lb) / 2, 10); kmx = int((La + Lb) / 20) + 1; }
        for (int k = -kmx; k <= kmx; k++) for (int f = 0; f < (fase > .01f && fase < 9.99f ? 2 : 1); f++) {
          float off = k * 10 + (f ? -fase : fase), sol = fminf(corto, (La + Lb) / 2 - fabsf(off)); if (!pl && sol < corto * (mt == PIN ? .9f : .45f)) continue;
          Pose g{q, t0 + e * off}; float c = c0 + (corto > 0 ? (1 - sol / corto) * 12 : 0) + (mt == AXLE && ht == HOLE ? 3 : 0); vec3 ref = uno ? g.t : p, d = ref - r.o; float pr = length(d - r.d * dot(d, r.d)); if (mt == VIDRIO && uno) { d = g.en(formas[elems[piezas[mano.ids[0]].elem].forma].c) - r.o; pr = fminf(pr, fmaxf(0, length(d - r.d * dot(d, r.d)) - 55)); } if (pr > LIM) continue;
          c += pr + .25f * (suelo ? fminf(length(ref - hit), 60) : length(ref - hit)) + (uno ? 0 : fminf(.3f * length(m.c.p), 24 + .06f * length(m.c.p))); if (c < 95) cs.push_back({c, g}); } } } }
  std::sort(cs.begin(), cs.end(), [](auto& a, auto& b) { return a.coste < b.coste; });
  vector<Pose> ok; int prob = 0, max = uno ? 260 : 120;
  auto igual = [](const Pose& a, const Pose& b) { return length(a.t - b.t) < .5f && fabsf(a.q.x * b.q.x + a.q.y * b.q.y + a.q.z * b.q.z + a.q.w * b.q.w) > .9995f; };
  vector<Pose> vistos;
  for (auto& c : cs) { if (suelo && ok.empty() && c.coste > 45) break; bool rep = false; for (auto& v : vistos) if (igual(v, c.g)) { rep = true; break; } if (rep) continue; vistos.push_back(c.g); if (prob++ >= max) break;
    if (!choca(mano.ids, mano.rel, c.g)) { ok.push_back(c.g); if ((int)ok.size() > tab) break; } }
  if (km.empty() && h.pieza >= 0 && !suelo) {  // sin conectores (láminas, gomas): se apoya en la cara señalada, alineada con esa pieza
    vec3 e = h.n; float lo = 1e9f; for (size_t k = 0; k < n; k++) { auto& F = formas[elems[piezas[mano.ids[k]].elem].forma]; Pose p = Pose{mano.q, {}} * mano.rel[k]; for (int c = 0; c < 8; c++) lo = fminf(lo, dot(p.en({c & 1 ? F.bb.min.x : F.bb.max.x, c & 2 ? F.bb.min.y : F.bb.max.y, c & 4 ? F.bb.min.z : F.bb.max.z}), e)); }
    Pose A = piezas[h.pieza].p; vec3 l = conj(A.q).rotate(hit - A.t), nl = conj(A.q).rotate(e); for (int i = 0; i < 3; i++) if (fabsf(nl[i]) < .1f) l[i] = roundf(l[i] / 5) * 5;
    out.g = {mano.q, A.en(l) + e * (.05f - lo)}; out.valida = out.encaja = !choca(mano.ids, mano.rel, out.g); return out; }
  out.opciones = (int)ok.size();
  if (!ok.empty()) { out.g = ok[tab % ok.size()]; out.valida = out.encaja = true; return out; }
  out.valida = suelo && !choca(mano.ids, mano.rel, base); return out;
}

// ---------------------------------------------------------------- pasos y partida
int Mundo::colocadas(int e) const { int n = 0; for (auto& P : piezas) n += P.elem == e && P.est == ESCENA; return n; }
int Mundo::necesarias(int e, int h) const { int n = 0; for (int i = 0; i <= h && i < (int)pasos.size(); i++) for (auto& [k, c] : pasos[i].piezas) if (k == e) n += c; return n; }
bool Mundo::pasoCompleto(int p) const { for (auto& [e, c] : pasos[p].piezas) if (colocadas(e) < necesarias(e, p)) return false; return true; }
int Mundo::faltan() const { vector<int> n(elems.size(), 0); for (auto& P : pasos) for (auto& [e, c] : P.piezas) n[e] += c; for (auto& P : piezas) if (P.est == ESCENA && n[P.elem] > 0) n[P.elem]--; int t = 0; for (int x : n) t += x; return t; }
bool Mundo::guardar(const string& f) const {
  string tmp = f + ".tmp"; { std::ofstream o(tmp); o << "BLOQUES1 " << piezas.size() << ' ' << paso << ' ' << bolsas << ' ' << semilla; o << ' ' << cajas << ' ' << (long long)(segundos + .5) << ' ' << previas << '\n'; o.precision(8);
    const auto& z = mano.vacia() ? piezas : antes_.z; for (auto& P : z) o << P.elem << ' ' << P.est << ' ' << P.p.q.x << ' ' << P.p.q.y << ' ' << P.p.q.z << ' ' << P.p.q.w << ' ' << P.p.t.x << ' ' << P.p.t.y << ' ' << P.p.t.z << '\n'; if (!o) return false; }
  std::remove(f.c_str()); return std::rename(tmp.c_str(), f.c_str()) == 0;
}
bool Mundo::leer(const string& f) {
  std::ifstream i(f); string m; size_t n; int pa, se; unsigned b; if (!(i >> m >> n >> pa >> b >> se) || m != "BLOQUES1" || n != piezas.size()) return false;
  unsigned cj = 1; double sg = 0; int pv = -1; string cola; std::getline(i, cola); { std::istringstream q(cola); if (!(q >> cj) || !(cj &= (1u << MAXC) - 1)) cj = 1; else if (!(q >> sg >> pv) || sg < 0) { sg = 0; pv = -1; } }  // las partidas antiguas no llevan la caja o el tiempo
  auto z = piezas; for (auto& P : z) { int e; if (!(i >> e >> P.est >> P.p.q.x >> P.p.q.y >> P.p.q.z >> P.p.q.w >> P.p.t.x >> P.p.t.y >> P.p.t.z) || e != P.elem || P.est < 0 || P.est > ESCENA) return false; }
  if (pv < 0) { pv = 0; for (auto& P : z) pv += P.est == ESCENA; } segundos = sg; previas = pv; piezas = z; paso = std::clamp(pa, 0, (int)pasos.size() - 1); bolsas = b; cajas = cj; semilla = se; mano = {}; hist.clear(); fut.clear(); return true;
}
}
