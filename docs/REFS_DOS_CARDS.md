# Referencia de cada card (artes v4)

Todas as artes sao ORIGINAIS (desenhadas por codigo em `host/scenes.py`); as capas so servem de referencia de clima/motivo.
Cada card tem 3 quadros (limpo + 2 "falhando"), que alternam enquanto o som toca. Gerar de novo: `python3 host/make_art.py`.

| # | Card | O que desenha | De onde vem a ref |
|---|------|---------------|-------------------|
| 0 | FL.MORTAS | rosa murcha, petalas no chao | nome do projeto (flor morta) |
| 1 | LUTO | cara de bicho estourada em xerox, olhos fundos | capa "Luto" (foto em alto contraste, manchas) |
| 2 | IMPOTENC. | mao mole com os dedos pendurados, em rabisco branco | ideia de rabisco do ENVERGON + titulo "Impotencia" |
| 3 | AVERSAO | parede de azulejo com janela basculante | capa "Flores Mortas" (banheiro, janela de vidro canelado) |
| 4 | MALIGNANT | bebe chorando no cueiro e cruz ortodoxa de tres travessas, caveirinhas nos cantos | capa do split "Malignant and Repulsive Religion" |
| 5 | NIHIL | moldura de A circulado, notas e flocos + figura encapuzada | capa "Follow Your Leader" (borda de simbolos) |
| 6 | CAD.ANAO | colagem rasgada: escada com gente sentada, caveira, A circulado | capa "ao vivo no Espaco Verde / filosofia USP" |
| 7 | ABUTRE | abutre de asas abertas | faixa "Abutre" |
| 8 | FOI MAL | massa de logo pingando + bonequinho dando de ombros | logo pingando do Cadaver de Anao + titulo |
| 9 | KARBURAR | cigarro aceso e fumaca em espiral | titulo "Na Intencao de Karburar um Kunk" |
| 10 | PLAYBOY | rosto com oculos escuros, topete, corrente, charuto, meio-tom | titulo "Playboy Otario" (nada de coelhinho: marca registrada) |
| 11 | JARAGUA | cocar de penas, pico do Jaragua com antena, torre de energia, respingo | capa "Jaragua Against Imperialismo" (indio, torres, cidade, respingo) |
| 12 | MASHER | vagao pegando fogo, fumaca preta, trilhos | capa do split Masher x Cadaver de Anao (trem queimando) |
| 13 | MUNDO M. | fabrica, chamines, fumaca grossa, engrenagem | titulo "Mundo Moderno" |
| 14 | ENVERGON. | rabisco de riscos brancos | o rabisco aprovado (nao mexi) |
| 15 | SEM ANIST | punho fechado, correntes partidas, raios | titulo "Sem Anistia!!" |
| 16 | DISOBEY | arame farpado cortando o quadro | titulo "Disobey" |
| 17 | TEST | carta de ajuste de TV (barras + alvo) cortada por uma onda de audio | nome "Test" (antes so tinha a onda) |
| 18 | CARNE H. | ganchos de acougue com costelas penduradas | EP "Carne Humana" |
| 19 | M'BOI M. | morro de casinhas empilhadas, caixa d'agua, fios | EP "M' Boi Mirim" (bairro da periferia de SP) |
| 20 | ESPECIES | besouro espetado em prancha de colecionador | titulo "Especies" |
| 21 | EUREKA | lampada estourando, raios e cacos | titulo "Eureka" |
| 22 | DST NOISE | pedal de noise com botoes, cabos embolados, raio | harsh noise (equipamento) |
| 23 | DESCULPE | olho enorme chorando | "Me Desculpe" + as lagrimas do bebe da capa Malignant |
| 24 | ROT | caveira apodrecendo (metade corroida), moscas, terra | nome "Rot" |
| 25 | CRUELFACE | rosto rachado, olhos e boca costurados | album "Cruel Face of Life" |
| 26 | NOWHERE | estrada vazia ate o horizonte, placa em branco | album "Nowhere" |
| 27 | D.O.M. | cabeca de reptiliano de olhos grandes e raios | capa "Protocolo Antirreptiliano" |
| 28 | COVARDE | touca ninja amassada sobre fundo de marcas repetidas | capa "Odio Puro" (balaclava com texto repetido) |
| 29 | RITUS | gorila com guitarra na diagonal | capa "Monkey vs Monkey" (gorilas e guitarras) |

Obs.: os cards de D.O.M. (27, 28, 29) usam as 3 capas que o usuario mandou, mas as faixas se chamam outra coisa; trocar de lugar e so mudar a ordem em `SCENES`.

## Fonte
`FONT_PUNK` (core/draw.c, gerada por `host/make_font.py`): letras e numeros 5x7 angulares, cantos de vidro quebrado, mais gordas. So a skin ANTIMUSICA usa; a skin 0 continua identica.
Os dialogos do Android (aviso de volume, renomear) ainda usam a fonte do sistema.
