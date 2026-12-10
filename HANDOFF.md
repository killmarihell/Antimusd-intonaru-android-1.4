# HANDOFF — INTONARUMORI MOBILE (Android)

> Para o modelo que assumir: leia este arquivo inteiro antes de mexer. Ele basta.
> O usuario fala portugues (Brasil). Responda em portugues, simples e direto.

## 0. O pedido (palavras do usuario, resumidas)
Portar o app de 3DS **INTONARUMORI 1.1** (feito antes com ele; zip `intonarumori_1_1_final.zip`) para **celular**,
como app **instalavel** (ele aceita compilar no GitHub com ajuda). **Remover a bateria e o ambiente**:
um app so de **noise**, com todas as funcoes de noise: a primeira tela, a segunda com os **60 cards**,
boas opcoes de **volume** e **gravar**, **start/stop** (abre com o som PARADO), a **mesma interface**, so readaptada.
Botoes fisicos do 3DS viram botoes na tela. Planejar, dizer quantos passos sao, e a cada passo fazer um
handoff muito explicado.

## 1. Decisoes tomadas (o usuario foi avisado e pode mudar)
- Plataforma: **Android** (APK). minSdk 29 (Android 10+), targetSdk/compileSdk 34.
- CARDS: decisao FINAL do usuario: "faca 30 mesmo, mantenha igual ao app". CDX-H = os 30 demonios, som identico.
- "bateria": removidos a bateria musical (DRM/groove) E o indicador de bateria do aparelho.
- Motor C **igual** ao do 3DS (32728 Hz); Android so e uma casca (Java + JNI). Sem bibliotecas externas.

## 2. Plano: 6 passos
1. [FEITO] Base so noise (core/), testes no PC.
2. [FEITO] Nucleo do app (core/app.c): estado, mixagem, start/stop, volumes, REC, reproducao.
3. [FEITO] Tela 1 (core/ui.c): arte da tela de cima + controles harsh, multitoque, editor de parametros.
4. [FEITO] Tela 2: 30 cards; telas WAV e SET.
5. [FEITO] Casca Android (android/): Activity, AudioTrack, JNI, CMake, Gradle, exportar/compartilhar WAV.
6. [FEITO] GitHub Actions (APK), chave de assinatura, README com instalacao, revisao final.

## 2b. Correcoes do usuario (durante o passo 2)
- "tire amb, cdx-a e drm" -> abas finais: **HSH, CDX-H, WAV, SET**. O editor e sub-vista do HSH (como no 3DS).
- Sobre os cards: primeiro ele disse 60; o zip tem 30. Decisao final: **30, iguais ao app** (as "faces II" foram removidas).
- "mude algumas coisas do set que tao associadas ao ds e adapte ao android": SET = SMOOTH, SPRING, LITE,
  STICK (OFF/TOUCH/TILT/BOTH, no lugar do Circle Pad/C-Stick), BURST/MUTE (HOLD/LATCH, novo), AUTO MUT, DAMAGE,
  DMG CHAR, SCREEN ON (novo), VIBRATE (novo). Sairam HOLD Y, JOURNEY, ALIVE e textos de SD.

## 3. Como validar
`make host` -> compila `core/` + cada `host/test_*.c` com ASAN/UBSAN. Tem que acabar em "TUDO OK".
Neste ambiente **nao ha SDK/NDK do Android** nem internet para baixar: o APK so e gerado no GitHub.
Seja honesto sobre isso.

## 4. Passo 1 (feito) — o que existe
- `core/synth.c/.h`, `damage.c/.h`, `rec.c/.h`, `gfx.c/.h`, `mathx.h`, `goetia.c/.h`: copiados SEM mudanca do 3DS.
- `core/art.c` : cortadas as cenas antigas (nao usadas: sigilos as substituiram) e as de ambient; ficaram
  `art_display` (osciloscopio + Hz), `art_intro` (abertura; legenda "NOISE INSTRUMENT", "MOBILE") e `art_accent`.
- `core/art.h`, `core/surf.h`: novos. `Surf` = framebuffer RGB565 **coluna a coluna, origem embaixo** (formato
  do 3DS: pixel (x,y) = `px[x*h + (h-1-y)]`). Mantido de proposito.
- Licenca: goetia vem do NOIZ DEMONS (GPL-3.0) -> projeto GPL-3.0; gfx/mathx do h1 (MIT, core/LICENSE-h1.txt).

## 5. Referencia do original (3DS) que precisa ser reproduzida
Do `source/main.c` do 3DS (zip original):
- Abre no preset slot 15 (ASMODEUS), pad XY = `patch_xy(15,..)`, som parado.
- `demon_load(k)`: se `demon_preset(k)>=0` -> `patch_preset`; senao `patch_seed(k*7919+13)`,
  `patch_preset(k/2)`, `patch_summon(depth do demonio)`, e restaura semente aleatoria. XY = `patch_xy(preset ou k/2)`.
- SUMMON: demonio aleatorio + `patch_summon(depth)`; preset=-1. MUTATE: `patch_mutate`.
- X segurado = BURST; Y segurado = MUTE. Setas = demonio anterior/proximo (30).
- SET: SMOOTH (suaviza o pad: `al = 1-0.85*smooth`), SPRING (pad volta ao soltar), LITE (sem mascara VFD,
  menos quadros), STICKS (circle pad: X=bend, Y=drive, zona morta .12), AUTO-MUT (10/20/40 s),
  DAMAGE e DMG CHAR (mix final).
- EDIT: 5 modulos de `synth.h` (`modules[]`), valor continuo = slider, 2..4 opcoes = botoes, 5+ = < valor >.
- WAV: gravar `REC_nnnn.wav`, tocar, renomear (15 chars, sem \ / : * ? " < > |), apagar com 2 toques.

## 6. Passo 2 (feito) — core/app.c e app.h
- `App` guarda todo o estado. Abre no preset 15 (card 29), PARADO (`running=0`).
- Audio (`app_audio`): synth -> DAMAGE -> fade start/stop -> GAIN (0..200%, limitador so acima de 100%) ->
  rec_push (grava o que se ouve, com GAIN) -> soma a reproducao de WAV (`wavvol`, 0.8 = 100%).
  Parado nao renderiza nem grava (igual ao pause do 3DS); WAV toca mesmo parado.
- Travas: `flock` (disco) antes de `alock` (estado/audio).
- Cards: 0..29 identicos ao `demon_load` do 3DS (testado: soam, estaveis, diferentes).
- WAV: ate 200 arquivos em `<dir>/rec`, mais novo primeiro; renomear com as regras do 3DS.
- Ajustes persistem em `<dir>/settings.dat` (smooth, damage, char, gain, wavvol, volume, mut, spring, lite, automut, stickmode, latch, screen_on, vibrate).
- `app_background`: para o som, fecha a gravacao e a reproducao, salva ajustes.
- STICKS do 3DS vira um stick virtual na tela (campos `bend`, `xdrive`); HOLD-Y some (ha botao START/STOP);
  JOURNEY e ALIVE eram do ambient (removidos).
- Teste: host/test_app.c.

## 7. Passos 3 e 4 (feitos) — core/ui.c, ui.h, draw.c, draw.h
- `draw.c/h`: primitivas, fonte 5x7 e paleta K_* extraidas SEM mudanca do ui.c do 3DS.
- Canvas logico 400 x H (H = 760..920, o Android escolhe pelo formato da tela e centraliza com bordas pretas).
- Fixo: cabecalho (status + anunciadores PL RC PA MU BU), abas HSH/CDX-H/WAV/SET, rodape START/STOP + REC.
- HSH tocar: sigilo + osciloscopio/Hz, 4 cartoes, VU, < nome >, pad XY, MUTATE/SUMMON/EDIT, BURST, STICK,
  MUTE, VOLUME (synth) e GAIN (mix final, 0..200%, encaixa em 100%).
- HSH editar: 5 modulos + "< PAD"; slider / pills / < > como no 3DS. Voltar do Android tambem sai.
- CDX-H: 30 cards 6x5. Tocar num card carrega E liga o som (como no 3DS).
- WAV: lista com rolagem por arrasto, PLAY/RENAME/DELETE (2 toques)/SHARE, volume de reproducao.
- RENAME e SHARE sao pedidos (`u->request`) que o Android atende. `u->haptic` pede vibracao.
- Multitoque: ate 10 dedos, cada um com seu controle (`u->ptr`).
- Desenho e toque usam as mesmas funcoes `r_*`. **Ao mudar layout, mude so elas.**
- host/test_ui.c: toca em tudo pelas areas reais, multitoque, 6000 toques aleatorios; gera build/*.ppm
  (converter com PIL para olhar). Capturas conferidas visualmente em 760 e 860.

## 8. Passo 5 (feito) — android/
- `app/src/main/cpp/jni.c` (so ponte) + `CMakeLists.txt` (compila `core/*.c`, -O2, paginas de 16 KB).
- Java em `app/src/main/java/br/mjcdn/intonarumori/`: `Native` (funcoes C), `MainActivity` (ciclo de vida, tela cheia,
  voltar, dialogos, inclinacao, foco de audio, fone desconectado = para), `SynthView` (bitmap 400xH, 30 q/s,
  15 em LITE, multitoque), `AudioEngine` (AudioTrack 32728 Hz + thread de disco), `Recordings` (copia para
  Musica/INTONARUMORI via MediaStore).
- Ao sair da tela: o som PARA, a gravacao e fechada, ajustes salvos. Nao ha som em segundo plano (precisaria
  de um servico em primeiro plano; ideia futura).
- `frame()` devolve bits: 0-1 pedido (rename/share), 2 vibrar, 3 tela ligada, 4 inclinacao, 5 LITE.
- Sem AndroidX / bibliotecas externas. `app/pessoal.keystore` (senha `intonarumori`) = chave fixa de uso pessoal.
  NAO trocar: senao a versao nova nao instala por cima. Nao serve para publicar em loja (e publica no repo).
- Verificacao sem SDK: `sh host/android-check/run.sh` (Java contra imitacoes das classes + JNI real na JVM com
  -Xcheck:jni). Passou. Isso NAO prova que o Gradle/NDK compilam nem que roda num aparelho.

## 9. Passo 6 (feito) — entrega
- `.github/workflows/build.yml`: dois jobs independentes. `checks` = `make host` + `host/android-check/run.sh`.
  `apk` = JDK 17, `android-actions/setup-android`, `sdkmanager` (platform 34, build-tools 34.0.0, **NDK 26.1.10909125**,
  cmake 3.22.1), Gradle **8.9** via `gradle/actions/setup-gradle` (NAO ha `gradlew` no repo: o ambiente nao tinha Gradle),
  `gradle -p android assembleRelease`, confere com `apksigner verify`, envia o artefato `INTONARUMORI-apk`
  (`INTONARUMORI-mobile.apk`). Tag `v*` anexa o APK numa release.
- `android/app/build.gradle`: `ndkVersion "26.1.10909125"` fixado (igual ao workflow; e o padrao do AGP 8.5.2).
- `.gitignore` (NAO ignora `pessoal.keystore`), `LICENSE` (GPL-3 completo), `README.md` (instalacao passo a passo, para iniciante).
- Revisao final: `make host` = TUDO OK (app, engine, ui). `gcc -O2 -Wall -Wextra` nos 9 `.c` do core = 0 avisos.
  Includes do core so usam o que o Bionic tem. Nenhuma permissao extra e necessaria (haptico via View, MediaStore no Android 10+).
- **NAO verificado (sem SDK/NDK/javac/Gradle/internet neste ambiente):** o build Gradle/NDK real, o `android-check/run.sh`
  (precisa de `javac`; so havia JRE) e qualquer execucao em aparelho. O primeiro build no GitHub pode falhar por detalhe de
  versao; se falhar, pedir ao usuario o texto do erro da aba Actions e corrigir. `android-check` roda em `bash`/`sh` na raiz.
- Proximos passos possiveis (nao pedidos): servico em primeiro plano (som com a tela apagada), `gradlew` no repo,
  icone adaptativo, traducao.

## 10. Rodada de melhorias (itens 4, 5, 6 + cards + latencia + aviso + icone) — FEITA
Estado em cada item (atualize esta lista se continuar):
- [FEITO] Cards mais separados: `r_card` em core/ui.c agora e {x=7+col*65, w=61}: folga de 4 px entre colunas
  (antes 2) e 4 px entre linhas, margem 7 dos dois lados. Desenho e toque usam a mesma funcao. `make host` = TUDO OK (app, engine, ui).
- [FEITO] Baixa latencia: `AudioEngine` pede `PERFORMANCE_MODE_LOW_LATENCY`. E so um PEDIDO: a 32728 Hz o Android
  reamostra e pode nao dar o caminho rapido de verdade. Se o pad XY ficar atrasado no aparelho, o proximo passo e Oboe/AAudio.
- [FEITO] Aviso de volume: `MainActivity.warnVolume()` (AlertDialog, so na 1a abertura, lembra em SharedPreferences "aviso"/"volume_ok").
  Sem teto de GAIN novo (nao pedido).
- [FEITO] Icone novo no tema REAL do app (preto avermelhado + vermelho VFD + branco-rosado; o icone antigo laranja/ciano nao combinava):
  sigilo ASMODEUS pontilhado (VFD) sobre fundo de "espectro de ruido" vermelho apagado. Arte gerada com o proprio codigo de desenho:
  `host/make_icon.c` (+ `host/make_icon.py` gera os PNGs). Icone ADAPTATIVO: `mipmap-anydpi-v26/ic_launcher.xml` e `ic_launcher_round.xml`
  (background = ic_launcher_background.png, foreground = ic_launcher_foreground.png, so xxxhdpi), `roundIcon` no manifesto,
  `ic_launcher.png` (192, legado). Conferido visualmente com mascara circular e arredondada (zona segura ok). colors.xml removido.
- [FEITO] `host/android-check/stubs_gen.py` atualizado para as novas chamadas (SharedPreferences, setMessage/setCancelable, setPerformanceMode).
- [FEITO] Java compilado de verdade contra os stubs com `java -m jdk.compiler/com.sun.tools.javac.Main` (saida 0, `-Xlint:all` sem avisos),
  usando as 40 classes imitadas de `stubs_gen.py`. Isso prova sintaxe/tipos contra as ASSINATURAS imitadas, nao contra o Android real.
  O teste JNI completo (`run.sh`) continua impossivel aqui (falta jni.h; so ha JRE).
- [FEITO] Item 4 — versao pela tag: `build.gradle` le `-PappVersion` / `-PappCode`; o workflow define `APP_VERSION` (tag `v1.2` -> 1.2;
  sem tag -> `1.0-build<N>`) e `versionCode = GITHUB_RUN_NUMBER`. `gradlew`: impossivel gerar offline (gradle-wrapper.jar e binario);
  o workflow tem passo opcional que gera o wrapper e sobe o artefato `gradle-wrapper-opcional`; se `android/gradlew` existir no repo,
  o build passa a usa-lo (`sh ./gradlew`). Gradle continua fixado em 8.9.
- [FEITO] Item 6 — assinatura por Secrets OPCIONAL: `build.gradle` usa `INTONARUMORI_KEYSTORE` / `_STORE_PASSWORD` / `_KEY_ALIAS` /
  `_KEY_PASSWORD` se existirem e nao forem vazias; o workflow decodifica o Secret `KEYSTORE_BASE64` (+ `KEYSTORE_PASSWORD`, `KEY_ALIAS`,
  `KEY_PASSWORD`). Sem Secrets = `pessoal.keystore` como antes. A chave padrao NAO foi trocada (trocar quebra a atualizacao por cima).
  README explica como criar a chave propria e o aviso de perda das gravacoes ao trocar.
- [FEITO] README e este handoff atualizados; YAML do workflow validado com PyYAML (1 erro de `: ` em nome de passo achado e corrigido);
  logica de shell da versao testada em bash.
- NAO verificado (igual antes): build Gradle/NDK real, o workflow no GitHub, execucao em aparelho (latencia real, audio, aviso, icone no launcher).
- Proximos passos possiveis: testar no celular e reportar erros do Actions; servico em primeiro plano (som com tela apagada);
  Oboe/AAudio se a latencia incomodar; teto opcional de GAIN.

---------------------------------------------------------------------------------------------------
# RODADA 1.1 (MP3 + bitrate + skins) — LEIA ESTA PARTE SE VOCE ASSUMIU DEPOIS DA 1.0
---------------------------------------------------------------------------------------------------

## 11. O pedido da rodada 1.1 (palavras do usuario, resumidas)
- "tudo igual", mais: **gravar em MP3**, **escolher o bitrate** (para WAV e para MP3), e **skins esteticas nas opcoes**.
- Skins pedidas: "do Garfield" e "do Snoopy", afetando TUDO: cards, cores, fontes e nomes.
- **Remover o botao SMOOTH** da tela SET (era do app de DS). "De resto, tudo show."
- Metodo: dizer quantas etapas, **handoff MUITO completo a cada etapa**, e no fim lancar o projeto final (zip).
- `build.yml` corrigido pelo usuario (setup-android quebrava com "Failed to find package 'tools'"): JA ADOTADO em
  `.github/workflows/build.yml` (usa o sdkmanager do runner). NAO volte para a acao antiga.

## 12. DECISAO SOBRE AS SKINS (importante, nao reverter)
Garfield e Snoopy sao personagens protegidos. NAO desenhar esses personagens (nem silhueta) e NAO usar os nomes
(skin, cards, rotulos). O usuario foi avisado e foi oferecido: duas skins ORIGINAIS com o mesmo "clima":
- skin 1 = gato preguicoso laranja: papel creme, laranja, tracos pretos, fonte gorda de quadrinho, nomes de comida/sono/gato genericos.
- skin 2 = cachorrinho sonhador: azul-ceu e branco com vermelho, fonte de maquina de escrever (minusculas), nomes de casinha/pipa/osso genericos.
Sem nomes registrados ("Garfield", "Snoopy", "Odie", "Woodstock", "lasanha", "segunda-feira" etc.). Se o usuario insistir, manter a recusa.

## 13. PLANO DA RODADA: 5 ETAPAS
1. [FEITO] Gravacao WAV/MP3 + bitrate no nucleo C (encoder, reamostrador, reprodutor MP3/WAV).
2. [FEITO] Sistema de skins (a maquinaria vale; as skins gato/cachorro serao SUBSTITUIDAS pela ANTIMUSICA, ver 17): paleta em tempo de execucao, fontes, nomes, rotulos, EMBLEMAS proprios; art/draw/ui lendo a skin. (Os DADOS das duas skins tambem ja estao prontos.)
3. [ ] (ver 17) Trocar as skins gato/cachorro por UMA skin ANTIMUSICA (aprovar o mockup antes); remover SMOOTH + tela SET nova (escolha de skin, formato WAV/MP3, kbps, bits, taxa) + rotulo do formato no botao REC + ajuste fino visual das skins.
4. [ ] Casca Android: Java/JNI para MP3 (renomear sem ".wav" fixo, MediaStore audio/mpeg, share), CMake com Shine/minimp3.
5. [ ] Testes finais, README, HANDOFF final, zip de entrega.

## 13b. AVISO DE CONTINUIDADE
O zip `intonarumori_mobile_final.zip` recebido na sessao 3 era a **1.0 pura**: a Etapa 1 feita antes NAO estava nele.
A Etapa 1 esta sendo REFEITA do zero (sessao 3), com Shine e minimp3 enviados pelo usuario (`shine-main.zip`, `minimp3-master.zip`).
Se voce receber um zip mais novo com `core/shine/` e `core/resamp.c`, use-o e ignore o que contradisser.

## 14. ETAPA 1 (FEITA, refeita na sessao 3) — gravacao WAV/MP3 + bitrate (nucleo C)
Estado: `make host` = TUDO OK (test_app, test_engine, test_rec, test_ui) com ASAN+UBSAN. Backup gerado no fim desta etapa.

### 14.1 Decisoes
- Android NAO tem encoder de MP3 -> encoder dentro do app em C: **Shine** (toots/shine, copiado de `shine-main.zip` enviado pelo usuario,
  so `src/lib/*.c *.h` em `core/shine/`; licenca LGPL-2 em `core/shine/COPYING-LGPL-2.0.txt`; projeto GPL-3 e compativel).
  Esta versao do Shine escolhe sozinha kernels AVX2 (x86_64) / NEON (arm64) / C puro; precisa de `-fsigned-char`. Sem config.h.
  Usado com `shine_initialise` (44100 Hz estereo, JOINT_STEREO, `SHINE_QUALITY_MAX`=1), quadro Info LAME no inicio e reescrito no fim.
- Decodificador: **minimp3** (CC0), `core/minimp3.h` + `core/mp3dec.c` (unico lugar com `MINIMP3_IMPLEMENTATION`, `MINIMP3_ONLY_MP3`).
  Licenca em `core/LICENSE-minimp3.txt`.
- 32728 Hz NAO e taxa valida de MP3 -> **reamostrador proprio** `core/resamp.c/.h` (sinc janelada Kaiser beta 9, 24 pontos por lado, 256 fases,
  interpolacao linear, normalizado por saida = ganho DC exato, sem atraso; ao reduzir a taxa estica o filtro e corta em 97% da Nyquist nova).
  Testado: 32728<->44100/48000, 8k, 96k, 192k: frequencia e nivel exatos.
- MP3 sempre 44100 Hz; bitrates CBR 64 96 128 160 192 256 320 (padrao 192 = indice 4).
- "Bitrate" do WAV = profundidade (16/24 bits) + taxa (32728 nativa / 44100 / 48000). HONESTIDADE (dizer no README): o motor mistura em
  16 bits; 24 bits e so "recipiente" (ganha resolucao apos reamostrar). WAV 16 bits 32728 = caminho DIRETO bit a bit igual a 1.0/3DS.

### 14.2 Arquivos
- NOVOS: `core/resamp.c/.h`, `core/mp3dec.c`, `core/minimp3.h`, `core/shine/*`, `core/LICENSE-minimp3.txt`, `host/test_rec.c`.
- REESCRITOS: `core/rec.h/.c`. API: `RecFormat{fmt FMT_WAV|FMT_MP3,kbps,bits,rate}`;
  `rec_open(r,dir,32728,ring,&fmt)` (fmt NULL = WAV16 nativo; numera REC_nnnn olhando .wav E .mp3); `rec_push/rec_pump/rec_close`;
  `rec_is_mp3(nome)`, `rec_file_info(path,&secs)` (wav ou mp3), `rec_wav_info` (so wav), `rec_format_label(f,buf,n)` ("MP3 192K", "WAV 24B 48K"; 32728 aparece "33K").
  Player (`play_open/pump/pull/close`): WAV PCM 16/24 bits (cabecalho com chunks, extensivel, tamanho invalido/interrompido ok), mono/estereo,
  8000..192000 Hz; MP3 qualquer taxa MPEG, mono/estereo, pula ID3v2 e o quadro Info/Xing (duracao do Xing, senao tamanho/bitrate).
  Tudo sai a 32728 estereo. `play_length/seconds` sempre em 32728. Campo `rate` = taxa do ARQUIVO; `mp3` = 1 se MP3.
  `rec_pump` consome no max 8192 quadros por chamada (deixa o `play_pump` respirar).
- `core/app.h/.c`: campos `recfmt, mp3_i, wav_bits_i, wav_rate_i, skin`; tabelas `app_mp3_kbps[7]`, `app_wav_bits[2]`, `app_wav_rates[3]`;
  `app_rec_format(a,&f)`; `APP_N_SKINS 3` (0 = original; 1 e 2 serao as skins); lista de arquivos aceita .wav e .mp3; renomear preserva a extensao;
  `APP_VERSION` = "INTONARUMORI MOBILE 1.1".
  **SMOOTH**: `a->smooth` continua existindo FIXO em 0.35, NAO e salvo nem lido. `core/ui.c` AINDA tem o botao SMOOTH (`S_SMOOTH`, `set_float`) — sai na etapa 3.
  `settings.dat`: magic "IMS3" (struct `Saved` = `Saved2` da 1.0 + 5 int32). Le tambem "IMS2" da 1.0 (campos novos = padrao). Testado.
- `Makefile`: `CORE` inclui `core/shine/*.c`; `-Icore/shine -fsigned-char`.
- `.github/workflows/build.yml`: substituido pelo corrigido do usuario (sdkmanager do runner). NAO voltar para `android-actions/setup-android`.
- Testes: `host/test_rec.c` grava seno 1 kHz em WAV 16/24 x 3 taxas e MP3 7 bitrates, toca de volta e confere frequencia (+-8 Hz), rms (~7071),
  L=R, bitrate real do MP3 (-10%/+15%), duracao; clipes de 0,05 e 0,01 s; gravacao vazia; numeracao .wav/.mp3; arquivos lixo recusados.
  `REC_QUICK=1` = versao curta; `REC_FFMPEG=1` tambem confere o MP3 com o ffmpeg (passou). `test_app.c` ganhou: gravar MP3 e WAV 24/48 pelo app,
  renomear mantendo extensao, tocar MP3, ajustes novos, compatibilidade IMS2.
  Verificado a parte com arquivos de terceiros (ffmpeg): WAV mono 8k, 24 bits 96k, 16 bits 192k, MP3 mono 22 kHz, MP3 48 kHz com ID3v2, MP3 sem Xing: todos tocam certo.

### 14.3 Cuidados / NAO feito
- MP3 tocado dura ~70 ms a mais que o gravado (atraso do encoder + preenchimento). Nao ha corte "gapless" pela etiqueta LAME. Aceitavel; melhoria futura.
- **Ainda NAO mexido (etapas seguintes)**: `ui.c` (tela SET, rotulo do REC, botao SMOOTH), `art/draw` (skins), `jni.c`/Java (renomear tira ".wav" fixo,
  MediaStore usa audio/x-wav, share), `android/app/src/main/cpp/CMakeLists.txt` (GLOB so de `core/*.c`: precisa `core/shine/*.c`, `-Icore/shine`, `-fsigned-char`),
  `host/android-check/run.sh` (idem). O Android continua na versao 1.0 ate a etapa 4.
- CPU: o encoder roda na thread de disco (`Native.pump`, 10 ms). Se um aparelho fraco nao acompanhar 320 kbps com qualidade 1, aparece `dropped`;
  mitigacao: `quality = 0` em `rec_open` (`c.mpeg.quality`). Nao testado em aparelho real.
- Sem SDK/NDK/Gradle aqui: build Android real continua nao verificado.

## 15. COMO CONTINUAR (para o proximo agente)
Leia este arquivo todo, rode `make host` (deve dar TUDO OK) e siga a primeira etapa NAO marcada em 13: a **Etapa 2** (sistema de skins).
Ideia de projeto para a etapa 2: `Skin` (paleta K_* em tempo de execucao no lugar dos `#define` de `core/draw.h`, fonte alternativa em `draw.c`,
tabela de nomes dos 30 cards + rotulos, cores do `art.c`/`gfx`), lida de `a->skin`; skin 0 = identica a 1.0. Desenho e toque usam as mesmas funcoes `r_*` em `ui.c`.
Ao terminar cada etapa: atualizar 13, escrever a secao da etapa e gerar novo zip de backup.

## 16. ETAPA 2 (FEITA) — sistema de skins
Estado: testes passam (test_app, test_engine, test_rec, test_ui, test_skin) e **a skin 0 e identica a 1.0 pixel a pixel**
(`host/golden_skin0.md5` = hash dos 40 quadros que `test_ui` gera; o Makefile confere no fim: "SKIN 0 IDENTICA").
Se mexer em desenho e esse teste falhar na skin 0, voce quebrou a versao original. So regenere o golden se a mudanca visual na skin 0 for INTENCIONAL.
`make host` completo leva ~8 min (ASAN+UBSAN, sobretudo test_rec). Para iterar rapido: `REC_QUICK=1 make host` ou compile so o teste que precisa.

### 16.1 O que e uma skin (core/skin.h, core/skin.c)
`Skin` = cores (bg panel panel2 grid dot white grey green lime yell amber red soft off), `art_bg/art_mesh` e `ink[7]` (tintas da arte),
`font` (FONT_STD / FONT_BOLD / FONT_TYPE), `lower` (tudo em minusculas), `mask` (matriz de pontos VFD), `light` (fundo claro),
`lab[LB_COUNT]` (rotulos renomeados), `card[30]` (nomes), `rank[7]` (legenda sob o emblema), `emblems` (30 emblemas).
- `g_skin` = skin ativa. `K_BG, K_WHITE...` agora sao macros de `g_skin->...` (draw.h inclui skin.h). `ui_draw` chama `skin_set(a->skin)` no inicio de cada quadro.
- `skin_count()`, `skin_set(i)` (fora da faixa = 0), `skin_index()`, `skin_name(i)`, `skin_lab(LB_x)`, `skin_demon_name(d,buf,n)`, `skin_rank_name(r)`, `skin_sigil(d)`.
- Papeis das cores (nao sao "cor literal"): WHITE = texto forte, GREY = texto secundario, GREEN = acento principal (PL, sliders, START), LIME = destaque do sigilo,
  YELL/AMBER/RED = vumetro/alertas, SOFT = 4a cor dos cartoes, OFF = fundo de botao apagado.
- `dimc(c,f)` (draw.c) substitui `mulc` em ui/draw: skin escura = escurece; skin clara (`light`) = mistura com o fundo (o dobro de presenca). Skin 0 identica.
- `art.c`: tabelas originais ficam; `sk(Col)` traduz as 7 cores originais para as tintas da skin; fundo/malha vem da skin; o "nucleo quase branco" (hot) some em skin clara;
  LUT da abertura e refeita quando a skin muda.
- `draw.c`: `glyph()` ganhou minusculas 5x8 (`font_lc`) e a fonte "gorda" (cada ponto +1 px a direita se sc>=2 e +1 px para baixo). `vfd_mask` nao faz nada se `mask`=0.
- Rotulos trocaveis (`LB_*`): abas, START/STOP, REC, PLAYING/STOPPED, MUTATE/SUMMON/EDIT, BURST/MUTE, VOLUME/GAIN/LEVEL. Os da tela SET e da aba WAV (PLAY/RENAME/...) NAO trocam (so a fonte).
- Nomes: na skin 0 = nomes goetia originais. Nas outras, `card[d]` com no maximo 9 letras (cabem no card). Painel do sigilo, titulo e lista de cards usam `skin_demon_name`.
  (Antes o painel do sigilo vazava "ASMODEUS/KING" nas skins novas: corrigido; o teste confere.)

### 16.2 As skins (DADOS prontos; tudo ORIGINAL, sem personagem nem nome de terceiros — secao 12)
- 0 `ORIGINAL`: 1.0. NAO MEXER.
- 1 `LAZY CAT`: papel creme + laranja + tracos escuros, fonte gorda, sem mascara. Rotulos: PURR/CARDS/TAPES/SET, WAKE/NAP, AWAKE/ASLEEP, STIR/POUNCE/TWEAK, ZOOM/SHH.
  30 nomes de soneca e comida (NAP, SIESTA, KIBBLE, FISHBONE... LAZYDAY). Legendas: DOZING...CHAOS.
- 2 `DREAM DOG`: azul-ceu + branco + vermelho, maquina de escrever (minusculas), sem mascara. Rotulos: dream/cards/tapes/set, play/rest, stir/fetch/tweak, dash/hush.
  30 nomes de pipa e casinha (kennel, kite, bone... postcard). Legendas: quiet...stormy.
- `APP_N_SKINS` = 3. `a->skin` ja e salvo em settings.dat (etapa 1). AINDA NAO HA botao na tela SET para escolher (etapa 3).

### 16.3 Emblemas proprios no lugar dos sigilos (pedido do usuario: "mude os simbolos pros temas respectivos")
- `host/make_emblems.py` GERA `core/emblems.c` (nao edite o .c a mao): `python3 host/make_emblems.py` e, para ver uma folha de conferencia, `--sheet arq.png` (precisa PIL).
  Cada emblema e arte de traco no MESMO formato dos sigilos (`goetia_demon_t`, x -14..14, y -19..17, y para baixo; segmentos "m" = cor de destaque; nos = pontos).
  30 de gato (zzz, sol, rosto de gato, tigela, espinha de peixe, garrafa de leite, peixe, biscoito, pizza, rosquinha, panqueca, caneca, manta, almofada, janela com sol,
  bigodes, rede, despertador, gato espreguicando, chiado, balao, rosnado, pata, lua+estrela, rosto dormindo, barriga, rabo, rato, gato "pao") e 30 de cachorro
  (portao, pipa, osso, bola+graveto, cabeca sonhando, vento, poca, latido, uivo, biscoito-coracao, lua, nuvem, travesseiro, casinha, telhado, estrela, balao de pensamento,
  apito, carta, tinteiro+pena, predios, laco, cachorro deitado, cachorro abanando, focinho, pegadas, mato+flor, notas, por do sol, cartao postal).
  Todos genericos; nada de personagem reconhecivel.
- `skin_sigil(d)` devolve o emblema da skin ou o sigilo original; `ui.c` usa em `draw_demon` e `page_cards`.
- O teste confere: 30 emblemas por skin, dentro da caixa (|x|<=16, y -21..19), nenhum repetido. Se editar o gerador, rode `python3 host/make_emblems.py` e `make host`.
- Os cards sao pequenos (~1,1 px por unidade): detalhes menores que ~3 unidades somem. Olhe a folha antes de adicionar detalhe.

### 16.4 Testes novos
- `host/test_skin.c`: dados (rotulos <=10 letras, nomes <=9, sem repeticao, so letras, sem reaproveitar nome original, **lista de palavras proibidas**:
  garfield snoopy odie woodstock peanuts charlie lasanha lasagna monday "jon " nermal pooky schulz davis), emblemas, quadros em 760/860/920 com as 3 skins
  (precisam ser diferentes) e gera `build/skinN_*.ppm` (1_stopped, 2_playing, 4_edit1, 5_cards, 6_wav, 7_set, 0_intro) para olhar. Converter com PIL.
- `host/golden_skin0.md5` + linha no Makefile (ver acima).

### 16.5 Cuidados / pendencias
- Conferi visualmente playing e cards nas 3 skins. NAO conferi com olho a aba WAV, SET, EDIT e a abertura nas skins novas (so rodam sem erro): olhar na Etapa 3.
- Possiveis ajustes finos da Etapa 3: contraste de textos pequenos em fundo claro, cor do cartao selecionado (rosado) nas skins claras, abertura (texto "NOISE INSTRUMENT"/"MOBILE" nao muda por skin).
- Fonte maquina de escrever: so minusculas simples (sem serifa de verdade); a "gorda" e um engrossamento simples. Se o usuario quiser mais cara de quadrinho/maquina, e aqui (`glyph`).
- Ainda NAO mexido: tela SET (botao SMOOTH continua la), rotulo do formato no REC, Android (jni/Java/CMake: precisa incluir `core/skin.c`, `core/emblems.c`,
  `core/resamp.c`, `core/mp3dec.c`, `core/shine/*.c`, `-Icore/shine`, `-fsigned-char`; o CMake usa GLOB so de `core/*.c`, entao skin/emblems/resamp/mp3dec ja entram, mas `core/shine/*.c` NAO).

## 17. MUDANCA DE RUMO (sessao 3, depois da Etapa 2) — LEIA ANTES DE CONTINUAR
O usuario DESCARTOU as skins gato e cachorro e **tirou-as dos planos**. Agora e **UM SO TEMA: ANTIMUSICA**, em **preto e branco**, com "fotos posterizadas de artes".
Pedido (resumido): base = "o simbolo que eu mandei" (**NAO CHEGOU nesta sessao: pedir de novo**); referencias: harsh noise, noise wall, Luigi Russolo e intonarumori,
DST Noise, Cadaver de Anao, Flores Mortas, Me Desculpe, Masher, Test, bandas de grindcore, noisecore e harsh noise. **Nada de nomes genericos**: nomes de bandas,
musicas e projetos da cena underground brasileira e internacional. Links dados: floresmortas.bandcamp.com, domnoise.bandcamp.com, cadverdeanao.bandcamp.com/album/cad-ver-de-an-o-split-masher.
Pediu: continuar com backups + handoff e **artes mostrando como vai ficar** (feito: docs/mockups/*.png).
Antes disso o usuario tambem pediu emblemas do Garfield e do Snoopy: **RECUSADO de novo** (secao 12). Nao reverter.

### 17.1 Decisoes e limites (honestidade)
- Nomes de bandas/faixas como TEXTO de rotulo: ok. **NAO reproduzir capas de album** (nem posterizadas): as "fotos posterizadas" sao ARTES ORIGINAIS geradas por codigo
  (cone de alto-falante, estatica, forma de onda, espectrograma, rachaduras, retícula de meio-tom, codigo de barras, glitch, hachura, moire, fita) + um desenho proprio do
  intonarumori (caixa com corneta e manivela; objeto historico de Russolo, 1913) posterizado em 3 tons. Se o usuario mandar arte PROPRIA (dele), pode ser posterizada.
- Nomes verificados nas paginas do Bandcamp (WebFetch): Cadaver de Anao x Masher: Abutre, Foi Mal, Familia Desorganizada Brasileira, Morte ao Cis, Da Existencia Nao Resta Nada,
  Playboy Otario, No Piratebay Nois Confia, Conceito de Amar, Ciclo Odioso, Jaraguá Against Imperialismo; Masher: It's Your Turn, Why Wait?, Mundo Moderno, Disobey, Sem Anistia!!,
  Envergonhado, We Love Noise!!, e covers de Desnutricao ("Querendo Anarquia"), Abuso Sonoro ("Sangue e Destruicao"), Agathocles, Disrupt, Sarcasm. Flores Mortas (Sao Paulo):
  Malignant and Repulsive Religion (split com D.O.M.), Impotencia, Luto, aversao aos meus semelhantes, "Follow your leader, fascist barstard". D.O.M. (Itapevi; "Diariamente Obrigacao
  Maltrata"): Covarde e Cruel, Talvez Humanos, Ritus Of Obduco, Isolated Within My Own Being etc. Busca achou tambem Cadu Tenorio (noise brasileiro). "DST Noise", "Me Desculpe" e
  "Test" foram citados PELO USUARIO e NAO foram verificados por mim: usar como ele escreveu.
- Cards: no maximo 9 letras (cabem 9 no card). Rascunho dos 30 (host/antimusica_skin_draft.txt): RUSSOLO, RUMORI, MERZBOW, MASONNA, WOLF EYES, PRURIENT, GEROGERI, SUTCLIFFE, NAPALM D.,
  CARCASS, REPULSION, B. TRUTH, DISRUPT, SARCASM, AGATHOCL., DST NOISE, CAD.ANAO, FL.MORTAS, DESCULPE, MASHER, TEST, D.O.M., CADU TEN., ABUTRE, LUTO, FOI MAL, DISOBEY, IMPOTENC.,
  DESNUTRI., ABUSO SON. (os internacionais Merzbow, Masonna, Wolf Eyes, Prurient, Gerogerigegege, Sutcliffe Jugend, Napalm Death, Carcass, Repulsion, Brutal Truth sao bandas reais; conferir
  grafia com o usuario). **O APP FICA EM INGLES (pedido do usuario)**; so os nomes de bandas/faixas ficam como sao. Rotulos: WALL/CARDS/TAPES/SET, START/STOP, NOISE/SILENCE, CORRODE/CHAOS/EDIT >, BURST/MUTE, VOLUME/GAIN/LEVEL. Legendas: HUM DRONE STATIC HARSH WALL NOISECORE GRIND.
- Paleta: preto/branco/cinzas puros, fonte gorda (FONT_BOLD), mascara de pontos ligada (vira meio-tom). Em preto e branco puro NAO ha vermelho: REC/alerta so por inversao/piscar.

### 17.2 Problema achado no mockup (a corrigir na implementacao)
Como `green` = branco, o texto de botoes cheios (START/STOP) que usa K_WHITE fica branco sobre branco. Precisa de um campo na Skin (ex.: `on_accent`) = cor do texto sobre fundo de acento
(skin 0: K_WHITE; ANTIMUSICA: preto). Checar tambem textos sobre `K_RED`/`K_AMBER` cheios (MUTE ligado etc.). Ver docs/mockups/playing.png.

### 17.3 O que existe agora
- `docs/mockups/{playing,cards,wav,set,edit,sheet}.png`: motor REAL renderizado com a paleta/nomes/rotulos da ANTIMUSICA + artes compostas por cima (so mockup; as artes NAO estao no app).
  Ferramentas: `host/mock.c` (inclui core/ui.c; precisa de uma copia do projeto com a skin ANTIMUSICA em core/skin.c e `skin_index()!=1` nos desenhos de sigilo — ver rascunho),
  `host/mock_art.py` (gera as artes posterizadas), `host/antimusica_skin_draft.txt` (dados da skin).
- O codigo em `core/` ainda tem as skins gato/cachorro + emblems.c (vetoriais) da Etapa 2. NADA do rumo novo foi implementado em core/ ainda.

### 17.4 Plano revisado (a partir daqui; ainda 5 etapas da rodada, a 3 mudou)
3. Implementar ANTIMUSICA no lugar de gato/cachorro: apagar `emblems.c`/`make_emblems.py`; emblemas viram BITMAPS 1-bit/3-tons (cards ~59x117 e painel grande ~96x96) gerados por script
   (`host/make_art.py` -> `core/artdata.c`), desenhados em `page_cards`/`draw_demon`; campo `on_accent`; `APP_N_SKINS` = 2; testes (`test_skin`, golden da skin 0) atualizados.
   Remover SMOOTH; tela SET nova (skin, formato WAV/MP3, kbps, bits, taxa); rotulo do formato no REC.
4. Casca Android (JNI/Java/CMake com Shine+minimp3, renomear, MediaStore audio/mpeg).
5. Testes finais, README, HANDOFF, zip.

(Nota final da sessao 3: mockups refeitos em INGLES, com o texto do botao START/STOP corrigido so no mockup; a correcao real = campo `on_accent`, ver 17.2.)

## 18. REGRAS DE NOMES E SIMBOLO (sessao 3, ultimas mensagens do usuario) — SUBSTITUEM os nomes de 17.1
- **Cards (30 nomes): SO projetos de GRIND e NOISE (harsh noise) de SP e do ABC paulista. NADA de punk nem hardcore. Nada internacional.** (Os nomes internacionais da 1a versao do mockup foram retirados.)
- **O app fica em INGLES** (rotulos); so os nomes de bandas/faixas ficam como sao.
- Verificado por mim (Bandcamp / Spirit of Metal / Vice): Flores Mortas (Sao Paulo), Masher (Sao Paulo), Cadaver de Anao (SP, cidade nao informada), Rot (Sao Paulo, grindcore, desde 1990;
  albuns Cruel Face of Life, Socially Conform, Sociopathic Behaviour, A Long Cold Stare, Nowhere, Organic), D.O.M. (**Itapevi** = Grande SP, NAO e a capital nem o ABC: o usuario mesmo mandou o link,
  mas CONFIRMAR se mantem). Citados SO pelo usuario (nao verificados): DST Noise, Me Desculpe, Test. Achados pela Vice mas descartados por serem grind/punk misturado ou sem confirmar: Hutt (SP),
  Rattu Morto (SP), Brigada do Odio e Nada (ABC) — **perguntar ao usuario se sao grind/noise** antes de usar. **Ainda NAO ha nenhum nome do ABC confirmado: PEDIR nomes ao usuario.**
- Lista atual dos 30 cards (rascunho, 9 letras no maximo; faixas/albuns dos projetos acima): FL.MORTAS, MASHER, CAD.ANAO, D.O.M., ROT, DST NOISE, DESCULPE, TEST, ABUTRE, FOI MAL, KARBURAR, PLAYBOY,
  CICLO, JARAGUA, MUNDO M., ENVERGON., SEM ANIST, BONDADE, WHY WAIT?, DISOBEY, LUTO, IMPOTENC., AVERSAO, MALIGNANT, CRUELFACE, SOCIALLY, NOWHERE, ORGANIC, COVARDE, RITUS.
  (Faixas: Cadaver de Anao = Abutre, Foi Mal, Na Intencao de Karburar um Kunk, Playboy Otario, Ciclo Odioso, Jaragua Against Imperialismo; Masher = Mundo Moderno, Envergonhado, Sem Anistia, Bondade, Why Wait?, Disobey;
  Flores Mortas = Luto, Impotencia, aversao aos meus semelhantes, Malignant and Repulsive Religion; D.O.M. = Covarde e Cruel, Ritus Of Obduco.)
- **Simbolo**: o usuario mandou 6 imagens de referencia (logo do Cadaver de Anao, logo pingando preto, o SIMBOLO branco = circulo pingando com nota musical e um X por cima, capa D.O.M. harsh noise wall,
  capa com personagem de anime, capa de ondas em preto e branco do tipo Merzbow). Sao ARTES/LOGOS de terceiros: eu NAO reproduzo nem trago para o app. Fiz um simbolo PROPRIO no mesmo espirito
  (`symbol()` em host/mock_art.py: circulo pingando + notas + X) para o painel grande e para o icone. **Se o simbolo for do proprio usuario (projeto dele), ele pode mandar o arquivo e ai e posterizado e usado exatamente.** Perguntar.
- Mockup atual: docs/mockups/sheet.png (4 telas), playing/cards/wav/set/edit.png, symbol.png (simbolo grande). Falta o usuario APROVAR antes de implementar a Etapa 3 (ver 17.4).

## 19. NOMES DOS CARDS — VERSAO ATUAL (substitui a lista de 18; pedido: "o maximo de reffs serem Flores Mortas, Cadaver de Anao, DST, Masher, Test, Me Desculpe")
Sai Rot e sai D.O.M. (nao estao entre os 6 pedidos). Todos de SP (confirmados no Bandcamp, exceto DST e Me Desculpe):
- **Flores Mortas** (SP): FL.MORTAS, LUTO, IMPOTENC.(Impotencia), AVERSAO (aversao aos meus semelhantes), MALIGNANT (Malignant and Repulsive Religion), NIHIL (Nihil scum shit).
- **Cadaver de Anao** (SP): CAD.ANAO, ABUTRE, FOI MAL, KARBURAR (Na Intencao de Karburar um Kunk), PLAYBOY (Playboy Otario), CICLO (Ciclo Odioso), JARAGUA (Jaragua Against Imperialismo), QUEIMANDO (bootleg Queimando um ao vivo no Verde/USP).
- **Masher** (SP): MASHER, MUNDO M., ENVERGON., SEM ANIST, BONDADE, DISOBEY, WHY WAIT?.
- **Test** (SP, dupla de death grind; testgrind.bandcamp.com; titulos: Carne Humana EP, M' Boi Mirim EP, Balao de Azar, Espécies, Eureka, Derrama Outro, O Jogo Humano, Disco Normal, Sem Esperancas, Arabe Macabre, Jesus Doom, GoaTesT, faixa "Erro"):
  TEST, CARNE H., M'BOI M., BALAO, ESPECIES, EUREKA, ERRO.
- **DST NOISE** e **DESCULPE** (Me Desculpe): so o nome do projeto; NAO achei pagina/faixas (busca falhou e a WebFetch so abre links dados pelo usuario ou achados em busca). **PEDIR ao usuario os links/titulos** para dar mais cards a eles.
- Nada do ABC confirmado ainda. Rascunho completo em host/antimusica_skin_draft.txt. Mockup: docs/mockups/sheet.png e cards2x.png.

## 20. NOMES APROVADOS (substitui a lista de 19)
Usuario: manter ROT e D.O.M. como referencias tambem; gostou dos nomes. Lista (30): FL.MORTAS, LUTO, IMPOTENC., AVERSAO, MALIGNANT, NIHIL, CAD.ANAO, ABUTRE, FOI MAL, KARBURAR, PLAYBOY, JARAGUA, MASHER, MUNDO M., ENVERGON., SEM ANIST, DISOBEY, TEST, CARNE H., M'BOI M., ESPECIES, EUREKA, DST NOISE, DESCULPE, ROT, CRUELFACE, NOWHERE, D.O.M., COVARDE, RITUS.
Sairam para abrir espaco (escolha do assistente): CICLO, QUEIMANDO, BONDADE, WHY WAIT?, BALAO, ERRO.
D.O.M. e de Itapevi (Grande SP): usuario confirmou que fica. Os mockups em docs/mockups ainda mostram a lista antiga.

## 21. ETAPA 3 FEITA
ANTIMUSICA em core (artes em core/artdata.c via host/make_art.py; gato/cachorro e emblems removidos), SMOOTH fora, SET com formato/kbps/bits/taxa,
rotulo no REC, tema fixado em jni.c, golden regenerado (mudanca intencional). test_app/engine/ui/skin OK (sem sanitizers; test_rec nao re-rodado).
CMake ja inclui Shine (-fsigned-char).
FALTA (etapa 4): Java: renomear sem ".wav" fixo, MediaStore audio/mpeg, share; android-check/run.sh. Etapa 5: README, testes finais.
Pedido novo: usar as referencias (bandas) para artes, SONS e nomes. Artes/sons originais, sem copiar capas/logos nem samplear.
Sons dos 30 cards ainda sao os originais: proposta = presets proprios por banda no tema ANTIMUSICA (confirmar, pois antes ele pediu som identico).

## 22. Artes v2
Usuario mandou 8 imagens (capas de Flores Mortas/Cadaver/Masher/D.O.M. + desenho branco em fundo preto) como referencia. host/scenes.py = artes ORIGINAIS no clima (cards 0..16); nada copiado.
Pendente: perguntar se o desenho branco e dele (se for, usar exatamente); sons novos por banda (aguarda resposta).

## 23. Artes v3 + Android MP3
Flor refeita (usuario: parecia coqueiro); cards 18..29 no mesmo estilo (0..17 aprovados). Java: renomear/compartilhar/MediaStore aceitam MP3. run.sh com Shine.
Testes app/ui/skin/engine/rec(quick)+golden OK; Java compila contra stubs. Build real so no GitHub (nao verificado). Falta: README citar MP3/tema.

## 24. Artes v4 + fonte punk (sessao 4)
Usuario achou cards repetidos (dom/eureka, masher/mundo m/disobey, flores mortas/malignant...). Auditoria: 18 dos 30 cards dividiam gerador (12 grupos). Agora `host/scenes.py` tem 30 cenas
DIFERENTES (uma por card), cada uma com ref numa capa/titulo: ver `docs/REFS_DOS_CARDS.md`. ENVERGON. (rabisco) ficou como estava (aprovado). TEST agora e carta de ajuste + onda.
- Animacao (usuario escolheu "2"): 3 quadros por card (`ART_FRAMES` em skin.h; quadro 0 limpo, 1 e 2 com faixas deslocadas e outro granulado). `art_tiles` agora guarda TONS 0/1/2
  (nao mais 0..255) na ordem card, quadro, y, x; `blit_tone` em ui.c. Parado = quadro 0. Tocando: card ativo falha rapido (mais com o volume), os outros de vez em quando.
- Fonte: `FONT_PUNK` (draw.c, gerada por `host/make_font.py`), usada pela ANTIMUSICA. Skin 0 intacta (golden confere: SKIN 0 IDENTICA).
- `host/shot_skin.c` = capturas do tema ANTIMUSICA (docs/mockups/app_*_v4.png). `python3 host/make_art.py folha.png 0` gera a folha de conferencia.
- Testes: app/engine/skin/ui OK, rec quick OK (engine precisa rodar da RAIZ: grava em ./build). Android/Gradle continua nao verificado.
- PENDENTE: artista **mjcdn** (so a parte noise): usuario mandou 3 links do YouTube (nao abrem daqui) e vai mandar o material. Sao 30 cards fixos: decidir quais saem.
  O painel grande da tela WALL ainda mostra o simbolo unico (art_symbol), nao a arte do card.

## 25. Nomes completos e nomes dos cards (sessao 5)
- `skin_demon_name` (ANTIMUSICA) = nome completo; telas grandes viram letreiro (`textmarq`). `skin_short_name` = nome curto (ate 10 letras) nos cards e no painel do osciloscopio (sem acento).
- Acentos do portugues em `textfit` (UTF-8, so C3 xx). Cards: mesma grade 6x5, nome com o dobro da altura (`texttall`). O usuario NAO quer cards maiores, so o nome.
- Grafias conferidas na web: Test (titulos), Jaraguá Against Imperialismo, Foi Mal, Envergonhado, CADAVER DE ANÃO (como no Bandcamp). As demais vieram deste handoff.
- PENDENTE: mistura dinamica de artes antigas + novas, sem repetir. Foi feita em OUTRA conversa e NAO esta no zip v4 (as artes antigas tambem nao). Pedir o zip mais novo.
