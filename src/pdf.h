// Lector de PDF: usa el que trae Windows (Windows.Data.Pdf), sin bibliotecas aparte. Trabaja en su propio hilo.
#pragma once
#include <memory>
#include <string>
#include <vector>
namespace bl {
struct Pdf {
  Pdf(); ~Pdf(); Pdf(const Pdf&) = delete; Pdf& operator=(const Pdf&) = delete;
  bool abrir(const std::string& ruta); void cerrar(); int paginas() const; bool abierto() const { return paginas() > 0; }
  static unsigned long long bytes(const std::string& ruta);  // tamaño del PDF original
  void pedir(int pagina, int ancho);  // la dibuja en segundo plano (páginas desde 1); si ya está o está en cola no hace nada
  bool lista(int pagina, int ancho, std::vector<unsigned char>& bmp, bool esperar = false);  // imagen BMP; vacía si no se pudo dibujar
 private:
  struct Dentro; std::unique_ptr<Dentro> d;
};
}
