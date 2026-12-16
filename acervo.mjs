// Inventário da mídia do Drive (modo "acervo"): baixa miniaturas do que ainda não foi usado.
// Só leitura: não marca nada como usado. Sai no branch temporário "acervo".
import { execFileSync } from 'node:child_process';
import { mkdirSync, writeFileSync, existsSync } from 'node:fs';
const SITE = (process.env.SITE || 'https://cenaria.cenaria-z2.workers.dev').replace(/\/$/, '');
const h = { 'x-robo': process.env.ROBO_TOKEN, 'user-agent': 'curl/8.5.0' };
const OUT = '/tmp/acervo'; mkdirSync(`${OUT}/m`, { recursive: true });
const j = async (q) => { const r = await fetch(`${SITE}/api/robo/acervo?${q}`, { headers: h }); const t = await r.json(); if (!r.ok) throw new Error(`${q}: ${r.status} ${t.erro || ''}`); return t; };
const itens = [];
for (const dia of (process.env.DIAS || '').split(',').filter(Boolean)) {
  try { for (const r of (await j(`dia=${dia}`)).roteiros) { console.log(dia, r.nome, r.usado ? 'USADO' : 'livre', r.arquivos.length);
    if (!r.usado) for (const a of r.arquivos) itens.push({ grupo: `${dia.slice(5)}-${r.nome}`.slice(0, 40), id: a.id, nome: a.nome, video: a.video, usado: a.usado }); } } catch (e) { console.log(e.message); }
}
for (const tema of ['PLANETAS', 'UNIVERSO', 'TEORIAS OBSCURAS', 'ALIENÍGENAS E CASOS REAIS']) {
  try { const cs = (await j(`tema=${encodeURIComponent(tema)}`)).clipes; console.log(tema, cs.length, 'livres', cs.filter((c) => !c.usado).length);
    for (const c of cs) itens.push({ grupo: tema.slice(0, 8), id: c.id, nome: c.nome, video: true, usado: c.usado, dur: c.dur, descricao: c.descricao }); } catch (e) { console.log(e.message); }
}
const livres = itens.filter((x) => !x.usado);
let k = 0;
const trab = async () => { while (k < livres.length) { const x = livres[k++], n = livres.indexOf(x);
  try {
    const r = await fetch(`${SITE}/api/robo/${x.video ? 'clipe' : 'imagem'}?id=${x.id}&ver=1`, { headers: h });
    if (!r.ok) throw new Error(`${r.status}`);
    const f = `/tmp/acervo/orig`; writeFileSync(`${f}${n}`, Buffer.from(await r.arrayBuffer()));
    const jpg = `${OUT}/m/${String(n).padStart(3, '0')}.jpg`;
    if (x.video) { // 3 quadros lado a lado: começo, meio e fim
      const d = Number(execFileSync('ffprobe', ['-v', 'error', '-show_entries', 'format=duration', '-of', 'csv=p=0', `${f}${n}`]).toString()) || 5; x.dur = +d.toFixed(1);
      execFileSync('ffmpeg', ['-v', 'error', '-y', '-i', `${f}${n}`, '-vf', `fps=3/${d},scale=200:356:force_original_aspect_ratio=increase,crop=200:356,tile=3x1`, '-frames:v', '1', jpg]);
    } else execFileSync('ffmpeg', ['-v', 'error', '-y', '-i', `${f}${n}`, '-vf', 'scale=200:356:force_original_aspect_ratio=increase,crop=200:356', '-frames:v', '1', jpg]);
    execFileSync('ffmpeg', ['-v', 'error', '-y', '-i', jpg, '-vf', `drawtext=fontfile=/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf:text='${n}':fontsize=30:fontcolor=yellow:box=1:boxcolor=black@0.8:x=4:y=4`, `${jpg}.tmp.jpg`]);
    execFileSync('mv', [`${jpg}.tmp.jpg`, jpg]); execFileSync('rm', ['-f', `${f}${n}`]); x.n = n;
  } catch (e) { console.log('falhou', n, x.grupo, x.nome, String(e.message).slice(0, 120)); } } };
await Promise.all([trab(), trab(), trab(), trab()]);
const ok = livres.filter((x) => x.n !== undefined && existsSync(`${OUT}/m/${String(x.n).padStart(3, '0')}.jpg`));
writeFileSync(`${OUT}/acervo.json`, JSON.stringify(ok, null, 0));
console.log(`acervo: ${itens.length} arquivos, ${ok.length} livres com miniatura`);
