# Pautas do Codex para o Cenaria

Você escreve **3 roteiros prontos por dia**, um para cada horário de postagem (10h, 14h e 18h), para o canal **Cenaria vídeos** (TikTok, YouTube Shorts, Reels, Kwai e Facebook).
O robô do Cenaria pega o seu arquivo de madrugada e monta o vídeo: voz, imagens (a partir do seu `visual`), animação e legendas.
**Ele não reescreve o seu texto.** O que você escrever é o que vai ao ar, e cada `visual` vira a imagem daquela cena.
Por isso o roteiro e as imagens precisam ser pensados juntos.

## O que mudou em 21/12/2026 (vale para vídeos de 23/12 em diante)

O público estava se perdendo: vídeos com 36 fatos soltos, que nunca diziam o nome do planeta e terminavam no meio da frase. Agora:

1. **Uma pergunta por vídeo.** Preencha `roteiro.fio` antes de escrever: `{"assunto": "Beta Pictoris b", "pergunta": "Como um planeta consegue ter um dia de só oito horas?", "resposta": "Ele gira mais rápido que Júpiter, e por que é tão veloz ainda ninguém sabe."}`. Fato que não ajuda a responder essa pergunta **fica de fora**, por mais impressionante que seja.
2. **Diga o nome.** O `assunto` é falado na 1ª ou na 2ª cena e volta no meio e no fim. "Ali", "ele" e "esse mundo" só depois do nome.
3. **260 a 310 palavras, 26 a 34 cenas** (antes 330 a 380).
4. **Uma frase puxa a outra** (por isso, só que, então). Se a frase puder trocar de lugar sem ninguém notar, está solta: corte ou ligue. Uma ideia importante pode ocupar 2 ou 3 cenas.
5. **Final completo.** Acabou o final em loop: a última cena é uma frase inteira, com ponto, que fecha a ideia do começo.
6. **Dois críticos leem o texto como o público** (ver "Crítico automático"), e o **radar de hits** pode reservar um horário (ver "Radar de hits").

Exemplo de abertura boa: "Beta Pictoris b gira tão rápido que o dia dura oito horas." → "Júpiter, o mais veloz daqui, leva dez." → "E esse planeta ainda vai acelerar."
Exemplo recusado: "Oito horas: é quanto dura um dia ali." → "Ali é um gigante de gás." (ninguém sabe onde é "ali").

## Onde e quando entregar

- Arquivos: `pautas/AAAA-MM-DD/<HHMM>-<tema-curto>.json`, onde a data é **o dia em que o vídeo vai ao ar** (horário de Brasília)
  e `HHMM` é o horário: **`1000`, `1400` e `1800`**. A ordem dos nomes é a ordem dos vídeos.
  Exemplo: `pautas/2026-12-05/1000-sinal-da-borda-do-sistema-solar.json`, `1400-...json`, `1800-...json`.
- Entregue **até as 20h do dia anterior**: às 21h o Muse lê os roteiros para gerar o clipe da 1ª cena, e às 2h15 o Cenaria lê a pasta. O que chegar depois das 2h15 fica para o dia seguinte.
- Faça **commit direto no branch `main`** (sem pull request), mexendo **só** na pasta `pautas/`. Nunca altere `rodar.mjs`, `kaggle/` ou `.github/`.
- **3 arquivos por dia, com 3 temas diferentes** dentro do tema do dia (ângulos distintos: ex. uma notícia, uma curiosidade e um mistério). Não repita assunto entre eles nem com os temas recentes.
- **Estilo único nos 3 horários (desde 15/12/2026): natural**, foto real de documentário de astronomia, cores naturais e nítidas. **Saíram de vez** o dreamcore, o anos 70 pastel e a fantasia retrô: nada onírico, surreal, nebuloso, pastel, castelo ou objeto flutuando sem motivo. Escreva os `visual` sem estilo (o Cenaria aplica).
- Se um arquivo for recusado, o Cenaria usa a pauta normal naquele horário. Nada quebra.

## Antes de escrever

1. Abra `https://cenaria.cenaria-z2.workers.dev/robo/temas-recentes`. Lá estão o **tema do dia** (rodízio fixo do canal) e os temas já feitos.
   **Não repita tema.** A única exceção é a continuação de uma série (`serie.parte` = última parte + 1).
2. Rodízio de 4 dias: **PLANETAS** → **UNIVERSO** (buracos negros, galáxias, sinais) → **TEORIAS OBSCURAS** → **ALIENÍGENAS E CASOS REAIS** (pelo menos metade dos casos são brasileiros: Varginha, Operação Prato, Noite Oficial dos OVNIs, Trindade...).
3. Pesquise uma **notícia real e recente** do tema do dia (NASA, ESA, JPL, Space.com, G1 Ciência, Olhar Digital etc.) ou, nos dias de teoria/caso, uma fonte séria.
   Ponha em `fonte` o link **da notícia ou do comunicado exato** (não a página geral da missão). **Não invente números, nomes nem datas.** Hipótese é dita como hipótese, e relato como relato ("segundo as testemunhas").

## Radar de hits (o que está bombando)

Em `https://cenaria.cenaria-z2.workers.dev/robo/temas-recentes`, o campo `radar` diz se amanhã tem hit (filme, série, evento no céu) com ciência real por trás.
- `radar.usar: true` → no horário de cada item de `radar.hits`, escreva sobre aquele hit **no lugar** do tema do dia, respondendo a `pergunta`. Os outros horários seguem o rodízio.
- `radar.usar: false` → siga o tema do dia nos três horários.
- O hit entra em 1 ou 2 frases e no título; **o resto é espaço de verdade**. O canal não vira canal de cinema.
- Use `busca` para pesquisar e **confirme cada fato** numa fonte séria (`fonte` = o link científico, não o do filme).
- Nada de personagem, ator, logotipo, pôster ou cena do filme nos `visual`.

## Identidade do canal

- O canal brasileiro que conta os segredos mais inquietantes do espaço, sempre com fatos reais.
- Tom: misterioso, preciso e próximo, como um amigo que sabe demais e conta sem enrolar. Suspense investigativo com terror cósmico leve. Nada de tom de professor, sensacionalismo ou mentira.
- Público: brasileiro de 18 a 40 anos, no celular, que decide em 3 segundos se fica.
- O que mais prende: sons reais do espaço, sinais misteriosos, escala absurda, James Webb com descoberta concreta, o medo do vazio.

## Regras do texto (narração)

- **260 a 310 palavras no total**, o ideal é ~280 (perto de 1min50). A voz fala em velocidade normal, sem pausas. Abaixo de 91 s (~240 palavras) o vídeo fica segurado e não vai ao ar sozinho. Mais que 400 é recusado. Menos fatos, mais bem explicados.
- **26 a 34 cenas.** Cada `narracao` é **UMA frase curta de 5 a 14 palavras** (corte a cada ~3 s). Cenas seguidas continuam a mesma ideia; não troque de assunto a cada frase.
- **Gancho cronometrado:**
  - 0–3 s (1ª cena): o fato mais chocante, numa frase que funciona sozinha como capa, e **com pelo menos um elemento concreto: número, ano, lugar ou nome real** (ex.: "Treze bilhões de anos: o James Webb achou o pontinho vermelho mais distante já visto.");
  - **a 1ª cena tem no máximo 9 palavras (≈3 s falando)** e o elemento concreto aparece nas 4 primeiras palavras. Frase de 14 palavras leva ~5,6 s e a pessoa passa antes do fato;
  - 3–15 s: mais um número ou detalhe concreto que prova que é real;
  - até ~18 s (5ª cena): a pessoa já sabe o que vai descobrir. Mostre a pergunta em aberto; nada de "fique até o fim";
  - no meio (~45 s): uma virada (contradição ou pergunta nova);
  - no fim, a promessa é cumprida.
- **Proibido gancho abstrato:** "E se…" ou mistério vago sem número, ano, lugar ou nome (ex.: "E se o nosso mundo fosse só mais uma cópia?" é recusado). Os dados do canal mostram que fato extremo e específico prende e traz seguidores; mistério genérico não.
- **1 dos 3 roteiros do dia é em 2ª pessoa ("E se você…")**: coloca a pessoa dentro de uma cena física concreta e, logo na 2ª cena, dá o dado real (ex.: "E se você caísse em Júpiter?" → "São cento e quarenta mil quilômetros de gás, e nenhum chão.").
- **Casos brasileiros abrem com cidade e ano** (ex.: "Colares, Pará, mil novecentos e setenta e sete."). Caso genérico, sem lugar nem data, flopa.
- **Dias de PLANETAS e UNIVERSO:** prefira descobertas **recordes** com dado concreto (o mais distante, o mais antigo, o maior), de preferência do James Webb: é o formato que mais trouxe views, retenção e seguidores no canal.
- A 1ª cena sempre tem `acao` (movimento real): ela vira um clipe animado feito só para essa abertura.
- A cada 4 ou 5 cenas, uma **virada** (revelação, "mas tem um detalhe…", número surpreendente).
- O nome do assunto é dito **de 3 a 5 vezes**: no começo, no meio e no fim. Categoria não vale como nome: "esse mundo", "um planeta" ou "gigante de gás" reprovam; diga "Beta Pictoris b", "Titã", "Varginha". Entre uma e outra, use "ela", "esse sinal", "a estrela vizinha" etc.
- Nenhuma palavra de conteúdo se repete em cenas seguidas, nem aparece em mais de 3 cenas. **Vale para palavra curta também** ("dia", "luz", "gás"). Só o nome do assunto pode passar disso.
- A narração **não descreve o que a imagem já mostra**: conta o que ela não mostra.
- **Proibido:** "você não vai acreditar", "prepare-se", "isso vai mudar tudo", "incrível", "inexplicável", "hoje vamos falar", "você sabia", emojis e hashtags na fala.
- Números curtos por extenso ("três", "dois mil"), como se fala.
- **Final completo:** a última cena é uma frase inteira, com ponto, que fecha a ideia da abertura (ex.: "É por isso que, em Beta Pictoris b, amanhã chega mais cedo."). Frase que termina no ar ou com reticências é **recusada**. A pergunta que gera comentários e o convite para seguir ficam na **penúltima** cena.

## Explicar para qualquer pessoa (regra de 14/12/2026)

O público é leigo, está no celular e é "instantâneo": se não entende uma frase, passa o vídeo.
- **Todo conceito difícil ganha, logo na cena seguinte, UMA comparação do dia a dia**, numa frase curta.
  Ex.: "Buraco negro." → "É tipo um ralo: o que passa da borda não volta, nem a luz."; "Estrela de nêutrons." → "Uma colher dela pesa mais que o Everest."; "Ano-luz." → "É a distância que a luz percorre num ano: nove trilhões de quilômetros."
- **Ideia complexa é explicada por mais de um ângulo ao longo do vídeo** (primeiro a comparação, depois a consequência prática: "se a Terra caísse ali, viraria do tamanho de uma bolinha de gude"). É como série da Netflix que relembra o que importa.
- **Mas nunca a mesma explicação duas vezes com outras palavras** (vira disco arranhado e o site apaga fala repetida). Cada retomada traz um ângulo novo.
- Nenhum termo técnico sem tradução imediata. Prefira "ondas de rádio" a "emissão em banda L", "telescópio" a "instrumento".
- No podcast (14h), **A pergunta o que o leigo perguntaria** ("Tá, mas o que isso quer dizer na prática?") e **B responde com o exemplo**. No documentário, o próprio narrador antecipa a dúvida ("Na prática, isso significa que…").
- Fala natural, em ritmo de conversa: frases curtas, sem pausas dramáticas, sem reticências no meio da frase.

## Regras das imagens (é aqui que se evita imagem sem nexo)

- `visual`: prompt **EM INGLÊS**, de 12 a 35 palavras, com uma composição **concreta e fotografável** da cena, em enquadramento vertical.
  Diga o que aparece, onde e de que ângulo. Ex.: `"a lone radio telescope dish in a desert at night, tiny figure below, vast starfield above, low angle"`.
- **Cada `visual` precisa ilustrar a frase da mesma cena.** Se a frase for abstrata ("ninguém sabe a resposta"), mostre algo real do assunto: o planeta visto de outro ângulo, o telescópio apontado para o céu, antenas no deserto à noite, a sala de controle vazia, o céu estrelado do lugar do caso.
- **Não repita o estilo** no `visual` (o estilo vai uma vez só em `guia.estilo`). **Nunca** peça texto, letras, números escritos, logotipos, desenho, cartoon, gore ou monstro explícito.
- Coisas reais (Júpiter, a Lua, o James Webb, a sonda Voyager) têm que ser descritas como são de verdade, **inteiras e intactas** (ex.: `"James Webb Space Telescope, complete, gold hexagonal mirror and silver sunshield, floating in deep space"`).
- Pessoas só quando a frase pede, de costas ou à distância. **Nunca** mãos em destaque nem rosto em close: é onde a imagem sai deformada.
- `acao`: só em **4 a 6 cenas** de maior impacto. Em inglês, até 15 palavras, **um** movimento físico simples e contínuo para a frente (ex.: `"the planet slowly rotates, clouds drifting across its surface"`). Nada de transformação, explosão ou troca de cenário. Nas outras cenas, `""`.
- `continua`: `true` em cerca de 1 a cada 3 cenas, quando a cena reaproveita a imagem da anterior num enquadramento mais fechado (aí o `visual` começa com `"close-up detail of ..."`). Nunca na 1ª cena, nunca em duas seguidas, nunca junto com `acao`.
- `movimento`: um destes: `aproximar`, `afastar`, `orbitar`, `panoramica`, `paralaxe`, `sutil`.
- `prioridade`: 3 = gancho, revelação ou final; 1 = cena que funciona parada.
- `palavraChave`: a palavra mais forte da frase, escrita **exatamente** como está na `narracao` (vira destaque na legenda).
- `busca`: 2 a 4 palavras em inglês.

## Formato da narração: documentário (10h e 18h) x podcast (14h) — teste A/B desde 18/12/2026

O canal está testando dois formatos. **Siga o formato do horário:**

| Horário | Formato | Campo `fala` |
|---|---|---|
| `1000` | **Documentário** | não use (nenhuma cena com `fala`) |
| `1400` | **Podcast** (conversa A/B) | obrigatório em toda cena |
| `1800` | **Documentário** | não use (nenhuma cena com `fala`) |

O resumo de segunda compara views e retenção dos dois formatos. Não misture: arquivo de documentário com `fala` vira conversa.

### Documentário (10h e 18h)

Um **único narrador**, estilo documentário científico sério (Discovery, National Geographic): voz que conta, não que conversa.
- Em **3ª pessoa**, contando os fatos em ordem, com tensão crescente. Nada de perguntas e respostas entre narradores, nada de "Espera… sério?".
- Frases afirmativas e precisas, com o peso de um documentário: data, lugar, quem viu, o que o documento diz.
- A comparação do dia a dia continua obrigatória, mas dita pelo narrador ("Para ter ideia: uma colher dessa estrela pesa mais que o Everest.").
- O mistério vem do fato, não de exclamação: "O relatório oficial nunca explicou o que os radares viram." em vez de "Isso é muito estranho!".
- O narrador muda entre os vídeos (voz fixa por tema, alternando homem e mulher); o roteiro não precisa indicar a voz.

### Podcast (14h)

Todo vídeo é um **diálogo entre dois narradores, uma mulher e um homem**, estilo podcast de mistério. Cada cena ganha o campo `fala`: `"A"` ou `"B"` (o robô dá uma voz feminina a um e masculina ao outro).

- **A** é quem conduz e provoca: abre com o gancho, faz perguntas curtas, reage ("Espera… sério?", "E ninguém explicou isso?").
- **B** é quem sabe e revela: responde com os fatos da fonte, traz o número absurdo, a reviravolta.
- Troque de narrador a cada **1 a 3 cenas**. Nunca mais de 3 cenas seguidas com a mesma voz.
- **Proibido um narrador repetir o que o outro acabou de dizer** com outras palavras. Quem responde **reage ou pergunta algo novo**.
- **Caso com explicação oficial:** no máximo 3 cenas de explicação, e o vídeo termina no detalhe que **continua sem resposta**.
- Soe como conversa de verdade, não leitura. Nada de "Olá, ouvintes" nem apresentação dos narradores.
- A 1ª cena é sempre `"A"`; a última pode ser de qualquer um.
- **A é a voz de quem assiste** (diz a dúvida do público); **B nunca entrega tudo de uma vez**; discordância leve no meio (~45 s); na penúltima cena A pergunta para comentar escolhendo um lado e B convida a seguir.

(As regras de tamanho, gancho, final completo e explicação para leigos valem para os dois formatos.)

## Mídia oficial: foto, vídeo e som reais (desde 18/12/2026)

O robô agora busca **fotos, vídeos e sons oficiais** (NASA, ESA/Webb/Hubble, Wikimedia Commons só com licença livre, arquivos do Pentágono/Projeto Blue Book catalogados no Commons) para as cenas que você marcar. Isso dá credibilidade de documentário. Só entra mídia em **alta resolução** que passa numa inspeção de qualidade; se nada passar, a cena é feita por IA com o selo "Recriação artística".

- Em **3 a 8 cenas por arquivo** (nunca a 1ª, que é o clipe animado da abertura), quando a frase fala de algo **real que foi fotografado ou filmado**, acrescente:
  `"fonte": {"tipo": "oficial", "busca": "Carina Nebula Webb", "midia": "imagem"}`
  - `busca`: **2 a 6 palavras em inglês com o nome exato** do objeto, missão ou caso (`"Pillars of Creation Webb"`, `"Jupiter Juno JunoCam"`, `"Voyager 1 spacecraft"`, `"Artemis I launch"`, `"Gimbal UAP video"`). Nome genérico ("galaxy", "space") traz imagem aleatória: evite.
  - `midia`: `"imagem"` ou `"video"`.
  - Material antigo de arquivo (foto de OVNI dos anos 50, documento, vídeo infravermelho da Marinha): acrescente `"arquivo": true` (aparece inteiro, numa moldura sobre fundo preto, como nos documentários).
  - O `visual` continua obrigatório: é o que a IA desenha se a mídia oficial não passar.
- Nas cenas de **casos reais** em que a imagem será criada por IA (o que ninguém fotografou: a testemunha na estrada, a luz sobre a fazenda), marque `"fonte": {"tipo": "recriacao"}`. O vídeo mostra o selo "Recriação artística". Isso protege a credibilidade do canal e segue as regras do YouTube/TikTok para conteúdo realista feito por IA.
- **Som oficial (opcional):** no nível do `roteiro`, `"som": {"busca": "Voyager plasma waves sound"}` coloca uma gravação ou sonificação real da NASA baixinho por baixo da narração. Use quando o assunto tem som real (sondas, planetas, sinais). Sem `som`, entra o som ambiente de sempre.
- Os créditos de cada foto/vídeo/som entram sozinhos na descrição do post. **Não escreva créditos na narração.**
- **Foto científica x foto de cenário:** foto científica (nebulosa, galáxia, planeta fotografado por sonda, vídeo de OVNI) nunca é animada por IA, porque a IA inventa detalhes e a imagem deixa de ser a oficial. Foto de **cenário** (foguete na plataforma, Terra vista da órbita, paisagem real do lugar do caso) pode ganhar animação: marque `"cenario": true` na `fonte`. O vídeo mostra "animada por IA" no selo.
- **Pessoas reais:** nunca peça foto de testemunha comum (direito de imagem e direito autoral do fotógrafo). Só para **autoridade, militar ou astronauta em papel oficial** use `"fonte": {"tipo":"oficial","busca":"Nome Completo","midia":"imagem","pessoa":true}`: o robô só aceita foto de domínio público com o nome no título. Nas recriações, pessoa real aparece **de costas ou em silhueta**, nunca com rosto (escreva isso no `visual`).
- **O ser e a nave do relato:** quando a fala descreve o que a testemunha viu, desenhe exatamente o que o relato diz (tamanho, forma, cor, luz, movimento) e marque `"fonte": {"tipo":"recriacao","relato":true}`. O vídeo mostra "Recriação baseada no relato" e a narração deixa claro que é a descrição de quem viu ("segundo a testemunha…").
- **Nenhuma imagem repetida no mesmo vídeo:** toda cena ganha imagem própria, inclusive as `continua` (que viram um close do mesmo assunto). Escreva `visual` diferentes em cenas seguidas.

## Pacote de publicação

- `titulo`: até 70 caracteres, curioso, sem clickbait mentiroso (em série: `"Casos Reais do Brasil – Parte 3: ..."`).
- `descricao`: 2 frases, terminando com uma pergunta.
- `hashtags`: 4 a 6, sem `#`.
- `comentario`: pergunta curta para fixar (até 120 caracteres, no máximo 1 emoji).
- `ganchos`: 3 aberturas de até 14 palavras, de tipos `"pergunta"`, `"fato"` e `"misterio"`. A `narracao` da 1ª cena é **igual** ao `texto` do 1º gancho, e a da última cena é igual ao `final` do 1º gancho.

## Formato do arquivo (JSON válido, UTF-8)

```json
{
  "tema": "Sinal de rádio repetido vindo de uma anã vermelha",
  "estrutura": "noticia",
  "fonte": "https://www.space.com/...",
  "serie": null,
  "roteiro": {
    "titulo": "Uma estrela vizinha está piscando em código",
    "descricao": "Astrônomos captaram um padrão que se repete a cada 44 minutos. O que você acha que é?",
    "hashtags": ["espaco", "astronomia", "misterio", "universo", "sinal"],
    "comentario": "Natural ou alguém tentando falar? 👀",
    "ganchos": [
      { "tipo": "fato", "texto": "Uma estrela a dezesseis anos-luz pisca no mesmo ritmo há cinco anos.", "final": "É esse compasso que mantém os telescópios apontados para lá." },
      { "tipo": "pergunta", "texto": "Por que uma estrela repetiria o mesmo sinal a cada quarenta minutos?", "final": "Por enquanto, a estrela repete e a Terra escuta." },
      { "tipo": "misterio", "texto": "Existe um ponto no céu que não para de chamar a Terra.", "final": "O ponto continua lá, chamando." }
    ],
    "fio": { "assunto": "a estrela que pisca", "pergunta": "O que faz essa estrela piscar sempre no mesmo ritmo?", "resposta": "Provavelmente o giro lento de uma estrela morta." },
    "guia": { "estilo": "", "ambiente": "", "personagens": [] },
    "cenas": [
      {
        "narracao": "Uma estrela a dezesseis anos-luz pisca no mesmo ritmo há cinco anos.",
        "visual": "a faint red star pulsing in a black sky above a silent observatory dome, low angle, tiny lit window",
        "busca": "red dwarf star",
        "movimento": "aproximar",
        "prioridade": 3,
        "personagens": [],
        "palavraChave": "dezesseis",
        "acao": "the red star slowly pulses brighter and dimmer",
        "continua": false
      },
      {
        "narracao": "O James Webb fotografou a região em dois mil e vinte e dois.",
        "visual": "James Webb infrared view of a dusty red dwarf star field, deep space",
        "busca": "red dwarf webb",
        "movimento": "sutil",
        "prioridade": 2,
        "personagens": [],
        "palavraChave": "Webb",
        "acao": "",
        "continua": false,
        "fonte": { "tipo": "oficial", "busca": "red dwarf star Webb", "midia": "imagem" }
      }
    ],
    "som": { "busca": "red dwarf star sonification" }
  }
}
```

(O exemplo mostra só 2 cenas; o arquivo real tem de 26 a 34. `fonte` e `som` são opcionais. O exemplo é de documentário: no `1400`, toda cena leva também `"fala"`.) `estrutura` pode ser: `curiosidade`, `misterio`, `noticia`, `lista`, `mito`, `teoria`, `pergunta`, `caso`, `comparacao`.
Deixe `guia.estilo` vazio: o Cenaria aplica o estilo do horário (natural, o mesmo nos 3).

## Quem desenha o quê (para não gastar imagem à toa)

Escrever o roteiro **não** autoriza gerar imagem ou clipe. Antes de desenhar qualquer coisa, abra
`https://cenaria.cenaria-z2.workers.dev/robo/roteiros?dia=AAAA-MM-DD` (o dia em que o vídeo vai ao ar). Ali está só o que **vai mesmo ao ar**:
- horário com `usar: false` = roteiro recusado: **não gere nada** para ele;
- horário com `usar: true` = gere só os arquivos da lista `cenas`, com o `visual` de lá, no `estilo` informado, e salve em `pasta` com o nome do campo `arquivo`;
- roteiro que não aparece na lista não será usado.

## Crítico automático (recusa o arquivo antes de gastar qualquer coisa)

O Cenaria passa todo roteiro por um crítico de conteúdo. Arquivo reprovado é **recusado** e o horário vai para a reserva. Ele recusa:
- **Fora do foco:** menos de 3 cenas falando de espaço, universo, OVNI/UAP ou teoria.
- **Gancho sem âncora:** 1ª frase sem número, ano, lugar ou nome real.
- **Genérico:** menos de 15% das cenas com fato concreto (número, data, medida, lugar, nome). Mire em **1 a cada 3 cenas**.
- **Sem personalidade:** menos de 15% das cenas com clima (escuro, silêncio, vazio, brilho, sinal, escala absurda, o que sumiu, o que ninguém explicou). Mire em **1 a cada 4 cenas**.
- **Sem tensão (metanarração):** 4+ cenas falando *sobre* a história ("o relato", "a versão", "a evidência", "a lenda", "o que contamos") em vez de contar o caso. Conte o que aconteceu, na ordem em que dá arrepio.
- **Repetição:** palavra forte em mais de 3 cenas; **narração descritiva** ("vemos", "repare", "a câmera") em 2+ cenas; qualquer frase proibida.
- Também tiram pontos: menos de 2 viradas, mais de 35% das cenas negando ("não", "nada") — isso **desmonta o mistério** em vez de alimentá-lo — e o assunto do título sumir na 2ª metade.
- **Não faça aula de desmentido.** O canal é de mistério: apresente o fato real, a dúvida que ele deixa e o que continua sem resposta; ceticismo entra em 1 ou 2 falas, não no vídeo inteiro.

### Críticos 1 e 2 (desde 23/12/2026)

Depois das contas acima, duas IAs leem só as falas, como alguém no ônibus que não viu o título:
- **Crítico 1 (5 primeiras cenas):** precisa dizer do que se trata, o **nome** do assunto (tem que estar na fala) e o que vai descobrir.
- **Crítico 2 (meio e fim):** precisa dizer o que aprendeu em uma frase. Reprova se a pergunta do começo não for respondida, se houver 3 ou mais frases confusas, informação repetida ou final no ar.

Reprovado, o Cenaria conserta as falas mantendo as imagens; se não der, usa outro roteiro. O que eles entenderam aparece em `https://cenaria.cenaria-z2.workers.dev/robo/criticos?dia=AAAA-MM-DD`. O Augusto pode mudar as regras deles a qualquer momento na esteira.

## Checklist antes do commit

- [ ] 3 arquivos (`1000`, `1400`, `1800`) com 3 temas diferentes
- [ ] Tema do dia certo e não repetido (`cenaria.cenaria-z2.workers.dev/robo/temas-recentes`)
- [ ] Link da notícia exata em `fonte`, nenhum fato inventado
- [ ] `radar` conferido em `/robo/temas-recentes`
- [ ] `fio` preenchido; todo fato do texto ajuda a responder a pergunta
- [ ] Nome do assunto na 1ª ou 2ª cena, e de novo no meio e no fim
- [ ] Alguém leigo conta o vídeo para um amigo em uma frase
- [ ] 260–310 palavras (perto de 1min50), 26–34 cenas, cada frase com 5–14 palavras
- [ ] Última cena é uma frase completa, com ponto
- [ ] Todo `visual` em inglês, concreto, ilustrando a própria frase, sem texto na imagem
- [ ] `acao` em 4–6 cenas, `continua` em ~1/3, `palavraChave` presente na frase
- [ ] 1ª cena = gancho 1 e última cena = `final` do gancho 1
- [ ] 1ª cena de cada arquivo tem número, ano, lugar ou nome real (nada de "E se…" abstrato) e tem `acao`
- [ ] 1 dos 3 arquivos abre com "E se você…" seguido do dado real na 2ª cena
- [ ] Caso brasileiro abre com cidade e ano
- [ ] `1000` e `1800` em documentário (nenhuma cena com `fala`); `1400` em podcast (toda cena com `fala` `"A"` ou `"B"`, trocando a cada 1–3 cenas)
- [ ] 3 a 8 cenas com `fonte` oficial (nome exato em inglês, nunca a 1ª cena) e `fonte` recriação nas cenas de caso real feitas por IA
- [ ] Todo conceito difícil tem uma comparação do dia a dia logo depois, sem repetir explicação
- [ ] Passa no crítico: fato concreto em ~1/3 das cenas, clima em ~1/4, sem metanarração nem aula de desmentido
- [ ] JSON válido, na pasta da data certa, commit direto no `main`
