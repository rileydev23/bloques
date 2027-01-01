// Manuales en la web: cada PDF se queda en este navegador (IndexedDB) y lo dibuja PDF.js. Nada sale del equipo.
// El juego sólo ve una ficha por manual en /manuales: una línea «BLOQUESPDF bytes hojas clave» y la portada en BMP.
const Manuales = (() => {
  const base = new URL('pdfjs/', document.baseURI).href; let lib, bd, doc = null, cola = Promise.resolve();
  // El lector se baja al arrancar, no al soltar el primer PDF: así un corte de red no parece un PDF estropeado. Si falla, se reintenta en cada uso.
  let va = 0; const pdfjs = () => lib ??= (async () => {
    const q = va++ ? '?' + Date.now() : ''; try {
      const [m, w] = await Promise.all([import(base + 'pdf.min.mjs' + q), fetch(base + 'pdf.worker.min.mjs' + q).then(r => { if (!r.ok) throw Error(r.status); return r.text(); })]);
      m.GlobalWorkerOptions.workerSrc = URL.createObjectURL(new Blob([w], { type: 'text/javascript' })); return m;
    } catch (e) { lib = null; throw e; } })();
  const abreBd = () => bd ??= new Promise((si, no) => { const q = indexedDB.open('bloques-manuales', 1); q.onupgradeneeded = () => q.result.createObjectStore('pdf'); q.onsuccess = () => si(q.result); q.onerror = () => { bd = null; no(q.error); }; });
  const pide = async (modo, f) => { const d = await abreBd(); return new Promise((si, no) => { const t = d.transaction('pdf', modo), q = f(t.objectStore('pdf')); t.oncomplete = () => si(q.result); t.onerror = t.onabort = () => no(t.error); }); };
  const abre = async blob => (await pdfjs()).getDocument({ data: new Uint8Array(await blob.arrayBuffer()), wasmUrl: base + 'wasm/', iccUrl: base + 'iccs/', cMapUrl: base + 'cmaps/', cMapPacked: true, standardFontDataUrl: base + 'standard_fonts/' }).promise;
  const cierra = async d => { try { await (await d)?.loadingTask.destroy(); } catch {} };
  async function dibuja(d, n, ancho) {  // una hoja, en RGBA (en modo impresión: de una vez, sin esperar a los fotogramas)
    const p = await d.getPage(n), v = p.getViewport({ scale: ancho / p.getViewport({ scale: 1 }).width }), c = document.createElement('canvas'); c.width = Math.round(v.width); c.height = Math.round(v.height);
    const g = c.getContext('2d', { willReadFrequently: true, alpha: false }); await p.render({ canvas: c, canvasContext: g, viewport: v, background: '#fff', intent: 'print' }).promise; p.cleanup(); const r = { w: c.width, h: c.height, px: g.getImageData(0, 0, c.width, c.height).data }; c.width = c.height = 0; return r;
  }
  function bmp({ w, h, px }) {  // BMP de 24 bits, como el que da Windows
    const f = (w * 3 + 3) & ~3, b = new Uint8Array(54 + f * h), v = new DataView(b.buffer); b[0] = 66; b[1] = 77; v.setUint32(2, b.length, true); v.setUint32(10, 54, true); v.setUint32(14, 40, true); v.setInt32(18, w, true); v.setInt32(22, h, true); v.setUint16(26, 1, true); v.setUint16(28, 24, true); v.setUint32(34, f * h, true);
    for (let y = 0; y < h; y++) for (let x = 0, i = y * w * 4, o = 54 + (h - 1 - y) * f; x < w; x++, i += 4, o += 3) { b[o] = px[i + 2]; b[o + 1] = px[i + 1]; b[o + 2] = px[i]; } return b;
  }
  const claveDe = t => t.slice(t.indexOf(' ', t.indexOf(' ', 11) + 1) + 1);
  const ficha = ruta => { const b = FS.readFile(ruta); return new TextDecoder().decode(b.subarray(0, b.indexOf(10))); };
  async function limpia() {  // PDF guardados que ya no usa ninguna ficha
    const usadas = new Set(FS.readdir('/manuales').filter(n => n.endsWith('.pdf')).map(n => claveDe(ficha('/manuales/' + n)))); for (const k of await pide('readonly', s => s.getAllKeys())) if (!usadas.has(k)) await pide('readwrite', s => s.delete(k));
  }
  async function recibe(archivo) {
    Module._bl_aviso(0); let d; const nombre = archivo.name.replace(/[\/\\\n\r]/g, '_'), clave = archivo.size + '-' + nombre, ruta = '/tmp/' + nombre;
    try {
      if (!/\.pdf$/i.test(nombre)) { Module.ccall('bl_recibir', 'number', ['string'], [ruta]); return; }
      try { await pdfjs(); } catch (e) { console.warn('lector', e); Module._bl_aviso(3); return; }
      try { d = await abre(archivo); } catch (e) { console.warn('pdf', e); Module._bl_aviso(1); return; }
      const cab = new TextEncoder().encode(`BLOQUESPDF ${archivo.size} ${d.numPages} ${clave}\n`), por = bmp(await dibuja(d, 1, 900)), t = new Uint8Array(cab.length + por.length); t.set(cab); t.set(por, cab.length);
      try { await pide('readwrite', s => s.put(archivo, clave)); } catch (e) { console.warn('guardar', e); Module._bl_aviso(2); return; }
      FS.writeFile(ruta, t); Module.ccall('bl_recibir', 'number', ['string'], [ruta]); FS.unlink(ruta); await limpia(); navigator.storage?.persist?.().catch(() => {});
    } finally { cierra(d); }
  }
  let claveAbierta = '';
  async function hoja(clave, n, ancho) {
    let r = null; try { if (clave !== claveAbierta) { cierra(doc); claveAbierta = clave; doc = pide('readonly', s => s.get(clave)).then(b => { if (!b) throw Error('falta ' + clave); return abre(b); }); } r = await dibuja(await doc, n, ancho); } catch (e) { console.warn('hoja', n, e); if (clave === claveAbierta) claveAbierta = ''; }
    const t = r && bmp(r), p = t ? Module._malloc(t.length) : 0; if (p) HEAPU8.set(t, p); Module.ccall('bl_hoja', null, ['string', 'number', 'number', 'number', 'number'], [clave, n, ancho, p, p ? t.length : 0]); if (p) Module._free(p);
  }
  const elige = document.createElement('input'); elige.type = 'file'; elige.accept = '.pdf,application/pdf'; elige.multiple = true; elige.hidden = true; document.body.append(elige);
  const recibeTodos = fs => { for (const f of [...fs]) cola = cola.then(() => recibe(f)).catch(e => console.error(e)); return cola; };
  elige.onchange = () => { recibeTodos(elige.files); elige.value = ''; };
  addEventListener('dragover', e => e.preventDefault()); addEventListener('drop', e => { e.preventDefault(); if (Module.listo) recibeTodos(e.dataTransfer.files); });
  return { prepara: () => pdfjs().catch(() => {}), elegir: () => elige.click(), hoja: (...a) => { cola = cola.then(() => hoja(...a)); } };
})();
