// Vídeo especial: grava as falas de especial/videos/<VIDEO>/voz.json com a voz do canal (pelo site, que confere cada fala com o roteiro).
import { readFileSync, writeFileSync, mkdirSync } from 'node:fs';
const { voz, falas } = JSON.parse(readFileSync(`especial/videos/${process.env.VIDEO}/voz.json`, 'utf8'));
const estilo = 'como narrador de documentário científico de TV: voz firme, segura e envolvente, tom sério, dicção clara, na velocidade normal da fala, mesmo ritmo do começo ao fim, emendando as frases sem pausas, sem sussurrar, sem arrastar, sem acelerar e sem exagerar emoção';
const dormir = (ms) => new Promise((r) => setTimeout(r, ms));
mkdirSync('/tmp/voz', { recursive: true });
let falhou = 0;
for (const [i, texto] of falas.entries()) {
  let ok = false;
  for (let t = 0; t < 4 && !ok; t++) {
    await dormir(t ? 15000 * t : 6500);
    try {
      const r = await fetch('https://cenariavideos.com/api/voz/gemini', { method: 'POST', headers: { 'x-robo': process.env.ROBO_TOKEN, 'content-type': 'application/json' }, body: JSON.stringify({ texto, voz, estilo, tentativa: t }), signal: AbortSignal.timeout(280000) });
      const b = Buffer.from(await r.arrayBuffer());
      if (!r.ok || b.length < 2000) throw new Error(`${r.status} ${b.toString('utf8').slice(0, 200)}`);
      writeFileSync(`/tmp/voz/${String(i).padStart(2, '0')}.wav`, b);
      console.log(`fala ${i}: ${(b.length / 48000).toFixed(1)} s · ${r.headers.get('x-modelo')} · tentativa ${t + 1}`); ok = true;
    } catch (e) { console.log(`fala ${i}, tentativa ${t + 1}: ${e.message}`); }
  }
  if (!ok) falhou++;
}
if (falhou) { console.error(`${falhou} fala(s) sem voz`); process.exitCode = 1; }
