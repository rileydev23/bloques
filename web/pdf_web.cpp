// Lector de PDF de la versión web: la misma interfaz que src/pdf.cpp, con PDF.js por detrás (web/manuales.js). Las hojas llegan solas, nunca se espera.
#include "../src/pdf.h"
#include <emscripten.h>
#include <deque>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <tuple>
EM_JS(void, js_hoja, (const char* clave, int n, int ancho), { Manuales.hoja(UTF8ToString(clave), n, ancho); });
namespace bl {
using Clave = std::tuple<std::string, int, int>; static std::map<Clave, std::vector<unsigned char>> img; static std::deque<Clave> orden; static std::set<Clave> espera;
struct Pdf::Dentro { std::string clave; int n = 0; std::vector<unsigned char> portada; };
static bool cabecera(std::istream& i, unsigned long long& bytes, int& n, std::string& clave) { std::string m; if (!(i >> m >> bytes >> n) || m != "BLOQUESPDF") return false; i.get(); return bool(std::getline(i, clave)); }
Pdf::Pdf() : d(new Dentro) {}
Pdf::~Pdf() = default;
bool Pdf::abrir(const std::string& ruta) { cerrar(); std::ifstream i(ruta, std::ios::binary); unsigned long long b; if (!cabecera(i, b, d->n, d->clave)) { d->n = 0; return false; } d->portada.assign(std::istreambuf_iterator<char>(i), {}); return d->n > 0; }
void Pdf::cerrar() { *d = {}; img.clear(); orden.clear(); }
int Pdf::paginas() const { return d->n; }
unsigned long long Pdf::bytes(const std::string& ruta) { std::ifstream i(ruta, std::ios::binary); unsigned long long b = 0; int n; std::string c; return cabecera(i, b, n, c) ? b : 0; }
void Pdf::pedir(int p, int w) { Clave k{d->clave, p, w}; if (p < 1 || p > d->n || img.count(k) || !espera.insert(k).second) return; js_hoja(d->clave.c_str(), p, w); }
bool Pdf::lista(int p, int w, std::vector<unsigned char>& b, bool esperar) {
  b.clear(); if (p < 1 || p > d->n) return true; if (esperar) { if (p == 1) b = d->portada; return true; }  // al recibir el PDF sólo hace falta la portada, y viene en la ficha
  pedir(p, w); auto i = img.find({d->clave, p, w}); if (i == img.end()) return false; b = i->second; return true;
}
}
void bl_llego();  // main.cpp: hay algo nuevo que pintar
extern "C" EMSCRIPTEN_KEEPALIVE void bl_hoja(const char* clave, int p, int w, const unsigned char* b, int n) {
  using namespace bl; Clave k{clave, p, w}; espera.erase(k); if (!img.count(k)) orden.push_back(k); img[k].assign(b, b + n); while (orden.size() > 4) { img.erase(orden.front()); orden.pop_front(); } bl_llego();
}
