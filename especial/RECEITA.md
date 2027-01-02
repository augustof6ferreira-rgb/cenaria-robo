# Especiais em 3D do Cenaria — receita

Vídeo vertical de ~2 min (91 a 179 s), todo em 3D calculado por código C próprio (sem IA de vídeo, sem app). Aprovado pelo Augusto em 26/12/2026.
Grade de 28/12 a 13/01: **10h, 14h e 18h, os três em 3D** (pedido do Augusto em 26/12, prolongado por ele em 31/12 para tentar 1 milhão de views no Facebook até 13/01; o que rendeu mais lá foi astro conhecido + pergunta física simples: Júpiter, Sol). Sem item na `fila.json` para um horário das 10h, ele volta a ser normal (robô). Quem posta é o site; aqui só se faz o vídeo e se escreve a agenda.

## Regras que não mudam
- Nunca postar, programar, apagar ou editar post em rede ou ferramenta nenhuma (Buffer, Zernio, Metricool, TikTok...). Só a agenda abaixo.
- Um tema por vídeo, da `fila.json`. Não repetir tema, abertura, sequência de cenas nem visual dos três especiais anteriores. Três tarefas trabalham em manhãs seguidas (10h, 14h, 18h): cada uma só mexe na pasta do seu tema.
- Fato só entra se conferido em fonte boa (NASA, ESA, artigo, agência) na hora de fazer. Incerteza vira "talvez" no texto. Conta própria: refazer duas vezes.
- Imagem real só de domínio público ou CC BY, com crédito no selo. Resto leva o selo "Simulação artística em 3D". Sem personagem, marca ou obra alheia, sem trilha de terceiros.
- Repositório público: nenhuma chave, token ou e-mail.
- Deu errado ou passou de 2 h de trabalho? Não pôr na agenda e avisar. O robô das 5h05 cobre o horário com um vídeo normal.

## Pastas
`videos/<slug>/`: `roteiro.json`, `voz.json` (como se fala), `video.json` (id, telas, chaves, selos, som), `cena.c` (motor; materiais prontos em `ferramentas/materiais.h`), `planos.py` → `planos.txt`, `extra.py` (opcional: rótulos), `falas/*.opus`, `tempo.json`.
Modelos: `videos/jupiter` (planeta com mapa real, nuvens volumétricas, objeto 3D, líquido, corte) `videos/m87` (buraco negro com luz curva, galáxia; montagem antiga, usar só a `cena.c`) e `videos/modelo-materiais` (materiais, água, vapor e foco; é só exemplo, não é vídeo publicado). Copie funções dos dois; não recomece do zero.

## Passo a passo
1. **Tema:** primeiro item de `fila.json` com `feito: false` e o `dia`/`hora` pedido. Conferir os fatos na web (3 a 6 buscas).
2. **Roteiro** (24 a 27 frases, 250 a 310 palavras, 4 a 18 palavras por frase): a 1ª frase diz o nome do assunto e já surpreende; a 3ª promete algo concreto e claro; 1 número a cada 4 frases, com comparação do dia a dia; 1 ou 2 perguntas no meio; nenhuma palavra solta ("isso", "ele") sem dono; penúltima frase = resposta, uma vez só; última = convite ("... Comenta e segue o Cenaria."). Nada depois. Formato igual ao `videos/jupiter/roteiro.json`.
3. **Crítico:** copiar o roteiro para `pautas/reserva/especial-<slug>-v1.json`, push, e abrir `https://cenaria.cenaria-z2.workers.dev/robo/criticos?reserva=especial-<slug>-v1&ler=1` (até 280 s). Precisa de `aprovado: true` e nota 8+ no começo e no fim. Corrigiu? Novo nome (v2, v3): o GitHub guarda cache de 5 min. No fim, apagar esses arquivos de `pautas/reserva`.
4. **Voz:** `voz.json` com voz `Iapetus` e 12 a 15 falas de 1 a 3 frases (números por extenso, siglas soletradas). Rodar o workflow `especial.yml` pela API: `gh api -X POST repos/augustof6ferreira-rgb/cenaria-robo/actions/workflows/especial.yml/dispatches -f ref=main -f 'inputs[etapa]=voz' -f 'inputs[video]=<slug>'` (`gh workflow run` não funciona). Baixar o artifact `voz` para `videos/<slug>/voz/`.
5. **Tempos:** `video.json` (`telas` = texto na tela, números em algarismo; `chaves` = 1 palavra de impacto por fala, vazia na última; `id` = uuid novo). `pip install faster-whisper cairocffi brotli`; `ouvir.py <pasta>` (cada fala deve bater 85%+), `guardar_voz.sh <pasta>`, `montar.py <pasta> --legendas`.
6. **Cenas:** primeiro o plano de câmera (seção "Direção de câmera e de lente"). 15 a 19 planos de 3 a 10 s, cada um mostrando o que a fala diz naquele instante; câmera sempre em movimento; o plano mais bonito nos primeiros 2 s; variar cor e escala. Pelo menos metade das cenas nova em relação aos modelos.
   `gcc -O3 -march=native -ffast-math -fopenmp cena.c -o /tmp/esp -lm` e `montar.py <pasta> --prova prova.png 1.2,8,15,...` para ver quadros com legenda. Olhar começo, meio e fim de cada plano e corrigir antes do render.
   Erros já vistos: branco estourado (baixar luz), bloco branco, roxo ou preto piscando (número inválido espalhado pelo brilho: manter o filtro de inválidos logo antes do brilho e nunca usar `powf(x,2)` com x negativo; use x*x), tela quase preta por mais de 3 s, areia em vez de líquido, objeto da mesma cor do fundo, palavra-chave cobrindo o assunto. Peso: ver "Acabamento de cinema".
   Mapas `.jpg` da pasta viram `.ppm` no render. `cena.c` recebe: largura altura quadro0 quadro1 passo planos.txt.
   **Materiais e luz (obrigatório desde 28/12, reforçado em 30/12 a pedido do Augusto: o máximo de detalhe, textura, material e realismo):** ver "Acabamento de foto" e "Acabamento de cinema" abaixo.
7. **Render:** commit + push, etapa `render` (20 máquinas, 5 a 40 min).
8. **Montar:** etapa `montar` com `inputs[render_run]=<id da execução do render>`. Ela junta, legenda, mixa, confere (`conferir.py`) e entrega no cofre do site. Se a conferência barrar, corrigir e renderizar de novo. Ela não vê tudo: baixar o artifact `final` e olhar SEMPRE uma folha de quadros (1 a cada 5 s) e a transcrição do áudio.
9. **Agenda:** em `agenda.json`, acrescentar `{id, dia, hora, titulo, descricao, hashtags, comentario, nota, duracao, tema, mp4: "cofre", apartirDe: "<véspera>T18:00:00-03:00"}` e tirar as linhas de dias passados. Marcar `feito: true` na fila. Push com `git pull --rebase` antes.
10. **Entregar:** mandar o MP4 ao Augusto com 2 ou 3 linhas: tema, notas do crítico, dia e hora, e que basta responder "não" até as 18h de hoje para tirar.

## Acabamento de foto (obrigatório desde 30/12 em todo objeto ou chão que aparece de perto)
A prioridade do canal é detalhe e realismo. Economia é não refazer cena; nunca é simplificar material.
1. **Referência:** antes de criar o material, veja 1 ou 2 fotos reais dele (NASA, museu, geologia) e anote o que o torna real: cor, sujeira, desgaste, tamanho do grão.
2. **Cor em 3 escalas:** mancha grande, variação média e grão fino. Uma escala só parece plástico ou borrão.
3. **Brilho acompanha a cor:** onde está sujo ou gasto, o brilho muda junto (`mt_material`, `mt_ggx`).
4. **Desgaste onde ele acontece:** quina raspada, pó em cima, escorrido embaixo de parafuso e emenda, fuligem perto de calor (`fm_risco`, `fm_ferrugem`, `fm_camadas`). Metal limpo por igual denuncia o 3D.
5. **Encostar de verdade:** sombra de contato e sujeira onde o objeto toca o chão (`lz_contato`, `lz_oclusao`), e a cor do chão rebatendo na parte de baixo (`lz_rebote`).
6. **Relevo na medida:** planeta visto de longe é quase liso. Crateras de tamanhos bem diferentes, muitas pequenas e poucas grandes, algumas gastas e sobrepostas.
7. **Chão nunca vazio:** cascalho fino, pedras médias e poucas grandes, meio enterradas. Chão rochoso usa textura fotografada (seção abaixo).
8. **Planta, fogo, tecido e água entram com tudo quando a história pede:** nervura e gota na folha, brasa e faísca que iluminam em volta, trama e dobra no pano. As funções estão nas seções abaixo.
Na prova, compare com a foto de referência e corrija a maior diferença antes do render.

## Texturas fotografadas (`ferramentas/texturas.h`): em todo chão rochoso
Visual aprovado pelo Augusto em 29/12 e liberado por ele em 30/12 para todos os vídeos novos: chão, pedra, paredão e céu fotografados (Poly Haven, CC0) dentro do 3D de sempre. **Obrigatório em plano perto do chão de planeta, lua ou asteroide rochoso.** Outro mundo (Vênus, Titã, exoplaneta): use o material mais parecido e troque a cor com `tx_tinge`, que mantém o desenho da foto. Gelo, nuvem, água e metal seguem com as funções de `materiais.h`.
- Na `cena.c`, depois de `materiais.h`: `#include "../../ferramentas/texturas.h"`. Exemplo aprovado: `videos/modelo-texturas/cena.c` (Marte e Lua). Copie de lá o chão, as pedras, a sombra e as duas grades de terreno; não mexa no visual do módulo.
- Materiais em `especial/texturas/` (não copiar para a pasta do vídeo): `marte_solo`, `marte_rocha`, `paredao`, `lua_solo`, `lua_rocha`, `basalto` e o céu `ceu_fino`. Solo e céu em 2K, resto em 1K: não trocar.
- Antes da prova local: `bash ../../ferramentas/abre.sh`. No render isso é automático.
- Só em plano com chão de planeta, lua ou asteroide rochoso. Céu fotografado só onde existe atmosfera; no vácuo o céu é preto. Planeta visto de longe segue como sempre.
- Peso: vale o limite geral, em "Acabamento de cinema". Se passar, corte primeiro vapor, luz com sombra e reflexo, não a textura.
- Selo: a imagem parece foto real, então o aviso fica o vídeo inteiro, pequeno, meio transparente e fora dos botões. Em `video.json`: `"selos": [[0, "Simulação 3D"]], "selo_pos": [72, 300], "selo_al": 0.7`. Plano com mapa ou foto real leva o crédito no lugar, na mesma posição.
- Conferir 3 quadros seguidos em 100%: o chão entre 5 e 10 m da câmera não pode cintilar.

## Sondas e naves reais da NASA (`ferramentas/malha.h`): use sempre que a história tiver uma delas
Liberado pelo Augusto em 30/12. Modelos do acervo grátis da NASA, em metros reais, prontos em `especial/modelos/`: `curiosity`, `perseverance`, `ingenuity`, `cassini`, `voyager`, `webb`, `modulo-lunar` (Apollo) e `parker`. **Não desenhe do zero uma sonda que já está aqui.**
- Na `cena.c`, depois de `texturas.h`: `#include "../../ferramentas/malha.h"`. Exemplo pronto: `videos/modelo-nasa/cena.c` (sondas no chão de Marte, com sombra, poeira e reflexo). Copie de lá `sonda`, `cena` e o trecho da sombra no chão.
- Uso: `ml_abre` uma vez no começo · `ml_pos(lugar, giro, normal do chão, 1)` · `ml_raio` acha o modelo · `ml_material(..., poeira 0 a 1, cor da poeira, ...)` · `ml_sombra` e `ml_oclusao` no modelo **e no chão em volta** · `ml_ilumina`.
- Poeira: .5 a .8 em Marte e na Lua; 0 no espaço. No vácuo, sombra com `larg` .005, céu preto e luz mais baixa: peça branca estoura fácil. Folha dourada lisa (módulo lunar): some `mt_relevo` com `MT_OURO`.
- Antes da prova local: `bash ../../ferramentas/abre.sh`. No render é automático.
- Peso: perto de 20 s por quadro com a sonda enchendo a tela (conta como plano pesado). Longe, quase nada.
- Os logotipos já saíram das texturas: não ponha marca de volta. Crédito no selo ou na descrição: "Modelo 3D: NASA". Nunca dê a entender que a NASA apoia o canal.
- Outro modelo: baixe de `github.com/nasa/NASA-3D-Resources` e converta com `ferramentas/malha.py`. Veja 1 quadro antes: alguns são simples demais para aparecer de perto (a Huygens, por exemplo) e só servem de longe.

## Imagem de câmera real (`ferramentas/natural.h`): em todo vídeo novo
Liberado pelo Augusto em 30/12. Inclua depois de `materiais.h`: `#include "../../ferramentas/natural.h"`. Exemplo pronto: `videos/modelo-nasa/cena.c`. Trabalha no quadro já calculado (`im` = cor, `z[i]=t*dot(d,F)`), então serve em qualquer `cena.c`.
Ordem no fim do quadro: bordas → `nt_luz` → `mt_foco` → `nt_movimento` → `mt_final`.
- **Borrão de movimento (`nt_movimento`): em todos os planos.** Calcule a câmera em três instantes do **mesmo plano**: 1/60 s antes, 1/60 s depois e agora. Se a câmera fica em variáveis globais, faça o "agora" por último: `NtCam K3[3];for(int q=2;q>=0;q--){tempo=s+(q==1?-1:q==2?1:0)/60.f; ...monta a cena e a câmera...; K3[q]=nt_cam(P,F,R,U,px);}` e no fim `nt_movimento(im,z,W,H,K3[0],K3[1],K3[2],.5f,0);`. Nunca use a câmera do plano vizinho: o corte viraria um risco. Obturador sempre .5.
  - Ele só enxerga o movimento da câmera. Objeto que cai, gira ou passa rápido: preencha `prop` (quanto cada pixel dele andou no quadro).
  - Estrelas, faíscas e poeira entram antes dele; linha de órbita, seta e marcação entram depois.
  - Chicote (`cm_chicote`) segue só com `cm_borrao`. Nunca os dois borrões no mesmo plano.
- **Luz que rebate (`nt_luz`): em plano com chão ou objeto de perto.** `nt_luz(im,z,W,H,px,1.1f,45,1,.35f)`: alcance de .6 a 1.5 m; 45 = distância em que some; último número .35 se a cena já tem oclusão, .7 se não tem. Não use em planeta de longe, galáxia, espaço aberto nem dentro de nuvem ou água turva.
- **Bordas lisas (`nt_borda`, `nt_sx`, `nt_sy`):** substitui o reforço de 3 raios antigo; pede 3 ou 7 raios só onde precisa. Copie o trecho do exemplo.
- Peso, medido no Curiosity em 1080x1920: borrão e luz quase nada; as bordas levaram o quadro de 15 para 22 s. Se o plano passar do limite, troque 7 por 3 em `nt_borda` (`q>3?3:q`) antes de cortar qualquer outra coisa.
- Na prova, veja 1 quadro do plano mais rápido: o borrão tem de seguir a câmera e o assunto continuar legível. Risco comprido no primeiro ou no último quadro do plano quer dizer câmera do plano vizinho.

## Acervo real: relevo, céu, planetas, nebulosas e plantas (liberado em 30/12: "o máximo potencial")
**Regra de ouro: se existe medido, fotografado ou escaneado aqui, use. Só invente o que ninguém mediu.** Antes da prova local, de dentro da pasta do vídeo: `bash ../../ferramentas/abre.sh` (abre só o que a `cena.c` usa; no render é automático). Copie do exemplo e troque lugar, câmera e luz.

**Terreno medido por satélite (`relevo.h`, exemplo `videos/modelo-relevo`): em todo voo ou plano aberto em Marte ou na Lua.** Escala 1:1, sombra, poeira no ar, curvatura do planeta e pôr do sol azul já resolvidos.

| Mapa | O que é | Recorte de 3 m |
|---|---|---|
| `coprates` | trecho mais fundo do Valles Marineris, 580 x 440 km | `dunas`: crista, dunas e 3,7 km de desnível |
| `candor` | centro do cânion: Candor, Ophir e Melas, 555 x 520 km | `candor1m`: camadas de rocha dobradas |
| `olimpo` | Monte Olimpo inteiro, 21 km de altura | não |
| `gale` | cratera Gale, a do Curiosity | não |
| `tycho`, `copernico`, `hadley` | crateras da Lua e o monte Hadley (Apollo 15) | não |
| `phoenix` | **Terra:** vale de Phoenix e Sierra Estrella, 140 x 130 km | não |
| `arizona` | **Terra:** estado do Arizona inteiro, 560 x 600 km; para mapa, com altura 6 vezes maior | não |

- `rl_abre("coprates","dunas",1,1)` → `rl_origem(RL_F.dx,RL_F.dz)` (ou `rl_lugar(lon,lat)`) → `rl_prepara(0)` (1 = Lua) → `rl_dia(sol, ar, lua)` → `rl_cena(...)` por pixel. Mapa da Lua não tem cor: terceiro número 0.
- **Terra de verdade:** o relevo de qualquer lugar sai de `s3.amazonaws.com/elevation-tiles-prod/skadi/N33/N33W113.hgt.gz` (quadros de 1 grau) e vira mapa com `grava` do `relevo.py`. Crédito: "Relevo: USGS". Exemplo: `videos/luzes-de-phoenix/cena.c` (`terreno`, `tapete` de luzes de cidade, `crista`, `mapa_cena`, `ceu_da_hora` com o céu do dia e da hora). Lente fechada (`fov` menor que 20) rasante ao relevo custa 25 a 40 s por quadro: no máximo 10 s de vídeo.
- Unidade é o metro: x leste, z norte, altura sempre acima do chão com `rl_alt`. Os pontos de vista testados estão em `videos/modelo-relevo/planos.txt`; comece por eles.
- Sol de 14 a 35 graus mostra o relevo; de 3 a 6 graus, com a câmera virada para ele, dá o pôr do sol azul. `ar`: .3 limpo, .5 comum, 1.5 tempestade.
- Exagero fica em 1. Se passar disso, o texto na tela avisa. Velocidade real: 100 a 500 m por segundo perto do chão, até 2 km/s bem alto. Mais que isso o borrão come a imagem.
- Sonda ou pedra em cima do relevo: `ml_pos` na altura `rl_alt`. Chão a menos de 5 m da câmera: use `modelo-texturas`, que tem pedras.
- Peso: 15 a 20 s por quadro.

**Céu real (`ceu.h`, exemplo `videos/modelo-ceu`): em todo plano com estrelas.** Nada de estrela sorteada: são 66 mil do catálogo Hipparcos, com posição, brilho e cor reais, e a Via Láctea da NASA.
- `ce_abre` → `ce_vira(ra,dec,direção,giro)` aponta o céu para onde a fala manda (Órion 83.8,-1; centro da galáxia 266.4,-29; Cruzeiro do Sul 187,-60) → `ce_via` no fundo → `ce_estrelas` antes de `nt_movimento`. `ce_dir(ra,dec)` dá a direção de uma estrela (Betelgeuse 88.79,7.41).
- Ao lado de planeta iluminado: `ce_via` em .2 e estrelas em .1, porque a câmera real quase não as vê. Céu profundo: 1. Visto de outra galáxia ou de muito longe do Sol, este céu não vale.
- **Nebulosas (`ce_nebulosa`, `ce_neb`):** fotos do Hubble e do Webb com profundidade: `cabeca-de-cavalo`, `montanha-mistica`, `caranguejo`, `carina`, `lagoa`, `orion`. Profundidade de .04 a .08 da largura e câmera andando devagar de lado. `carina` e `lagoa` são deitadas: chegue perto. `orion` é pequena: só ao fundo.

**Planetas (`planeta.h`, mesmo exemplo):** `pl_abre(PL_TERRA | PL_LUA | PL_MARTE | PL_JUPITER | PL_EUROPA)`, `pl_poe`, `pl_cena`. Terra com nuvens e sombra delas, reflexo no mar, cidades à noite e atmosfera calculada; Lua e Marte com relevo medido. Lua ou Marte enchendo a tela de muito perto: passe para `relevo.h`. Peso: quase nada.

**Plantas, pedras e rochas escaneadas (`malha.h`, exemplo `videos/modelo-natureza`):** `samambaia`, `samambaia-2`, `trevo`, `urtiga`, `grama`, `grama-2`, `dente-de-leao`, `calateia`, `arbusto`, `arvore` (do deserto africano), `toco`, `pedra-musgo`, `rochedo`, `rochedo-2`, `pedra`, `rocha-lunar-1` a `-3`.
- `ml_campo` espalha milhares, cada uma com giro e tamanho próprios. Em folha, some `ml_passa` (o sol atravessa). Planta só na Terra.
- Rochas servem em Marte e na Lua: ponha `poeira` de .4 a .7 na cor do lugar em `ml_material`.
- Mata inteira: use `vg_mata` (seção "Seres de verdade e mata cheia"), que é mais cheia e mais leve. `ml_campo` ficou para canteiro pequeno: a mata com ele leva perto de 40 s por quadro, no máximo 4 s de vídeo.

**Texturas novas (`tx_abre`; entre parênteses, metros e relevo):** `neve` (2, .05), `neve_longe` (80, 1.5), `metal` (.5, .002), `ferrugem` (1, .004), `ferrugem_grossa` (2.2, .01), `floresta` (3.15, .06), `folhas` (3, .05), `casca` (1, .04), `musgo` (3, .05), `lama_seca` (1.5, .04), `grama` (2, .05), `areia` (1.5, .02), `areia_molhada` (2, .02), `seixos` (2.15, .05), `serra` (50, 3), `planalto` (90, 3.2), `penhasco` (1.83, .15).
**Céus da Terra em 360 graus (`tx_volta`):** `mata_volta`, `ceu_nuvens_volta`, `ceu_tarde_volta`, `ceu_tempestade_volta`; servem de fundo, de reflexo e de luz do ambiente.

**Crédito obrigatório** no selo do plano ou na descrição: relevo de Marte "NASA/USGS/ESA/DLR/FU Berlin" (recorte de 3 m: "NASA/JPL/Univ. do Arizona"); Lua "NASA/LRO"; Via Láctea "NASA/GSFC, ESA/Gaia"; estrelas "ESA/Hipparcos"; `cabeca-de-cavalo`, `montanha-mistica`, `lagoa` e `orion` "NASA/ESA/Hubble"; `caranguejo` "NASA/ESA/ASU"; `carina` "NASA/ESA/CSA/STScI". Poly Haven é CC0 e não precisa. O aviso "Simulação 3D" continua o vídeo inteiro.

## Seres de verdade e mata cheia (`ferramentas/vivo.h`): obrigatório desde 01/01/2027
Pedido do Augusto: astronauta, gente e dinossauro com anatomia polida, no mesmo nível do cenário, e natureza repleta de plantas. **Não desenhe mais pessoa, astronauta ou bicho com formas matemáticas** (`fm_`, `as_`, barra, bola): use os modelos abaixo. Exemplos completos: `videos/modelo-vida/cena.c` (lago com dinossauros, tiranossauro andando na mata, pessoas na beira do lago, Lua e órbita) e `videos/modelo-mundo/cena.c` (recife, campo, lobo à noite, mamutes na neve, Estação Espacial por fora e por dentro, cúpula e asteroide). Copie dele `ser`, `monta`, `sombra`, `cena` e o trecho do `vg_planta`.

| Modelo | O que é | Mexe com | Crédito |
|---|---|---|---|
| `astronauta-andando`, `astronauta-flutuando` | traje de caminhada espacial, visor dourado que reflete | `vv_anda`; `vv_pose` a cada 6 s | NASA |
| `astronauta-jato` | o mesmo traje com a mochila a jato de 1984; só em órbita | nada | NASA |
| `traje-z2` | traje de teste da NASA, sujo de uso, parado; bom para Marte | nada | NASA |
| `homem-andando`, `mulher-andando` | passo completo | `vv_anda` | não precisa |
| `homem-olhando`, `mulher-apontando`, `homem-sentado` | olhando ou apontando para o céu | nada | não precisa |
| `tiranossauro` (12 m), `sauropode` (18 m) | andam | `vv_anda` | `creditos.py` |
| `quetzalcoatlus` (10,5 m de asa) | réptil voador do fim do Cretáceo, com crista colorida | `vv_pose`, 1 ciclo a cada 2,5 s | `creditos.py` |
| `triceratope` (8,5 m), `estegossauro` (7 m), `alossauro` (9 m), `carcarodontossauro` (12,5 m), `espinossauro` (14 m) | respiram no lugar | `vv_respira` | `creditos.py` |
| `lobo`, `cavalo`, `cervo`, `mamute` (3,3 m) | andam | `vv_anda` | `creditos.py` |
| `aguia` (2,1 m de asa), `coruja` (parada, em cima de um toco) | voa; olha | `vv_nada` com `VV_ASA`; nada | `creditos.py` |
| `baleia-jubarte` (14 m), `golfinho` (2,6 m), `sardinha`, `atum` (2 m) | nadam | `vv_pose` | `creditos.py` |
| `baleia-azul` (25 m), `tubarao` (4,5 m), `tartaruga` (1,15 m), `agua-viva` (1,2 m) | nadam | `vv_nada` com `VV_BALEIA`, `VV_PEIXE`, `VV_ASA`, `VV_SINO` | `creditos.py` |

- Uso: `vv_abre` uma vez · `vv_pose(&A, fase)` ou `vv_respira(&A, t, 1)` **uma vez por quadro, fora do laço paralelo** · `ml_pos` no chão · depois use `A.m` como qualquer `Malha` (`ml_raio`, `ml_sombra`, `ml_oclusao`, `ml_ilumina`). Outro igual em cena: `vv_copia`.
- **Para não destoar do lugar:** mesma luz e mesma névoa do cenário, `vv_couro` no dinossauro (escama e barro nas patas), `vv_pele` em gente e bicho, oclusão no corpo e no chão em volta, pés afundados de 1 a 10 cm, planta na frente das patas, sombra das árvores caindo em cima dele. Poeira `.5` no traje na Lua e em Marte, 0 em órbita.
- **Quem anda usa `vv_anda(&A, metros)`**, com os metros já percorridos no plano: o pé fica firme no chão sozinho. Velocidade por segundo: gente 1,35 m, astronauta na Lua .4, tiranossauro .9 a 1,8, mamute .9, cavalo e cervo 1,2, lobo .7 a 1,1.
- Bicho parado de outro acervo pode andar: `python3 ferramentas/anda.py modelo receita` (receitas `rex`, `lobo`, `cavalo`, `cervo`, `mamute`, `traje`). Medidas das juntas erradas entortam a perna: veja 6 fases antes de usar.
- Traje de perto: `vv_traje` dá dobra, trama e poeira. Água-viva: `vv_gelatina`.
- Dinossauro certo na época certa: estegossauro e alossauro são do Jurássico (uns 150 milhões de anos); tiranossauro, triceratope e quetzalcoatlus, do fim do Cretáceo (68 a 66). Mamute é da Era do Gelo, muito depois dos dinossauros. Nunca juntos como se fosse o mesmo dia. O `modelo-vida` mistura só para mostrar. Quetzalcoatlus não é dinossauro: é réptil voador.
- Gente: rosto inventado (MakeHuman), serve de costas, de lado e de longe. De frente, no máximo 1/3 da altura do quadro. Outra pessoa: `ferramentas/gente.py`.
- **Crédito obrigatório:** rode `python3 ferramentas/creditos.py videos/<slug>` e cole a linha que ele escrever no fim da `descricao`, na `agenda.json`. Se aparecer AVISO, não publique antes de resolver.
- Precisa de um bicho ou pessoa que não está aqui? Siga "Elemento novo", na próxima seção.

**Mata cheia.** Toda cena de natureza na Terra usa `vg_mata`, que soma quatro camadas: forração, planta baixa, arbusto e árvore. Cena de natureza com chão pelado ou meia dúzia de plantas está reprovada.
- `vg_mata(tipo, alt, arv, 1, semente)`: `VG_MATA` (hoje), `VG_ANTIGA` (tempo dos dinossauros: sem capim nem flor), `VG_BEIRA` (lago, rio). `alt` devolve -99 onde nada nasce: água, caminho da câmera e embaixo do bicho.
- `vg_planta(&F, x, z)` **uma vez por plano**, com os seres já no lugar; `vg_raio` acha a planta; `vg_sol` faz a sombra.
- Ao longe: `vg_longe` no chão, árvores até 170 m e foto de céu em 360 graus atrás. Primeiro plano: uma folha desfocada na beira do quadro dá profundidade.
- Enfeites para quebrar a repetição: `tronco-caido`, `galhos`, `raizes`, `toco`, `pedra-musgo`, `arvore-baixa`.
- Peso medido aqui em 1080x1920: mata com dinossauro 20 a 27 s por quadro, astronauta 2 a 8 s. A mata conta como plano pesado e já cabe no limite normal (some até 25 s de vídeo). O antigo limite de 4 s vale só para `ml_campo`. Recife 12 s, campo com árvores ao fundo e noite na mata 20 a 30 s com `BORDA` 3 (com 7 passa do limite), neve 12 s, estação por dentro ou por fora 3 a 6 s, asteroide 4 s.
- No vácuo, em outro planeta e em lua não há planta.

**Fundo do mar cheio.** Use `vg_recife(alt, 1, semente)` no lugar de `vg_mata`, e `vg_coral` para dar cor viva (último número 0 = coral branqueado). Copie do `modelo-mundo` (modo RECIFE) a cor que some com a distância, os raios de luz, a superfície vista de baixo e o cardume de 210 peixes. Oceano de Europa e Encélado: **sem** bicho nem coral, ninguém achou vida lá.

## Cidade, veículos, barcos e naves (`ferramentas/cidade.h`): obrigatório desde 01/01/2027
**Regra geral, pedida pelo Augusto: nenhum elemento pode destoar do cenário.** Tudo o que a pessoa reconhece na hora (gente, bicho, planta, carro, avião, prédio, barco, ponte, nave, móvel) entra como modelo pronto. Forma matemática só para o que não tem forma conhecida: rocha, nuvem, gás, luz, água, terreno, planeta, esquema e gráfico. Exemplo completo: `videos/modelo-cidade/cena.c` (rua de dia, rua molhada à noite, avião sobre a cidade, porto com navio e ponte, naves em órbita).

| Grupo | Modelos | Medida real |
|---|---|---|
| Aéreos | `aviao` (passageiros, sem companhia), `jato` (caça sem insígnia), `helicoptero` | 62, 19 e 17 m |
| Carros | `carro-hatch`, `-sedan`, `-suv`, `-picape`, `-van`, `-perua`, `-compacto` | 3,7 a 5,2 m |
| Serviço | `onibus`, `caminhao`, `ambulancia` | 11,5, 8,8 e 6,2 m |
| Prédios | `predio-alto`, `predio-alto-2`, `predio-vidro`, `predio-torre`, `predio-condominio`, `predio-moradia`, `predio-velho`, `predio-conjunto`, `casa-madeira` | 4,6 a 161 m de altura |
| Rua | `poste`, `poste-energia`, `ponte` (400 m); texturas `asfalto` (3, .02), `calcada` (1.92, .012), `concreto` (3, .02) | |
| Mar | `navio` (128 m), `barco-pesca` (13 m), `caravela` (24 m, só século 15 e 16) | |
| Estação Espacial (NASA) | `estacao` (109 m, por fora), `estacao-dentro` (20 m de corredor e laboratório), `estacao-cupula` (janelas viradas para a Terra) | exemplo em `modelo-mundo` |
| Asteroides (NASA) | `asteroide-bennu` (510 m), `asteroide-toutatis` (4,6 km), formato medido; superfície com `asteroide.h` (`ad_rocha`) | núcleo de cometa genérico: o mesmo, com cor .03 e jatos de `mt_vapor` |
| Pedra do espaço | `meteorito`, `meteorito-2` | 1 m; mude a escala |
| Espaço (NASA) | `hubble`, `onibus-espacial`, `saturno-v` (110 m), `juno`, `satelite` (Landsat 8), `osiris-rex`, `antena-70m` | |

- **Cidade inteira:** `cd_abre` uma vez · `cd_constroi(&C, CD_CENTRO ou CD_BAIRRO, x, z, raio, semente, tem)` uma vez por plano (`tem` devolve 0 onde não há cidade: mar, campo) · `cd_transito(&C, tempo, cheio, raio)` uma vez por quadro · `cd_raio` e `cd_piso` acham o que o raio bate · `cd_sol` faz a sombra. Copie `cena` do exemplo: pintura do asfalto, reflexo do vidro e da lataria já estão resolvidos.
- **Noite:** `cd_janela` (último número = quantas janelas acesas: .42 comum, **0 = apagão**, ideal para tempestade solar), `cd_postes`, `cd_farol` e `cd_fachos`; asfalto molhado com `lz_molha` dá os reflexos.
- **Peso em 1080x1920:** rua 6 a 7 s por quadro, avião sobre 2 mil prédios 8 s, porto 3 s, órbita 2 s. Cabe folgado: não corte detalhe.
- Os prédios são genéricos: não diga que é uma cidade real. Cidade de verdade (São Paulo, Phoenix) leva o nome só na fala, com o selo de simulação.
- Frente do modelo em +z; `ml_pos(lugar, giro, ...)` com giro 0 olha para +z e 90 para +x. Confira em 2 quadros que ele anda **para a frente**.
- Peça de lataria, avião e vidro: reflexo da cena (`refl` no exemplo). Sem reflexo, carro parece de brinquedo.
- Catástrofe (explosão, queda, afogamento): sem vítima em cena.

- Novos em 02/01/2027: `cacto-saguaro` (9 m, só no deserto de Sonora), `telescopio` (refletor de quintal, 1,7 m) e `paraquedas` (redondo, 9 m com as cordas).

**Elemento novo (o que não está em nenhuma tabela):**
1. Veja a NASA (`github.com/nasa/NASA-3D-Resources`) e o Poly Haven; senão `python3 ferramentas/busca_modelo.py "nome em inglês"` e olhe `/tmp/busca.jpg`. Escolha o mais real, não o mais curtido.
2. `--baixa` confere a licença e recusa cópia suspeita. Só CC BY ou CC0. Recuse jogo, filme, personagem e autor que escreve NoAI. **Se o mesmo modelo aparece com dois autores, ou o nome do arquivo cita outro artista, não use**: em 01/01/2027 quatro modelos saíram do acervo por isso.
3. Converta com `malha.py` (metros reais, `--vidro` para janela, `--reduz` acima de 200 mil triângulos). Textura com marca, bandeira, placa ou letreiro: apague com `--limpa`.
4. Frente errada: `vira.py`. Ponha autor e endereço em `modelos/creditos.json`. Até 4 MB por modelo.
5. Veja 1 quadro ao lado do cenário antes de usar. Se destoar, troque de modelo; não publique "quase".

## Acabamento de cinema (`ferramentas/materiais.h`)
Inclua na `cena.c` depois de `fbm`: `#include "../../ferramentas/materiais.h"`. Exemplo completo e aprovado em quadro: `videos/modelo-materiais/cena.c` (sonda à beira de um lago; modo 10 mostra a luz antiga, para comparar). Copie de lá o que servir.

| Técnica | Função | Quando usar |
|---|---|---|
| Ruído procedural | `noise`, `fbm`, `mt_celula`, `mt_crista` | toda superfície; nada de cor lisa |
| Luz de estúdio (softbox) | `mt_painel` + `mt_ilumina` | todo objeto sólido: 1 painel grande de lado e 1 menor atrás, de outra cor |
| Relevo fino (bump) | `mt_relevo` | rocha, metal, gelo, folha de ouro, lava |
| Brilho que varia (roughness) | `mt_material` | sempre; brilho igual por todo lado parece plástico |
| Objetos espalhados | `mt_pedras` | chão, gelo, destroços, anéis: cada um com tamanho, giro e cor próprios |
| Água, vidro, gelo | `mt_refrata`, `mt_fresnel_agua`, `mt_ondas`, `mt_causticas`, `mt_absorve` | lago, oceano, janela, capacete |
| Lâmpadas de cena | `Lamp` + lente acesa | farol, painel, janela, lava: a luz aparece e ilumina em volta |
| Vapor com volume | `mt_vapor` | poeira, névoa, gêiser, fumaça; em meia resolução |
| Foco de cinema | `mt_foco` | planos com objeto ou chão; o foco pode andar da frente para o assunto |
| Brilho + cor | `mt_final` com `MT_COR_QUENTE`, `_FRIA` ou `_NEUTRA` | última etapa, no lugar do brilho e do ACES antigos (já tira número inválido) |

- Use 4 ou mais técnicas em cada plano com objeto ou chão. Planeta visto de longe, galáxia e espaço aberto não pedem foco nem painel: ali valem relevo, nuvem, sombra e cor. Não ponha água ou vapor onde não existe.
- O tema manda no visual: a ciência não muda para ficar bonito, e cada vídeo precisa de paleta própria. Não repita a cena do modelo inteira.
- Fundo mais escuro que o assunto: é o que faz o brilho aparecer. Luz quente de um lado e fria do outro separa o objeto do fundo.
- Relevo: `e` perto de metade do pixel na distância do ponto (`max(.001, dist*.0007)`) e força menor ao longe, senão a imagem chuvisca quando a câmera anda. Confira 3 quadros seguidos em 100%.
- Peso (desde 30/12): média de até 16 s por quadro em 1080x1920 na máquina onde você trabalha; plano pesado, acima disso, até 30 s por quadro, somando no máximo 25 s de vídeo. É teto, não meta, mas cena muito abaixo dele tem folga para mais detalhe: use. As máquinas do render são mais rápidas (30/12: Vênus dava uns 6 s aqui e uns 2 s lá). **Realismo nunca custa o horário:** se faltar tempo para render de novo dentro das 2 h, alivie o vapor e as luzes e volte para perto de 8 s. Para aliviar: caixa de proteção em volta do objeto, 2ª amostra só nas bordas, vapor em meia resolução, menos passos na sombra e no reflexo.
- Passou de 2 h ou travou? Tire primeiro a refração e o vapor; mantenha material, textura, desgaste, sombra de contato, painel e cor.

## Direção de câmera e de lente (`ferramentas/lente.h` + `camera.h` + `ritmo.h`): obrigatório desde 02/01/2027
Pedido do Augusto em 01/01/2027: jogo de câmera profissional, filtros, câmera lenta e efeitos de lente. Os seis vídeos de 01 e 02/01 não tiveram troca de foco, vertigem, chicote nem câmera lenta. Exemplo de tudo: `videos/modelo-lente/cena.c`.

**1. Plano de câmera, antes de escrever as cenas.** Para cada plano decida: o que a fala quer que a pessoa sinta, o movimento, a lente e o filtro. Escreva no próprio plano, em uma linha: `/* CAMERA: troca de foco, do rosto dele para a casa que ficou longe */`.

| A fala | Movimento | Lente (`fov`) |
|---|---|---|
| abre, chama para dentro | voo ou aproxima rápido | 55 a 70 |
| dá um número, mostra tamanho | revela, grua, inclina | 50 a 65 |
| pergunta, tensão | aproxima bem lento | 30 a 40 |
| muda de assunto | chicote ou corte por forma | 45 |
| "e aí tudo muda", medo | vertigem | 35 a 50 |
| liga duas coisas | troca de foco | 30 a 44 |
| explica, apresenta objeto | órbita curta, lateral | 40 a 50 |
| solidão, fim | revela muito lento, assunto pequeno | 50 a 60 |

**2. Um momento marcante por vídeo:** troca de foco, vertigem ou chicote, na hora mais forte. E câmera lenta (`rt_tempo`) quando algo se move de verdade: queda, impacto, respingo, objeto girando. Não use em planeta ou galáxia parada.
**3. Câmera com peso:** `le_peso(e, .25, .40)` no lugar do `e`. Impacto: `le_treme` no instante exato da pancada.
**4. Algo na frente da lente** em pelo menos 3 planos que tenham lugar para isso: pedra, folha, peça, ou `le_poeira` (poeira de Marte, neve, mata, fundo do mar). No vácuo limpo não há poeira: use um objeto.
**5. Cortes que combinam:** se a câmera terminou indo para a direita, o plano seguinte começa indo para a direita ou para dentro; inverta só para dar susto. Alterne plano aberto e fechado. O assunto fica perto do mesmo ponto da tela dos dois lados do corte.

**Filtros de cor** (último número do `mt_final`). Escolha 1 dominante e até 2 de apoio:

| Filtro | Serve para |
|---|---|
| `LE_EPICO` | aventura, descoberta: sombra azulada, luz laranja |
| `LE_DOURADO` | origem, esperança, fim de tarde |
| `LE_NOITE` | luar, silêncio, solidão |
| `LE_TENSAO` | perigo, catástrofe: cor lavada, contraste duro |
| `LE_GELO` · `LE_CALOR` | mundos gelados · Vênus, lava, perto do Sol |
| `LE_ARQUIVO` | recriação de caso ou missão antiga; **mantenha o selo de simulação**, para não parecer filme de época |
| `LE_SONHO` | "e se", imaginação |

`le_entre(a, b, k)` passa de um para outro sem corte. O filtro não pode mentir sobre a cor do lugar: Marte continua ferrugem, o pôr do sol de Marte continua azul, a Terra continua azul.

**Efeitos de lente** (ordem: `nt_movimento` -> `le_poeira` -> `le_maquete` -> `le_clarao` -> `le_halo` -> `le_prisma` -> `mt_final`):
- `le_clarao`: só com sol, estrela ou farol no quadro. Calcule `le_visivel` **antes** do foco e de limitar o `z`. 1 a 3 planos por vídeo.
- `le_halo` .15 a .30 e `le_prisma` .0012: podem ficar em todos os planos, quase não se notam. Prisma forte (.004), só em impacto.
- `le_maquete`: faz cidade ou cratera parecer miniatura. No máximo 1 plano.
- `le_adapta`: o olho se acostuma ao sair do claro para o escuro, em 1 a 2 s. Nunca pisque: a conferência barra clarão.
- Peso: tudo junto soma menos de 1 s por quadro.

**6. Confira antes do render:** `python3 ferramentas/plano_camera.py videos/<slug>`. Corrija tudo o que sair como FALTA; DICA é decisão sua. Se o tema não aceitar mesmo um item, siga e diga o motivo na mensagem final. **Não passe do horário por causa disso:** falta de tempo vale mais que FALTA.
**7. Legenda:** nada de chicote, vertigem, maquete ou tremor em cima de palavra-chave ou número importante.

## Mais recursos de cinema (29/12, somam ao acabamento acima)
Quatro peças novas, ao lado de `materiais.h` (que não mudou). Inclua depois dela, só o que for usar:
`#include "../../ferramentas/formas.h"` · `luz.h` · `camera.h` · `fogo.h`. Exemplo com tudo junto: `videos/modelo-fogo/cena.c` (lava à noite, folhagem, faíscas e cinco movimentos de câmera).

**Câmera (`camera.h`)**: escolha pelo que a fala pede, e varie. Cada função devolve posição, alvo, lente, foco e inclinação.

| Movimento | Função | Serve para |
|---|---|---|
| 01 Aproxima (push-in) | `cm_aproxima` | tensão, pergunta, detalhe |
| 02 Revela (pull-out) | `cm_revela` | mostrar o tamanho do lugar no fim |
| 03 Lateral (truck) | `cm_lateral` | profundidade, com algo na frente |
| 04 Grua (crane up) | `cm_grua` | escala |
| 05 Órbita (orbit) | `cm_orbita` | apresentar um objeto; 25 a 60 graus |
| 06 Vertigem (dolly zoom) | `cm_vertigem` | medo, abismo; 1 por vídeo |
| 07 Troca de foco (rack focus) | `cm_troca_foco` + `mt_foco` | passar a atenção da frente para o fundo |
| 08 Chicote (whip pan) | `cm_chicote` + `cm_borrao` | virada de assunto; 1 por vídeo |
| 09 Inclina (tilt up) | `cm_inclina` | grandeza, do chão ao céu |
| 10 Voo (FPV) | `cm_voo` + `cm_borrao` | entrar no lugar; ótimo nos 2 primeiros segundos |

`cm_mao` dá um respiro leve de câmera na mão (.003 a .006). Use pelo menos 5 movimentos diferentes por vídeo e não repita o mesmo em planos seguidos. A legenda precisa continuar legível: nada de chicote ou vertigem em fala longa.

**Forma e superfície (`formas.h`)**

| Recurso | Função |
|---|---|
| Formas reais, com quina arredondada | `fm_caixa`, `fm_cilindro`, `fm_barra`, `fm_anel`, `fm_une`, `fm_corta`, `fm_roda` |
| Deslocamento (muda a silhueta e a sombra) | `fm_rocha`, `fm_cordas`; some com `mt_relevo` para o detalhe fino |
| Texturas procedurais | `fm_camadas`, `fm_ferrugem`, `fm_risco` |
| Folhagem recortada (alpha-cut) | `fm_folhas` com `Folha`; só na Terra |
| Superfície que se mexe (animated normals) | `mt_ondas` com o tempo |

**Luz e clima (`luz.h`)**

| Recurso | Função |
|---|---|
| Luz do céu (sky light) | `lz_ceu` como fundo e ambiente |
| Temperatura de cor | `lz_kelvin` (2700 lâmpada, 5600 sol, 9500 luar) |
| Queda com a distância (falloff) | `lz_queda` |
| Sombra macia e de contato | `lz_sombra`, `lz_contato`, `lz_oclusao` |
| Rebote de cor (bounce) | `lz_rebote` |
| Luz de contorno (rim) | `lz_contorno` |
| Luz que atravessa (translucency) | `lz_translucida`: folha, tecido, plástico |
| Luz por dentro (subsurface) | `lz_por_dentro`: gelo, cera, cristal leitoso |
| Chão molhado e espelho plano | `lz_poca`, `lz_molha`, `lz_espelho` + `mt_fresnel_agua` |
| Névoa baixa e névoa com volume | `lz_nevoa` (rápida, todo pixel) e `mt_vapor` (com fachos de luz) |

**Fogo e calor (`fogo.h`)**

| Recurso | Função |
|---|---|
| Cor do calor (corpo negro) e metal aceso | `fg_corpo_negro`, `fg_luz` (o objeto quente ilumina em volta) |
| Turbulência e fumaça | `fg_giro`, `fg_fumaca` + `mt_vapor` |
| Tremular (perto de 8 Hz) | `fg_tremula`; nunca varie mais de 15%, senão a conferência barra como clarão e cansa a vista |
| Ar tremendo | `fg_ar_quente` |
| Brasa que respira | `fg_brasa` |
| Faísca com rastro, que quica | `Jato` + `fg_faiscas` |
| Borda fina esfria antes | `fg_esfria` |
| Vapor de têmpera (800 a 40 graus C) | `fg_tempera` |
| Pouca luz | `FG_COR_NOITE` no `mt_final` |

- **A ciência continua mandando.** No vácuo não há fogo, fumaça, som, vento, ar tremendo nem facho de luz visível; faísca não quica sem chão. Fogo e brasa servem para lava, reentrada na atmosfera, impacto, motor e estrela de perto. Folhagem e água líquida, só onde existem. Meteorito pequeno chega frio ao chão.
- Escolha 2 ou 3 recursos novos que ajudem a história em cada plano; não é para usar todos de uma vez.
- Lava e textura que corre: mesma velocidade em toda a largura. Se o meio correr mais que a borda, o desenho vira listra depois de alguns segundos.
- Peso: a cena de lava leva uns 30 s por quadro em 1080x1920 nesta máquina, por causa de 5 luzes com sombra, folhas, reflexo e vapor juntos. Vale o limite de peso da seção anterior: no vídeo do canal, corte luzes com sombra (2 bastam) e reflexos.

## Som, ritmo, escala e tecido (29/12, pedido do Augusto; somam às seções acima)
Exemplo completo: `videos/modelo-cinema` (gota vira Terra, astronauta na Lua, impacto lento, tecido, visor vira a gota do começo). Copie de lá o que servir.

**Som da cena (use em todo vídeo novo).** `ferramentas/som_cena.py` cria os barulhos por código e soma à trilha. Em `video.json`, dentro de `som`: `"cena": [{"som":"lava","plano":3,"desloc":0.5,"dur":4,"g":0.5}, ...]`. Sem essa lista, a trilha sai igual a antes.
- Sons: `vento folhas insetos gota agua lava fogo gelo pedras` · `impacto tremor sopro cresce freio solta` · `respiro respiro_rapido coracao radio pedrinhas tecido motor`. O arquivo explica as opções (`pan`, `capacete`, `sala`, `some`).
- 5 a 10 sons por vídeo, cada um colado no que a imagem mostra naquele instante. Volume `g`: fundo .2 a .4, presente .6, destaque 1. A voz continua na frente: conferir a transcrição do áudio final.
- **No vácuo não há som no ar.** Só o que chega pelo traje ou pelo chão: `respiro`, `radio`, `coracao`, `tremor`, `pedrinhas`, ou outro som com `"capacete": true`.

**Pessoa para dar escala:** use `astronauta-andando`, `astronauta-flutuando` ou as pessoas de `vivo.h` (seção "Seres de verdade"). O `astronauta.h` antigo só serve para figura minúscula, com menos de 5% da altura. Pequeno no quadro (7% a 25% da altura) ao lado de algo enorme. 1 ou 2 planos por vídeo. Não ponha pessoa onde ninguém sobreviveria nem de traje (dentro do Sol, em Júpiter fundo).

**Ritmo** (`ritmo.h`, depois de `camera.h`)
- Câmera lenta: `rt_tempo(t, começo, duração, lentidão, rampa, &vel)` devolve o tempo da cena. Uma vez por vídeo, no momento mais forte, 2 a 4 s, lentidão .05 a .20. Use `vel` no rastro das faíscas e os sons `freio` e `solta` nas pontas.
- Corte por forma: `rt_encaixa` põe a bola das duas cenas (planeta, gota, olho, visor, lua, lente) no mesmo lugar e tamanho; `rt_passa` troca primeiro dentro dela, em 8 a 12 quadros. 1 ou 2 por vídeo.
- Final que emenda: a última passagem volta para a cena do começo, no tempo `t - duração` (negativo). Vale quando a frase final deixar; a legenda e o convite terminam antes da passagem.

**Tecido** (`tecido.h`): `tc_veste` com `TC_LONA` (traje), `TC_JEANS`, `TC_MALHA`, `TC_SEDA`, `TC_LA`; `tc_dobras` na forma, `tc_costura` nas emendas, `tc_penugem` na borda. A trama some sozinha ao longe, sem chuvisco. **Folhagem:** `fm_folhas` para o conjunto; folha de perto, com nervura e gotas, em `videos/modelo-cinema/cena.c` (`cor_folha`, `d_contas`).

- Peso: Lua com astronauta leva 45 a 60 s por quadro em 1080x1920 nesta máquina; é exemplo. No vídeo do canal vale o limite de peso de sempre: astronauta de perto por no máximo 3 s, e longe dele chame `as_mapa` só perto do corpo.
- Terra com mapa: conferir se não saiu espelhada (o Brasil fica à direita dos Andes).

## Se o Augusto disser "não"
Antes das 18h da véspera: apagar a linha da `agenda.json` e dar push. Pronto: o robô faz um normal. Depois disso o post já está agendado: avisar e tratar na conversa.
