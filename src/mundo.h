// Mundo: catálogo de piezas (biblioteca + set), estado de cada pieza y encaje. Sin SDL ni GL (se prueba solo).
// Unidades LDU: 1 stud = 20, placa = 8, ladrillo = 24. Escenario centrado en (0,0,0), suelo y=0.
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include "mat.h"
namespace bl {
enum Tipo { STUD, ANTI, PIN, HOLE, AXLE, AXHOLE, BAR, BARHOLE, TUBE, TUBEHOLE, SCREW, SCREWHOLE, HINGE, HINGEHOLE, PERNO, HUECO, VIDRIO, RANURA };
struct Vert { vec3 p, n; float mat; };
struct Con { int t; vec3 p, a; float l; };
struct Pose { quat q; vec3 t; vec3 en(vec3 v) const { return q.rotate(v) + t; } };
inline quat conj(quat q) { return {-q.x, -q.y, -q.z, q.w}; }
inline quat norma(quat q) { float l = sqrtf(q.x*q.x + q.y*q.y + q.z*q.z + q.w*q.w); return {q.x/l, q.y/l, q.z/l, q.w/l}; }
inline Pose operator*(const Pose& a, const Pose& b) { return {norma(a.q * b.q), a.en(b.t)}; }
inline Pose inv(const Pose& a) { quat c = conj(a.q); return {c, c.rotate(-a.t)}; }
struct Forma { std::string clave, nombre; std::vector<Vert> v; std::vector<uint32_t> i; std::vector<Con> con; std::vector<AABB> cajas; std::vector<vec3> ar; AABB bb; vec3 c; float r; };
struct Color { std::string id, nombre; vec3 rgb; float alfa, metal; };
struct Elem { std::string id; int forma, color, total = 0; };
struct Paso { int pagina, bolsa; std::vector<std::pair<int, int>> piezas; int impreso = 0; };  // (elemento, cantidad)
enum Estado { BOLSA, CAJA, ESCENA, MANO };
struct Pieza { int elem, bolsa, est; Pose p; };
struct Rayo { vec3 o, d; };
struct Golpe { int pieza = -1; float t = 1e30f; vec3 p, n; };
struct ConMano { Con c; quat q; };
struct Mano { std::vector<int> ids; std::vector<Pose> rel; std::vector<ConMano> con; quat q; bool fino = false; vec3 ancla; bool vacia() const { return ids.empty(); } };
struct Propuesta { Pose g; bool valida = false, encaja = false; int opciones = 0; };

struct Mundo {
  static constexpr float CX = 500, CZ = 350, CH = 150;  // caja: semi-medidas interiores y alto
  static constexpr int MAXC = 12; unsigned cajas = 1;  // bit k: existe la caja k; cada una tiene su sitio fijo alrededor del escenario
  static vec3 posCaja(int k) { static const vec3 S[MAXC] = {{-1080, 0, 0}, {-1080, 0, -1080}, {160, 0, -1080}, {1400, 0, -1080}, {1400, 0, 0}, {-2320, 0, 0}, {-2320, 0, -1080}, {-1080, 0, -2160}, {160, 0, -2160}, {1400, 0, -2160}, {-2320, 0, -2160}, {2640, 0, 0}}; return S[k]; }
  std::vector<Forma> formas; std::vector<Color> colores; std::vector<Elem> elems; std::vector<Paso> pasos; std::vector<Pieza> piezas;
  std::map<std::string, int> idElem; std::string dirSet, error;
  Mano mano; int paso = 0; unsigned bolsas = 0; int nBolsas = 0; int semilla = 1;
  double segundos = 0; int previas = 0;  // tiempo armando; piezas que ya estaban puestas cuando empezó a contarse (partidas antiguas)
  bool cargar(const std::string& raiz, const std::string& set); bool cargarFormas(const std::string& raiz, const std::vector<std::string>& claves);  // la segunda, sólo mallas sueltas
  // caja
  void abrirBolsa(int b, int k = 0); void remover(int k = 0); void asentar(const std::vector<int>& nuevas, int k); void aCaja(int id, vec3 donde);
  int ponerCaja(); int quitarCaja(int k); void mover(const std::vector<int>& ids, int k);  // quitarCaja pasa lo que tenga a otra y dice a cuál
  int cajaEn(vec3 p, float mar = 0) const { for (int k = 0; k < MAXC; k++) if (cajas >> k & 1 && fabsf(p.x - posCaja(k).x) < CX + mar && fabsf(p.z - posCaja(k).z) < CZ + mar) return k; return -1; }
  int cajaDe(int id) const { auto& P = piezas[id]; return P.est == CAJA ? cajaEn(P.p.en(formas[elems[P.elem].forma].c), 60) : -1; }
  int primeraCaja() const { int k = 0; while (k < MAXC - 1 && !(cajas >> k & 1)) k++; return k; }
  bool sobreCaja(vec3 p) const { return cajaEn(p) >= 0; }
  // manos
  void tomar(int id, bool grupo); void soltar(const Propuesta& p); void manoACaja(vec3 donde); void cancelar();
  void girar(vec3 eje, float ang);
  Golpe rayo(const Rayo& r, int est) const;
  Propuesta proponer(const Rayo& r, int tab, bool libre, bool abajo = false) const;  // abajo: prefiere los encajes que quedan por detrás de lo señalado
  bool choca(const std::vector<int>& ids, const std::vector<Pose>& rel, const Pose& g, bool suelo = false) const;
  bool unidas(int a, int b) const; std::vector<int> grupo(int id) const;
  // pasos
  int colocadas(int elem) const; int necesarias(int elem, int hasta) const; bool pasoCompleto(int p) const; int faltan() const;  // piezas que faltan para acabar el set
  // historia y partida
  void foto(); bool deshacer(); bool rehacer(); bool guardar(const std::string& f) const; bool leer(const std::string& f);
 private:
  struct Snap { std::vector<Pieza> z; unsigned b, c; }; std::vector<Snap> hist, fut; Snap antes_;
  std::map<int, Pose> monton(int b, int sem) const;
};
}
