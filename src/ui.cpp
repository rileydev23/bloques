#include "ui.h"
#include <algorithm>
#include <fstream>
#include <iterator>
#include "render.h"
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#include "stb_image.h"
namespace bl {
static unsigned sig(const std::string& s, size_t& i) { unsigned char c = s[i++]; if (c < 0x80) return c; int n = c >= 0xE0 ? (c >= 0xF0 ? 3 : 2) : 1; unsigned r = c & (0x3F >> n); while (n-- && i < s.size()) r = r << 6 | (s[i++] & 0x3F); return r; }
static int hueco(unsigned c) { if (c == 0x2013 || c == 0x2014) c = 45; return c >= 32 && c < 256 ? c - 32 : 31; }  // la letra no trae el guion largo
bool Ui::iniciar(const std::string& f, const std::string& fi) {
  std::ifstream in(f, std::ios::binary); ttf.assign(std::istreambuf_iterator<char>(in), {}); if (ttf.size() < 1000) return false;
  prog = programa("layout(location=0) in vec4 p; layout(location=1) in vec4 c; layout(location=2) in vec4 l; layout(location=3) in vec2 m; uniform vec2 S; out vec2 u; out vec4 C; out vec4 K; out vec2 M; void main(){ u=p.zw; C=c; K=l; M=m; gl_Position=vec4(p.x/S.x*2.-1.,1.-p.y/S.y*2.,0,1); }",
                  "in vec2 u; in vec4 C; in vec4 K; in vec2 M; uniform sampler2D t; out vec4 o; void main(){ vec2 q=abs(K.xy)-K.zw+M.x; float d=length(max(q,0.))+min(max(q.x,q.y),0.)-M.x; float a=clamp(.5-d,0.,1.); if(M.y>2.5) { q=abs(K.xy)-K.zw+u.x+M.x; d=length(max(q,0.))+min(max(q.x,q.y),0.)-M.x; a=1.-smoothstep(-u.x,u.x,d); o=vec4(C.rgb,C.a*a*a); } else if(M.y<.5) o=vec4(C.rgb,C.a*a); else if(M.y<1.5) o=vec4(C.rgb,C.a*texture(t,u).r); else { o=texture(t,u)*C; o.a*=a; } }");
  glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo); glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo); int o = 0, z[4] = {4, 4, 4, 2}; for (int k = 0; k < 4; k++) { glEnableVertexAttribArray(k); glVertexAttribPointer(k, z[k], GL_FLOAT, 0, sizeof(V), (void*)(size_t)(o * 4)); o += z[k]; }
  glGenTextures(1, &atlas); int w, h, n; unsigned char* p = stbi_load(fi.c_str(), &w, &h, &n, 1); if (!p) return false;
  glGenTextures(1, &icos); glBindTexture(GL_TEXTURE_2D, icos); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, w, h, 0, GL_RED, GL_UNSIGNED_BYTE, p); glGenerateMipmap(GL_TEXTURE_2D); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); stbi_image_free(p); return true;
}
// Dibuja un glifo con relleno "no cero" (stb_truetype deja muescas donde se solapan los trazos): 8 líneas por píxel, cobertura horizontal exacta.
static void glifo(const stbtt_fontinfo& fi, int gl, float k, int x0, int y0, int w, int h, unsigned char* o, int paso) {
  stbtt_vertex* v = nullptr; int n = stbtt_GetGlyphShape(&fi, gl, &v); struct S { float x0, y0, x1, y1; }; std::vector<S> e; float px = 0, py = 0; auto linea = [&](float x, float y) { if (y != py) e.push_back({px, py, x, y}); px = x; py = y; };
  for (int i = 0; i < n; i++) { float x = v[i].x * k - x0, y = -v[i].y * k - y0; if (v[i].type == STBTT_vmove) { px = x; py = y; } else if (v[i].type == STBTT_vline) linea(x, y); else { float a = px, b = py, cx = v[i].cx * k - x0, cy = -v[i].cy * k - y0; for (int j = 1; j <= 8; j++) { float t = j / 8.f, u = 1 - t; linea(u * u * a + 2 * u * t * cx + t * t * x, u * u * b + 2 * u * t * cy + t * t * y); } } }
  stbtt_FreeShape(&fi, v); const int N = 8; std::vector<float> f(w); std::vector<std::pair<float, int>> c;
  for (int y = 0; y < h; y++) { std::fill(f.begin(), f.end(), 0.f);
    for (int q = 0; q < N; q++) { float Y = y + (q + .5f) / N; c.clear(); for (auto& l : e) if ((l.y0 <= Y) != (l.y1 <= Y)) c.push_back({l.x0 + (Y - l.y0) * (l.x1 - l.x0) / (l.y1 - l.y0), l.y1 > l.y0 ? 1 : -1}); std::sort(c.begin(), c.end());
      int g = 0; for (size_t i = 0; i + 1 < c.size(); i++) if (g += c[i].second) { float a = fmaxf(c[i].first, 0), b = fminf(c[i + 1].first, float(w)); for (int x = int(a); x < w && x < b; x++) f[x] += fmaxf(0, fminf(b, x + 1.f) - fmaxf(a, float(x))) / N; } }
    for (int x = 0; x < w; x++) o[y * paso + x] = (unsigned char)(fminf(1, f[x]) * 255 + .5f); }
}
void Ui::hornea() {
  const float T[5] = {14, 18, 26, 11.5f, 44}; int A = esc > 1 ? 2048 : 1024, cx = 1, cy = 1, fila = 0; std::vector<unsigned char> b(A * A, 0); stbtt_fontinfo fi; stbtt_InitFont(&fi, ttf.data(), 0); int q0, q1, q2, cap = 0; stbtt_GetCodepointBox(&fi, 'H', &q0, &q1, &q2, &cap);
  for (int t = 0; t < 5; t++) { px[t] = roundf(T[t] * esc * 1.16f); float k = stbtt_ScaleForMappingEmToPixels(&fi, roundf(T[t] * esc * 1.14f)); asc[t] = .563f * T[t] * esc + cap * k / 2;
    for (int c = 0; c < 224; c++) { int gl = stbtt_FindGlyphIndex(&fi, c + 32), x0, y0, x1, y1, av, lb; stbtt_GetGlyphHMetrics(&fi, gl, &av, &lb); stbtt_GetGlyphBitmapBox(&fi, gl, k, k, &x0, &y0, &x1, &y1); int w = x1 - x0, h = y1 - y0; if (cx + w + 1 > A) { cx = 1; cy += fila + 1; fila = 0; } if (cy + h + 1 > A) w = h = 0;
      if (w > 0 && h > 0) glifo(fi, gl, k, x0, y0, w, h, &b[cy * A + cx], A); g[t][c] = {float(x0), float(y0), float(x0 + w), float(y0 + h), cx / float(A), cy / float(A), (cx + w) / float(A), (cy + h) / float(A), av * k}; cx += w + 1; fila = std::max(fila, h); } }
  glBindTexture(GL_TEXTURE_2D, atlas); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, A, A, 0, GL_RED, GL_UNSIGNED_BYTE, b.data()); for (GLenum q : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, q, GL_LINEAR); hecho = esc;
}
void Ui::empieza(int w, int h, float e) { W = w; H = h; esc = e; if (hecho != esc) hornea(); vs.clear(); ls.clear(); tapas.clear(); tip.clear(); }
void Ui::quad(GLuint t, Rect r, vec4 uv, vec4 c, float rad, float m) {
  if (ls.empty() || ls.back().t != t) ls.push_back({t, 0});
  float hw = r.w / 2, hh = r.h / 2; V q[4]; for (int k = 0; k < 4; k++) { int a = k == 1 || k == 2, b = k >= 2; q[k] = {r.x + a * r.w, r.y + b * r.h, a ? uv.z : uv.x, b ? uv.w : uv.y, c.x, c.y, c.z, c.w, a ? hw : -hw, b ? hh : -hh, hw, hh, rad, m}; } for (int k : {0, 1, 2, 0, 2, 3}) vs.push_back(q[k]); ls.back().n += 6;
}
void Ui::rect(Rect r, vec4 c, float rad, float b, vec4 cb) { GLuint t = ls.empty() ? atlas : ls.back().t; if (b > 0) { quad(t, r, {}, cb, rad, 0); r = {r.x + b, r.y + b, r.w - 2 * b, r.h - 2 * b}; rad = fmaxf(0, rad - b); } quad(t, r, {}, c, rad, 0); }
void Ui::imagen(GLuint t, Rect r, vec4 uv, vec4 c) { quad(t, r, uv, c, 2, 2); }
float Ui::ancho(const std::string& s, int t) { float x = 0; for (size_t i = 0; i < s.size();) { unsigned c = sig(s, i); x += g[t][hueco(c)].av; } return x; }
float Ui::texto(float x, float y, const std::string& s, vec4 c, int t, int al) { if (al) x -= ancho(s, t) * (al == 1 ? .5f : 1); x = roundf(x); y = roundf(y + asc[t]); for (size_t i = 0; i < s.size();) { unsigned k = sig(s, i); auto& q = g[t][hueco(k)]; if (k != 32) quad(atlas, {x + q.x0, y + q.y0, q.x1 - q.x0, q.y1 - q.y0}, {q.u0, q.v0, q.u1, q.v1}, c, 0, 1); x += q.av; } return x; }
bool Ui::zona(Rect r) { tapa(r); return clic && r.dentro(raton); }
static vec4 tono(vec4 c, float k) { return k < 1 ? vec4(c.x * k, c.y * k, c.z * k, c.w) : vec4(c.x + (1 - c.x) * (k - 1), c.y + (1 - c.y) * (k - 1), c.z + (1 - c.z) * (k - 1), c.w); }
void Ui::icono(int i, float cx, float cy, float t, vec4 c) { const float C = 96, P = 6, w = C * ICO_COL, h = C * ICO_FIL, x = i % ICO_COL * C + P, y = i / ICO_COL * C + P, k = C - 2 * P; quad(icos, {roundf(cx - t / 2), roundf(cy - t / 2), t, t}, {x / w, y / h, (x + k) / w, (y + k) / h}, c, 0, 1); }
void Ui::sombra(Rect r, float rad, float b, float a) { quad(ls.empty() ? atlas : ls.back().t, {r.x - b, r.y - b, r.w + 2 * b, r.h + 2 * b}, {b, b, b, b}, {.08f, .10f, .16f, a}, rad, 3); }
void Ui::tarjeta(Rect r, float rad) { sombra({r.x, r.y + 3 * esc, r.w, r.h}, rad * esc, 9 * esc, .26f); rect(r, tema::BLANCO, rad * esc); }
void Ui::tachon(float x, float y, float r, vec4 c) { auto o = [&](float q, float dy, vec4 k) { rect({x - q, y - q + dy, 2 * q, 2 * q}, k, q); }; o(r, r * .16f, tono(c, .74f)); o(r, 0, c); o(r * .72f, 0, tono(c, 1.22f)); }
float Ui::tecla(float x, float y, const std::string& s) { float w = fmaxf(ancho(s, 3) + 12 * esc, 21 * esc); rect({x, y, w, 21 * esc}, {.76f, .78f, .81f, 1}, 5 * esc); rect({x, y, w, 18.5f * esc}, tema::BLANCO, 5 * esc, 1, {.80f, .82f, .85f, 1}); texto(x + w / 2, y + 2.5f * esc, s, tema::TINTA, 3, 1); return x + w; }
bool Ui::boton(Rect r, int ico, const std::string& s, int est, bool on, const std::string& t) {  // un bloque: cara arriba y canto oscuro; se hunde al pulsar
  bool e = on && r.dentro(raton); vec4 f = est == ACTIVO ? tema::AMARILLO : est == VERDEB ? tema::VERDE : tema::FONDO, c = est == VERDEB ? tema::BLANCO : tema::TINTA; if (!on) { f = tema::FONDO; c = {.12f, .13f, .16f, .28f}; } else if (e) f = est ? tono(f, 1.18f) : vec4(.90f, .91f, .93f, 1);
  float l = 3 * esc, b = e && abajo ? 2 * esc : 0; if (on) rect(r, tono(f, est ? .76f : .84f), 8 * esc); rect({r.x, r.y + b, r.w, r.h - l}, f, 8 * esc);
  float w = (ico >= 0 ? 18 * esc + (s.empty() ? 0 : 7 * esc) : 0) + ancho(s), x = r.x + (r.w - w) / 2, cy = r.y + b + (r.h - l) / 2; if (ico >= 0) { icono(ico, x + 9 * esc, cy, 18 * esc, c); x += 25 * esc; } if (!s.empty()) texto(x, cy - .563f * 14 * esc, s, c);
  if (r.dentro(raton) && !t.empty()) { tip = t; tipR = r; } bool p = zona(r) && on; pulsado |= p; return p;
}
void Ui::termina() {
  if (!tip.empty()) { float w = ancho(tip, 3) + 18 * esc, h = 25 * esc; Rect q{fminf(fmaxf(4 * esc, tipR.x + (tipR.w - w) / 2), W - w - 4 * esc), tipR.y + tipR.h + 8 * esc, w, h}; if (q.y + h > H) q.y = tipR.y - h - 8 * esc; rect(q, tema::TINTA, 6 * esc); texto(q.x + w / 2, q.y + 5 * esc, tip, tema::BLANCO, 3, 1); }
  glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDisable(GL_DEPTH_TEST); glViewport(0, 0, W, H); glUseProgram(prog); glUniform2f(glGetUniformLocation(prog, "S"), float(W), float(H)); glUniform1i(glGetUniformLocation(prog, "t"), 0); glActiveTexture(GL_TEXTURE0); glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferData(GL_ARRAY_BUFFER, vs.size() * sizeof(V), vs.data(), GL_STREAM_DRAW);
  int o = 0; for (auto& l : ls) { glBindTexture(GL_TEXTURE_2D, l.t); glDrawArrays(GL_TRIANGLES, o, l.n); o += l.n; } glDisable(GL_BLEND); tapasPrev = tapas; clic = false;
}
}
