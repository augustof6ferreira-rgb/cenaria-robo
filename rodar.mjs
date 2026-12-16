// Robô do Cenaria (roda no GitHub Actions, sem tela): abre o site com ?robo=1, espera os vídeos ficarem prontos,
// padroniza o MP4 (H.264 + AAC, aceito por TikTok e YouTube) e envia ao cofre (R2) com os metadados.
import { chromium } from 'playwright';
import { execFileSync, spawnSync } from 'node:child_process';
import { readFileSync, statSync, writeFileSync, existsSync } from 'node:fs';

const SITE = (process.env.SITE || 'https://cenaria.cenaria-z2.workers.dev').replace(/\/$/, '');
const TOKEN = process.env.ROBO_TOKEN;
const QTD = Math.max(1, Math.min(4, Number(process.env.QTD) || 3));
const LIMITE_MIN = 280; // 3 vídeos com folga (o job tem 300 min)
if (!TOKEN) { console.error('Falta o segredo ROBO_TOKEN no GitHub.'); process.exit(1); }

const browser = await chromium.launch({ channel: 'chrome', args: ['--autoplay-policy=no-user-gesture-required'] });
const ctx = await browser.newContext({ acceptDownloads: true, viewport: { width: 1280, height: 900 } });
await ctx.addInitScript((t) => {
  try { localStorage.setItem('cenaria.config', JSON.stringify({ ...JSON.parse(localStorage.getItem('cenaria.config') || '{}'), robo: t })); } catch {}
}, TOKEN);
const page = await ctx.newPage();
page.on('dialog', (d) => d.dismiss().catch(() => {}));      // nenhum "confirmar" passa sozinho (ex.: gasto pago)
page.on('console', (m) => { if (m.text().startsWith('[robo]')) console.log(m.text()); });
// erros de rede agrupados por serviço (ex.: 429 = limite por minuto): mostra QUEM está limitando, sem poluir o log
const falhas = new Map();
page.on('response', (r) => {
  if (r.status() < 400) return;
  const u = new URL(r.url());
  const k = `${r.status()} ${u.host}${u.pathname.replace(/\/[0-9a-f-]{20,}.*$/i, '/…').slice(0, 60)}`;
  falhas.set(k, (falhas.get(k) || 0) + 1);
});
const resumoFalhas = () => { if (falhas.size) console.log('[rede] ' + [...falhas].sort((a, b) => b[1] - a[1]).map(([k, n]) => `${n}x ${k}`).join(' | ')); falhas.clear(); };
page.on('pageerror', (e) => console.log('ERRO NA PÁGINA:', e.message));
const arquivos = new Map();
page.on('download', async (d) => {
  const destino = `/tmp/${d.suggestedFilename()}`;
  await d.saveAs(destino);
  arquivos.set(d.suggestedFilename(), destino);
  console.log('baixado', d.suggestedFilename());
});

const VITRINE = process.env.MODO === 'vitrine'; // vídeo de apresentação da landing (não vai para a fila de posts)
const TESTE = process.env.MODO === 'teste'; // amostra: 1 vídeo de uma pauta já existente, fora da fila (vai para o branch amostras)
const RESERVA = process.env.MODO === 'reserva'; // vídeos de pautas/reserva/<nome>.json, só com mídia do Drive: vão para a reserva, não para a fila de posts
const PAUTA = encodeURIComponent(process.env.PAUTA || '');
const ESTILO = /^(anos70|dreamcore|fantasy80)$/.test(process.env.ESTILO || '') ? `&estilo=${process.env.ESTILO}` : '';
// nova tentativa: os horários que faltam (0 = 10h, 1 = 14h, 2 = 18h) mantêm horário e estilo certos
const VAGAS = /^\d(,\d)*$/.test(process.env.VAGAS || '') ? `&vagas=${process.env.VAGAS}` : '';
await page.goto(`${SITE}/?robo=1&${VITRINE ? 'modo=vitrine' : RESERVA ? `modo=reserva&pauta=${PAUTA}` : TESTE ? `modo=teste&pauta=${PAUTA}${ESTILO}` : `qtd=${QTD}${ESTILO}${VAGAS}`}`, { waitUntil: 'domcontentloaded' });
const ini = Date.now();
let estado;
// cada vídeo vai para o cofre ASSIM QUE fica pronto (antes esperava o lote inteiro: se o 2º travasse, o 1º se perdia junto)
const enviadosIds = new Set();
let enviados = 0, descartados = 0;
const enviarProntos = async (videos) => {
  for (const v of videos || []) {
    if (enviadosIds.has(v.ordem) || !arquivos.has(v.arquivo)) continue; // ainda baixando
    enviadosIds.add(v.ordem);
    await enviarVideo(v).catch((e) => console.log(`vídeo ${v.ordem + 1}: ${e.message}`));
  }
};
for (;;) {
  await page.waitForTimeout(15000);
  estado = await page.evaluate(() => window.__robo && { status: window.__robo.status, videos: window.__robo.videos }).catch(() => null);
  if ((Date.now() - ini) % (10 * 60e3) < 15000) resumoFalhas(); // a cada ~10 min
  if (!VITRINE && !TESTE) await enviarProntos(estado?.videos);
  if (estado?.status === 'fim') break;
  if (Date.now() - ini > LIMITE_MIN * 60e3) { console.log('Tempo esgotado.'); break; }
}
resumoFalhas();
const r = await page.evaluate(() => window.__robo).catch(() => null);
await page.waitForTimeout(5000); // termina de salvar o último download
await browser.close();

if (VITRINE) {
  const bruto = arquivos.get('vitrine.mp4');
  for (const e of r?.erros || []) console.log('erro:', e);
  if (!bruto) { console.log('vitrine: download não chegou'); process.exit(1); }
  execFileSync('ffmpeg', ['-y', '-loglevel', 'error', '-i', bruto, '-c:v', 'libx264', '-preset', 'slow', '-crf', '19', '-pix_fmt', 'yuv420p',
    '-c:a', 'aac', '-b:a', '160k', '-ar', '48000', '-movflags', '+faststart', '/tmp/vitrine-final.mp4'], { stdio: 'inherit' });
  console.log(`vitrine pronta: ${(statSync('/tmp/vitrine-final.mp4').size / 1048576).toFixed(1)} MB · ${r?.videos?.[0]?.duracao || '?'} s`);
  process.exit(0);
}
if (TESTE) { // amostra: nada vai para o cofre nem marca pauta
  for (const e of r?.erros || []) console.log('erro:', e);
  const v = r?.videos?.[0], bruto = v && arquivos.get(v.arquivo);
  if (!bruto) { console.log('amostra: vídeo não chegou'); process.exit(1); }
  execFileSync('ffmpeg', ['-y', '-loglevel', 'error', '-i', bruto, '-c:v', 'libx264', '-preset', 'veryfast', '-crf', '22', '-maxrate', '4000k', '-bufsize', '8000k',
    '-pix_fmt', 'yuv420p', '-c:a', 'aac', '-b:a', '160k', '-ar', '48000', '-movflags', '+faststart', '/tmp/amostra.mp4'], { stdio: 'inherit' });
  writeFileSync('/tmp/amostra.json', JSON.stringify({ ...v, arquivo: undefined, log: r?.log || [] }, null, 1));
  console.log(`amostra pronta: ${v.titulo} · ${v.duracao} s · nota ${v.nota} · ${(statSync('/tmp/amostra.mp4').size / 1048576).toFixed(1)} MB`);
  process.exit(0);
}
if (!VITRINE) await enviarProntos(r?.videos); // o que sobrou (último vídeo)
for (const e of r?.erros || []) console.log('erro:', e);
console.log(`Resumo: ${enviados}/${QTD} vídeo(s) prontos para aprovação${descartados ? ` · ${descartados} descartado(s) por falta de imagem/voz` : ''}.`);
process.exit(enviados ? 0 : 1);

async function enviarVideo(v) {
  // trava de qualidade: vídeo com cena sem imagem (ou sem voz) não vai para o cofre — evita "tela verde" na aprovação
  const falta = [].concat(v.itensFaltando || v.falta || []).join(' | ');
  if (/cenas com imagem/i.test(falta)) {
    descartados++;
    console.log(`[robo] vídeo ${v.ordem + 1} DESCARTADO: cena(s) sem imagem ou voz (${falta})`);
    return;
  }
  const bruto = arquivos.get(v.arquivo);
  if (!bruto) { console.log(`vídeo ${v.ordem + 1}: download não chegou`); return; }
  const final = bruto.replace(/\.mp4$/, '-final.mp4');
  // teto de tamanho: o envio ao cofre recusava acima de ~100 MB (erro 413 = "vídeo grande demais") e o rascunho do TikTok aceita até 64 MB.
  // Bitrate calculado para caber em ~58 MB pela duração (90 s -> ~4,9 Mbps, sem perda visível com o filtro dreamcore).
  const dur = Math.max(30, Number(v.duracao) || 120);
  const kbps = Math.max(1200, Math.min(6000, Math.floor((58 * 8 * 1024) / dur) - 160));
  const codificar = (k) => execFileSync('ffmpeg', ['-y', '-loglevel', 'error', '-i', bruto, '-c:v', 'libx264', '-preset', 'veryfast', '-crf', '20',
    '-maxrate', `${k}k`, '-bufsize', `${k * 2}k`, '-pix_fmt', 'yuv420p',
    '-c:a', 'aac', '-b:a', '160k', '-ar', '48000', '-movflags', '+faststart', final], { stdio: 'inherit' });
  codificar(kbps);
  if (statSync(final).size > 62 * 1048576) { console.log(`vídeo ${v.ordem + 1}: ainda grande, recomprimindo`); codificar(Math.floor(kbps * 0.7)); }
  // etapa 4 (grátis): confere o MP4 final; problema = TRAVA (segura para revisão, não refaz nada e não gasta)
  const problemas = inspecionarFinal(final);
  if (problemas.length) {
    v.itensFaltando = [`TRAVA: ${problemas.join('; ')}`, ...[].concat(v.itensFaltando || [])];
    console.log(`[robo] vídeo ${v.ordem + 1}: inspeção final segurou para revisão (${problemas.join('; ')})`);
  } else console.log(`[robo] vídeo ${v.ordem + 1}: inspeção final ok (sem tela preta, congelamento ou silêncio)`);
  const meta = Buffer.from(JSON.stringify({ ...v, arquivo: undefined })).toString('base64');
  // falha de transporte (rede, 5xx do cofre) não pode jogar fora um vídeo pronto: tenta 3 vezes
  let resp, j = {};
  for (let t = 1; t <= 3; t++) {
    try {
      resp = await fetch(`${SITE}/api/robo/video`, {
        method: 'PUT', headers: { 'x-robo': TOKEN, 'x-meta': meta, 'content-type': 'video/mp4' }, body: readFileSync(final),
      });
      j = await resp.json().catch(() => ({}));
      if (resp.ok || resp.status < 500) break;
    } catch (e) { resp = { ok: false, status: 0 }; j = { erro: e.message }; }
    if (t < 3) { console.log(`vídeo ${v.ordem + 1}: envio falhou (${resp.status}), tentando de novo em 20 s`); await new Promise((ok) => setTimeout(ok, 20000)); }
  }
  if (j.duplicado) console.log(`⚠ vídeo ${v.ordem + 1}: a pauta já estava no cofre (${j.estado}); arquivo novo descartado`);
  if (!resp.ok) { console.log(`vídeo ${v.ordem + 1}: envio falhou (${resp.status}) ${j.erro || ''}`); return; }
  enviados++;
  // só agora a pauta conta como feita (se o vídeo tivesse falhado, a pauta ficaria livre para a nova tentativa)
  if (v.pautaId) await fetch(`${SITE}/api/pautas/usada`, { method: 'POST', headers: { 'x-robo': TOKEN, 'content-type': 'application/json' }, body: JSON.stringify({ id: v.pautaId }) })
    .catch((e) => console.log(`pauta ${v.pautaId}: ${e.message}`));
  if (v.reserva) console.log(`✔ RESERVA: ${j.titulo} · ${j.duracao} s · nota ${j.nota} · ${SITE}/robo/v/${j.id}.mp4`);
  else console.log(`✔ vídeo ${v.ordem + 1} no cofre: ${j.titulo} · nota ${j.nota} · ${(statSync(final).size / 1048576).toFixed(1)} MB · posta ${j.quando}`);
  // textos exatos do post para a tarefa que agenda no Metricool (ela lê este log com `gh api` e decodifica com base64 -d;
  // a leitura pelo site resumia a legenda em vez de copiar)
  // capa dreamcore: quadro da abertura + título curto (Instagram usa; YouTube/TikTok só em contas verificadas/empresa)
  let capa = '';
  try {
    const curto = String(j.titulo || '').split(/[:–—|]/)[0].trim().toUpperCase().slice(0, 48);
    const linhas = []; let atual = '';
    for (const w of curto.split(/\s+/)) { if ((atual + ' ' + w).trim().length > 16 && atual) { linhas.push(atual); atual = w; } else atual = (atual + ' ' + w).trim(); }
    if (atual) linhas.push(atual);
    const txt = bruto.replace(/\.mp4$/, '-capa.txt'), jpg = bruto.replace(/\.mp4$/, '-capa.jpg');
    writeFileSync(txt, linhas.slice(0, 3).join('\n'));
    const fonte = ['/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', '/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf'].find(existsSync);
    const vf = ['scale=1080:1920:force_original_aspect_ratio=increase,crop=1080:1920', 'eq=contrast=1.06:saturation=0.85', 'vignette=PI/4.5',
      'drawbox=x=0:y=ih*0.48:w=iw:h=ih*0.52:color=black@0.18:t=fill', 'drawbox=x=0:y=ih*0.56:w=iw:h=ih*0.44:color=black@0.2:t=fill', 'drawbox=x=0:y=ih*0.62:w=iw:h=ih*0.38:color=black@0.22:t=fill',
      ...(fonte ? [`drawtext=fontfile=${fonte}:textfile=${txt}:fontsize=96:line_spacing=14:fontcolor=white:borderw=6:bordercolor=black@0.85:x=(w-text_w)/2:y=h*0.64`] : [])].join(',');
    execFileSync('ffmpeg', ['-y', '-loglevel', 'error', '-ss', '1.2', '-i', final, '-frames:v', '1', '-vf', vf, '-q:v', '3', jpg]);
    const rc = await fetch(`${SITE}/api/robo/capa?id=${j.id}`, { method: 'PUT', headers: { 'x-robo': TOKEN, 'content-type': 'image/jpeg' }, body: readFileSync(jpg) });
    const jc = await rc.json().catch(() => ({}));
    if (rc.ok) capa = jc.capa || ''; else console.log(`capa ${v.ordem + 1}: envio falhou (${rc.status}) ${jc.erro || ''}`);
  } catch (e) { console.log(`capa ${v.ordem + 1}: ${e.message}`); }
  const tags = (j.hashtags || []).map((h) => `#${String(h).replace(/^#/, '')}`).join(' ');
  const post = { id: j.id, titulo: j.titulo || '', texto: [String(j.descricao || '').trim(), tags].filter(Boolean).join('\n\n'), comentario: j.comentario || '', capa };
  if (!v.reserva) console.log(`[post] ${j.id} ${Buffer.from(JSON.stringify(post)).toString('base64')}`);
}

/** inspeção final do MP4 com os detectores do ffmpeg: tela preta, imagem congelada, buraco no áudio e duração.
 * Devolve a lista de problemas (vazia = ok). Se o ffmpeg falhar aqui, não trava o vídeo (só avisa no log). */
function inspecionarFinal(arquivo) {
  const problemas = [];
  try {
    const dur = Number(execFileSync('ffprobe', ['-v', 'error', '-show_entries', 'format=duration', '-of', 'csv=p=0', arquivo]).toString().trim()) || 0;
    if (dur && dur < 85) problemas.push(`duração final ${Math.round(dur)} s`);
    // stderr do ffmpeg traz as detecções; -f null não grava nada
    const log = String(spawnSync('ffmpeg', ['-hide_banner', '-nostats', '-i', arquivo,
      '-vf', 'blackdetect=d=1.2:pix_th=0.06,freezedetect=n=0.0015:d=9.5', '-af', 'silencedetect=n=-48dB:d=3', '-f', 'null', '-'],
      { maxBuffer: 64 * 1048576 }).stderr || '');
    const pretos = [...log.matchAll(/black_start:([\d.]+) black_end:([\d.]+)/g)]
      .filter((m) => Number(m[1]) > 0.5 && Number(m[2]) < dur - 0.5); // fade de entrada/saída não conta
    if (pretos.length) problemas.push(`tela preta em ${pretos.map((m) => `${Math.round(m[1])}s`).join(', ')}`);
    const congelados = [...log.matchAll(/freeze_start: ([\d.]+)/g)].map((m) => Math.round(Number(m[1])));
    if (congelados.length) problemas.push(`imagem congelada em ${congelados.join(', ')}s`);
    const silencios = [...log.matchAll(/silence_start: ([\d.]+)/g)].map((m) => Number(m[1])).filter((t) => t < dur - 3);
    if (silencios.length) problemas.push(`sem som em ${silencios.map((t) => `${Math.round(t)}s`).join(', ')}`);
  } catch (e) { console.log(`[robo] inspeção final indisponível: ${e.message}`); }
  return problemas;
}
