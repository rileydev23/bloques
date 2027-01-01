// Bloques: arma el set pieza por pieza. Escenario blanco + caja de piezas + manual.
//   bloques.exe [--set 10334] [--partida archivo] [--idioma en] [--guion archivo]   (guion: órdenes para pruebas y capturas, sin mostrar ventana)
#define SDL_MAIN_HANDLED
#include <SDL.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
static constexpr bool WEB = true;
#else
static constexpr bool WEB = false;
#endif
#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include "idioma.h"
#include "intro.h"
#include "pdf.h"
#include "render.h"
#include "sonido.h"
#include "ui.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_BMP
#define STBI_ONLY_PNG
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
using namespace bl; using std::string; namespace fs = std::filesystem;
static string fmt(const char* f, ...) { char b[512]; va_list a; va_start(a, f); vsnprintf(b, 512, f, a); va_end(a); return b; }

struct App {
  Mundo m; Render r; Ui ui; Sonido so; SDL_Window* v = nullptr; string raiz, set, partida, guion; bool vivo = true, sucio = true; int W = 1600, H = 900;
  Camara cam, camObj; int foco = 0; bool panel = true, grande = false, ayuda = false, pista = false, libre = false, mayus = false, abajo = false; int busca = -1, filtroColor = -1, tab = 0, pagina = 0, encima = -1; Propuesta prop; vec2 raton; bool ratonNuevo = true;
  std::vector<Pose> vis; bool anim = false; int boton = 0; vec2 desde; bool arrastra = false, tomado = false, arrastrar = true, soltando = false; int asida = -1; string aviso; Uint32 avisoHasta = 0, guardarEn = 0;
  struct Ficha { string id, nombre; string manual, pdf, pega; int hojas = 0; uintmax_t bytes = 0; int piezas = 0, pasos = 0, puestas = 0; GLuint tex = 0; int w = 1, h = 1; }; std::vector<Ficha> fichas; bool enMenu = false; string elegido; bool partidaFija = false;
  bool conjunto = false; std::vector<char> enGrupo; int nGrupo = 0; bool porGrupo() const { return conjunto != mayus; }  // con Mayús se invierte el modo
  int act = 0, bolsaEn = 0, vuelve = -1, hayCaja[Mundo::MAXC]{}, hallo[Mundo::MAXC]{}; bool eligeIdioma = false; string idioma = "auto"; bool modal() const { return ayuda || bolsaEn || eligeIdioma; }  // caja elegida; bolsa que espera saber en qué caja; caja a la que volver tras repartir
  Pdf doc, ojea; struct Portada { string sello; int hojas = 0; std::vector<unsigned char> bmp; }; std::map<string, Portada> vistas; string manuales, selloDir; bool reintenta = false; Uint32 miraEn = 0;  // manuales: carpeta con los PDF de cada persona
  GLuint tPag = 0; int pagCargada = -1, pw = 1, ph = 1; bool hayPag = false, cargando = false;

  // Final: se pide con Listo en la última hoja. Sale el manual, vuelan las cajas y queda el modelo con su tiempo.
  bool enFinal = false, pideFinal = false, panelAntes = true, completo = false; float tFin = 0; GLuint tPan = 0; int wPan = 0; Uint32 uso = 0, tReloj = 0;
  bool ultima() const { return pagina >= m.pasos.back().pagina; }
  static float suave(float u) { u = clampf(u, 0, 1); return u * u * (3 - 2 * u); }
  float anchoPanel() const { return enFinal ? roundf(wPan * (1 - suave(tFin / .55f))) : panel ? roundf(fminf(W * (grande ? .58f : .36f), H * (grande ? 1.15f : .82f))) : 0; }
  float escala() const { return clampf(fminf(H / 900.f, W / 1150.f), .8f, 2.4f); }  // tamaño de la interfaz
  int vw() const { return std::max(64, W - (int)anchoPanel()); }
  void di(const string& s) { aviso = s; avisoHasta = SDL_GetTicks() + 2600; sucio = true; }
  void cambio() { nGrupo = 0; alPaso(); completo = !m.faltan(); if (!(m.cajas >> act & 1)) act = m.primeraCaja(); guardarEn = SDL_GetTicks() + 1200; ratonNuevo = sucio = true; }
  void enfocar(int f) {  // 0 general, 1 escenario, 2 caja
    foco = f; sucio = true; float asp = float(vw()) / H, k = fmaxf(1, 1.45f / asp);
    if (f == 0) { float a = -1750, b = 500, c = -530, d = 490; for (int i = 0; i < Mundo::MAXC; i++) if (m.cajas >> i & 1) { vec3 p = Mundo::posCaja(i); a = fminf(a, p.x - 670); b = fmaxf(b, p.x + 520); c = fminf(c, p.z - 530); } camObj = {{-520 + (a + b + 1250) / 2, 0, 40 + (c + 530) / 2}, m.cajas == 1 ? -.28f : -.12f, .80f, 3350 * k * fmaxf(1, fmaxf((b - a) / 2250, (d - c) / 2150))}; }
    else if (f == 2) camObj = {Mundo::posCaja(act) + vec3(0, 10, 20), -.12f, 1.05f, 1950 * k};
    else { vec3 a(1e9f, 1e9f, 1e9f), b = a * -1.f; for (auto& P : m.piezas) if (P.est == ESCENA) { auto& F = m.formas[m.elems[P.elem].forma]; vec3 c = P.p.en(F.c), e{F.r, F.r, F.r}; a = vmin(a, c - e); b = vmax(b, c + e); } if (a.x > b.x) { a = {-120, 0, -120}; b = {120, 60, 120}; } float d = fmaxf(length(b - a), 260); camObj.c = (a + b) * .5f; camObj.dist = clampf(d * 2.1f * k, 560, 4200); if (cam.pitch < .15f || cam.pitch > 1.2f || foco == 1) { camObj.yaw = -.55f; camObj.pitch = .6f; } }
  }
  // Una hoja del manual lleva varios pasos: se navega por hojas y m.paso es el primero que queda por hacer en la que se ve.
  std::pair<int, int> hoja(int pg) const { int a = 0, n = (int)m.pasos.size(); while (a < n && m.pasos[a].pagina < pg) a++; int b = a; while (b < n && m.pasos[b].pagina == pg) b++; return {a, b}; }
  bool hojaLista() const { auto [a, b] = hoja(pagina); bool hay = false; for (int i = a; i < b; i++) { if (!m.pasoCompleto(i)) return false; hay |= !m.pasos[i].piezas.empty(); } return hay; }
  void alPaso() { auto [a, b] = hoja(pagina); if (a == b) return; m.paso = b - 1; for (int i = a; i < b; i++) if (!m.pasoCompleto(i)) { m.paso = i; break; } }
  void irHoja(int p) { int a = pagCargada; bool habia = hayPag && animar && panel; float dura = p != pagina ? so.toca(HOJA) : 0; if (habia && p != pagina) std::swap(tPag, tAnt); pagina = p; busca = -1; zm = 1; zc = {.5f, .5f}; cargarPagina(); if (habia && dura > 0) { if (pagCargada != a && hayPag && !cargando) { tHoja = 0; dHoja = dura; sHoja = pagCargada > a ? 1 : -1; } else if (pagCargada == a) std::swap(tPag, tAnt); } alPaso(); auto [i0, i1] = hoja(pagina); if (i0 < i1 && !(m.bolsas >> m.pasos[i0].bolsa & 1)) di(fmt(tr("Esta hoja usa la bolsa %d: ábrela en la caja"), m.pasos[i0].bolsa)); cambio(); }
  void irPaso(int p) { irHoja(m.pasos[std::clamp(p, 0, (int)m.pasos.size() - 1)].pagina); }
  // Zoom del manual: zm aumentos, zc centro visible (0..1); hojaV es el marco en pantalla y hojaB la hoja entera sin zoom.
  float zm = 1; vec2 zc{.5f, .5f}, hojaB; Rect hojaV{}; bool hojaAsida = false;
  Rect hojaR(vec2& t) { float w = hojaB.x * zm, h = hojaB.y * zm; Rect d{0, 0, fminf(w, hojaV.w), fminf(h, hojaV.h)}; d.x = hojaV.x + (hojaV.w - d.w) / 2; d.y = hojaV.y + (hojaV.h - d.h) / 2; t = {d.w / w, d.h / h}; zc = {clampf(zc.x, t.x / 2, 1 - t.x / 2), clampf(zc.y, t.y / 2, 1 - t.y / 2)}; return d; }
  void zoomHoja(float k, vec2 p) { vec2 t; Rect d = hojaR(t); vec2 u{zc.x - t.x / 2 + (p.x - d.x) / (hojaB.x * zm), zc.y - t.y / 2 + (p.y - d.y) / (hojaB.y * zm)}; zm = clampf(zm * k, 1, 6); d = hojaR(t); zc = {u.x - (p.x - d.x) / (hojaB.x * zm) + t.x / 2, u.y - (p.y - d.y) / (hojaB.y * zm) + t.y / 2}; hojaR(t); sucio = true; }
  bool buscada(const Pieza& P) const {
    if (busca >= 0) return P.elem == busca;
    if (filtroColor >= 0) return m.elems[P.elem].color == filtroColor;
    if (pista) { auto [a, b] = hoja(pagina); if (a == b) { a = m.paso; b = a + 1; } for (int i = a; i < b; i++) for (auto& [e, c] : m.pasos[i].piezas) if (e == P.elem && m.colocadas(e) < m.necesarias(e, i)) return true; }
    return false;
  }
  Rayo rayo() const { return r.rayo(cam, raton.x, raton.y); }
  bool enCaja() const { Rayo q = rayo(); if (q.d.y > -.01f) return false; vec3 p = q.o + q.d * ((40 - q.o.y) / q.d.y); return m.cajaEn(p, 60) >= 0 && m.rayo(q, ESCENA).pieza < 0; }
  vec3 puntoCaja() const { Rayo q = rayo(); return q.o + q.d * ((40 - q.o.y) / q.d.y); }
  // ---- menú de sets
  string rutaPartida(const string& id) { char* pp = SDL_GetPrefPath("bloques", "bloques"); string t = string(pp ? pp : "") + id + ".sav"; SDL_free(pp); return t; }
  static string sello(const fs::path& p) { std::error_code e; auto t = fs::last_write_time(p, e); return p.filename().string() + fmt(":%llu:%lld;", (unsigned long long)fs::file_size(p, e), (long long)t.time_since_epoch().count()); }
  static bool esPdf(const fs::path& p) { string x = p.extension().string(); for (char& c : x) c = (char)tolower((unsigned char)c); return x == ".pdf"; }
  string selloManuales() const { std::error_code ec; std::vector<string> v; for (auto& d : fs::directory_iterator(fs::path(manuales), ec)) if (esPdf(d.path())) v.push_back(sello(d.path())); std::sort(v.begin(), v.end()); string t; for (auto& x : v) t += x; return t; }
  // ¿Es este PDF el manual de la ficha? Por su nombre o por su tamaño exacto, y siempre con las hojas que espera el paso a paso.
  bool esManual(const Ficha& f, const fs::path& p, string& pega) {
    if (f.manual.empty()) return false; string num = f.manual.substr(0, f.manual.find('.')); if (p.filename().string().find(num) == string::npos && Pdf::bytes(p.string()) != f.bytes) return false;
    auto& o = vistas[p.string()]; string t = sello(p); if (o.sello != t || !o.hojas) { o = {t, 0, {}}; if (ojea.abrir(p.string())) { o.hojas = ojea.paginas(); ojea.lista(1, 900, o.bmp, true); } ojea.cerrar(); }
    if (!o.hojas) { pega = tr("No se puede leer el PDF"); return false; } if (o.hojas != f.hojas) { pega = fmt(tr("El PDF tiene %d hojas y debe tener %d"), o.hojas, f.hojas); return false; } return true;
  }
  void leerFichas() {
    for (auto& f : fichas) if (f.tex) glDeleteTextures(1, &f.tex);
    fichas.clear(); std::error_code ec; auto lineas = [](const fs::path& p) { std::ifstream i(p); string l; int n = 0; while (std::getline(i, l)) n += !l.empty() && l[0] != '#'; return n; }; selloDir = selloManuales(); reintenta = false;
    for (auto& d : fs::directory_iterator(fs::path(raiz) / "sets", ec)) { if (!fs::exists(d.path() / "piezas.tsv")) continue; Ficha f; f.id = f.nombre = d.path().filename().string();
      std::ifstream i(d.path() / "set.tsv"); string l; while (std::getline(i, l)) { if (!l.empty() && l.back() == '\r') l.pop_back(); size_t t = l.find('\t'); if (t == string::npos) continue; string k = l.substr(0, t), x = l.substr(t + 1); if (k == "nombre") f.nombre = x; else if (k == "manual") f.manual = x; else if (k == "hojas") f.hojas = atoi(x.c_str()); else if (k == "bytes") f.bytes = strtoull(x.c_str(), nullptr, 10); }
      f.piezas = lineas(d.path() / "piezas.tsv"); f.pasos = lineas(d.path() / "pasos.tsv");
      if (guion.empty()) { std::ifstream g(rutaPartida(f.id)); if (std::getline(g, l)) while (std::getline(g, l)) { int e, est; if (sscanf(l.c_str(), "%d %d", &e, &est) == 2) f.puestas += est == ESCENA; } }
      for (auto& p : fs::directory_iterator(fs::path(manuales), ec)) if (f.pdf.empty() && esPdf(p.path()) && esManual(f, p.path(), f.pega)) f.pdf = p.path().string();
      if (!f.pdf.empty()) f.pega.clear(); reintenta |= f.pega == tr("No se puede leer el PDF");
      if (!f.pdf.empty()) { auto& o = vistas[f.pdf].bmp; int n; if (unsigned char* p = o.empty() ? nullptr : stbi_load_from_memory(o.data(), (int)o.size(), &f.w, &f.h, &n, 3)) { glGenTextures(1, &f.tex); glBindTexture(GL_TEXTURE_2D, f.tex); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, f.w, f.h, 0, GL_RGB, GL_UNSIGNED_BYTE, p); glGenerateMipmap(GL_TEXTURE_2D); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); stbi_image_free(p); } }
      fichas.push_back(f); }
    std::sort(fichas.begin(), fichas.end(), [](auto& a, auto& b) { return a.id < b.id; });
  }
  void vigilar(Uint32 t) {  // en el menú: si aparece o cambia un PDF en la carpeta, se nota solo
    if (!enMenu || t < miraEn) return; miraEn = t + 1000; if (!reintenta && selloManuales() == selloDir) return; std::vector<string> antes; for (auto& f : fichas) if (!f.pdf.empty()) antes.push_back(f.id); leerFichas(); sucio = true;
    for (auto& f : fichas) if (!f.pdf.empty() && std::find(antes.begin(), antes.end(), f.id) == antes.end()) di(fmt(tr("%s: manual reconocido. Ya puedes armarlo"), tr(f.nombre).c_str()));
  }
  void recibir(const string& ruta) {  // un archivo soltado en la ventana
    fs::path p(ruta); if (!esPdf(p)) { di(tr("Suelta el PDF de instrucciones de un set")); return; } string pega;
    for (auto& f : fichas) { if (!esManual(f, p, pega)) continue; std::error_code ec, e2; fs::create_directories(manuales, ec); fs::path a = fs::path(manuales) / f.manual; if (!fs::equivalent(p, a, e2)) { fs::copy_file(p, a, fs::copy_options::overwrite_existing, ec); if (ec) { di(tr("No se pudo copiar el PDF a la carpeta manuales")); return; } } string n = tr(f.nombre); if (enMenu) leerFichas(); di(fmt(tr("%s: manual reconocido. Ya puedes armarlo"), n.c_str())); return; }
    di(pega.empty() ? tr("Ese PDF no es de ninguno de los sets disponibles") : pega);
  }
  void abrirCarpeta() {
#ifdef __EMSCRIPTEN__
    EM_ASM({ Manuales.elegir(); }); return;
#endif
    std::error_code ec; fs::create_directories(manuales, ec); string u = "file:///"; for (unsigned char c : fs::absolute(manuales).generic_string()) if (isalnum(c) || strchr("/:.-_~", c)) u += (char)c; else u += fmt("%%%02X", c); if (SDL_OpenURL(u.c_str())) di(fmt(tr("La carpeta es %s"), manuales.c_str())); }
  void elegir(const Ficha& f) { if (f.pdf.empty()) di(f.pega.empty() ? fmt(WEB ? tr("Falta su manual: arrastra aquí %s") : tr("Falta su manual: deja %s en la carpeta manuales"), f.manual.c_str()) : f.pega); else elegido = f.id; }
  // Sonido: el botón sale en la intro, el menú y el juego; se recuerda de una vez para otra.
  string rutaAjustes() const { char* pp = SDL_GetPrefPath("bloques", "bloques"); string t = string(pp ? pp : "") + "ajustes.txt"; SDL_free(pp); return t; }
  void guardarAjustes() { if (guion.empty()) { std::ofstream o(rutaAjustes()); o << "sonido " << so.on << "\narrastrar " << arrastrar << "\nidioma " << idioma << "\n"; } }
  void modoArrastrar(bool x) { devolver(); asida = -1; arrastrar = x; guardarAjustes(); di(x ? tr("Arrastra las piezas para moverlas") : tr("Clic para tomar la pieza y otro para ponerla")); sucio = true; }
  void sonido(bool on) { so.enciende(on); guardarAjustes(); if (on) so.toca(ENCAJAR); if (!enIntro()) di(on ? tr("Sonido activado") : tr("Sonido apagado")); sucio = true; }
  void leerAjustes() { std::ifstream i(rutaAjustes()); string k, v; while (i >> k >> v) { if (k == "sonido") so.on = atoi(v.c_str()); if (k == "arrastrar") arrastrar = atoi(v.c_str()); if (k == "idioma") idioma = v; } }
  // Idioma: el del dispositivo (o del navegador) mientras no se elija otro.
  void titulo() { string t = "Bloques"; if (!enMenu) for (auto& f : fichas) if (f.id == set) t += " · " + tr(f.nombre); SDL_SetWindowTitle(v, t.c_str()); }
  void aplicaIdioma(const string& c) {
    Idioma::uno().pon(c);
#ifdef __EMSCRIPTEN__
    EM_ASM({ document.documentElement.lang = UTF8ToString($0); }, Idioma::uno().codigos[Idioma::uno().cual].c_str());
#endif
  }
  void ponIdioma(const string& c) { idioma = c; aplicaIdioma(c); guardarAjustes(); eligeIdioma = false; avisoHasta = 0; if (enMenu) leerFichas(); titulo(); sucio = true; }
  void ventanaIdioma(float s, bool clic) {
    auto& I = Idioma::uno(); const int n = (int)I.codigos.size() + 1; const float fh = 44 * s, w = 330 * s, h = n * fh + 76 * s; ui.tapa({0, 0, (float)W, (float)H}); ui.rect({0, 0, (float)W, (float)H}, {.1f, .1f, .12f, .45f}); Rect q{(W - w) / 2, (H - h) / 2, w, h}; ui.tarjeta(q, 16);
    ui.icono(I_LANGUAGE, q.x + 38 * s, q.y + 33 * s, 26 * s, tema::AZUL); ui.texto(q.x + 60 * s, q.y + 18 * s, tr("Idioma"), tema::TINTA, 2); string el; ui.clic = clic;
    for (int i = 0; i < n; i++) { string c = i ? I.codigos[i - 1] : "auto", t = i ? I.nombres[i - 1] : string(tr("Automático")) + ": " + I.nombres[I.delSistema()]; if (ui.boton({q.x + 22 * s, q.y + 62 * s + i * fh, w - 44 * s, 38 * s}, -1, t, idioma == c ? ACTIVO : NORMAL)) el = c; }
    ui.clic = false; if (!el.empty()) ponIdioma(el); else if (clic && !q.dentro(ui.raton)) { eligeIdioma = false; sucio = true; }
  }
  void botonSonido(float x, float y, float hb, float s) { ui.tarjeta({x - 7 * s, y - 7 * s, hb + 14 * s, hb + 14 * s}); if (ui.boton({x, y, hb, hb}, so.on ? I_VOLUME_HIGH : I_VOLUME_MUTE, "", 0, true, so.on ? tr("Apagar el sonido (F2)") : tr("Encender el sonido (F2)"))) sonido(!so.on); }
  // Pantalla de inicio: se arma la palabra, y la última imagen sube como un telón que descubre el menú. Cualquier tecla o clic la salta.
  Intro in; Render ri; float tIn = -1, telon = -1; GLuint tTel = 0, fTel = 0; int wTel = 0, hTel = 0;
  bool enIntro() const { return tIn >= 0; }
  void empezarIntro() { Mundo x; if (!x.cargarFormas(raiz, Intro::formas())) return; in.armar(); if (ri.iniciar(x)) { tIn = 0; telon = -1; } else ri.liberar(); sucio = true; }
  void saltarIntro() { if (enIntro() && telon < 0) { telon = 0; so.toca(TELON_S); } sucio = true; }
  void acabarIntro() { tIn = telon = -1; ri.liberar(); if (tTel) { glDeleteTextures(1, &tTel); glDeleteFramebuffers(1, &fTel); tTel = fTel = 0; } sucio = true; }
  void escenaIntro() {
    std::vector<std::vector<Inst>> f(Intro::formas().size()); for (auto& B : in.b) { if (tIn <= B.cae) continue; Pose p = Intro::pose(B, tIn); f[B.forma].push_back({{p.q.x, p.q.y, p.q.z, p.q.w}, {p.t.x, p.t.y, p.t.z}, 1, {B.rgb.x, B.rgb.y, B.rgb.z}, 0}); }
    float k = clampf(tIn / (in.fin + Intro::PAUSA), 0, 1); k = k * k * (3 - 2 * k); Camara c; c.c = {0, 78, 0}; c.yaw = lerpf(-.55f, -.16f, k); c.pitch = lerpf(.34f, .20f, k); c.dist = fmaxf(1750 * H / W * 1.12f, 1000) * lerpf(1.12f, 1, k);
    ri.tam(W, H); ri.escena(f, c, 0, 0, W, H);
  }
  void cuadroIntro(float dt) {
    if (telon < 0) { float a = tIn; tIn += dt; bool toca = false; for (auto& B : in.b) toca |= a < B.cae + Intro::VUELO && tIn >= B.cae + Intro::VUELO; if (toca) so.toca(LADRILLO, .7f); if (a < in.fin + .12f && tIn >= in.fin + .12f) so.toca(LISTO, .8f); anim = true; ratonNuevo = false; escenaIntro(); if (tIn > in.fin + Intro::PAUSA) { telon = 0; so.toca(TELON_S); } float s = escala(); ui.empieza(W, H, s); botonSonido(W - 74 * s, 26 * s, 34 * s, s); ui.termina(); return; }
    if (!tTel) { escenaIntro(); wTel = W; hTel = H; glGenTextures(1, &tTel); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tTel); glBindFramebuffer(GL_FRAMEBUFFER, 0); glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, 0, 0, W, H, 0); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glGenFramebuffers(1, &fTel); glBindFramebuffer(GL_FRAMEBUFFER, fTel); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tTel, 0); glBindFramebuffer(GL_FRAMEBUFFER, 0); }
    telon += dt / Intro::TELON; if (telon >= 1) { acabarIntro(); menu(); return; }
    menu(); int y = int(H * telon * telon * (3 - 2 * telon)); glBindFramebuffer(GL_READ_FRAMEBUFFER, fTel); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0); glDisable(GL_SCISSOR_TEST); glBlitFramebuffer(0, 0, wTel, hTel, 0, y, W, y + H, GL_COLOR_BUFFER_BIT, GL_LINEAR); glBindFramebuffer(GL_FRAMEBUFFER, 0); anim = true; ratonNuevo = false;
  }
  void irMenu() { if (!m.mano.vacia()) m.cancelar(); if (!set.empty() && partida.size() && !m.guardar(partida)) { di(tr("No se pudo guardar la partida")); return; } guardarEn = 0; avisoHasta = 0; leerFichas(); enMenu = sucio = true; ayuda = false; boton = 0; if (enFinal) { enFinal = false; panel = panelAntes; } }
  bool abrirSet(const string& id) {  // deja la app lista para armar ese set, con su partida guardada
    if (id != set) {
      Mundo x; try { if (!x.cargar(raiz, id)) { di(fmt(tr("No se pudo abrir el set: %s"), x.error.c_str())); return false; } } catch (std::exception& e) { di(fmt(tr("Datos dañados: %s"), e.what())); return false; }
      if (!set.empty()) r.liberar();
      m = std::move(x); set = id; if (!r.iniciar(m)) SDL_Log("aviso GL al iniciar");
      if (!partidaFija && guion.empty()) partida = rutaPartida(id);
      bool nueva = true; if (partida.size() && fs::exists(partida)) { if (m.leer(partida)) nueva = false; else { std::error_code ec; fs::rename(partida, partida + ".dañada", ec); di(tr("La partida guardada no se pudo leer; empiezas de nuevo")); } }
      vis.assign(m.piezas.size(), {}); for (size_t i = 0; i < vis.size(); i++) vis[i] = m.piezas[i].p; pararAnim(); prop = {}; act = m.primeraCaja(); bolsaEn = 0; vuelve = -1; busca = filtroColor = encima = -1; tab = 0; pista = abajo = false; nGrupo = 0; pagCargada = -1; hayPag = false; doc.cerrar(); for (auto& f : fichas) if (f.id == id && !f.pdf.empty()) doc.abrir(f.pdf); pagina = m.pasos[m.paso].pagina; zm = 1; zc = {.5f, .5f}; alPaso(); completo = !m.faltan(); ayuda = nueva && guion.empty();
    }
    enMenu = false; enfocar(0); cam = camObj; ratonNuevo = sucio = true; titulo(); return true;
  }
  void franja(Rect q, float paso) {  // placa amarilla con tachones, vista desde arriba
    ui.rect(q, tema::AMARILLO); for (float y = q.y + paso / 2; y + paso / 2 <= q.y + q.h + 1; y += paso) for (float x = q.x + paso / 2; x - paso / 2 < q.x + q.w; x += paso) ui.tachon(x, y, paso * .31f, {.985f, .765f, .03f, 1});
  }
  void menu() {
    using namespace tema; glBindFramebuffer(GL_FRAMEBUFFER, 0); glDisable(GL_SCISSOR_TEST); glViewport(0, 0, W, H); glClearColor(FONDO.x, FONDO.y, FONDO.z, 1); glClear(GL_COLOR_BUFFER_BIT);
    float s = escala(); ui.empieza(W, H, s); const bool mod = eligeIdioma, ck = ui.clic; const vec2 rat = raton; if (mod) { ui.clic = false; ui.raton = raton = {-1e4f, -1e4f}; } float M = 48 * s, esp = 28 * s, sup = 150 * s, pie = 146 * s;
    franja({0, 0, (float)W, 200 * s}, 40 * s); ui.sombra({0, 196 * s, (float)W, 4 * s}, 0, 8 * s, .20f); { float w = fmaxf(ui.ancho("Bloques", 4), ui.ancho(tr("¿Qué quieres armar?"), 1)) + 96 * s; ui.tarjeta({M, 28 * s, w, 94 * s}, 14); ui.icono(I_CUBE, M + 40 * s, 75 * s, 44 * s, {.84f, .10f, .10f, 1}); ui.texto(M + 74 * s, 33 * s, "Bloques", TINTA, 4); ui.texto(M + 76 * s, 88 * s, tr("¿Qué quieres armar?"), GRIS, 1); }
    botonSonido(W - M - 41 * s, 35 * s, 34 * s, s); { auto& I = Idioma::uno(); const string& t = I.nombres[I.cual]; float bw = ui.anchoBoton(I_LANGUAGE, t), x = W - M - 65 * s - bw; ui.tarjeta({x - 7 * s, 28 * s, bw + 14 * s, 48 * s}); if (ui.boton({x, 35 * s, bw, 34 * s}, I_LANGUAGE, t, 0, true, tr("Cambiar el idioma"))) eligeIdioma = sucio = true;
      if (WEB) { x -= 62 * s; ui.tarjeta({x - 7 * s, 28 * s, 48 * s, 48 * s}); if (ui.boton({x, 35 * s, 34 * s, 34 * s}, I_INFORMATION_CIRCLE, "", 0, true, tr("Créditos y licencias"))) SDL_OpenURL("creditos.html"); } }
    int n = (int)fichas.size(); if (!n) ui.texto(M, 230 * s, tr("No hay sets en la carpeta sets"), GRIS, 1);
    int col = std::max(1, std::min(n, int((W - 2 * M + esp) / (300 * s + esp)))); float cw = fminf(440 * s, (W - 2 * M - esp * (col - 1)) / col); int fil = (n + col - 1) / std::max(1, col); float iw = cw * .64f, disp = (H - sup - 30 * s - esp * (fil - 1)) / std::max(1, fil) - pie; if (iw > disp) iw = fmaxf(60 * s, disp);
    for (int k = 0; k < n; k++) { auto& f = fichas[k]; Rect q{M + (k % col) * (cw + esp), sup + (k / col) * (iw + pie + esp), cw, iw + pie}; bool e = q.dentro(raton); if (e) q.y -= 3 * s; ui.sombra({q.x, q.y + 6 * s, q.w, q.h}, 14 * s, (e ? 20 : 13) * s, e ? .38f : .28f); ui.rect(q, BLANCO, 14 * s);
      Rect im{q.x + 12 * s, q.y + 12 * s, cw - 24 * s, iw}; if (f.tex) { float k = fminf(im.w / f.w, im.h / f.h); ui.imagen(f.tex, {im.x + (im.w - f.w * k) / 2, im.y + (im.h - f.h * k) / 2, f.w * k, f.h * k}); } else { ui.rect(im, FONDO, 10 * s); const bool chico = im.h < 170 * s; float cx = im.x + im.w / 2, cy = im.y + im.h / 2 - (chico ? 34 : 56) * s; ui.icono(f.pdf.empty() ? I_LOCK_CLOSED : I_CUBE, cx, cy, (chico ? 34 : 52) * s, {.62f, .65f, .70f, 1}); if (f.pdf.empty()) { auto linea = [&](float y, const string& t) { ui.texto(cx, y, t, GRIS, ui.ancho(t) > im.w - 8 * s ? 3 : 0, 1); }; cy += (chico ? 22 : 40) * s; ui.texto(cx, cy, f.pega.empty() ? tr("Falta su manual") : tr("Este manual no sirve"), TINTA, 1, 1); linea(cy + 27 * s, f.pega.empty() ? fmt(tr("Arrastra aquí %s"), f.manual.c_str()) : f.pega); if (!chico) linea(cy + 48 * s, WEB ? tr("Se queda en tu navegador, no se sube") : tr("o déjalo en la carpeta manuales")); } }
      float x = q.x + 18 * s, y = q.y + iw + 18 * s; ui.texto(x, y, tr(f.nombre), TINTA, 1); ui.texto(q.x + cw - 18 * s, y + 3 * s, f.id, GRIS, 0, 2);
      ui.icono(I_CUBE, x + 8 * s, y + 39 * s, 16 * s, GRIS); float t = ui.texto(x + 21 * s, y + 31 * s, fmt(tr("%d piezas"), f.piezas), GRIS) + 16 * s; ui.icono(I_BOOK, t + 8 * s, y + 39 * s, 16 * s, GRIS); ui.texto(t + 21 * s, y + 31 * s, fmt(tr("%d pasos"), f.pasos), GRIS); if (f.puestas) ui.texto(q.x + cw - 18 * s, y + 31 * s, fmt(tr("%d puestas"), f.puestas), VERDE, 0, 2);
      Rect b{x, y + 58 * s, cw - 36 * s, 6 * s}; ui.rect(b, LINEA, 3 * s); if (f.puestas) ui.rect({b.x, b.y, fmaxf(6 * s, b.w * f.puestas / std::max(1, f.piezas)), b.h}, VERDE, 3 * s);
      if (f.pdf.empty()) { float m2 = (cw - 36 * s - 8 * s) / 2; if (ui.boton({x, y + 76 * s, m2, 40 * s}, I_FILE_TRAY_FULL, WEB ? tr("Elegir el PDF") : tr("Abrir carpeta"), NORMAL)) abrirCarpeta(); if (ui.boton({x + m2 + 8 * s, y + 76 * s, m2, 40 * s}, I_DOWNLOAD, tr("Bajar de LEGO"), ACTIVO, true, tr("Abre la página oficial de instrucciones en tu navegador"))) SDL_OpenURL(("https://www.lego.com/service/building-instructions/" + f.id).c_str()); ui.zona(q); continue; }
      bool z = ui.boton({x, y + 76 * s, cw - 36 * s, 40 * s}, I_PLAY, f.puestas ? tr("Seguir armando") : tr("Empezar"), ACTIVO); if (ui.zona(q) || z) elegir(f); }
    if (avisoHasta) { float w = ui.ancho(aviso) + 32 * s; Rect q{(W - w) / 2, H - 60 * s, w, 34 * s}; ui.rect(q, {.13f, .14f, .16f, .94f}, 17 * s); ui.texto(q.x + w / 2, q.y + 9 * s, aviso, {1, 1, 1, 1}, 0, 1); }
    if (mod) { ui.raton = raton = rat; ventanaIdioma(s, ck); }
    ui.termina(); if (!elegido.empty()) { string id = elegido; elegido.clear(); abrirSet(id); sucio = true; }
  }
  void apuntar() {  // recalcula propuesta o pieza señalada
    ratonNuevo = false; int e = -1; bool fuera = raton.x >= vw() || ui.encima(raton) || modal() || enFinal;
    if (!m.mano.vacia()) { prop = m.proponer(rayo(), tab, libre, abajo); if (enCaja()) { vec3 p = puntoCaja(); prop = {}; prop.g = {m.mano.q, {p.x, Mundo::CH + 40, p.z}}; prop.opciones = -1; } }
    else if (!fuera && boton != 3 && boton != 2) { Golpe a = m.rayo(rayo(), ESCENA), b = m.rayo(rayo(), CAJA); e = a.t < b.t ? a.pieza : b.pieza; }
    if (e != encima || !m.mano.vacia()) sucio = true;
    encima = e; const bool gr = e >= 0 && m.piezas[e].est == ESCENA && porGrupo(); if (gr && nGrupo && enGrupo[e]) return;  // sigue sobre el mismo conjunto
    if (nGrupo) { nGrupo = 0; sucio = true; } if (gr) { auto g = m.grupo(e); enGrupo.assign(m.piezas.size(), 0); for (int i : g) enGrupo[i] = 1; nGrupo = (int)g.size(); sucio = true; }
  }
  void coger(int id, bool grupo) { bool deCaja = m.piezas[id].est == CAJA; m.tomar(id, grupo); tab = 0; encima = -1; so.toca(TOMAR); vuelve = deCaja && foco == 2 ? act : -1; if (vuelve >= 0) enfocar(1); cambio(); }
  void devolver() { if (m.mano.vacia()) return; m.cancelar(); tab = 0; if (vuelve >= 0) { act = vuelve; enfocar(2); vuelve = -1; } cambio(); }
  // Al arrastrar, la pieza nunca se queda pegada: encaja, cae en una caja o vuelve a su sitio.
  void soltarArrastre() { if (m.mano.vacia()) return; if (ui.encima(raton) || raton.x >= vw() || modal()) { soltando = sucio = true; return; } dejar(); if (!m.mano.vacia()) { devolver(); di(tr("Ahí no cabe: la pieza vuelve a su sitio")); } }
  void soltada(int k) { so.toca(SOLTAR); tab = 0; if (vuelve >= 0 && m.cajas >> vuelve & 1) { act = vuelve; enfocar(2); } else act = k; vuelve = -1; cambio(); }
  // reparto directo: lo que llevas en la mano, o la pieza señalada, a la caja k
  void meter(int k) {
    if (k < 0 || k >= Mundo::MAXC || !(m.cajas >> k & 1)) { di(fmt(tr("No hay caja %d. Añádela con +"), k + 1)); return; } vec3 c = Mundo::posCaja(k);
    if (m.mano.vacia() && encima >= 0 && m.piezas[encima].est == CAJA) { int de = m.cajaDe(encima), el = m.piezas[encima].elem; if (de == k) return; std::vector<int> ids; for (size_t i = 0; i < m.piezas.size(); i++) if ((int)i == encima || (mayus && m.piezas[i].elem == el && m.cajaDe((int)i) == de)) ids.push_back((int)i); m.foto(); m.mover(ids, k); so.toca(SOLTAR); di(ids.size() > 1 ? fmt(tr("%d piezas iguales, a la caja %d"), (int)ids.size(), k + 1) : fmt(tr("A la caja %d"), k + 1)); encima = -1; cambio(); return; }
    if (m.mano.vacia() && encima >= 0) { m.tomar(encima, porGrupo()); vuelve = -1; } if (m.mano.vacia()) return;
    int n = m.semilla * 7 + m.mano.ids[0]; m.manoACaja(c + vec3(float(n * 97 % 700 - 350), 0, float(n * 61 % 460 - 230))); di(fmt(tr("A la caja %d"), k + 1)); soltada(k);
  }
  void porConjunto() { conjunto = !conjunto; ratonNuevo = true; di(conjunto ? tr("Por conjunto: tomas todo lo que esté unido") : tr("Por pieza: tomas una a una")); }
  void otraCaja() { if (!m.mano.vacia()) return; if (m.cajas + 1 == 1u << Mundo::MAXC) { di(tr("No caben más cajas")); return; } m.foto(); act = m.ponerCaja(); enfocar(0); di(fmt(tr("Caja %d lista"), act + 1)); cambio(); }
  void quitar() { if (!m.mano.vacia() || !(m.cajas & (m.cajas - 1))) return; int q = act, n = hayCaja[q]; m.foto(); act = m.quitarCaja(q); if (foco) enfocar(foco); else enfocar(0); di(n ? fmt(tr("Caja %d quitada. Sus piezas están en la %d"), q + 1, act + 1) : fmt(tr("Caja %d quitada"), q + 1)); cambio(); }
  void dejar() {
    if (m.mano.vacia()) return; apuntar(); if (enCaja()) { vec3 p = puntoCaja(); int k = m.cajaEn(p, 60); m.manoACaja(p); soltada(k); return; }
    if (!prop.valida) { di(tr("Ahí no cabe. Gira la pieza, prueba Tab o mantén Alt para colocarla libre")); return; }
    int p0 = m.paso; bool antes = m.pasoCompleto(p0), lista = hojaLista(); m.soltar(prop); so.toca(prop.encaja ? ENCAJAR : SOLTAR); tab = 0; const bool fin = !completo && !m.faltan();
    if ((!lista && hojaLista()) || (!antes && m.pasoCompleto(p0))) celebrar(false);
    if (fin) di(ultima() ? tr("¡Esa era la última pieza! Pulsa Listo") : tr("¡Esa era la última pieza! Ve a la última hoja y pulsa Listo")); else if (!lista && hojaLista()) di(ultima() ? tr("Hoja completa") : tr("Hoja completa. Enter: siguiente hoja")); else if (!antes && m.pasoCompleto(p0)) { alPaso(); di(fmt(tr("Paso %d listo. Sigue el %d"), m.pasos[p0].impreso, m.pasos[m.paso].impreso)); } cambio();
  }
  void girar(int eje, int s) {
    if (m.mano.vacia()) return; vec3 e{0, 1, 0}; auto cerca = [](vec3 v) { return fabsf(v.x) > fabsf(v.z) ? vec3(v.x > 0 ? 1 : -1, 0, 0) : vec3(0, 0, v.z > 0 ? 1 : -1); };
    if (eje == 1) e = cerca({cosf(cam.yaw), 0, -sinf(cam.yaw)}); if (eje == 2) e = cerca({sinf(cam.yaw), 0, cosf(cam.yaw)});
    m.girar(e, s * (mayus ? PI / 12 : PI / 2)); tab = 0; ratonNuevo = sucio = true;
  }
  void tecla(SDL_Keycode k, bool ctrl) {
    if (k == SDLK_F2) { sonido(!so.on); return; }
    if (k == SDLK_F3 && !enIntro()) { modoArrastrar(!arrastrar); return; }
    if (enIntro() && k != SDLK_F11) { saltarIntro(); return; }
    if (eligeIdioma && k != SDLK_F11) { if (k == SDLK_ESCAPE) { eligeIdioma = false; sucio = true; } return; }
    sucio = true; if (enMenu) { if (k == SDLK_ESCAPE && !set.empty()) abrirSet(set); else if (k >= SDLK_1 && k <= SDLK_9 && k - SDLK_1 < (int)fichas.size()) elegir(fichas[k - SDLK_1]); else if (k == SDLK_F11) SDL_SetWindowFullscreen(v, SDL_GetWindowFlags(v) & SDL_WINDOW_FULLSCREEN_DESKTOP ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP); return; }
    if (enFinal) { if (k == SDLK_ESCAPE) volver(); else if (k == SDLK_F11) SDL_SetWindowFullscreen(v, SDL_GetWindowFlags(v) & SDL_WINDOW_FULLSCREEN_DESKTOP ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP); return; }
    if (completo && ultima() && !modal() && m.mano.vacia() && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) { listo(); return; }
    if (ctrl) { if (k == SDLK_z || k == SDLK_y) { pararAnim(); bool ok = (k == SDLK_z && !mayus) ? m.deshacer() : m.rehacer(); di(ok ? (k == SDLK_z && !mayus ? tr("Deshecho") : tr("Rehecho")) : tr("No hay más")); tab = 0; cambio(); } return; }
    switch (k) {
      case SDLK_q: girar(0, 1); break; case SDLK_e: girar(0, -1); break; case SDLK_w: girar(1, -1); break; case SDLK_s: girar(1, 1); break; case SDLK_a: girar(2, 1); break; case SDLK_d: girar(2, -1); break;
      case SDLK_TAB: tab += mayus ? (tab ? -1 : 0) : 1; if (prop.opciones >= 0 && tab > prop.opciones) tab = 0; ratonNuevo = true; break;
      case SDLK_x: if (!m.mano.vacia()) { abajo = !abajo; tab = 0; ratonNuevo = true; } break;
      case SDLK_1: case SDLK_2: case SDLK_3: case SDLK_4: case SDLK_5: case SDLK_6: case SDLK_7: case SDLK_8: case SDLK_9: meter(k - SDLK_1); break; case SDLK_n: otraCaja(); break; case SDLK_c: porConjunto(); break;
      case SDLK_ESCAPE: if (bolsaEn) bolsaEn = 0; else if (ayuda) ayuda = false; else if (!m.mano.vacia()) devolver(); else { busca = filtroColor = -1; pista = false; } break;
      case SDLK_DELETE: case SDLK_BACKSPACE: if (m.mano.vacia() && encima >= 0 && m.piezas[encima].est == ESCENA) m.tomar(encima, porGrupo()); if (!m.mano.vacia()) { meter(act); } break;
      case SDLK_f: enfocar(1); break; case SDLK_b: enfocar(2); break; case SDLK_v: enfocar(0); break; case SDLK_SPACE: enfocar(foco == 2 ? 1 : 2); break;
      case SDLK_m: panel = !panel; break; case SDLK_h: pista = !pista; busca = filtroColor = -1; break; case SDLK_r: revolver(); break; case SDLK_F1: ayuda = !ayuda; break;
      case SDLK_RETURN: case SDLK_KP_ENTER: case SDLK_RIGHT: case SDLK_PAGEDOWN: irHoja(pagina + 1); break; case SDLK_LEFT: case SDLK_PAGEUP: irHoja(pagina - 1); break;
      case SDLK_F11: SDL_SetWindowFullscreen(v, SDL_GetWindowFlags(v) & SDL_WINDOW_FULLSCREEN_DESKTOP ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP); break; }
  }
  void revolver() { if (!m.mano.vacia()) return; m.foto(); std::vector<Pose> de(m.piezas.size()); for (size_t i = 0; i < de.size(); i++) de[i] = m.piezas[i].p; m.remover(act); cae.assign(m.piezas.size(), 0); float t = so.toca(REMOVER); if (animar) { deCaja = de; agitar(act, t, 30); } cambio(); }
  void abrir(int b, int k = 0) {  // k < 0: en una caja nueva
    if (!m.mano.vacia()) return; if (k < 0 && m.cajas + 1 == 1u << Mundo::MAXC) { di(tr("No caben más cajas")); return; } m.foto(); bool nueva = k < 0; if (nueva) k = m.ponerCaja(); act = k; if (foco == 2 || nueva) enfocar(foco == 2 ? 2 : 0); std::vector<int> n; for (size_t i = 0; i < m.piezas.size(); i++) if (m.piezas[i].est == BOLSA) n.push_back((int)i); m.abrirBolsa(b, k); for (int i : n) if (m.piezas[i].est == CAJA) vis[i] = m.piezas[i].p; if (animar) { float t = so.toca(BOLSA_S); cae.resize(m.piezas.size(), 0); deCaja.clear(); std::vector<int> q; for (int i : n) if (m.piezas[i].est == CAJA) q.push_back(i); std::sort(q.begin(), q.end(), [&](int a, int b) { return m.piezas[a].p.t.y < m.piezas[b].p.t.y; }); for (size_t j = 0; j < q.size(); j++) cae[q[j]] = CAE + .22f + fmaxf(0, t - .30f - CAE) * powf(float(j) / q.size(), 1.3f); agitar(k, t, 5); } else so.toca(BOLSA_S); di(m.cajas == 1 ? fmt(tr("Bolsa %d abierta"), b) : fmt(tr("Bolsa %d, en la caja %d"), b, k + 1)); cambio(); }
  void pulsa(int b, vec2 p) { if (enIntro()) { raton = ui.raton = p; if (b == 1 && telon < 0 && ui.encima(p)) ui.clic = true; else saltarIntro(); return; } ui.abajo = b == 1; raton = p; ui.raton = p; boton = b; desde = p; arrastra = false; tomado = false; sucio = true; if (enMenu) { ui.clic = b == 1; boton = 0; return; } if (enFinal) { if (ui.encima(p)) { ui.clic = b == 1; boton = 0; } else boton = b == 1 ? 3 : b; return; } if (panel && hayPag && !modal() && hojaV.dentro(p)) { hojaAsida = true; boton = 0; return; } if (ui.encima(p) || p.x >= vw() || modal()) { if (b == 1) { ui.clic = true; } boton = 0; return; }
    apuntar(); if (b == 1) { if (!m.mano.vacia()) { if (arrastrar) soltarArrastre(); else dejar(); } else if (arrastrar) asida = encima; else if (encima >= 0) { coger(encima, porGrupo()); tomado = true; } } }
  void suelta(int b) { if (enFinal) boton = 0; hojaAsida = false; ui.abajo = false; sucio = true; if (b == 1 && arrastrar) { if (asida >= 0) di(tr("Arrastra la pieza para moverla. Se cambia en Controles (F1)")); asida = -1; soltarArrastre(); } else if (b == 1 && tomado && arrastra && !m.mano.vacia()) dejar(); if (b == boton) boton = 0; tomado = false; ratonNuevo = true; }
  void mueve(vec2 p) {
    if (ui.encima(raton)) sucio = true; vec2 d = p - raton; raton = p; ui.raton = p; if (enMenu) { sucio = true; return; } if (hojaAsida) { zc = {zc.x - d.x / (hojaB.x * zm), zc.y - d.y / (hojaB.y * zm)}; vec2 t; hojaR(t); sucio = true; return; } ratonNuevo = true; if (length(p - desde) > 8) arrastra = true; if (asida >= 0 && arrastra) { int i = asida; asida = -1; if (m.mano.vacia() && i < (int)m.piezas.size() && (m.piezas[i].est == CAJA || m.piezas[i].est == ESCENA)) coger(i, porGrupo()); } if (panel || ui.encima(p)) sucio = true;
    if (boton == 3) { camObj.yaw -= d.x * .006f; camObj.pitch = clampf(camObj.pitch + d.y * .006f, -1.45f, 1.55f); cam.yaw = camObj.yaw; cam.pitch = camObj.pitch; sucio = true; }
    if (boton == 2) { float k = cam.dist * .56f / H; vec3 R{cosf(cam.yaw), 0, -sinf(cam.yaw)}, F = normalize(cam.c - cam.ojo()), U = cross(R, F); camObj.c += R * (-d.x * k) + U * (d.y * k); cam.c = camObj.c; sucio = true; }
  }
  void rueda(float y) { if (enMenu || modal()) return; if (panel && raton.x >= vw()) { if (hayPag && hojaV.dentro(raton)) zoomHoja(powf(1.2f, y), raton); return; } float f = powf(.86f, y), nd = clampf(camObj.dist * f, 120, 9000); f = nd / camObj.dist; Rayo q = rayo(); Golpe g = m.rayo(q, ESCENA); float t = g.pieza >= 0 ? g.t : q.d.y < -.05f ? -q.o.y / q.d.y : cam.dist; if (t < 9000) camObj.c = lerp(q.o + q.d * fminf(t, cam.dist * 2), camObj.c, f); camObj.dist = nd; ratonNuevo = sucio = true; }

  // --- animaciones acompasadas con su sonido (mide = lo que dura) ---
  std::vector<float> cae; float tCaja = 0, dCaja = 0, aCaja = 0, tHoja = 0, dHoja = 0, tGiro = 0, dGiro = 0, yGiro = 0, tBrillo = 0; int kCaja = -1, sHoja = 1; std::vector<Pose> deCaja; GLuint tAnt = 0; bool animar = true;
  static constexpr float CAE = .32f;  // lo que tarda en caer una pieza de la bolsa
  void agitar(int k, float dura, float fuerza) { if (!animar) return; kCaja = k; tCaja = 0; dCaja = dura; aCaja = fuerza; }
  void celebrar(bool fin) { float t = fin ? so.toca(FINAL) : .55f; if (!animar) return; tBrillo = t; if (fin) { enfocar(1); tGiro = 0; dGiro = t; yGiro = camObj.yaw; } }  // brilla lo armado; al terminar el set, la vista le da una vuelta. Un paso completo sólo brilla, no suena
  void contar(Uint32 t) {  // el reloj para en el menú, a los 2 minutos sin tocar nada y al poner la última pieza
    if (!set.empty() && !enMenu && !enIntro() && !enFinal && !completo && t - uso < 120000 && !(SDL_GetWindowFlags(v) & SDL_WINDOW_MINIMIZED)) m.segundos += fminf((t - tReloj) / 1000.f, 1); tReloj = t;
  }
  void listo() {
    int n = m.faltan(); if (!n) { pideFinal = sucio = true; return; } int i = 0; while (i + 1 < (int)m.pasos.size() && m.pasoCompleto(i)) i++;
    di(fmt(n == 1 ? tr("Falta %d pieza: mira la hoja %d, paso %d") : tr("Faltan %d piezas: mira la hoja %d, paso %d"), n, m.pasos[i].pagina, m.pasos[i].impreso));
  }
  void empezarFinal() {  // con el fotograma ya pintado: se copia el manual para que se vaya deslizando
    devolver(); asida = -1; wPan = 0; if (animar && panel) { wPan = W - vw(); if (!tPan) glGenTextures(1, &tPan); glBindTexture(GL_TEXTURE_2D, tPan); glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, vw(), 0, wPan, H, 0); for (GLenum q : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, q, GL_LINEAR); for (GLenum q : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D, q, GL_CLAMP_TO_EDGE); }
    pararAnim(); panelAntes = panel; panel = false; enFinal = true; ayuda = pista = false; bolsaEn = boton = 0; busca = filtroColor = encima = -1; nGrupo = 0; avisoHasta = 0; cambio(); tFin = 0; enfocar(0); if (!animar) { tFin = 99; alLego(); }
  }
  void volver() { enFinal = false; panel = panelAntes; pararAnim(); enfocar(0); boton = 0; ratonNuevo = true; }
  static constexpr float VUELA = .95f, SALE = .45f;  // lo que tarda una caja en irse y cuándo sale la primera
  float vuelo(int k) const { int o = 0; for (int i = 0; i < k; i++) o += m.cajas >> i & 1; return clampf((tFin - SALE - .14f * o) / VUELA, 0, 1); }
  float tLego() const { int o = 0; for (int i = 0; i < Mundo::MAXC; i++) o += m.cajas >> i & 1; return SALE + .14f * (o - 1) + VUELA * .8f; }
  void alLego() { celebrar(true); enfocar(1); camObj.pitch = .38f; camObj.dist *= 1.2f; camObj.c.y -= camObj.dist * .075f; tBrillo = 0; }
  string duracion() const { long long t = (long long)m.segundos; if (m.previas && t < 60) return tr("Sin medir"); return t >= 3600 ? fmt("%lld h %lld min", t / 3600, t / 60 % 60) : t >= 60 ? fmt("%lld min %lld s", t / 60, t % 60) : fmt("%lld s", t); }
  void interfazFinal(float s) {
    using namespace tema; if (wPan && tFin < .55f) { Rect q{(float)vw(), 0, (float)wPan, (float)H}; ui.sombra(q, 0, 10 * s, .22f); ui.imagen(tPan, q, {0, 1, 1, 0}); }
    float u = suave((tFin - tLego() - .5f) / .5f); if (u <= 0) return; string nom, d = duracion(), pie = fmt(tr("%d piezas  ·  %d pasos"), (int)m.piezas.size(), (int)m.pasos.size()), nota; for (auto& f : fichas) if (f.id == set) nom = tr(f.nombre); if (m.previas) nota = m.segundos < 60 ? tr("Lo armaste antes de que el juego midiera el tiempo") : fmt(tr("Sin contar las primeras %d piezas: aún no se medía"), m.previas);
    float b1 = ui.anchoBoton(I_BOOK, tr("Volver al manual")), b2 = ui.anchoBoton(I_GRID, tr("Elegir otro set")), w = fmaxf(fmaxf(b1 + b2 + 8 * s, ui.ancho(nom, 2) + 34 * s), fmaxf(ui.ancho(d, 4), ui.ancho(nota, 3))) + 56 * s, h = (nota.empty() ? 212 : 232) * s; Rect q{(W - w) / 2, H - (h + 22 * s) * u, w, h}; float c = W / 2.f, y = q.y + 16 * s; ui.tarjeta(q, 16);
    float nw = ui.ancho(nom, 2) + 32 * s; ui.icono(I_CHECKMARK_CIRCLE, c - nw / 2 + 12 * s, y + 17 * s, 26 * s, VERDE); ui.texto(c - nw / 2 + 32 * s, y, nom, TINTA, 2); y += 42 * s; ui.texto(c, y, tr("Tiempo de armado"), GRIS, 0, 1); y += 14 * s; ui.texto(c, y, d, TINTA, 4, 1); y += 62 * s; ui.texto(c, y, pie, GRIS, 0, 1); y += 20 * s; if (!nota.empty()) { ui.texto(c, y + 1 * s, nota, GRIS, 3, 1); y += 20 * s; } y += 8 * s;
    float x = c - (b1 + b2 + 8 * s) / 2; if (ui.boton({x, y, b1, 38 * s}, I_BOOK, tr("Volver al manual"), NORMAL, true, tr("Esc"))) volver(); else if (ui.boton({x + b1 + 8 * s, y, b2, 38 * s}, I_GRID, tr("Elegir otro set"), ACTIVO)) irMenu();
  }
  void pararAnim() { cae.assign(m.piezas.size(), 0); deCaja.clear(); kCaja = -1; dHoja = dGiro = tBrillo = 0; }
  vec3 vaiven(int k) const { if (k != kCaja) return {}; float u = tCaja / dCaja, e = sinf(PI * clampf(u * 1.15f, 0, 1)), w = TAU * 3.5f * tCaja; return {aCaja * e * sinf(w), aCaja * .28f * e * fabsf(sinf(w)), aCaja * .3f * e * sinf(w * .5f)}; }
  vec3 sube(int k) const { if (!enFinal || k < 0) return {}; float u = vuelo(k); return {0, 5200 * u * u * u, 0}; }
  void avanzar(float dt) {
    if (kCaja >= 0) { anim = true; if ((tCaja += dt) >= dCaja) { kCaja = -1; deCaja.clear(); } }
    if (dHoja > 0) { anim = true; if ((tHoja += dt) >= dHoja) dHoja = 0; }
    if (enFinal && tFin < 99) { anim = true; float a = tFin, l = tLego(); tFin += dt; if (a < SALE && tFin >= SALE) so.toca(TELON_S); if (a < l && tFin >= l) alLego(); if (tFin > l + 1.2f) tFin = 99; }
    if (tBrillo > 0) { anim = true; tBrillo = fmaxf(0, tBrillo - dt); }
    if (dGiro > 0) { anim = true; if (boton == 3) dGiro = 0; else { tGiro += dt; float u = clampf(tGiro / dGiro, 0, 1); cam.yaw = camObj.yaw = yGiro + TAU * u * u * (3 - 2 * u); if (u >= 1) { cam.yaw = camObj.yaw = yGiro; dGiro = 0; } } }
  }
  void cargarPagina() {
    pagina = std::clamp(pagina, 1, doc.abierto() ? doc.paginas() : m.pasos.back().pagina); if (pagina == pagCargada) { cargando = false; return; } const int AN = 2764; int n; std::vector<unsigned char> b; cargando = !doc.lista(pagina, AN, b, !WEB); if (cargando) { hayPag = true; pagCargada = -1; return; } unsigned char* d = b.empty() ? nullptr : stbi_load_from_memory(b.data(), (int)b.size(), &pw, &ph, &n, 3);
    hayPag = d; pagCargada = pagina; doc.pedir(pagina + 1, AN); doc.pedir(pagina - 1, AN);  // las vecinas, para pasar hoja sin espera
    if (!d) return; if (!tPag) glGenTextures(1, &tPag); glBindTexture(GL_TEXTURE_2D, tPag); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, pw, ph, 0, GL_RGB, GL_UNSIGNED_BYTE, d); glGenerateMipmap(GL_TEXTURE_2D); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); for (GLenum q : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D, q, GL_CLAMP_TO_EDGE); stbi_image_free(d);
  }
  void pasaHoja(Rect d) {  // la hoja gira sobre el borde izquierdo: al avanzar se va la anterior, al volver llega la que se pide
    if (dHoja <= 0 || !tAnt) return; float u = clampf(tHoja / dHoja, 0, 1); u = u * u * (3 - 2 * u); float a = sHoja > 0 ? cosf(u * PI / 2) : sinf(u * PI / 2); if (sHoja < 0) ui.imagen(tAnt, d);
    float w = d.w * a, som = 40 * ui.esc * sinf(u * PI); for (int i = 0; i < 6; i++) ui.rect({d.x + w, d.y, fminf(som * (i + 1) / 6, d.w - w), d.h}, {0, 0, 0, .05f}); float l = 1 - .30f * sinf(u * PI); ui.imagen(sHoja > 0 ? tAnt : tPag, {d.x, d.y, w, d.h}, {0, 0, 1, 1}, {l, l, l, 1});
  }
  void icono(int e, Rect q, float a = 1) { float n = (float)r.icN, x = e % r.icN / n, y = e / r.icN / n; ui.imagen(r.iconos, q, {x, y + 1 / n, x + 1 / n, y}, {1, 1, 1, a}); }
  void interfaz() {
    float s = escala(); ui.empieza(W, H, s); const vec4 T = tema::TINTA, G = tema::GRIS, OKc = tema::VERDE, AZ = tema::AZUL; float x0 = (float)vw(), M = 14 * s, g = 6 * s, hb = 36 * s; if (enFinal) { interfazFinal(s); ui.termina(); return; }
    const bool ay = modal(), ck = ui.clic; const vec2 rat = ui.raton; if (ay) { ui.clic = false; ui.raton = {-1e4f, -1e4f}; }  // con la ayuda o la elección de caja abierta, lo de debajo no responde
    int puestas = 0, enCajaN = hayCaja[act]; for (auto& P : m.piezas) puestas += P.est == ESCENA; const bool mano = !m.mano.vacia(), varias = m.cajas & (m.cajas - 1), filtro = busca >= 0 || filtroColor >= 0 || pista; auto echada = [&](Rect q) { return soltando && !m.mano.vacia() && q.dentro(rat); };  // pieza arrastrada hasta el número o el rótulo de una caja
    // rótulo de cada caja, en su frente
    if (varias) for (int k = 0; k < Mundo::MAXC; k++) if (m.cajas >> k & 1) { vec4 q = r.vp(cam) * vec4(Mundo::posCaja(k) + vec3(0, Mundo::CH * .5f, Mundo::CZ + 15), 1); if (q.w < 1) continue; string t = fmt(tr("Caja %d"), k + 1), u = filtro && hallo[k] ? fmt(tr("%d aquí"), hallo[k]) : hayCaja[k] ? fmt("%d", hayCaja[k]) : string(tr("vacía")); float w = ui.ancho(t) + ui.ancho(u, 3) + 28 * s; Rect b{(q.x / q.w * .5f + .5f) * x0 - w / 2, (.5f - q.y / q.w * .5f) * H - 14 * s, w, 28 * s}; if (b.x < 0 || b.x + b.w > x0 || b.y < 70 * s || b.y + b.h > H - 122 * s) continue;
        bool en = b.dentro(ui.raton); ui.tarjeta(b, 9); if (k == act || en) ui.rect(b, k == act ? tema::AMARILLO : tema::FONDO, 9 * s); ui.texto(b.x + 10 * s, b.y + 5 * s, t, T); ui.texto(b.x + b.w - 10 * s, b.y + 7 * s, u, filtro && hallo[k] ? AZ : G, 3, 2); if (echada(b)) meter(k); if (ui.zona(b)) { if (mano) meter(k); else { act = k; enfocar(2); } } }
    // arriba: sets, vista, deshacer, ayuda y cuenta de piezas
    { const char* n[4] = {tr("Sets"), tr("Todo"), tr("Escenario"), tr("Caja")}; const char* tp[4] = {tr("Elegir otro set"), tr("Ver todo (V)"), tr("Ver el escenario (F)"), tr("Ver la caja elegida (B)")}; int ic[4] = {I_GRID, I_SCAN, I_CUBE, I_FILE_TRAY_FULL}; string cu = fmt(tr("%d de %d"), puestas, (int)m.piezas.size()); float cw = ui.ancho(cu) + 48 * s, mw = panel ? 0 : ui.anchoBoton(I_BOOK, tr("Manual")) + 2 * g + M, w = 0;
      auto mide = [&](bool txt) { float z = 2 * g + 4 * (hb + g) + 36 * s + (txt ? ui.anchoBoton(I_EXTENSION_PUZZLE, tr("Conjunto")) : hb); for (int k = 0; k < 4; k++) z += (txt ? ui.anchoBoton(ic[k], n[k]) : hb) + (k < 3 ? g : 0); return z; }; bool txt = mide(true) < x0 - 3 * M - cw - mw; w = mide(txt); float x = M + g, y = M + g; ui.tarjeta({M, M, w, hb + 2 * g});
      auto sep = [&] { ui.rect({x + 5 * s, y + 4 * s, 1, hb - 10 * s}, tema::LINEA); x += 12 * s; };
      for (int k = 0; k < 4; k++) { float bw = txt ? ui.anchoBoton(ic[k], n[k]) : hb; if (ui.boton({x, y, bw, hb}, ic[k], txt ? n[k] : "", k && foco == k - 1, true, tp[k])) { if (!k) { irMenu(); ui.termina(); return; } enfocar(k - 1); } x += bw + (k == 3 ? 0 : g); if (!k || k == 3) sep(); }
      { float bw = txt ? ui.anchoBoton(I_EXTENSION_PUZZLE, tr("Conjunto")) : hb; if (ui.boton({x, y, bw, hb}, I_EXTENSION_PUZZLE, txt ? tr("Conjunto") : "", conjunto, true, tr("Tomar todo lo unido, no una pieza (C)"))) porConjunto(); x += bw; sep(); }
      if (ui.boton({x, y, hb, hb}, I_ARROW_UNDO, "", 0, true, tr("Deshacer (Ctrl Z)"))) { pararAnim(); di(m.deshacer() ? tr("Deshecho") : tr("No hay más")); tab = 0; cambio(); } x += hb + g; if (ui.boton({x, y, hb, hb}, I_ARROW_REDO, "", 0, true, tr("Rehacer (Ctrl Y)"))) { di(m.rehacer() ? tr("Rehecho") : tr("No hay más")); tab = 0; cambio(); } x += hb + g; if (ui.boton({x, y, hb, hb}, I_HELP_CIRCLE, "", ayuda, true, tr("Controles y ajustes (F1)"))) ayuda = !ayuda; x += hb + g; if (ui.boton({x, y, hb, hb}, so.on ? I_VOLUME_HIGH : I_VOLUME_MUTE, "", 0, true, so.on ? tr("Apagar el sonido (F2)") : tr("Encender el sonido (F2)"))) sonido(!so.on);
      float xc = x0 - M - cw - mw; ui.tarjeta({xc, M, cw, hb + 2 * g}); ui.icono(I_LAYERS, xc + 22 * s, M + 19 * s, 18 * s, G); ui.texto(xc + 37 * s, M + 11 * s, cu, T); ui.rect({xc + 12 * s, M + 36 * s, cw - 24 * s, 4 * s}, tema::LINEA, 2 * s); if (puestas) ui.rect({xc + 12 * s, M + 36 * s, fmaxf(4 * s, (cw - 24 * s) * puestas / m.piezas.size()), 4 * s}, OKc, 2 * s);
      if (!panel) { float bw = mw - 2 * g - M; ui.tarjeta({x0 - M - bw - 2 * g, M, bw + 2 * g, hb + 2 * g}); if (ui.boton({x0 - M - bw - g, y, bw, hb}, I_BOOK, tr("Manual"), 0, true, tr("Mostrar el manual (M)"))) panel = true; } }
    // abajo izquierda: bolsas, remover, pista y colores de la caja
    { int nec = m.pasos[m.paso].bolsa; float y = H - M - g - hb, x = M + 2 * g, wr = ui.anchoBoton(I_SHUFFLE, tr("Remover")), wp = ui.anchoBoton(I_BULB, tr("Pista")), tw = ui.ancho(tr("Bolsas")), w = 2 * g + 30 * s + tw + 10 * s + m.nBolsas * (hb + g) + 12 * s + wr + g + wp + g; ui.tarjeta({M, y - g, w, hb + 2 * g});
      ui.icono(I_BAG, x + 9 * s, y + 16 * s, 18 * s, G); ui.texto(x + 24 * s, y + 9 * s, tr("Bolsas"), G); x += 34 * s + tw;
      for (int b = 1; b <= m.nBolsas; b++) { bool ab = m.bolsas >> b & 1; Rect q{x, y, hb, hb}; if (b == nec && !ab) ui.rect({q.x - 3 * s, q.y - 3 * s, q.w + 6 * s, q.h + 6 * s}, AZ, 10 * s); if (ui.boton(q, -1, std::to_string(b), ab ? ACTIVO : NORMAL, true, ab ? fmt(tr("Bolsa %d, ya abierta"), b) : fmt(b == nec ? tr("Abrir la bolsa %d: la pide esta hoja") : tr("Abrir la bolsa %d"), b)) && !ab) { if (mano) di(tr("Suelta antes la pieza")); else if (!varias && !enCajaN) abrir(b, act); else { bolsaEn = b; } } x += hb + g; }
      ui.rect({x + 2 * s, y + 4 * s, 1, hb - 10 * s}, tema::LINEA); x += 10 * s; if (ui.boton({x, y, wr, hb}, I_SHUFFLE, tr("Remover"), 0, enCajaN > 0, varias ? fmt(tr("Remover la caja %d (R)"), act + 1) : string(tr("Remover la caja (R)")))) revolver(); x += wr + g; if (ui.boton({x, y, wp, hb}, I_BULB, tr("Pista"), pista, true, tr("Resaltar lo que falta de esta hoja (H)"))) { pista = !pista; busca = filtroColor = -1; }
      std::vector<int> n(m.colores.size()); int nc = 0; for (auto& P : m.piezas) if (P.est == CAJA) nc += !n[m.elems[P.elem].color]++; y -= g + 48 * s;
      // cajas: elegir, añadir, quitar; con una pieza en la mano, el número la echa ahí
      float fx = M; { int nq = 0; for (int k = 0; k < Mundo::MAXC; k++) nq += m.cajas >> k & 1; float tw = ui.ancho(tr("Cajas")), w = 2 * g + 30 * s + tw + 10 * s + (nq + (varias ? 2 : 1)) * (hb + g); ui.tarjeta({M, y - g, w, hb + 2 * g}); x = M + 2 * g; ui.icono(I_FILE_TRAY_FULL, x + 9 * s, y + 16 * s, 18 * s, G); ui.texto(x + 24 * s, y + 9 * s, tr("Cajas"), G); x += 34 * s + tw;
        for (int k = 0; k < Mundo::MAXC; k++) if (m.cajas >> k & 1) { Rect q{x, y, hb, hb}; if (ui.boton(q, -1, std::to_string(k + 1), k == act && !mano ? ACTIVO : NORMAL, true, mano ? fmt(tr("Echar la pieza en la caja %d"), k + 1) : hayCaja[k] ? fmt(tr("Ver la caja %d: %d piezas"), k + 1, hayCaja[k]) : fmt(tr("Ver la caja %d: vacía"), k + 1))) { if (mano) meter(k); else { act = k; enfocar(2); } } if (echada(q)) meter(k); if (filtro && hallo[k]) ui.rect({q.x + hb - 11 * s, q.y + 3 * s, 8 * s, 8 * s}, AZ, 4 * s); x += hb + g; }
        if (ui.boton({x, y, hb, hb}, I_ADD, "", 0, !mano && nq < Mundo::MAXC, tr("Añadir una caja (N)"))) otraCaja(); x += hb + g; if (varias && ui.boton({x, y, hb, hb}, I_TRASH, "", 0, !mano, enCajaN ? fmt(tr("Quitar la caja %d y pasar sus piezas a otra"), act + 1) : fmt(tr("Quitar la caja %d"), act + 1))) quitar(); fx = M + w + 10 * s; }
      { float w = nc ? nc * 30 * s + 2 * g + 4 * s : m.bolsas ? 0 : 390 * s; if (fx + w > x0 - M) { fx = M; y -= 56 * s; } y -= 2 * s; }
      if (nc) { ui.tarjeta({fx, y, nc * 30 * s + 2 * g + 4 * s, 40 * s}); x = fx + g + 2 * s; for (size_t c = 0; c < n.size(); c++) if (n[c]) { Rect q{x, y + 5 * s, 30 * s, 30 * s}; auto& K = m.colores[c]; bool on = filtroColor == (int)c; float cx = x + 15 * s, cy = y + 20 * s; ui.rect({cx - 13 * s, cy - 13 * s, 26 * s, 26 * s}, on ? AZ : tema::LINEA, 13 * s); if (on) ui.rect({cx - 11 * s, cy - 11 * s, 22 * s, 22 * s}, tema::BLANCO, 11 * s); ui.tachon(cx, cy, (on ? 9.5f : 11.5f) * s, {K.rgb.x, K.rgb.y, K.rgb.z, 1});
          if (q.dentro(ui.raton)) { string t = fmt(tr("%s: %d en las cajas"), tr(K.nombre).c_str(), n[c]); float w = ui.ancho(t, 3) + 18 * s; ui.rect({fx, y - 32 * s, w, 25 * s}, T, 6 * s); ui.texto(fx + 9 * s, y - 27 * s, t, tema::BLANCO, 3); } if (ui.zona(q)) { filtroColor = on ? -1 : (int)c; busca = -1; pista = false; } x += 30 * s; } }
      else if (!m.bolsas) { const char* t = tr("La caja está vacía. Abre la bolsa 1 para empezar"); float w = ui.ancho(t) + 48 * s; ui.rect({fx, y, w, 38 * s}, AZ, 10 * s); ui.icono(I_INFORMATION_CIRCLE, fx + 20 * s, y + 19 * s, 18 * s, tema::BLANCO); ui.texto(fx + 36 * s, y + 11 * s, t, tema::BLANCO); } }
    // aviso y etiqueta de pieza
    if (avisoHasta) { float w = ui.ancho(aviso) + 36 * s; Rect q{(x0 - w) / 2, 108 * s, w, 36 * s}; ui.rect(q, {.12f, .13f, .16f, .94f}, 18 * s); ui.texto(q.x + w / 2, q.y + 10 * s, aviso, {1, 1, 1, 1}, 0, 1); }
    int e = encima; if (!m.mano.vacia()) e = -1; auto rotulo = [&](Rect q, int el, const string& t) { auto& K = m.colores[m.elems[el].color].rgb; ui.tachon(q.x + 17 * s, q.y + 15 * s, 8 * s, {K.x, K.y, K.z, 1}); ui.texto(q.x + 32 * s, q.y + 7 * s, t, T); }; auto nom = [&](int el) { auto& E = m.elems[el]; return Idioma::uno().pieza(m.formas[E.forma].nombre) + "  ·  " + tr(m.colores[E.color].nombre); };
    if (e >= 0 && boton == 0 && !ui.encima(raton)) { int el = m.piezas[e].elem; string t = nGrupo > 1 ? fmt(tr("Conjunto de %d piezas"), nGrupo) : nom(el); float w = ui.ancho(t) + 44 * s; Rect q{clampf(raton.x + 18 * s, 0, fmaxf(0, x0 - w)), raton.y + 20 * s, w, 30 * s}; ui.tarjeta(q, 9); rotulo(q, el, t); }
    if (!m.mano.vacia()) { int el = m.piezas[m.mano.ids[0]].elem; string t = m.mano.ids.size() > 1 ? fmt(tr("Conjunto de %d piezas"), (int)m.mano.ids.size()) : nom(el); if (abajo) t += string("  ·  ") + tr("por debajo");
      const char* A[][5] = {{tr("Clic"), tr("poner")}, {"Q", "E", "W", "S", tr("girar")}, {tr("Tab"), tr("otro encaje")}, {"X", tr("por debajo")}, {tr("Alt"), tr("libre")}, {tr("Esc"), tr("cancelar")}}; auto fila = [&](float x, float y, bool pinta) { for (auto& a : A) for (int k = 0; k < 5 && a[k]; k++) { bool ult = k == 4 || !a[k + 1]; if (ult) { if (pinta) ui.texto(x + 2 * s, y + 3 * s, a[k], G, 3); x += ui.ancho(a[k], 3) + 16 * s; } else { float w = fmaxf(ui.ancho(a[k], 3) + 12 * s, 21 * s); if (pinta) ui.tecla(x, y, a[k]); x += w + 3 * s; } } return x; };
      float fw = fila(0, 0, false) - 16 * s, tw = ui.ancho(t) + 44 * s; bool cab = fw + 28 * s < x0 - 2 * M; float w = fmaxf(tw, cab ? fw + 28 * s : 0); Rect q{(x0 - w) / 2, H - M - (cab ? 178 : 150) * s, w, (cab ? 64 : 34) * s}; ui.tarjeta(q); rotulo({q.x + (w - tw) / 2, q.y + 2 * s, tw, 30 * s}, el, t); if (cab) fila(q.x + (w - fw) / 2, q.y + 35 * s, true); }
    if (panel) {
      ui.tapa({x0, 0, W - x0, (float)H}); ui.sombra({x0, 0, W - x0, (float)H}, 0, 10 * s, .22f); ui.rect({x0, 0, W - x0, (float)H}, tema::BLANCO); float x = x0 + M, w = W - x0 - 2 * M, y = 0; cargarPagina(); auto [pa, pb] = hoja(pagina); const int np = pb - pa; bool lista = hojaLista();
      // cabecera: la hoja y los pasos que lleva
      ui.rect({x0, 0, W - x0, 72 * s}, tema::AMARILLO); float bw = 40 * s; ui.tarjeta({x - 4 * s, 9 * s, w + 8 * s, 54 * s}, 11); int pg = pagina; if (ui.boton({x + 3 * s, 16 * s, bw, 41 * s}, I_CHEVRON_BACK, "", 0, pagina > 1, tr("Hoja anterior"))) pg--; if (ui.boton({x + w - bw - 3 * s, 16 * s, bw, 41 * s}, I_CHEVRON_FORWARD, "", lista && !ultima() ? VERDEB : NORMAL, true, tr("Hoja siguiente (Enter)"))) pg++;
      string tp = fmt(tr("Hoja %d"), pagina), de = tr("sin pasos"); if (np) { int a = m.pasos[pa].impreso, b = m.pasos[pb - 1].impreso; de = np == 1 ? fmt(tr("paso %d"), a) : fmt(tr("%d pasos"), np) + (b - a == np - 1 ? fmt(np == 2 ? tr(": %d y %d") : tr(": %d a %d"), a, b) : string()); de += "  ·  " + fmt(tr("bolsa %d"), m.pasos[pa].bolsa); }
      float xx = x + bw + 16 * s; ui.texto(xx, 20 * s, tp, lista ? OKc : T, 2); xx += ui.ancho(tp, 2) + 10 * s; if (lista) { ui.icono(I_CHECKMARK_CIRCLE, xx + 10 * s, 36 * s, 20 * s, OKc); xx += 28 * s; } { const float cabe = x + w - bw - 9 * s - xx; int tm = ui.ancho(de) > cabe ? 3 : 0; if (ui.ancho(de, tm) > cabe) de = de.substr(0, de.find("  ·  ")); if (ui.ancho(de, tm) > cabe) de = de.substr(0, de.find(':')); if (ui.ancho(de, tm) <= cabe) ui.texto(xx, (tm ? 32 : 30) * s, de, G, tm); }
      ui.rect({x0, 72 * s, W - x0, 5 * s}, tema::LINEA); ui.rect({x0, 72 * s, (W - x0) * pb / m.pasos.size(), 5 * s}, AZ); y = 90 * s;
      // un recuadro por paso, con sus piezas; se reparten en filas
      struct Caj { Rect q; int fc; }; std::vector<Caj> cj; const float cw = 64 * s, ch = 78 * s, sp = 4 * s, bo = 7 * s, cab = 25 * s; float alto = 0; { float cx = 0, cy = 0, fila = 0; int tope = std::max(1, int((w - 2 * bo + sp) / (cw + sp)));
        for (int i = pa; i < pb; i++) { int k = (int)m.pasos[i].piezas.size(), fc = std::clamp(k, 1, tope), fl = (k + fc - 1) / fc; float bx = k ? fmaxf(2 * bo + fc * (cw + sp) - sp, ui.ancho(fmt(tr("Paso %d"), m.pasos[i].impreso)) + 2 * bo + 26 * s) : ui.ancho(tr("sin piezas nuevas"), 3) + 2 * bo + 4 * s, by = cab + bo + (k ? fl * (ch + sp) - sp : 20 * s); if (cx > 0 && cx + bx > w) { cx = 0; cy += fila + 7 * s; fila = 0; } cj.push_back({{cx, cy, bx, by}, fc}); cx += bx + 7 * s; fila = fmaxf(fila, by); } alto = cy + fila; }
      if (hayPag) { float mx = fmaxf(150 * s, H - y - (grande ? 58 * s : 82 * s + alto + 26 * s) - (ultima() ? 62 * s : 0)), ih = fminf(w * ph / pw, mx); hojaV = {x, y, w, ih}; hojaB = {fminf(w, ih * pw / ph), fminf(w * ph / pw, ih)}; vec2 t; Rect d = hojaR(t); if (zm > 1) ui.rect(hojaV, tema::FONDO); if (cargando) { ui.rect(d, tema::FONDO, 8 * s); ui.texto(d.x + d.w / 2, d.y + d.h / 2 - 9 * s, tr("Cargando la hoja"), G, 0, 1); } else { ui.imagen(tPag, d, {zc.x - t.x / 2, zc.y - t.y / 2, zc.x + t.x / 2, zc.y + t.y / 2}); pasaHoja(d); } y += ih + 9 * s;
        if (ui.boton({x + w - bw, y, bw, 32 * s}, grande ? I_CONTRACT : I_EXPAND, "", 0, true, grande ? tr("Reducir el manual") : tr("Ampliar el manual"))) { grande = !grande; ratonNuevo = true; } string z = fmt("%d %%", (int)roundf(zm * 100)); float bz = ui.anchoBoton(I_SCAN, z); if (zm > 1.001f && ui.boton({x + w - bw - g - bz, y, bz, 32 * s}, I_SCAN, z, ACTIVO, true, tr("Ver la hoja entera"))) { zm = 1; zc = {.5f, .5f}; } }
      else { hojaV = {}; ui.texto(x, y, tr("No se puede mostrar el manual"), T, 1); ui.texto(x, y + 26 * s, WEB ? tr("Vuelve a añadir su PDF desde el menú") : tr("Comprueba su PDF en la carpeta manuales"), G); y += 60 * s; }
      if (hayPag && (grande || !np)) ui.texto(x, y + 7 * s, np ? tr("Rueda: zoom. Arrastra para mover") : tr("Esta hoja no lleva pasos: pasa a la siguiente"), G);
      else { ui.icono(I_SEARCH, x + 9 * s, y + 15 * s, 18 * s, T); ui.texto(x + 25 * s, y + 5 * s, tr("Busca en la caja"), T, 1); }
      y += 42 * s; int sob = -1; if (!grande || !hayPag) for (int i = pa; i < pb; i++) { auto& P = m.pasos[i]; Caj c = cj[i - pa]; Rect b{x + c.q.x, y + c.q.y, c.q.w, c.q.h}; bool comp = m.pasoCompleto(i) && !P.piezas.empty(), act = i == m.paso && !lista;
        ui.rect(b, comp ? vec4(.90f, .965f, .92f, 1) : tema::FONDO, 11 * s, act ? 2.5f * s : 0, tema::AMARILLO); string t = fmt(tr("Paso %d"), P.impreso); ui.texto(b.x + bo + 2 * s, b.y + 4 * s, t, comp ? OKc : T); if (comp) ui.icono(I_CHECKMARK_CIRCLE, b.x + bo + ui.ancho(t) + 14 * s, b.y + 14 * s, 16 * s, OKc); if (P.piezas.empty()) ui.texto(b.x + bo + 2 * s, b.y + cab + 1 * s, tr("sin piezas nuevas"), G, 3);
        for (size_t k = 0; k < P.piezas.size(); k++) { auto [el, c2] = P.piezas[k]; int hay = std::clamp(m.colocadas(el) - m.necesarias(el, i - 1), 0, c2); bool li = hay >= c2, on = busca == el; Rect q{b.x + bo + (k % c.fc) * (cw + sp), b.y + cab + (k / c.fc) * (ch + sp), cw, ch}; bool so = q.dentro(ui.raton); if (so) sob = el;
          ui.rect(q, li ? vec4(.90f, .965f, .92f, 1) : so ? vec4(.92f, .95f, 1, 1) : tema::BLANCO, 8 * s, on ? 2.5f * s : 0, AZ); icono(el, {q.x + 5 * s, q.y + 3 * s, 54 * s, 54 * s}, li ? .45f : 1); if (li) ui.icono(I_CHECKMARK_CIRCLE, q.x + cw / 2, q.y + 67 * s, 16 * s, OKc); else ui.texto(q.x + cw / 2, q.y + 57 * s, fmt(tr("%d de %d"), hay, c2), T, 3, 1);
          if (ui.zona(q)) { busca = on ? -1 : el; filtroColor = -1; pista = false; int n = 0; for (auto& z : m.piezas) n += z.est == CAJA && z.elem == el; if (!on && !n) di(tr("No queda ninguna en las cajas. Mira si su bolsa está cerrada")); } } }
      if (ultima() && ui.boton({x, H - 62 * s, w, 48 * s}, I_CHECKMARK_CIRCLE, tr("Listo"), completo ? VERDEB : NORMAL, true, completo ? tr("Terminar el set (Enter)") : tr("Aún faltan piezas"))) listo();
      if (np && (!grande || !hayPag)) ui.texto(x, H - (ultima() ? 86 : 26) * s, sob >= 0 ? nom(sob) : tr("Clic en una pieza para resaltarla en las cajas"), G, 3);
      if (pg != pagina) irHoja(pg);
    }
    ui.raton = rat; if (bolsaEn && ay) {  // ¿en qué caja se abre la bolsa?
      ui.tapa({0, 0, (float)W, (float)H}); ui.rect({0, 0, (float)W, (float)H}, {.1f, .1f, .12f, .30f}); ui.clic = ck; int nq = 0, va = -1; for (int k = 0; k < Mundo::MAXC; k++) if (m.cajas >> k & 1) { nq++; if (!hayCaja[k] && va < 0) va = k; } const int col = 4, tot = nq + (nq < Mundo::MAXC); float bw = 150 * s, bh = 54 * s, w = std::min(tot, col) * (bw + 8 * s) + 40 * s, h = ((tot + col - 1) / col) * (bh + 8 * s) + 78 * s; w = fmaxf(w, 360 * s); Rect q{fmaxf(M, (x0 - w) / 2), H - 140 * s - h, w, h}; ui.tarjeta(q, 14); ui.icono(I_BAG, q.x + 33 * s, q.y + 30 * s, 22 * s, AZ); ui.texto(q.x + 52 * s, q.y + 18 * s, fmt(tr("¿Dónde abro la bolsa %d?"), bolsaEn), T, 1); int i = 0, el = -2;
      auto op = [&](const string& t, const string& u, int est, int k) { Rect b{q.x + 24 * s + (i % col) * (bw + 8 * s), q.y + 56 * s + (i / col) * (bh + 8 * s), bw, bh}; i++; if (ui.boton(b, -1, "", est)) el = k; ui.icono(k < 0 ? I_ADD : I_FILE_TRAY_FULL, b.x + 23 * s, b.y + 25 * s, 20 * s, T); ui.texto(b.x + 42 * s, b.y + 7 * s, t, T); ui.texto(b.x + 42 * s, b.y + 26 * s, u, est ? T : G, 3); };
      if (nq < Mundo::MAXC) op(tr("Caja nueva"), tr("para ella sola"), va < 0 ? ACTIVO : NORMAL, -1); for (int k = 0; k < Mundo::MAXC; k++) if (m.cajas >> k & 1) op(fmt(tr("Caja %d"), k + 1), hayCaja[k] ? fmt(tr("mezclar con %d"), hayCaja[k]) : string(tr("vacía")), k == va ? ACTIVO : NORMAL, k);
      if (el > -2) { int b = bolsaEn; bolsaEn = 0; abrir(b, el); } else if (ck && !q.dentro(raton)) bolsaEn = 0; }
    if (ayuda) { ui.tapa({0, 0, (float)W, (float)H}); ui.rect({0, 0, (float)W, (float)H}, {.1f, .1f, .12f, .45f}); const char* L[][2] = {{arrastrar ? tr("Arrastrar una pieza") : tr("Clic en una pieza"), tr("tomarla (de la caja o del modelo)")}, {arrastrar ? tr("Soltar el botón") : tr("Clic otra vez, o arrastrar"), tr("ponerla donde encaje")}, {arrastrar ? tr("C, o Mayús + arrastrar") : tr("C, o Mayús + clic"), tr("tomar el conjunto entero, para acoplarlo a otro")}, {"Q E", tr("girar sobre el suelo")}, {"W S  /  A D", tr("volcar hacia delante o de lado")}, {tr("Mayús + giro"), tr("giros finos de 15°")}, {tr("Tab"), tr("probar otro encaje cercano")}, {"X", tr("encajar por debajo de lo señalado (o volver a encima)")}, {tr("Alt"), tr("colocar libre, sin encaje")}, {tr("Supr"), tr("devolver a la caja")}, {tr("Ctrl Z  /  Ctrl Y"), tr("deshacer y rehacer")}, {tr("Botón derecho"), tr("girar la vista (también desde abajo)")}, {tr("Botón central, rueda"), tr("mover y acercar")}, {tr("Espacio"), tr("alternar caja y escenario")}, {"H", tr("pista: resalta lo que falta de la hoja")}, {"R", tr("remover la caja elegida")}, {tr("1 a 9"), tr("echar la pieza en esa caja (Mayús: todas las iguales)")}, {"N", tr("añadir otra caja")}, {tr("Enter, flechas"), tr("cambiar de hoja")}, {tr("Rueda sobre el manual"), tr("zoom; arrastra para mover la hoja")}, {"M  /  F11  /  F2", tr("manual, pantalla completa, sonido")}};
      int n = sizeof L / sizeof *L; float w = 720 * s, h = (n * 27 + 88) * s, x = (W - w) / 2, y = (H - h) / 2; ui.tarjeta({x, y, w, h}, 16); ui.icono(I_HELP_CIRCLE, x + 42 * s, y + 36 * s, 28 * s, AZ); ui.texto(x + 66 * s, y + 21 * s, tr("Controles"), T, 2); ui.boton({x + w - 56 * s, y + 18 * s, 36 * s, 36 * s}, I_CLOSE, ""); const string ta = tr("Arrastrar piezas (F3)"); const float sw = 46 * s, sh = 26 * s, tw = ui.ancho(ta); Rect z{x + w - 80 * s - sw - 10 * s - tw, y + 18 * s, tw + 10 * s + sw, 36 * s}, pi{z.x + z.w - sw, z.y + 5 * s, sw, sh}; const bool enSw = z.dentro(ui.raton); { auto& I = Idioma::uno(); const string& t = I.nombres[I.cual]; float bw = ui.anchoBoton(I_LANGUAGE, t); Rect q{z.x - 16 * s - bw, y + 19 * s, bw, 34 * s}; const bool c0 = ui.clic; ui.clic = ck && ay; if (ui.boton(q, I_LANGUAGE, t)) { ayuda = false; eligeIdioma = sucio = true; } ui.clic = c0; } ui.texto(z.x, z.y + 9 * s, ta, enSw ? AZ : T); ui.rect(pi, arrastrar ? OKc : vec4(.70f, .72f, .75f, 1), sh / 2); ui.rect({arrastrar ? pi.x + sw - sh + 3 * s : pi.x + 3 * s, pi.y + 3 * s, sh - 6 * s, sh - 6 * s}, tema::BLANCO, sh / 2 - 3 * s);  // interruptor
      y += 70 * s; for (auto& l : L) { ui.tecla(x + 28 * s, y, l[0]); ui.texto(x + 256 * s, y + 2 * s, l[1], G); y += 27 * s; } if (ay && ck) { if (enSw) { modoArrastrar(!arrastrar); so.toca(BOTON); } else ayuda = false; } }
    if (eligeIdioma && ay) ventanaIdioma(s, ck);
    if (soltando) { soltando = false; devolver(); }
    ui.termina();
  }
  void cuadro(float dt) {
    if (enIntro()) { cuadroIntro(dt); return; }
    if (enMenu) { anim = ratonNuevo = false; menu(); return; }
    float k = 1 - expf(-dt * 9); auto ac = [&](float& a, float b) { if (fabsf(a - b) > .0008f * fmaxf(1, fabsf(b))) { a = lerpf(a, b, k); anim = true; } else a = b; }; anim = false; avanzar(dt); if (guion.size()) k = 1;
    ac(cam.yaw, camObj.yaw); ac(cam.pitch, camObj.pitch); ac(cam.dist, camObj.dist); for (int i = 0; i < 3; i++) if (fabsf(cam.c[i] - camObj.c[i]) > .3f) { cam.c[i] = lerpf(cam.c[i], camObj.c[i], k); anim = true; } else cam.c[i] = camObj.c[i];
    r.tam(vw(), H); if (anim) ratonNuevo = true; if (ratonNuevo) apuntar();
    std::vector<std::vector<Inst>> f(m.formas.size()); bool filtro = busca >= 0 || filtroColor >= 0 || pista; float k2 = guion.size() ? 1 : 1 - expf(-dt * 14); r.cajas.clear(); for (int i = 0; i < Mundo::MAXC; i++) { hayCaja[i] = hallo[i] = 0; if (m.cajas >> i & 1 && !(enFinal && vuelo(i) >= 1)) r.cajas.push_back(Mundo::posCaja(i) + vaiven(i) + sube(i)); }
    for (size_t i = 0; i < m.piezas.size(); i++) { auto& P = m.piezas[i]; Pose d = P.p; float ef = 0; if (P.est == BOLSA) { vis[i] = P.p; continue; } int cj = m.cajaDe((int)i); bool bu = filtro && cj >= 0 && buscada(P); if (cj >= 0) { hayCaja[cj]++; hallo[cj] += bu; }
      if (P.est == MANO) { size_t q = std::find(m.mano.ids.begin(), m.mano.ids.end(), (int)i) - m.mano.ids.begin(); d = prop.g * m.mano.rel[q]; ef = prop.opciones < 0 ? 0 : prop.valida ? (prop.encaja ? 3 : 0) : 2; } else if ((int)i == encima || (nGrupo && enGrupo[i])) ef = 1; else if (filtro && P.est == CAJA) ef = bu ? 5 : 4;
      if (length(vis[i].t - d.t) > .15f || fabsf(vis[i].q.x * d.q.x + vis[i].q.y * d.q.y + vis[i].q.z * d.q.z + vis[i].q.w * d.q.w) < .99995f) { float kk = P.est == MANO ? 1 - powf(1 - k2, 2.2f) : k2; vis[i] = {slerp(vis[i].q, d.q, kk), lerp(vis[i].t, d.t, kk)}; anim = true; } else vis[i] = d;
      auto& E = m.elems[P.elem]; auto& K = m.colores[E.color]; Pose o = vis[i];
      if (P.est == CAJA && i < cae.size() && cae[i] > 0) { cae[i] -= dt; anim = true; vis[i] = d; if (cae[i] > CAE) continue; float u = clampf(1 - cae[i] / CAE, 0, 1); o = d; o.t.y += 430 * (1 - u * u); o.q = norma(quat::axis_angle({float(i % 3) - 1, 0, float(i % 5) - 2.1f}, (1 - u) * 1.6f) * d.q); } else if (i < cae.size()) cae[i] = 0;
      if (P.est == CAJA && cj == kCaja && cj >= 0) { if (deCaja.size() == m.piezas.size()) { float u = clampf(tCaja / dCaja, 0, 1), v = u * u * (3 - 2 * u); vis[i] = d; o = {slerp(deCaja[i].q, d.q, v), lerp(deCaja[i].t, d.t, v)}; o.t.y += 46 * sinf(PI * u) * fabsf(sinf(TAU * 3.5f * tCaja * .5f + i * .9f)); } o.t += vaiven(cj); }
      if (enFinal && P.est == CAJA) { if (cj < 0 || vuelo(cj) >= 1) continue; o.t += sube(cj); }
      if (tBrillo > 0 && P.est == ESCENA && !ef) ef = 3;
      f[E.forma].push_back({{o.q.x, o.q.y, o.q.z, o.q.w}, {o.t.x, o.t.y, o.t.z}, K.metal > 0 ? 2.f : K.alfa, {K.rgb.x, K.rgb.y, K.rgb.z}, ef}); }
    glBindFramebuffer(GL_FRAMEBUFFER, 0); glDisable(GL_SCISSOR_TEST); glClearColor(1, 1, 1, 1); glClear(GL_COLOR_BUFFER_BIT); r.escena(f, cam, 0, 0, W, H); interfaz(); if (pideFinal) { pideFinal = false; empezarFinal(); }
  }
  void captura(const string& f) { std::vector<unsigned char> b(W * H * 4); glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, b.data()); for (size_t i = 3; i < b.size(); i += 4) b[i] = 255; stbi_flip_vertically_on_write(1); stbi_write_png(f.c_str(), W, H, 4, b.data(), W * 4); }
  // órdenes de prueba: usan el mismo camino que el ratón y el teclado
  int correrGuion() {
    std::ifstream in(guion); string l; int fallas = 0, n = 0; auto ver = [&](int c = 3) { while (c--) { cuadro(.016f); SDL_GL_SwapWindow(v); } }; auto punto = [&](vec3 p) { vec4 q = r.vp(cam) * vec4(p, 1); return vec2((q.x / q.w * .5f + .5f) * vw(), (.5f - q.y / q.w * .5f) * H); }; ver();
    while (std::getline(in, l)) { n++; if (!l.empty() && l.back() == '\r') l.pop_back(); std::stringstream s(l); string c; if (!(s >> c) || c[0] == '#') continue; string a; float x, y, z;
      if (c == "foto") { s >> a; ver(4); cuadro(.016f); captura(a); SDL_GL_SwapWindow(v); }
      else if (c == "tecla") { while (s >> a) { bool ct = a.rfind("ctrl+", 0) == 0; if (ct) a = a.substr(5); tecla(SDL_GetKeyFromName(a.c_str()), ct); ver(1); } }
      else if (c == "mayus") { s >> x; mayus = x > 0; } else if (c == "alt") { s >> x; libre = x > 0; ratonNuevo = true; }
      else if (c == "abrir") { s >> x; y = 1; s >> y; abrir((int)x, (int)y - 1); ver(); } else if (c == "cuenta") { s >> x >> y; ver(1); if (!(m.cajas >> ((int)x - 1) & 1) || hayCaja[(int)x - 1] != (int)y) { printf("l.%d caja %d: hay %d, esperaba %d\n", n, (int)x, hayCaja[(int)x - 1], (int)y); fallas++; } } else if (c == "paso") { s >> x; irPaso((int)x - 1); ver(); }
      else if (c == "vista") { float yw, pi, d; s >> x >> y >> z >> yw >> pi >> d; camObj = cam = {{x, y, z}, yw, pi, d}; ver(); }
      else if (c == "apunta") { s >> x >> y >> z; mueve(punto({x, y, z})); ver(); }
      else if (c == "animado") { s >> x; animar = x > 0; if (!animar) pararAnim(); } else if (c == "pasa") { s >> x; for (float t = 0; t < x; t += .016f) cuadro(.016f); } else if (c == "cuadro") { s >> a; cuadro(.001f); captura(a); SDL_GL_SwapWindow(v); } else if (c == "completa") { s >> x; int k = 0; for (auto& P : m.piezas) if (++k > (int)x) { P.est = ESCENA; P.p.t = {float(k % 20) * 60 - 600, 0, float(k / 20) * 60}; } else P.est = BOLSA; cambio(); ver(); } else if (c == "enfinal") { s >> x; if (enFinal != (x > 0)) { printf("l.%d en el final: %d, esperaba %d\n", n, enFinal, (int)x); fallas++; } } else if (c == "cuenta_s") { s >> x >> y; m.segundos = 0; uso = tReloj; for (Uint32 k = 0, t0 = tReloj; k < x * 5; k++) contar(t0 + (k + 1) * 200); if (fabs(m.segundos - y) > .5) { printf("l.%d reloj: %.1f s, esperaba %.0f\n", n, m.segundos, y); fallas++; } } else if (c == "reloj") { s >> x >> y; m.segundos = x; m.previas = (int)y; std::getline(s >> std::ws, a); if (a.size() && duracion() != a) { printf("l.%d tiempo: %s, esperaba %s\n", n, duracion().c_str(), a.c_str()); fallas++; } } else if (c == "celebra") { celebrar(true); } else if (c == "quieto") { cuadro(.016f); if (anim) { printf("l.%d sigue animándose\n", n); fallas++; } }
      else if (c == "suena") { s >> x; if (so.tocados != (int)x) { printf("l.%d efectos: %d, esperaba %d\n", n, so.tocados, (int)x); fallas++; } } else if (c == "grabados") { s >> x; if (so.propios != (int)x) { printf("l.%d sonidos grabados: %d, esperaba %d\n", n, so.propios, (int)x); fallas++; } } else if (c == "callado") { if (so.on) { printf("l.%d el sonido sigue encendido\n", n); fallas++; } so.tocados = 0; } else if (c == "encendido") { if (!so.on) { printf("l.%d el sonido sigue apagado\n", n); fallas++; } so.tocados = 0; }
      else if (c == "intro") { if (!enIntro()) { irMenu(); empezarIntro(); } s >> x; while (enIntro() && telon < 0 && tIn < x) cuadro(.016f); if (!enIntro()) { printf("l.%d la intro no arranca\n", n); fallas++; } } else if (c == "telon") { s >> x; if (telon < 0) saltarIntro(); while (enIntro() && telon < x) cuadro(.016f); } else if (c == "sinintro") { if (enIntro()) { printf("l.%d la intro no ha terminado\n", n); fallas++; } }
      else if (c == "vigila") { miraEn = 0; vigilar(SDL_GetTicks()); ver(); } else if (c == "suelta") { std::getline(s >> std::ws, a); recibir(a); ver(); } else if (c == "manuales") { std::getline(s >> std::ws, manuales); leerFichas(); ver(); } else if (c == "activos") { s >> x; int k = 0; for (auto& f : fichas) k += !f.pdf.empty(); if (k != (int)x) { printf("l.%d sets activos: %d, esperaba %d\n", n, k, (int)x); fallas++; } } else if (c == "menu") { irMenu(); ver(); } else if (c == "elige") { s >> a; if (!abrirSet(a)) { printf("l.%d no abre el set %s\n", n, a.c_str()); fallas++; } ver(); }
      else if (c == "arrastrar") { s >> x; if (arrastrar != (x > 0)) { printf("l.%d arrastrar: %d, esperaba %d\n", n, arrastrar, (int)x); fallas++; } } else if (c == "baja") { s >> x; pulsa((int)x, raton); ver(); } else if (c == "sube") { s >> x; suelta((int)x); ver(); } else if (c == "clic") { pulsa(1, raton); suelta(1); ver(); } else if (c == "raton") { s >> x >> y; mueve({x, y}); ver(); }
      else if (c == "coge") { s >> a; auto it = m.idElem.find(a); int id = -1; for (size_t i = 0; i < m.piezas.size(); i++) if (it != m.idElem.end() && m.piezas[i].elem == it->second && m.piezas[i].est == CAJA) { mueve(punto(m.piezas[i].p.en(m.formas[m.elems[m.piezas[i].elem].forma].c))); apuntar(); id = (int)i; if (encima == id) break; } if (id < 0) { printf("l.%d no está en la caja: %s\n", n, a.c_str()); fallas++; } else { bool visb = encima == id; if (visb) { pulsa(1, raton); if (!arrastrar) suelta(1); } else coger(id, false); } ver(); }
      else if (c == "mano") { s >> x; if (m.mano.ids.size() != (size_t)x) { printf("l.%d en la mano: %d, esperaba %d\n", n, (int)m.mano.ids.size(), (int)x); fallas++; } } else if (c == "espera") { int pu, un; s >> pu >> un; int p = 0, mano = (int)m.mano.ids.size(); for (auto& q : m.piezas) p += q.est == ESCENA; int g = 0; for (auto& q : m.piezas) if (q.est == ESCENA) { g = (int)m.grupo(int(&q - &m.piezas[0])).size(); break; } if (p != pu || g != un || mano) { printf("l.%d espera %d puestas / %d unidas: hay %d / %d, en mano %d\n", n, pu, un, p, g, mano); fallas++; } }
      else if (c == "en") { s >> a >> x >> y >> z; auto it = m.idElem.find(a); float mejor = 1e9f; vec3 w; for (auto& q : m.piezas) if (it != m.idElem.end() && q.elem == it->second && q.est == ESCENA) { float d = length(q.p.t - vec3(x, y, z)); if (d < mejor) { mejor = d; w = q.p.t; } } if (mejor > .5f) { printf("l.%d %s no está en %g %g %g; la más cercana en %g %g %g\n", n, a.c_str(), x, y, z, w.x, w.y, w.z); fallas++; } }
      else if (c == "tam") { s >> x >> y; SDL_SetWindowSize(v, (int)x, (int)y); SDL_PumpEvents(); SDL_GL_GetDrawableSize(v, &W, &H); ver(); }
      else if (c == "rueda") { s >> x; rueda(x); ver(); } else if (c == "arrastra") { s >> x >> y; pulsa(1, raton); mueve({x, y}); suelta(1); ver(); } else if (c == "mide") { glFinish(); Uint64 t0 = SDL_GetPerformanceCounter(); for (int i = 0; i < 30; i++) { ratonNuevo = true; cuadro(.016f); glFinish(); } printf("cuadro: %.1f ms\n", (SDL_GetPerformanceCounter() - t0) * 1000.0 / SDL_GetPerformanceFrequency() / 30); }
      else { printf("orden desconocida: %s\n", c.c_str()); fallas++; } }
    GLenum e = glGetError(); if (e) { printf("GL error %x\n", e); fallas++; } printf("guion: %d fallas\n", fallas); fflush(stdout); return fallas;
  }
  int error(const string& s) { if (guion.size()) fprintf(stderr, "%s\n", s.c_str()); else SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Bloques", s.c_str(), v); return 1; }
  int correr(int n, char** a) { string pideIdioma;
    for (int i = 1; i + 1 < n; i++) { string k = a[i]; if (k == "--set") set = a[++i]; else if (k == "--partida") partida = a[++i]; else if (k == "--guion") guion = a[++i]; else if (k == "--idioma") pideIdioma = a[++i]; }
    SDL_SetMainReady(); SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2"); if (SDL_Init(SDL_INIT_VIDEO | (guion.empty() ? SDL_INIT_AUDIO : 0)) && SDL_Init(SDL_INIT_VIDEO)) return error(SDL_GetError());
    char* bp = SDL_GetBasePath(); fs::path p = bp ? bp : "."; SDL_free(bp); for (int i = 0; i < 4 && !fs::exists(p / "biblioteca/elementos.tsv"); i++) p = p.parent_path().empty() ? p / ".." : p.parent_path(); raiz = p.string(); manuales = (p / "manuales").string(); if (!fs::exists(p / "biblioteca/elementos.tsv")) return error(tr("No encuentro la carpeta biblioteca junto al programa"));
    Idioma::uno().cargar(raiz + "/data/idiomas.tsv"); if (guion.empty()) leerAjustes(); aplicaIdioma(!pideIdioma.empty() ? pideIdioma : guion.empty() ? idioma : "es");
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, WEB ? 0 : 3); SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, WEB ? SDL_GL_CONTEXT_PROFILE_ES : SDL_GL_CONTEXT_PROFILE_CORE);
    if (guion.empty()) { SDL_Rect u; if (!SDL_GetDisplayUsableBounds(0, &u)) { W = int(u.w * .9f); H = int(u.h * .86f); } }
    v = SDL_CreateWindow("Bloques", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI | (guion.empty() ? 0 : SDL_WINDOW_HIDDEN)); if (!v) return error(SDL_GetError());
    SDL_GLContext gl = SDL_GL_CreateContext(v); if (!gl || !gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress)) return error(tr("Se necesita OpenGL 3.3")); SDL_GL_SetSwapInterval(guion.empty() ? 1 : 0); SDL_SetWindowMinimumSize(v, 900, 560); SDL_GL_GetDrawableSize(v, &W, &H);
    if (!ui.iniciar(raiz + "/data/Baloo2-SemiBold.ttf", raiz + "/data/iconos.png")) return error("Faltan data/Baloo2-SemiBold.ttf o data/iconos.png"); animar = guion.empty(); if (guion.size()) arrastrar = false; so.cargar({raiz + "/sonidos", raiz + "/data/sonidos"}); if (guion.empty()) so.iniciar();
    partidaFija = !partida.empty(); string pide = set; set.clear(); if (pide.empty() && guion.size()) pide = "10334"; leerFichas();
    if (pide.empty()) { enMenu = true; empezarIntro(); } else if (!abrirSet(pide)) { if (guion.size()) return error(aviso); enMenu = true; }
    if (guion.size()) { int f = correrGuion(); if (partida.size()) m.guardar(partida); return f != 0; }
    t0 = SDL_GetTicks();
#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop_arg([](void* a) { ((App*)a)->vuelta(); }, this, 0, 1);  // el navegador llama a cada fotograma; no vuelve
#endif
    while (vivo) vuelta();
    guardarYa(); so.cerrar(); SDL_GL_DeleteContext(gl); SDL_DestroyWindow(v); SDL_Quit(); return 0;
  }
  void guardarYa() { if (!set.empty() && !enMenu) { if (!m.mano.vacia()) m.cancelar(); m.guardar(partida); } }
  Uint32 t0 = 0;
  void vuelta() {  // atiende lo que haya llegado y, si algo cambió, pinta
    { SDL_Event e; bool hay = (WEB || sucio || anim || ratonNuevo) ? SDL_PollEvent(&e) : SDL_WaitEventTimeout(&e, 200);
      for (; hay; hay = SDL_PollEvent(&e)) { int ww, wh; SDL_GetWindowSize(v, &ww, &wh); float dp = ww ? float(W) / ww : 1; SDL_Keymod km = SDL_GetModState(); { bool ma = km & KMOD_SHIFT; if (ma != mayus) { mayus = ma; ratonNuevo = sucio = true; } } bool al = km & KMOD_ALT; if (al != libre) { libre = al; ratonNuevo = sucio = true; }
        if (e.type >= SDL_KEYDOWN && e.type <= SDL_MOUSEWHEEL) uso = SDL_GetTicks();
        switch (e.type) { case SDL_QUIT: vivo = false; break; case SDL_WINDOWEVENT: SDL_GL_GetDrawableSize(v, &W, &H); ratonNuevo = sucio = true; break; case SDL_DROPFILE: { string f = e.drop.file; SDL_free(e.drop.file); recibir(f); break; } case SDL_KEYDOWN: tecla(e.key.keysym.sym, km & KMOD_CTRL); break;
          case SDL_MOUSEBUTTONDOWN: SDL_CaptureMouse(SDL_TRUE); pulsa(e.button.button, vec2(e.button.x * dp, e.button.y * dp)); break; case SDL_MOUSEBUTTONUP: SDL_CaptureMouse(SDL_FALSE); suelta(e.button.button); break; case SDL_MOUSEMOTION: mueve({e.motion.x * dp, e.motion.y * dp}); break; case SDL_MOUSEWHEEL: rueda(e.wheel.preciseY); break; } }
      Uint32 t = SDL_GetTicks(); contar(t); vigilar(t);
 if (avisoHasta && t > avisoHasta) { avisoHasta = 0; sucio = true; } if (guardarEn && t > guardarEn) { guardarEn = 0; if (!set.empty() && !enMenu && !m.guardar(partida)) di(tr("No se pudo guardar la partida")); }
      if (W < 8 || H < 8 || SDL_GetWindowFlags(v) & SDL_WINDOW_MINIMIZED) { SDL_Delay(WEB ? 0 : 50); t0 = t; return; }
      if (sucio || anim || ratonNuevo) { bool c = ui.clic; sucio = false; cuadro(fminf((t - t0) / 1000.f, .05f)); if (ui.pulsado) { ui.pulsado = false; so.toca(BOTON); } if (c) sucio = true; SDL_GL_SwapWindow(v); } t0 = t; }
  }
};
static App app;
#ifdef __EMSCRIPTEN__
void bl_llego() { app.sucio = true; }
extern "C" EMSCRIPTEN_KEEPALIVE void bl_recibir(const char* ruta) { app.recibir(ruta); }
extern "C" EMSCRIPTEN_KEEPALIVE void bl_aviso(int k) { const char* t[] = {tr("Leyendo el PDF"), tr("No se puede leer el PDF"), tr("No hay sitio en el navegador para guardar el PDF"), tr("No se pudo cargar el lector de PDF. Revisa la conexión y prueba otra vez")}; app.di(t[k]); }
extern "C" EMSCRIPTEN_KEEPALIVE void bl_guardar() { app.guardarYa(); app.sucio = true; }  // al ocultar o cerrar la pestaña
#endif
int main(int n, char** a) { return app.correr(n, a); }
