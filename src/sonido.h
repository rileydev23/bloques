// Sonido: mezclador pequeño con un efecto por acción. Primero busca sonidos/<efecto>*.wav (los de cada persona), luego data/sonidos, y lo que falte lo genera.
#pragma once
#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>
namespace bl {
enum Efecto { TOMAR, ENCAJAR, SOLTAR, BOLSA_S, REMOVER, HOJA, BOTON, LISTO, FINAL, LADRILLO, TELON_S, N_EFECTOS };
struct Sonido {
  using Onda = std::vector<float>; static constexpr int HZ = 44100;
  static const char* nombre(int e) { static const char* N[N_EFECTOS] = {"tomar", "encajar", "soltar", "bolsa", "remover", "hoja", "boton", "listo", "final", "ladrillo", "telon"}; return N[e]; }
  std::vector<Onda> ondas[N_EFECTOS]; int propios = 0, tocados = 0; bool on = true;
  void cargar(const std::vector<std::string>& dirs) {
    for (int e = 0; e < N_EFECTOS; e++) ondas[e].clear();
    propios = 0; for (auto& dir : dirs) {
    bool ya[N_EFECTOS]; for (int e = 0; e < N_EFECTOS; e++) ya[e] = !ondas[e].empty();
    std::error_code ec; std::vector<std::filesystem::path> v; for (auto& d : std::filesystem::directory_iterator(std::filesystem::path(dir), ec)) v.push_back(d.path()); std::sort(v.begin(), v.end());
    for (auto& p : v) { std::string n = p.filename().string(); for (char& c : n) c = (char)tolower((unsigned char)c); if (n.size() < 5 || n.substr(n.size() - 4) != ".wav") continue; n.resize(n.size() - 4); while (!n.empty() && (isdigit((unsigned char)n.back()) || strchr(" _-", n.back()))) n.pop_back();
      for (int e = 0; e < N_EFECTOS; e++) if (n == nombre(e) && !ya[e]) { Onda o = lee(p.string()); if (!o.empty()) { ondas[e].push_back(std::move(o)); propios++; } } } }
    for (int e = 0; e < N_EFECTOS; e++) if (ondas[e].empty()) for (int k = 0; k < (e == LADRILLO || e == ENCAJAR || e == TOMAR || e == SOLTAR ? 4 : 2); k++) ondas[e].push_back(genera(e, k));
  }
  void iniciar() { SDL_AudioSpec s{}; s.freq = HZ; s.format = AUDIO_F32SYS; s.channels = 1; s.samples = 512; s.userdata = this; s.callback = [](void* u, Uint8* b, int n) { ((Sonido*)u)->mezcla((float*)b, n / 4); }; d = SDL_OpenAudioDevice(nullptr, 0, &s, nullptr, 0); if (d) SDL_PauseAudioDevice(d, 0); }
  void cerrar() { if (d) SDL_CloseAudioDevice(d); d = 0; }
  // Devuelve lo que dura, para que la animación acabe a la vez (también con el sonido apagado).
  float toca(int e, float vol = 1) { if (ondas[e].empty()) return .3f; auto& o = ondas[e][azar() % ondas[e].size()]; bool musica = e == LISTO || e == FINAL; Voz z{&o, 0, musica ? 1 : .95f + (azar() % 100) * .001f, vol}; float dura = o.size() / z.paso / HZ; if (!on) return dura; tocados++; if (d) SDL_LockAudioDevice(d); if (voces.size() >= 20) voces.erase(voces.begin()); voces.push_back(z); if (d) SDL_UnlockAudioDevice(d); return dura; }
  void enciende(bool x) { on = x; if (on) return; if (d) SDL_LockAudioDevice(d); voces.clear(); if (d) SDL_UnlockAudioDevice(d); }
  void mezcla(float* b, int n) {
    for (int i = 0; i < n; i++) b[i] = 0;
    for (auto& z : voces) for (int i = 0; i < n; i++) { size_t k = (size_t)z.pos; if (k + 1 >= z.o->size()) break; float f = float(z.pos - k); b[i] += ((*z.o)[k] * (1 - f) + (*z.o)[k + 1] * f) * z.vol; z.pos += z.paso; }
    voces.erase(std::remove_if(voces.begin(), voces.end(), [](auto& z) { return (size_t)z.pos + 1 >= z.o->size(); }), voces.end());
    for (int i = 0; i < n; i++) b[i] = tanhf(b[i]);
  }
 private:
  struct Voz { const Onda* o; double pos; float paso, vol; }; std::vector<Voz> voces; SDL_AudioDeviceID d = 0; unsigned r = 7;
  unsigned azar() { r = r * 1664525 + 1013904223; return r >> 12; } float ru() { return (azar() & 0xffff) / 32768.f - 1; }
  // Todos al mismo volumen: se iguala la energía de los 120 ms más fuertes (lo que el oído nota), no el pico.
 public:
  static float fuerza(const Onda& o) { size_t n = size_t(.12f * HZ); double c = 0, m = 0; for (size_t i = 0; i < o.size(); i++) { c += o[i] * o[i]; if (i >= n) c -= o[i - n] * o[i - n]; m = std::max(m, c); } return sqrtf(float(m / n)); }
 private:
  static void iguala(Onda& o) { for (int k = 0; k < 6; k++) { float f = fuerza(o); if (f < 1e-6f) return; for (float& x : o) { x *= .07f / f; float a = fabsf(x); if (a > .6f) x = copysignf(.6f + .35f * tanhf((a - .6f) / .35f), x); } } int f = std::min<int>((int)o.size(), HZ / 100); for (int i = 0; i < f; i++) o[o.size() - 1 - i] *= float(i) / f; }
  static Onda lee(const std::string& p) {  // cualquier WAV: a mono, 44,1 kHz, sin el silencio inicial, 4 s como mucho y al mismo nivel que los demás
    SDL_AudioSpec s; Uint8* b = nullptr; Uint32 n = 0; if (!SDL_LoadWAV(p.c_str(), &s, &b, &n)) return {}; SDL_AudioCVT c; Onda o;
    if (SDL_BuildAudioCVT(&c, s.format, s.channels, s.freq, AUDIO_F32SYS, 1, HZ) >= 0) { std::vector<Uint8> t((size_t)n * std::max(1, c.len_mult)); memcpy(t.data(), b, n); c.buf = t.data(); c.len = (int)n; if (!c.needed) c.len_cvt = (int)n; if (!c.needed || !SDL_ConvertAudio(&c)) o.assign((float*)t.data(), (float*)t.data() + c.len_cvt / 4); }
    SDL_FreeWAV(b); float m = 0; for (float x : o) m = fmaxf(m, fabsf(x)); if (m < 1e-4f) return {}; size_t i = 0; while (i < o.size() && fabsf(o[i]) < m * .02f) i++; o.erase(o.begin(), o.begin() + (long)(i > 40 ? i - 40 : 0)); if (o.size() > 4u * HZ) o.resize(4u * HZ); iguala(o); return o;
  }
  // --- efectos propios ---
  void choque(Onda& o, float t, float f, float v, float seco = 1) {  // golpe de plástico: chasquido y tres resonancias que se apagan rápido
    size_t a = size_t(t * HZ); float lp = 0, f2 = f * (1.61f + ru() * .05f), f3 = f * (2.43f + ru() * .08f); for (size_t i = 0; i < size_t(.09f * HZ) && a + i < o.size(); i++) { float x = float(i) / HZ; lp += (ru() - lp) * .55f; o[a + i] += v * (lp * expf(-x * 420 * seco) * 1.1f + sinf(6.2832f * f * x) * expf(-x * 95 * seco) * .45f + sinf(6.2832f * f2 * x) * expf(-x * 150 * seco) * .32f + sinf(6.2832f * f3 * x) * expf(-x * 210 * seco) * .2f); }
  }
  void soplo(Onda& o, float t, float dur, float v, float a0, float a1) { size_t a = size_t(t * HZ), n = size_t(dur * HZ); float l = 0, h = 0; for (size_t i = 0; i < n && a + i < o.size(); i++) { float x = float(i) / n, k = a0 + (a1 - a0) * x; l += (ru() - l) * k; h += (l - h) * .06f; o[a + i] += v * (l - h) * sinf(3.1416f * x) * sinf(3.1416f * x); } }
  void nota(Onda& o, float t, float f, float v) { size_t a = size_t(t * HZ); for (size_t i = 0; a + i < o.size(); i++) { float x = float(i) / HZ, e = fminf(1, x * 400); o[a + i] += v * e * (sinf(6.2832f * f * x) * expf(-x * 7) + .25f * sinf(6.2832f * f * 4 * x) * expf(-x * 26)); } }
  Onda genera(int e, int k) {
    Onda o; auto l = [&](float s) { o.assign(size_t(s * HZ), 0.f); }; float g = 1 + (k - 1.5f) * .05f;
    switch (e) {
      case TOMAR: l(.12f); choque(o, 0, 2100 * g, .6f, 1.5f); break;
      case ENCAJAR: l(.16f); choque(o, 0, 1250 * g, .5f, 1.3f); choque(o, .022f, 1750 * g, 1); break;  // roce y «clic»
      case SOLTAR: l(.18f); choque(o, 0, 760 * g, 1, .8f); choque(o, .055f, 900 * g, .3f); break;
      case BOLSA_S: l(1.25f); for (int i = 0; i < 9; i++) soplo(o, i * .035f + ru() * .01f, .07f, .5f, .9f, .6f); for (int i = 0; i < 46; i++) { float t = .24f + .8f * powf((ru() + 1) / 2, 1.5f); choque(o, t, 900 + 1500 * (ru() + 1) / 2, .5f * (1.15f - t * .7f)); } break;  // se rasga y caen
      case REMOVER: l(.95f); for (int i = 0; i < 42; i++) { float t = .82f * (ru() + 1) / 2; choque(o, t, 800 + 1400 * (ru() + 1) / 2, .3f + .3f * sinf(3.1416f * t / .82f)); } soplo(o, 0, .9f, .5f, .3f, .2f); break;
      case HOJA: l(.34f); soplo(o, 0, .30f, 1, .35f, .85f); soplo(o, .17f, .10f, .7f, .9f, .7f); break;
      case BOTON: l(.08f); choque(o, 0, 1500 * g, 1, 2.2f); break;
      case LISTO: l(.7f); nota(o, 0, 659.26f, .8f); nota(o, .10f, 987.77f, 1); break;
      case FINAL: l(1.7f); { const float n[5] = {523.25f, 659.26f, 783.99f, 1046.5f, 1318.5f}; for (int i = 0; i < 5; i++) nota(o, i * .12f, n[i], .8f); } break;
      case LADRILLO: l(.13f); choque(o, 0, (1000 + 170 * k), 1, 1.1f); break;
      case TELON_S: l(.6f); soplo(o, 0, .58f, 1, .05f, .30f); break; }
    iguala(o); return o;
  }
};
}
