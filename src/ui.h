// Interfaz inmediata mínima: rectángulos redondeados, botones de bloque, texto (stb_truetype), iconos e imágenes.
#pragma once
#include <glad/glad.h>
#include <string>
#include <vector>
#include "iconos.h"
#include "mat.h"
namespace bl {
struct Rect { float x, y, w, h; bool dentro(vec2 p) const { return p.x >= x && p.y >= y && p.x < x + w && p.y < y + h; } };
namespace tema { const vec4 TINTA{.12f, .13f, .16f, 1}, GRIS{.40f, .42f, .46f, 1}, BLANCO{1, 1, 1, 1}, AMARILLO{1, .80f, .05f, 1}, VERDE{.09f, .58f, .28f, 1}, AZUL{.05f, .42f, .82f, 1}, FONDO{.945f, .95f, .96f, 1}, LINEA{.86f, .87f, .89f, 1}; }
enum Estilo { NORMAL, ACTIVO, VERDEB };
struct Ui {
  bool iniciar(const std::string& ttf, const std::string& iconos); void empieza(int w, int h, float esc); void termina();
  void rect(Rect r, vec4 c, float rad = 0, float borde = 0, vec4 cb = {}); float texto(float x, float y, const std::string& s, vec4 c, int tam = 0, int alin = 0); float ancho(const std::string& s, int tam = 0);
  void imagen(GLuint t, Rect r, vec4 uv = {0, 0, 1, 1}, vec4 c = {1, 1, 1, 1});
  bool boton(Rect r, int ico, const std::string& s, int estilo = NORMAL, bool on = true, const std::string& tip = {}); float anchoBoton(int ico, const std::string& s) { return (ico >= 0 ? 18 * esc + (s.empty() ? 0 : 7 * esc) : 0) + ancho(s) + 24 * esc; }
  void icono(int i, float cx, float cy, float t, vec4 c); void sombra(Rect r, float rad, float b, float a); void tarjeta(Rect r, float rad = 12); void tachon(float cx, float cy, float r, vec4 c); float tecla(float x, float y, const std::string& s);
  bool zona(Rect r); void tapa(Rect r) { tapas.push_back(r); }
  bool encima(vec2 p) const { for (auto& r : tapasPrev) if (r.dentro(p)) return true; return false; }
  vec2 raton; bool clic = false, abajo = false, pulsado = false; float esc = 1; int W = 0, H = 0; float alto(int t) const { return px[t]; }
 private:
  struct V { float x, y, u, v, r, g, b, a, lx, ly, hw, hh, rad, modo; }; struct L { GLuint t; int n; }; std::vector<V> vs; std::vector<L> ls; std::vector<Rect> tapas, tapasPrev; void quad(GLuint t, Rect r, vec4 uv, vec4 c, float rad, float modo); void hornea();
  GLuint prog = 0, vao = 0, vbo = 0, atlas = 0; std::vector<unsigned char> ttf; float px[5]{}, hecho = 0; struct G { float x0, y0, x1, y1, u0, v0, u1, v1, av; } g[5][224]; float asc[5]{}; GLuint icos = 0; std::string tip; Rect tipR{};
};
}
