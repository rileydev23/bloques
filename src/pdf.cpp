#include "pdf.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <asyncinfo.h>
#include <inspectable.h>
#include <objidl.h>
#include <roapi.h>
#include <shcore.h>
#include <shlwapi.h>
#include <winstring.h>
#include <condition_variable>
#include <deque>
#include <filesystem>
#include <functional>
#include <map>
#include <mutex>
#include <thread>
// MinGW no trae windows.data.pdf.h: sólo se declara lo que se usa, en el orden de la interfaz publicada por Microsoft.
// (Fuera de un espacio anónimo: ahí GCC da por hecho que nadie las implementa y descarta las llamadas.)
namespace winpdf {
struct Documento : IInspectable { virtual HRESULT __stdcall GetPage(UINT32, struct Pagina**) = 0; virtual HRESULT __stdcall get_PageCount(UINT32*) = 0; };
struct Opciones : IInspectable {
  virtual HRESULT __stdcall g0(void*) = 0; virtual HRESULT __stdcall p0(const void*) = 0; virtual HRESULT __stdcall g1(UINT32*) = 0; virtual HRESULT __stdcall put_DestinationWidth(UINT32) = 0; virtual HRESULT __stdcall g2(UINT32*) = 0; virtual HRESULT __stdcall p2(UINT32) = 0;
  virtual HRESULT __stdcall g3(void*) = 0; virtual HRESULT __stdcall p3(UINT32) = 0; virtual HRESULT __stdcall g4(boolean*) = 0; virtual HRESULT __stdcall p4(boolean) = 0; virtual HRESULT __stdcall g5(GUID*) = 0; virtual HRESULT __stdcall put_BitmapEncoderId(GUID) = 0; };
struct Accion : IInspectable { virtual HRESULT __stdcall put_Completed(void*) = 0; virtual HRESULT __stdcall get_Completed(void**) = 0; virtual HRESULT __stdcall GetResults() = 0; };
struct Carga : IInspectable { virtual HRESULT __stdcall put_Completed(void*) = 0; virtual HRESULT __stdcall get_Completed(void**) = 0; virtual HRESULT __stdcall GetResults(Documento**) = 0; };
struct Pagina : IInspectable { virtual HRESULT __stdcall RenderToStreamAsync(IUnknown*, Accion**) = 0; virtual HRESULT __stdcall RenderWithOptionsToStreamAsync(IUnknown*, Opciones*, Accion**) = 0; };
struct Fabrica : IInspectable { virtual HRESULT __stdcall LoadFromFileAsync(void*, Carga**) = 0; virtual HRESULT __stdcall b(void*, HSTRING, Carga**) = 0; virtual HRESULT __stdcall LoadFromStreamAsync(IUnknown*, Carga**) = 0; };
}
namespace bl {
using namespace winpdf;
namespace {
const GUID ID_FABRICA{0x433a0b5f, 0xc007, 0x4788, {0x90, 0xf2, 0x08, 0x14, 0x3d, 0x92, 0x25, 0x99}}, ID_OPCIONES{0x3c98056f, 0xb7cf, 0x4c29, {0x9a, 0x04, 0x52, 0xd9, 0x02, 0x67, 0xf4, 0x25}}, ID_FLUJO{0x905a0fe1, 0xbc53, 0x11df, {0x8c, 0x49, 0x00, 0x1e, 0x4f, 0xc6, 0x86, 0xda}}, ID_INFO{0x00000036, 0, 0, {0xc0, 0, 0, 0, 0, 0, 0, 0x46}}, BMP{0x69be8bb4, 0xd66d, 0x47c8, {0x86, 0x5a, 0xed, 0x15, 0x89, 0x43, 0x37, 0x82}};
template <class T> struct Com { T* p = nullptr; Com() = default; Com(const Com&) = delete; Com& operator=(const Com&) = delete; ~Com() { suelta(); } void suelta() { if (p) p->Release(); p = nullptr; } T* operator->() const { return p; } T** operator&() { suelta(); return &p; } explicit operator bool() const { return p; } };
struct Texto { HSTRING h = nullptr; Texto(const wchar_t* t) { WindowsCreateString(t, (UINT32)wcslen(t), &h); } ~Texto() { WindowsDeleteString(h); } };
bool espera(IUnknown* a) { Com<IAsyncInfo> i; if (FAILED(a->QueryInterface(ID_INFO, (void**)&i))) return false; for (int n = 0; n < 30000; n++) { AsyncStatus s; if (FAILED(i->get_Status(&s))) return false; if (s != Started) return s == Completed; Sleep(1); } return false; }
bool abre(const std::string& ruta, Com<Documento>& doc, UINT32& n) {
  std::wstring w(MultiByteToWideChar(CP_UTF8, 0, ruta.c_str(), -1, nullptr, 0), 0); MultiByteToWideChar(CP_UTF8, 0, ruta.c_str(), -1, w.data(), (int)w.size());
  Com<Fabrica> f; Com<IUnknown> s; Com<Carga> c; Texto t(L"Windows.Data.Pdf.PdfDocument"); n = 0;
  return SUCCEEDED(RoGetActivationFactory(t.h, ID_FABRICA, (void**)&f)) && SUCCEEDED(CreateRandomAccessStreamOnFile(w.c_str(), 0, ID_FLUJO, (void**)&s)) && SUCCEEDED(f->LoadFromStreamAsync(s.p, &c)) && espera(c.p) && SUCCEEDED(c->GetResults(&doc)) && doc && SUCCEEDED(doc->get_PageCount(&n)) && n > 0;
}
std::vector<unsigned char> dibuja(Documento* doc, int pag, int ancho) {
  std::vector<unsigned char> r; Com<Pagina> p; Com<IInspectable> o; Com<Opciones> op; Com<IStream> m; Com<IUnknown> s; Com<Accion> a; Texto t(L"Windows.Data.Pdf.PdfPageRenderOptions");
  if (FAILED(doc->GetPage(pag - 1, &p)) || FAILED(RoActivateInstance(t.h, &o)) || FAILED(o->QueryInterface(ID_OPCIONES, (void**)&op)) || FAILED(op->put_DestinationWidth(ancho)) || FAILED(op->put_BitmapEncoderId(BMP))) return r;
  m.p = SHCreateMemStream(nullptr, 0); if (!m || FAILED(CreateRandomAccessStreamOverStream(m.p, BSOS_DEFAULT, ID_FLUJO, (void**)&s)) || FAILED(p->RenderWithOptionsToStreamAsync(s.p, op.p, &a)) || !espera(a.p) || FAILED(a->GetResults())) return r;
  STATSTG st{}; LARGE_INTEGER z{}; if (FAILED(m->Stat(&st, STATFLAG_NONAME)) || FAILED(m->Seek(z, STREAM_SEEK_SET, nullptr))) return r;
  r.resize((size_t)st.cbSize.QuadPart); ULONG l = 0; if (FAILED(m->Read(r.data(), (ULONG)r.size(), &l)) || l != r.size()) r.clear(); return r;
}
}
struct Pdf::Dentro {
  using Clave = std::pair<int, int>; std::mutex mx; std::condition_variable hay, hecho; std::deque<std::function<void()>> cola; std::map<Clave, std::vector<unsigned char>> img; std::deque<Clave> orden, espera; Com<Documento> doc; int n = 0; bool fin = false; std::thread hilo;
  Dentro() : hilo([this] { RoInitialize(RO_INIT_MULTITHREADED); for (;;) { std::function<void()> t; { std::unique_lock<std::mutex> l(mx); hay.wait(l, [&] { return fin || !cola.empty(); }); if (cola.empty()) break; t = std::move(cola.front()); cola.pop_front(); } t(); hecho.notify_all(); } doc.suelta(); RoUninitialize(); }) {}
  ~Dentro() { { std::lock_guard<std::mutex> l(mx); cola.clear(); fin = true; } hay.notify_all(); hilo.join(); }
};
Pdf::Pdf() : d(new Dentro) {}
Pdf::~Pdf() = default;
unsigned long long Pdf::bytes(const std::string& ruta) { std::error_code e; auto n = std::filesystem::file_size(std::filesystem::path(ruta), e); return e ? 0 : n; }
int Pdf::paginas() const { std::lock_guard<std::mutex> l(d->mx); return d->n; }
bool Pdf::abrir(const std::string& ruta) {
  bool listo = false; std::unique_lock<std::mutex> l(d->mx); d->cola.clear(); d->espera.clear(); d->img.clear(); d->orden.clear(); d->n = 0;
  d->cola.push_back([&, D = d.get()] { D->doc.suelta(); UINT32 n = 0; bool ok = abre(ruta, D->doc, n); std::lock_guard<std::mutex> g(D->mx); D->img.clear(); D->orden.clear(); D->n = ok ? (int)n : 0; listo = true; });
  d->hay.notify_all(); d->hecho.wait(l, [&] { return listo; }); return d->n > 0;
}
void Pdf::cerrar() { bool listo = false; std::unique_lock<std::mutex> l(d->mx); d->cola.clear(); d->espera.clear(); d->cola.push_back([&, D = d.get()] { D->doc.suelta(); std::lock_guard<std::mutex> g(D->mx); D->img.clear(); D->orden.clear(); D->n = 0; listo = true; }); d->hay.notify_all(); d->hecho.wait(l, [&] { return listo; }); }
void Pdf::pedir(int p, int w) {
  std::lock_guard<std::mutex> l(d->mx); Dentro::Clave k{p, w}; if (p < 1 || p > d->n || d->img.count(k)) return; for (auto& e : d->espera) if (e == k) return;
  d->espera.push_back(k); d->cola.push_back([D = d.get(), k] { auto b = dibuja(D->doc.p, k.first, k.second); std::lock_guard<std::mutex> g(D->mx); for (auto i = D->espera.begin(); i != D->espera.end(); ++i) if (*i == k) { D->espera.erase(i); break; } D->img[k] = std::move(b); D->orden.push_back(k); if (D->orden.size() > 5) { D->img.erase(D->orden.front()); D->orden.pop_front(); } }); d->hay.notify_all();
}
bool Pdf::lista(int p, int w, std::vector<unsigned char>& b, bool esperar) {
  pedir(p, w); std::unique_lock<std::mutex> l(d->mx); Dentro::Clave k{p, w}; if (p < 1 || p > d->n) { b.clear(); return true; } if (esperar) d->hecho.wait(l, [&] { return d->img.count(k) > 0; }); auto i = d->img.find(k); if (i == d->img.end()) return false; b = i->second; return true;
}
}
