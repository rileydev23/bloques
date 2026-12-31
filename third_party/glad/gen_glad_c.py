# Genera src/glad.c a partir de include/glad/glad.h (glad 0.1.27, GL 4.3 core, copiado de switch-glad).
# Carga TODAS las funciones del encabezado sin mirar la versión: en un contexto GLES 3.0 así también
# quedan funciones de GL >3.0 que GLES 3 sí tiene (glTexStorage2D, glInvalidateFramebuffer...).
# Las que no existan quedan a NULL. Uso: python -I gen_glad_c.py
import re, pathlib
here = pathlib.Path(__file__).parent
h = (here / "include/glad/glad.h").read_text(encoding="utf-8")
procs = re.findall(r"^GLAPI (PFN\w+PROC) glad_(\w+);", h, re.M)
vers = re.findall(r"^GLAPI int (GLAD_GL_\w+);", h, re.M)
out = ["/* Generado por gen_glad_c.py: no editar a mano. */",
       "#include <string.h>", "#include <stdio.h>", "#include <glad/glad.h>", "",
       "struct gladGLversionStruct GLVersion = {0, 0};"]
out += ["int %s = 0;" % v for v in vers]
out += ["%s glad_%s = NULL;" % (t, n) for t, n in procs]
out += ["", "int gladLoadGLLoader(GLADloadproc load) {"]
out += ['\tglad_%s = (%s)load("%s");' % (n, t, n) for t, n in procs]
out += [
 "\tif (!glad_glGetString) return 0;",
 "\tconst char *v = (const char *)glad_glGetString(GL_VERSION);",
 "\tif (!v) return 0;",
 '\tconst char *pre[] = {"OpenGL ES-CM ", "OpenGL ES-CL ", "OpenGL ES ", NULL};',
 "\tfor (int i = 0; pre[i]; i++) { size_t l = strlen(pre[i]); if (strncmp(v, pre[i], l) == 0) { v += l; break; } }",
 '\tsscanf(v, "%d.%d", &GLVersion.major, &GLVersion.minor);',
 "\treturn 1;", "}", ""]
(here / "src/glad.c").write_text("\n".join(out), encoding="utf-8")
print(len(procs), "funciones")
