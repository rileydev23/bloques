// Idiomas: los textos del código están en español y data/idiomas.tsv da su traducción (una columna por idioma). Lo que falte sale en español.
#pragma once
#include <SDL.h>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>
namespace bl {
struct Idioma {
  std::vector<std::string> codigos, nombres; std::unordered_map<std::string, std::vector<std::string>> t; int cual = 0;  // columna en uso; 0 = español
  static Idioma& uno() { static Idioma i; return i; }
  void cargar(const std::string& f) {
    std::ifstream in(f, std::ios::binary); std::string l; while (std::getline(in, l)) { if (!l.empty() && l.back() == '\r') l.pop_back(); std::vector<std::string> c; for (size_t a = 0, b; a <= l.size(); a = b + 1) { b = l.find('\t', a); if (b == std::string::npos) b = l.size(); c.push_back(l.substr(a, b - a)); }
      if (c.size() < 2) continue; if (codigos.empty()) codigos = c; else if (nombres.empty()) nombres = c; else if (c.size() == codigos.size()) t[c[0]] = c; }
    if (codigos.empty()) { codigos = {"es"}; } if (nombres.size() != codigos.size()) nombres = codigos;
  }
  int busca(const std::string& c) const { for (size_t i = 0; i < codigos.size(); i++) if (codigos[i] == c) return (int)i; return -1; }
  // El primero de los idiomas preferidos del dispositivo (o del navegador) que tengamos; si no hay ninguno, inglés.
  int delSistema() const { int k = -1; if (SDL_Locale* p = SDL_GetPreferredLocales()) { for (SDL_Locale* q = p; q->language && k < 0; q++) k = busca(q->language); SDL_free(p); } if (k < 0) k = busca("en"); return k < 0 ? 0 : k; }
  void pon(const std::string& c) { int k = c == "auto" ? delSistema() : busca(c); cual = k < 0 ? delSistema() : k; }
  const char* di(const char* s) const { if (!cual) return s; auto i = t.find(s); return i == t.end() || i->second[cual].empty() ? s : i->second[cual].c_str(); }
  // Nombres de pieza: en la tabla las medidas son «#», y vuelven a su sitio en el mismo orden («Placa 1×4» -> «Placa #» -> «Plate #» -> «Plate 1×4»).
  std::string pieza(const std::string& s) const {
    std::string k, r; std::vector<std::string> n; auto cifra = [](char c) { return c >= '0' && c <= '9'; }; auto par = [&](size_t i) { return i + 1 < s.size() && ((s[i] == '\xC3' && s[i + 1] == '\x97') || (s[i] == '\xC2' && s[i + 1] == '\xBD')); };  // × y ½
    for (size_t i = 0; i < s.size();) { if (!cifra(s[i])) { k += s[i++]; continue; } size_t a = i; while (i < s.size()) { if (cifra(s[i])) i++; else if (par(i)) i += 2; else break; } n.push_back(s.substr(a, i - a)); k += '#'; }
    size_t j = 0; for (const char* p = di(k.c_str()); *p; p++) { if (*p == '#' && j < n.size()) r += n[j++]; else r += *p; } if (size_t p = r.find("\xE2\x85\x94"); p != std::string::npos) r.replace(p, 3, " 2/3"); return r;  // la letra no trae ⅔
  }
};
inline const char* tr(const char* s) { return Idioma::uno().di(s); }
inline std::string tr(const std::string& s) { return tr(s.c_str()); }
}
