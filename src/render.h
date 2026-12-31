// Render: estudio blanco con sombra suave, oclusión ambiental y MSAA. Una malla por forma, dibujada por instancias.
#pragma once
#include <glad/glad.h>
#include <string>
#include "mundo.h"
namespace bl {
GLuint programa(const char* vs, const char* fs);
struct Inst { float q[4], t[3], alfa, rgb[3], efecto; };  // efecto: 0 normal, 1 señalada, 2 inválida, 3 encajada, 4 atenuada, 5 buscada
struct Camara { vec3 c{0, 40, 0}; float yaw = -.35f, pitch = .6f, dist = 1500; vec3 ojo() const { return c + vec3(sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)) * dist; } };
struct Render {
  bool iniciar(const Mundo& m); void liberar(); void tam(int w, int h);
  void escena(const std::vector<std::vector<Inst>>& porForma, const Camara& c, int x, int y, int W, int H);  // dibuja en el rectángulo (x,y abajo-izq) de la ventana
  mat4 vp(const Camara& c) const; Rayo rayo(const Camara& c, float px, float py) const;
  GLuint iconos = 0; int icN = 1;  // atlas de miniaturas de elementos
  int w = 0, h = 0; std::vector<vec3> cajas;  // dónde dibujar cada caja
 private:
  struct Malla { GLuint vao = 0, vbo = 0, ibo = 0; int n = 0; GLuint vaoA = 0, vboA = 0; int nA = 0; }; std::vector<Malla> mallas; Malla cajaM, sueloM; GLuint ivbo = 0; float maxAlfa = 1;
  GLuint pArista = 0, pPieza = 0, pProf = 0, pSombra = 0, pSuelo = 0, pAO = 0, pBlur = 0, pFin = 0, pIcono = 0, vaoV = 0;
  GLuint fSombra = 0, tSombra = 0, fMS = 0, rC = 0, rZ = 0, fRes = 0, tRes = 0, fPre = 0, tNor = 0, tZ = 0, fAO[2]{}, tAO[2]{};
  Malla sube(const std::vector<Vert>& v, const std::vector<uint32_t>& i); void aristas(const std::vector<std::vector<Inst>>& f); void dibuja(const std::vector<std::vector<Inst>>& f, GLuint p, int filtro); void miniaturas(const Mundo& m); std::vector<char> transp;
};
}
