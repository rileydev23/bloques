#include "render.h"
#include <SDL.h>
#include <cstdio>
#include <cstddef>
#ifdef __EMSCRIPTEN__
#define GLSL "#version 300 es\nprecision highp float; precision highp int; precision highp sampler2D; precision highp sampler2DShadow;\n"
#else
#define GLSL "#version 330 core\n"
#endif
namespace bl {
// Los shaders valen para OpenGL 3.3 y WebGL 2: GLSL ES no convierte enteros solo, así que todo número real lleva su punto.
static GLuint sh(GLenum t, const char* s) { GLuint o = glCreateShader(t); const char* p[2] = {GLSL, s}; glShaderSource(o, 2, p, nullptr); glCompileShader(o); GLint ok; glGetShaderiv(o, GL_COMPILE_STATUS, &ok); if (!ok) { char b[2000]; glGetShaderInfoLog(o, 2000, nullptr, b); SDL_Log("shader: %s\n%s", b, s); fprintf(stderr, "shader: %s\n", b); } return o; }
GLuint programa(const char* v, const char* f) { GLuint p = glCreateProgram(); glAttachShader(p, sh(GL_VERTEX_SHADER, v)); glAttachShader(p, sh(GL_FRAGMENT_SHADER, f)); glLinkProgram(p); return p; }
static void um(GLuint p, const char* n, const mat4& m) { glUniformMatrix4fv(glGetUniformLocation(p, n), 1, 0, m.m); }
static void u3(GLuint p, const char* n, vec3 v) { glUniform3f(glGetUniformLocation(p, n), v.x, v.y, v.z); }
static void u1i(GLuint p, const char* n, int v) { glUniform1i(glGetUniformLocation(p, n), v); }
static void u2(GLuint p, const char* n, float a, float b) { glUniform2f(glGetUniformLocation(p, n), a, b); }

static const char* VP = R"(layout(location=0) in vec3 p; layout(location=1) in vec3 n; layout(location=2) in float mat; layout(location=3) in vec4 q; layout(location=4) in vec4 t; layout(location=5) in vec4 col;
uniform mat4 VP; out vec3 P, N; flat out vec4 C; flat out float A; out float M; vec3 rot(vec4 q, vec3 v){ vec3 c=2.*cross(q.xyz,v); return v+q.w*c+cross(q.xyz,c); }
void main(){ P=rot(q,p)+t.xyz; N=rot(q,n); C=col; A=t.w; M=mat; gl_Position=VP*vec4(P,1); })";
static const char* LUZ = R"(uniform vec3 ojo, L; uniform mat4 SM; uniform sampler2DShadow sombra; uniform sampler2D ao; uniform vec2 px;
float som(vec3 P, vec3 N){ vec4 s=SM*vec4(P+N*1.3,1); vec3 c=s.xyz*.5+.5; if(any(lessThan(c.xy,vec2(0)))||any(greaterThan(c.xy,vec2(1)))) return 1.; float r=0.,w=0.; vec2 e=1./vec2(textureSize(sombra,0)); for(int i=-3;i<=3;i++)for(int j=-3;j<=3;j++){ float g=exp(-float(i*i+j*j)*.13); r+=g*texture(sombra,vec3(c.xy+vec2(i,j)*e*1.25,c.z-.0004)); w+=g; } return r/w; }
)";
static const char* FP = R"(in vec3 P,N; flat in vec4 C; flat in float A; in float M; out vec4 o;
float env(vec3 r){ float s=.35+.45*smoothstep(-.3,.9,r.y); s+=1.6*smoothstep(.80,.93,dot(r,normalize(vec3(-.35,.8,.5)))); s+=.7*smoothstep(.72,.9,dot(r,normalize(vec3(.8,.35,.3)))); return s; }
void main(){ vec3 n=normalize(N), V=normalize(ojo-P); if(dot(n,V)<0.) n=-n; vec3 c=pow(C.rgb,vec3(2.2)); int m=int(M+.5); if(m==1)c=vec3(.012); if(m==2)c=vec3(.10,.11,.12); if(m==3)c=vec3(.85); if(m>3){ const vec3 I[10]=vec3[10](vec3(.007,.061,.305),vec3(.40,.03,.26),vec3(.42),vec3(.65,.01,.01),vec3(.21,.24,.02),vec3(.12,.145,.013),vec3(.062,.08,.009),vec3(.019,.026,.004),vec3(.50,.22,.10),vec3(.80,.45,.01)); c=m==6?c*I[2]:I[min(m,13)-4]; } int ef=int(C.a+.5);
 float s=som(P,n), a=texture(ao,gl_FragCoord.xy*px).r; float d=max(dot(n,L),0.)*s; float amb=mix(.36,.62,n.y*.5+.5)*a;
 vec3 r=c*(amb*1.02+d*.62)+c*c*.10*a; vec3 R=reflect(-V,n); float f=.04+.55*pow(1.-max(dot(n,V),0.),5.); float metal=A>1.5?1.:0.; vec3 F=mix(vec3(f),c,metal*.8); r=mix(r,r*.45,metal)+F*env(R)*mix(.55,1.,a)*(.6+.4*s)*(metal>.5?1.:.9);
 vec3 h=normalize(L+V); r+=pow(max(dot(n,h),0.),90.)*.35*s;
 float al=A>1.5?1.:A; if(ef==1) r=mix(r,vec3(1),.18)+.03; if(ef==2){ r=mix(r,vec3(.85,.05,.04),.6); al*=.75; } if(ef==3) r+=vec3(.0,.10,.22)*pow(1.-max(dot(n,V),0.),2.)+.015; if(ef==4) r=mix(r,vec3(.62,.6,.57),.86); if(ef==5) r=r*1.25+.06;
 if(al<.99) al=clamp(al+f+.1,0.,1.); o=vec4(r,al); })";
static const char* FS_SUELO = R"(in vec3 P,N; flat in vec4 C; flat in float A; in float M; out vec4 o;
float h(vec2 p){ return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453); }
void main(){ vec3 n=normalize(N); float s=som(P,n), a=texture(ao,gl_FragCoord.xy*px).r; vec3 c;
 if(M<.5){ float d=length(P.xz-vec2(-450,0)); float k=smoothstep(1500.,2600.,d); vec2 g=abs(fract(P.xz/20.+.5)-.5)*20.; float ce=length(P.xz); float dots=(1.-smoothstep(.5,1.1,length(g)))*(1.-smoothstep(200.,420.,ce))*.10; c=vec3(.93)*(1.-(1.-s)*vec3(.40,.385,.36))*mix(.45,1.,a)-dots; c=mix(c,vec3(.93),k); if(!gl_FrontFacing) discard; }
 else { vec3 k=pow(vec3(.80,.63,.44),vec3(2.2)); float t=h(floor(P.xy*vec2(.7,.12)+P.z*.3))*.05; float on=M>1.5?.92+.08*sin((P.x+P.z)*1.1):1.; k*=(.97+t)*on; c=k*(mix(.42,.66,n.y*.5+.5)*mix(.35,1.,a)+max(dot(n,L),0.)*s*.6); }
 o=vec4(c,1); })";
static const char* VT = "out vec2 u; void main(){ u=vec2((gl_VertexID<<1)&2,gl_VertexID&2); gl_Position=vec4(u*2.-1.,0,1); }";
static const char* FAO = R"(in vec2 u; out float o; uniform sampler2D z, nor; uniform mat4 IP, PR; uniform mat4 VW;
vec3 pos(vec2 t){ vec4 p=IP*vec4(vec3(t,texture(z,t).r)*2.-1.,1); return p.xyz/p.w; }
void main(){ float d=texture(z,u).r; if(d>=1.){o=1.;return;} vec3 p=pos(u), n=normalize(mat3(VW)*(texture(nor,u).xyz*2.-1.)); float a=fract(52.98*fract(dot(gl_FragCoord.xy,vec2(.0671,.00584))))*6.283, r=0.; const int K=14;
 for(int i=0;i<K;i++){ float f=(float(i)+.5)/float(K); float ra=mix(2.,26.,f*f), th=a+float(i)*2.4; vec3 q=p+vec3(cos(th),sin(th),0)*ra; vec4 c=PR*vec4(q,1); vec2 t=c.xy/c.w*.5+.5; vec3 v=pos(t)-p; float l=length(v)+1e-3; r+=max(dot(n,v/l)-.08,0.)*(1.-smoothstep(12.,34.,l)); }
 o=clamp(1.-r/float(K)*2.1,0.,1.); })";
static const char* FBL = R"(in vec2 u; out float o; uniform sampler2D t, z; uniform vec2 e; uniform mat4 IP; float lz(vec2 q){ vec4 p=IP*vec4(0,0,texture(z,q).r*2.-1.,1); return p.z/p.w; }
void main(){ float r=0.,w=0.,d=lz(u); for(int i=-2;i<=2;i++)for(int j=-2;j<=2;j++){ vec2 q=u+vec2(i,j)*e; float k=max(1.-abs(lz(q)-d)/6.,.001); r+=k*texture(t,q).r; w+=k; } o=r/w; })";
static const char* FFIN = R"(in vec2 u; out vec4 o; uniform sampler2D t; void main(){ vec3 c=texture(t,u).rgb; c=min(c,c/(1.+max(c-.8,0.)*.8)); o=vec4(pow(clamp(c*1.08,0.,1.),vec3(1./2.2)),1); })";

Render::Malla Render::sube(const std::vector<Vert>& v, const std::vector<uint32_t>& i) {
  Malla m; m.n = (int)i.size(); glGenVertexArrays(1, &m.vao); glBindVertexArray(m.vao); glGenBuffers(1, &m.vbo); glBindBuffer(GL_ARRAY_BUFFER, m.vbo); glBufferData(GL_ARRAY_BUFFER, v.size() * 28, v.data(), GL_STATIC_DRAW);
  glGenBuffers(1, &m.ibo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.ibo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, i.size() * 4, i.data(), GL_STATIC_DRAW);
  glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, 0, 28, (void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, 0, 28, (void*)12); glEnableVertexAttribArray(2); glVertexAttribPointer(2, 1, GL_FLOAT, 0, 28, (void*)24);
  glBindBuffer(GL_ARRAY_BUFFER, ivbo); for (int k = 3; k < 6; k++) { glEnableVertexAttribArray(k); glVertexAttribDivisor(k, 1); } return m;
}
static void caja(std::vector<Vert>& v, std::vector<uint32_t>& ix, vec3 a, vec3 b, float mat) {
  for (int e = 0; e < 3; e++) for (int s = 0; s < 2; s++) { vec3 n; n[e] = s ? 1.f : -1.f; int u = (e + 1) % 3, w = (e + 2) % 3; uint32_t k = (uint32_t)v.size(); for (int q = 0; q < 4; q++) { vec3 p; p[e] = s ? b[e] : a[e]; int x = q == 1 || q == 2, y = q >= 2; if (!s) std::swap(x, y); p[u] = x ? b[u] : a[u]; p[w] = y ? b[w] : a[w]; v.push_back({p, n, mat}); } for (int q : {0, 1, 2, 0, 2, 3}) ix.push_back(k + q); }
}
void Render::liberar() {  // para cambiar de set sin cerrar la app
  mallas.push_back(cajaM); mallas.push_back(sueloM); for (auto& x : mallas) { glDeleteVertexArrays(1, &x.vao); glDeleteBuffers(1, &x.vbo); glDeleteBuffers(1, &x.ibo); glDeleteVertexArrays(1, &x.vaoA); glDeleteBuffers(1, &x.vboA); }
  for (GLuint p : {pArista, pPieza, pProf, pSombra, pSuelo, pAO, pBlur, pFin, pIcono}) glDeleteProgram(p);
  for (GLuint t : {tSombra, tRes, tNor, tZ, tAO[0], tAO[1], iconos}) glDeleteTextures(1, &t);
  for (GLuint f : {fSombra, fMS, fRes, fPre, fAO[0], fAO[1]}) glDeleteFramebuffers(1, &f);
  glDeleteRenderbuffers(1, &rC); glDeleteRenderbuffers(1, &rZ); glDeleteVertexArrays(1, &vaoV); glDeleteBuffers(1, &ivbo); *this = Render{};
}
bool Render::iniciar(const Mundo& m) {
  glGenBuffers(1, &ivbo); for (auto& f : m.formas) { mallas.push_back(sube(f.v, f.i)); auto& M = mallas.back(); M.nA = (int)f.ar.size(); if (!M.nA) continue; glGenVertexArrays(1, &M.vaoA); glBindVertexArray(M.vaoA); glGenBuffers(1, &M.vboA); glBindBuffer(GL_ARRAY_BUFFER, M.vboA); glBufferData(GL_ARRAY_BUFFER, f.ar.size() * 12, f.ar.data(), GL_STATIC_DRAW); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, 0, 12, nullptr); for (int k = 3; k < 6; k++) { glEnableVertexAttribArray(k); glVertexAttribDivisor(k, 1); } }
  { std::vector<Vert> v; std::vector<uint32_t> i; float X = Mundo::CX + 8, Z = Mundo::CZ + 8, H = Mundo::CH, g = 7; vec3 c; caja(v, i, c + vec3(-X, -1, -Z), c + vec3(X, -.2f, Z), 1); caja(v, i, c + vec3(-X - g, 0, -Z), c + vec3(-X, H, Z), 1); caja(v, i, c + vec3(X, 0, -Z), c + vec3(X + g, H, Z), 1); caja(v, i, c + vec3(-X - g, 0, -Z - g), c + vec3(X + g, H, -Z), 1); caja(v, i, c + vec3(-X - g, 0, Z), c + vec3(X + g, H, Z + g), 1);
    // solapas abiertas hacia fuera
    auto sol = [&](vec3 a, vec3 b, vec3 fuera) { vec3 A = c + a, B = c + b, D = normalize(fuera) * 170, n = normalize(cross(B - A, D)), h = n * 3; uint32_t k = (uint32_t)v.size(); vec3 P[4] = {A, B, B + D - normalize(B - A) * 25, A + D + normalize(B - A) * 25}; for (int s = 0; s < 2; s++) { for (auto& p : P) v.push_back({p + h * (s ? 1.f : -1.f), n * (s ? 1.f : -1.f), 1}); } for (int q : {4, 5, 6, 4, 6, 7, 0, 2, 1, 0, 3, 2}) i.push_back(k + q); for (int e = 0; e < 4; e++) { int f = (e + 1) % 4; uint32_t j = (uint32_t)v.size(); vec3 nn = normalize(cross(P[f] - P[e], n)); v.push_back({P[e] - h, nn, 2}); v.push_back({P[f] - h, nn, 2}); v.push_back({P[f] + h, nn, 2}); v.push_back({P[e] + h, nn, 2}); for (int q : {0, 1, 2, 0, 2, 3}) i.push_back(j + q); } };
    sol({-X - g, H, -Z - g}, {X + g, H, -Z - g}, {0, -.25f, -1}); sol({-X - g, H, -Z}, {-X - g, H, Z}, {-1, -.45f, 0}); sol({-X, H, Z + g}, {X, H, Z + g}, {0, -.72f, .8f}); cajaM = sube(v, i); }
  { float R = 9000; std::vector<Vert> v{{{-R, -1.2f, -R}, {0, 1, 0}, 0}, {{-R, -1.2f, R}, {0, 1, 0}, 0}, {{R, -1.2f, R}, {0, 1, 0}, 0}, {{R, -1.2f, -R}, {0, 1, 0}, 0}}; for (auto& x : v) x.p.y = -.25f; sueloM = sube(v, {0, 1, 2, 0, 2, 3}); }
  std::string a = std::string(LUZ) + FP, b = std::string(LUZ) + FS_SUELO; pPieza = programa(VP, a.c_str()); pSuelo = programa(VP, b.c_str());
  pProf = programa(VP, "in vec3 P,N; flat in vec4 C; flat in float A; in float M; out vec4 o; void main(){ if(A<.9) discard; o=vec4(normalize(N)*.5+.5,1); }"); pSombra = programa(VP, "in vec3 P,N; flat in vec4 C; flat in float A; in float M; void main(){ if(A<.9&&fract(sin(dot(floor(gl_FragCoord.xy),vec2(12.9,78.2)))*43758.5)>.3) discard; }");
  pArista = programa("layout(location=0) in vec3 p; layout(location=3) in vec4 q; layout(location=4) in vec4 t; layout(location=5) in vec4 col; uniform mat4 VP; uniform vec3 ojo; uniform float nit; flat out vec4 C; vec3 rot(vec4 q, vec3 v){ vec3 c=2.*cross(q.xyz,v); return v+q.w*c+cross(q.xyz,c); } void main(){ vec3 P=rot(q,p)+t.xyz; float d=distance(P,ojo); vec3 c=pow(col.rgb,vec3(2.2)); float l=dot(c,vec3(.3,.6,.1)); float f=smoothstep(3200.,700.,d); C=vec4(l<.05?mix(c,vec3(.30),.55):c*.28,(l<.05?.55:.5)*f*nit); if(col.a>3.5&&col.a<4.5||col.a>1.5&&col.a<2.5) C.a*=.25; gl_Position=VP*vec4(P+normalize(ojo-P)*(.12+d*.00025),1); }",
                      "flat in vec4 C; out vec4 o; void main(){ o=C; }");
  pAO = programa(VT, FAO); pBlur = programa(VT, FBL); pFin = programa(VT, FFIN);
  pIcono = programa(VP, "in vec3 P,N; flat in vec4 C; flat in float A; in float M; out vec4 o; void main(){ vec3 n=normalize(N),L=normalize(vec3(-.35,.8,.55)); int m=int(M+.5); vec3 c=C.rgb; if(m==1)c=vec3(.1); if(m==2)c=vec3(.36); if(m==3)c=vec3(.95); if(m>3){ const vec3 I[10]=vec3[10](vec3(.007,.061,.305),vec3(.40,.03,.26),vec3(.42),vec3(.65,.01,.01),vec3(.21,.24,.02),vec3(.12,.145,.013),vec3(.062,.08,.009),vec3(.019,.026,.004),vec3(.50,.22,.10),vec3(.80,.45,.01)); c=m==6?c*I[2]:pow(I[min(m,13)-4],vec3(.4545)); } float d=max(dot(n,L),0.); float s=pow(max(dot(reflect(-normalize(vec3(-.7,.84,1)),n),L),0.),20.); o=vec4(c*(.55+.5*d)+.05+.16*s,A>1.5?1.:max(A,.55)); }");
  glGenVertexArrays(1, &vaoV);
  glGenFramebuffers(1, &fSombra); glGenTextures(1, &tSombra); glBindTexture(GL_TEXTURE_2D, tSombra); glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, 4096, 4096, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
  for (GLenum q : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, q, GL_LINEAR); for (GLenum q : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D, q, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
  glBindFramebuffer(GL_FRAMEBUFFER, fSombra); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, tSombra, 0); glDrawBuffer(GL_NONE); glReadBuffer(GL_NONE);
  glGenFramebuffers(1, &fMS); glGenFramebuffers(1, &fRes); glGenFramebuffers(1, &fPre); glGenFramebuffers(2, fAO); glGenRenderbuffers(1, &rC); glGenRenderbuffers(1, &rZ); glGenTextures(1, &tRes); glGenTextures(1, &tNor); glGenTextures(1, &tZ); glGenTextures(2, tAO);
  for (auto& c : m.elems) { (void)c; } miniaturas(m); return glGetError() == GL_NO_ERROR;
}
static void tex(GLuint t, GLenum in, int w, int h, GLenum f, GLenum ty, GLenum fil) { glBindTexture(GL_TEXTURE_2D, t); glTexImage2D(GL_TEXTURE_2D, 0, in, w, h, 0, f, ty, nullptr); for (GLenum q : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, q, fil); for (GLenum q : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D, q, GL_CLAMP_TO_EDGE); }
static void cuelga(GLuint f, GLuint c, GLuint z = 0) { glBindFramebuffer(GL_FRAMEBUFFER, f); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, c, 0); if (z) glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, z, 0); }
void Render::tam(int W, int H) {
  if (W == w && H == h) return;
  w = W; h = H;
  int s; glGetIntegerv(GL_MAX_SAMPLES, &s); s = s > 4 ? 4 : s; glBindRenderbuffer(GL_RENDERBUFFER, rC); glRenderbufferStorageMultisample(GL_RENDERBUFFER, s, GL_RGBA16F, w, h); glBindRenderbuffer(GL_RENDERBUFFER, rZ); glRenderbufferStorageMultisample(GL_RENDERBUFFER, s, GL_DEPTH_COMPONENT24, w, h);
  glBindFramebuffer(GL_FRAMEBUFFER, fMS); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, rC); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rZ);
  tex(tRes, GL_RGBA16F, w, h, GL_RGBA, GL_FLOAT, GL_LINEAR); cuelga(fRes, tRes); tex(tNor, GL_RGBA8, w, h, GL_RGBA, GL_UNSIGNED_BYTE, GL_NEAREST); tex(tZ, GL_DEPTH_COMPONENT24, w, h, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, GL_NEAREST); cuelga(fPre, tNor, tZ);
  for (int k = 0; k < 2; k++) { tex(tAO[k], GL_R8, w, h, GL_RED, GL_UNSIGNED_BYTE, GL_LINEAR); cuelga(fAO[k], tAO[k]); }
}
static const float FOV = .55f;
static mat4 proy(const Camara& c, int w, int h) { return perspective(FOV, float(w) / fmaxf(1, h), fmaxf(4, c.dist * .04f), c.dist + 9000); }
static mat4 vista(const Camara& c) { return look_at(c.ojo(), c.c, fabsf(c.pitch) > 1.55f ? vec3(-sinf(c.yaw), 0, -cosf(c.yaw)) : vec3(0, 1, 0)); }
mat4 Render::vp(const Camara& c) const { return proy(c, w, h) * vista(c); }
Rayo Render::rayo(const Camara& c, float px, float py) const { mat4 i = inverse(vp(c)); auto un = [&](float z) { vec4 p = i * vec4(px / w * 2 - 1, 1 - py / h * 2, z, 1); return vec3(p.x, p.y, p.z) / p.w; }; vec3 a = un(-1), b = un(.9f); return {c.ojo(), normalize(b - a)}; }
void Render::dibuja(const std::vector<std::vector<Inst>>& f, GLuint, int fil) {  // fil 0 opacas, 1 transparentes, 2 todas
  static std::vector<Inst> b;
  for (size_t k = 0; k < f.size(); k++) { b.clear(); for (auto& i : f[k]) { bool t = i.alfa < .9f || i.efecto == 2; if (fil == 2 || t == (fil == 1)) b.push_back(i); } if (b.empty()) continue; auto& m = mallas[k];
    glBindVertexArray(m.vao); glBindBuffer(GL_ARRAY_BUFFER, ivbo); glBufferData(GL_ARRAY_BUFFER, b.size() * sizeof(Inst), b.data(), GL_STREAM_DRAW); for (int a = 0; a < 3; a++) glVertexAttribPointer(3 + a, 4, GL_FLOAT, 0, sizeof(Inst), (void*)(size_t)(a * 16));
    glDrawElementsInstanced(GL_TRIANGLES, m.n, GL_UNSIGNED_INT, nullptr, (int)b.size()); }
}
void Render::aristas(const std::vector<std::vector<Inst>>& f) {  // aristas de LDraw: finas, como en el manual
  for (size_t k = 0; k < f.size(); k++) { auto& m = mallas[k]; if (f[k].empty() || !m.nA) continue; glBindVertexArray(m.vaoA); glBindBuffer(GL_ARRAY_BUFFER, ivbo); glBufferData(GL_ARRAY_BUFFER, f[k].size() * sizeof(Inst), f[k].data(), GL_STREAM_DRAW); for (int a = 0; a < 3; a++) glVertexAttribPointer(3 + a, 4, GL_FLOAT, 0, sizeof(Inst), (void*)(size_t)(a * 16)); glDrawArraysInstanced(GL_LINES, 0, m.nA, (int)f[k].size()); }
}
void Render::escena(const std::vector<std::vector<Inst>>& f, const Camara& c, int X, int Y, int, int) {
  auto fijo = [&](Malla& m, vec3 en = {}) { glBindVertexArray(m.vao); for (int k = 3; k < 6; k++) glDisableVertexAttribArray(k); glVertexAttrib4f(3, 0, 0, 0, 1); glVertexAttrib4f(4, en.x, en.y, en.z, 1); glVertexAttrib4f(5, 1, 1, 1, 0); glDrawElements(GL_TRIANGLES, m.n, GL_UNSIGNED_INT, nullptr); };
  auto todas = [&] { for (vec3 p : cajas) fijo(cajaM, p); };
  float ax = -2010, bx = 890, az = -1050, bz = 1050; for (vec3 p : cajas) { ax = fminf(ax, p.x - 930); bx = fmaxf(bx, p.x + 800); az = fminf(az, p.z - 800); bz = fmaxf(bz, p.z + 800); } vec3 sc{(ax + bx) / 2, 0, (az + bz) / 2}; float sx = (bx - ax) / 2, sz = (bz - az) / 2;
  vec3 L = normalize({-.38f, 1, .42f}); mat4 V = vista(c), P = proy(c, w, h), W = P * V, SM = ortho(-sx, sx, -sz, sz, 10, 7000) * look_at(sc + L * 3500, sc, {0, 0, -1});
  glEnable(GL_DEPTH_TEST); glDisable(GL_BLEND); glDisable(GL_CULL_FACE); glDisable(GL_SCISSOR_TEST);
  glViewport(0, 0, 4096, 4096); glBindFramebuffer(GL_FRAMEBUFFER, fSombra); glClear(GL_DEPTH_BUFFER_BIT); glUseProgram(pSombra); um(pSombra, "VP", SM); glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(1.5f, 2); dibuja(f, pSombra, 2); todas(); glDisable(GL_POLYGON_OFFSET_FILL);
  glViewport(0, 0, w, h); glBindFramebuffer(GL_FRAMEBUFFER, fPre); glClearColor(0, 0, 0, 0); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); glUseProgram(pProf); um(pProf, "VP", W); dibuja(f, pProf, 0); todas(); if (c.ojo().y > 0) fijo(sueloM);
  glDisable(GL_DEPTH_TEST); glBindVertexArray(vaoV); mat4 IP = inverse(P); glUseProgram(pAO); glBindFramebuffer(GL_FRAMEBUFFER, fAO[0]); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tZ); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, tNor); u1i(pAO, "z", 0); u1i(pAO, "nor", 1); um(pAO, "IP", IP); um(pAO, "PR", P); um(pAO, "VW", V); glDrawArrays(GL_TRIANGLES, 0, 3);
  glUseProgram(pBlur); glBindFramebuffer(GL_FRAMEBUFFER, fAO[1]); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, tAO[0]); u1i(pBlur, "z", 0); u1i(pBlur, "t", 1); um(pBlur, "IP", IP); u2(pBlur, "e", 1.f / w, 1.f / h); glDrawArrays(GL_TRIANGLES, 0, 3);
  glEnable(GL_DEPTH_TEST); glBindFramebuffer(GL_FRAMEBUFFER, fMS); glClearColor(.93f, .93f, .93f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); glEnable(GL_MULTISAMPLE);
  glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tSombra); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, tAO[1]);
  for (GLuint p : {pSuelo, pPieza}) { glUseProgram(p); um(p, "VP", W); um(p, "SM", SM); u3(p, "ojo", c.ojo()); u3(p, "L", L); u1i(p, "sombra", 0); u1i(p, "ao", 1); u2(p, "px", 1.f / w, 1.f / h); }
  dibuja(f, pPieza, 0); glUseProgram(pSuelo); todas(); fijo(sueloM); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glUseProgram(pArista); um(pArista, "VP", W); u3(pArista, "ojo", c.ojo()); glUniform1f(glGetUniformLocation(pArista, "nit"), 1); glDepthMask(GL_FALSE); aristas(f); glUseProgram(pPieza); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); dibuja(f, pPieza, 1); glDepthMask(GL_TRUE); glDisable(GL_BLEND);
  glBindFramebuffer(GL_READ_FRAMEBUFFER, fMS); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fRes); glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
  glBindFramebuffer(GL_FRAMEBUFFER, 0); glDisable(GL_DEPTH_TEST); glViewport(X, Y, w, h); glUseProgram(pFin); glBindVertexArray(vaoV); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tRes); u1i(pFin, "t", 0); glDrawArrays(GL_TRIANGLES, 0, 3);
}
void Render::miniaturas(const Mundo& m) {  // misma proyección que los dibujos del manual
  while (icN * icN < (int)m.elems.size()) icN++;
  const int C = 128, S = icN * C; GLuint f, z; glGenFramebuffers(1, &f); glGenRenderbuffers(1, &z); glGenTextures(1, &iconos); tex(iconos, GL_RGBA8, S, S, GL_RGBA, GL_UNSIGNED_BYTE, GL_LINEAR); glBindRenderbuffer(GL_RENDERBUFFER, z); glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, S, S); cuelga(f, iconos); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, z);
  glViewport(0, 0, S, S); glClearColor(0, 0, 0, 0); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); glEnable(GL_DEPTH_TEST); glDisable(GL_BLEND); glUseProgram(pIcono); std::vector<std::vector<Inst>> v(m.formas.size());
  for (size_t e = 0; e < m.elems.size(); e++) { auto& F = m.formas[m.elems[e].forma]; auto& K = m.colores[m.elems[e].color]; float a = 1e9f, b = -1e9f, c = 1e9f, d = -1e9f; for (auto& x : F.v) { float u = .863f * x.p.x + .605f * x.p.z, w_ = .35f * x.p.x + .881f * x.p.y - .493f * x.p.z; a = fminf(a, u); b = fmaxf(b, u); c = fminf(c, w_); d = fmaxf(d, w_); }
    float s = fminf(116 / fmaxf(b - a, d - c), 2.2f), k = 2 * s / S; int cx = (int)e % icN, cy = (int)e / icN; float ox = ((cx + .5f) * C) / S * 2 - 1 - (a + b) / 2 * k, oy = ((cy + .5f) * C) / S * 2 - 1 - (c + d) / 2 * k;
    mat4 M; M(0, 0) = .863f * k; M(0, 1) = 0; M(0, 2) = .605f * k; M(0, 3) = ox; M(1, 0) = .35f * k; M(1, 1) = .881f * k; M(1, 2) = -.493f * k; M(1, 3) = oy; vec3 t = normalize({-.701f, .838f, 1.f}); M(2, 0) = -t.x / 500; M(2, 1) = -t.y / 500; M(2, 2) = -t.z / 500; M(2, 3) = 0; um(pIcono, "VP", M);
    v[m.elems[e].forma].push_back({{0, 0, 0, 1}, {0, 0, 0}, K.metal > 0 ? 2.f : K.alfa, {K.rgb.x, K.rgb.y, K.rgb.z}, 0}); dibuja(v, pIcono, 2); v[m.elems[e].forma].clear(); }
  glBindFramebuffer(GL_FRAMEBUFFER, 0); glDeleteFramebuffers(1, &f); glDeleteRenderbuffers(1, &z); glBindTexture(GL_TEXTURE_2D, iconos); glGenerateMipmap(GL_TEXTURE_2D); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
}
}
