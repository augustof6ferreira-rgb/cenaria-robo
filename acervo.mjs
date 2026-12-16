// Inventário da mídia do Drive (modo "acervo"): baixa miniaturas do que ainda não foi usado e monta folhas de contato.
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
      execFileSync('ffmpeg', ['-v', 'error', '-y', '-i', `${f}${n}`, '-vf', `fps=3/${d},scale=150:266:force_original_aspect_ratio=increase,crop=150:266,tile=3x1`, '-frames:v', '1', jpg]);
    } else execFileSync('ffmpeg', ['-v', 'error', '-y', '-i', `${f}${n}`, '-vf', 'scale=450:266:force_original_aspect_ratio=decrease,pad=450:266:(ow-iw)/2:0', '-frames:v', '1', jpg]);
    execFileSync('ffmpeg', ['-v', 'error', '-y', '-i', jpg, '-vf', `drawtext=fontfile=/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf:text='${n}':fontsize=30:fontcolor=yellow:box=1:boxcolor=black@0.8:x=4:y=4`, `${jpg}.tmp.jpg`]);
    execFileSync('mv', [`${jpg}.tmp.jpg`, jpg]); execFileSync('rm', ['-f', `${f}${n}`]); x.n = n;
  } catch (e) { console.log('falhou', n, x.grupo, x.nome, String(e.message).slice(0, 120)); } } };
await Promise.all([trab(), trab(), trab(), trab()]);
// folhas 4 x 6 na ordem do índice
const ok = livres.filter((x) => x.n !== undefined && existsSync(`${OUT}/m/${String(x.n).padStart(3, '0')}.jpg`));
for (let p = 0; p * 24 < ok.length; p++) {
  const lote = ok.slice(p * 24, p * 24 + 24); mkdirSync(`${OUT}/f${p}`, { recursive: true });
  lote.forEach((x, i) => execFileSync('cp', [`${OUT}/m/${String(x.n).padStart(3, '0')}.jpg`, `${OUT}/f${p}/${String(i).padStart(2, '0')}.jpg`]));
  execFileSync('ffmpeg', ['-v', 'error', '-y', '-framerate', '1', '-i', `${OUT}/f${p}/%02d.jpg`, '-vf', 'scale=450:266,tile=4x6:padding=4', '-frames:v', '1', '-q:v', '4', `${OUT}/folha${p}.jpg`]);
}
writeFileSync(`${OUT}/acervo.json`, JSON.stringify(ok, null, 0));
console.log(`acervo: ${itens.length} arquivos, ${ok.length} livres com miniatura`);
