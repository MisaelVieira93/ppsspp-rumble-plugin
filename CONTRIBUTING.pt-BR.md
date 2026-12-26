# Como contribuir

*[Read in English](CONTRIBUTING.md)*

Há duas formas de ajudar:

- **Regras de vibração para um jogo** (um arquivo de texto, sem programação):
  enviadas por **e-mail** e publicadas no archive.org. Veja abaixo.
- **Melhorias no código do plugin**: enviadas como **pull requests** aqui no
  GitHub. Veja [Contribuindo com código](#contribuindo-com-código).

# Adicionando vibração a um jogo

Cada jogo é um arquivo de texto: `PSP/PLUGINS/rumble/rules/<ID>.ini`, com o
ID escrito sem o traço (`ULUS-10041` → `ULUS10041.ini`). O plugin escolhe o
arquivo pelo ID do disco. Comece a partir do `rules/TEMPLATE.ini`, que vem com
o plugin.

Não é preciso compilar nada: instale o plugin de uma release, coloque o seu
arquivo de regras em `PSP/PLUGINS/rumble/rules/` e edite com o jogo aberto
(ele é relido a cada segundo). Este mesmo guia vem no zip da release, como
`COMO-CONTRIBUIR.txt`.

## 1. Encontre os valores

Você precisa do endereço de cada valor que deve causar vibração: vida, balas
no pente, dano no veículo...

**Pelos códigos CWCheat** (o jeito mais fácil). Sites de cheats listam os
códigos por ID do jogo. Os endereços do CWCheat contam a partir de
`0x08800000`:

- `_L 0x2AAAAAAA 0xVVVVVVVV` (escrita de 32 bits) → endereço
  `0x08800000 + AAAAAAA`.
- `_L 0x1AAAAAAA ...` (16 bits) e `_L 0x0AAAAAAA ...` (8 bits) funcionam igual.
- Códigos de ponteiro: `_L 0x6AAAAAAA 0xVVVVVVVV` + `_L 0x000T0001 0xOOOOOOOO`
  significam "leia o ponteiro em `0x08800000 + AAAAAAA` e escreva em
  ponteiro + `OOOOOOOO`". Numa regra, isso vira
  `address = 0x08800000 + AAAAAAA` e `offsets = 0xOOOOOOOO`.

Exemplo do GTA VCS (Europa): o *Infinite Health* é `_L 0x603C8530 0x42C80000`
/ `_L 0x00020001 0x000004E4`, então a vida é `address = 0x08BC8530`,
`offsets = 0x4E4`, `type = float`.

Prefira ponteiros a endereços fixos: em muitos jogos o personagem fica numa
memória alocada durante o jogo e muda de lugar a cada sessão.

**Procurando na memória.** O depurador do PPSSPP (programa próprio) procura um
valor e acompanha as mudanças dele. Procure a sua munição, atire, procure o
novo valor e repita.

## 2. Escreva as regras

```ini
[rule]
name = pistola
address = 0x08BC8530       ; endereço fixo, ou o começo de uma cadeia de ponteiros
offsets = 0x5D4            ; opcional; vários = vários passos de ponteiro
type = s32                 ; u8 s8 u16 s16 u32 s32 float
trigger = decrease         ; decrease increase change nonzero above below level
motor = weak               ; strong weak both
strength = 80              ; % (ou scale = % por unidade de mudança)
max_delta = 1              ; ignora saltos maiores (recarga, carregamento)
frames = 3                 ; quanto tempo um gatilho vibra
settle_frames = 0          ; espera desta regra quando o endereço aparece
```

Todas as chaves, por assunto:

**Onde fica o valor**

| Chave | Significado |
| --- | --- |
| `address`, `offsets` | Onde fica o valor. Com `offsets`, `address` guarda um ponteiro; cada offset, menos o último, é mais um passo de ponteiro. |
| `type` | Tamanho e tipo do valor. |

**Quando dispara**

| Chave | Significado |
| --- | --- |
| `trigger` | `decrease`/`increase`/`change` disparam quando o valor muda pelo menos `min_delta` (e no máximo `max_delta`, se houver). `nonzero`, `above`, `below` (com `threshold`) vibram enquanto valerem. `level` (plugin 1.6.4 ou mais novo) usa o próprio valor como força, veja [abaixo](#quando-o-valor-já-é-a-força-trigger--level). |
| `min_delta`, `max_delta` | Menor e maior mudança que contam. |
| `ignore_below` | Gatilhos de mudança: ignora mudanças que começam abaixo deste valor (ex.: carro pegando fogo perdendo lataria sozinho). |
| `ignore_above` | Plugin 1.6.0 ou mais novo. Gatilhos de mudança: ignora mudanças que começam acima deste valor (ex.: roda voltando do ar, em 1,0). |
| `ignore_new_below` | Plugin 1.6.0 ou mais novo. Não vibra quando o valor novo fica abaixo deste, por exemplo `1` para um slot de arma que esvazia não vibrar. |
| `repeat_frames` | Plugin 1.6.0 ou mais novo. A regra só dispara quando o disparo anterior dela foi há no máximo esse número de quadros, então o primeiro tiro de uma sequência não dispara. Serve, por exemplo, para somar o motor fraco a partir do segundo tiro seguido de uma escopeta. |
| `group` | Plugin 1.6.0 ou mais novo. Um nome comum a várias regras: quando duas ou mais disparam no mesmo quadro, nenhuma vibra. Serve, por exemplo, para o cheat de armas, que enche todos os slots de uma vez, não vibrar. |

**Força**

| Chave | Significado |
| --- | --- |
| `motor` | `strong` = motor esquerdo/grande, `weak` = direito/pequeno, `both` = os dois. |
| `strength` | Força fixa, em %. |
| `scale` | No lugar de `strength`: % por unidade de mudança (10 de dano × `scale = 3` = 30%). Com `trigger = level`: % por unidade do valor. |
| `min_strength` | Com `scale`: a força mínima de um gatilho, em %, para mudanças pequenas ainda serem sentidas. |
| `max_strength` | A força máxima desta regra, em %. No `[main]`, vale como teto para todas as regras. |

**Duração e espera**

| Chave | Significado |
| --- | --- |
| `frames` | Duração de um gatilho, em quadros (60 = 1 s). Com `trigger = level`: quanto a vibração continua quando o valor para de mudar. |
| `delay_frames` | Plugin 1.6.0 ou mais novo. Gatilhos de mudança: a vibração começa este número de quadros (1/60 s) depois do gatilho, ex.: granada que explode 2 s depois de jogada. |
| `cancel_address`, `cancel_offsets`, `cancel_type` | Plugin 1.6.0 ou mais novo. Com `delay_frames`: a vibração é cancelada se este valor mudar entre o gatilho e a vibração, ex.: vida que sobe ao entrar numa ambulância. |
| `settle_frames` | Quando o endereço aparece ou muda (início, carregar save, veículo novo), só observa por esse tempo antes de reagir. Valores indo no sentido "contrário" (subindo, numa regra `decrease`) recomeçam a espera. Padrão: o do `[main]`. |

**Condições (a regra só vale enquanto...)**

| Chave | Significado |
| --- | --- |
| `if_address`, `if_offsets`, `if_type`, `if_mask` | Condição opcional: a regra só vale enquanto este valor não for zero (ou enquanto `valor & if_mask` não for zero). Exemplo: "o jogador está num veículo". |
| `if_value` | Plugin 1.6.0 ou mais novo. Junto com a condição acima: a regra só vale enquanto o valor (depois do `if_mask`, se houver) for um destes, por exemplo `33, 32`, ou nenhum deles com `!`, por exemplo `!30, 31`. Serve, por exemplo, para diferenciar as armas. |
| `if_abs_above` | Plugin 1.6.0 ou mais novo. Junto com a condição acima: a regra só vale enquanto o valor absoluto (lido como `if_type`) for maior que este, por exemplo uma roda girando em qualquer sentido. |
| `if_abs_below` | Plugin 1.6.0 ou mais novo. Como `if_abs_above`, mas vale quando o valor (ou o tamanho do vetor) é menor. |
| `if_vector` | Plugin 1.6.0 ou mais novo. `2` ou `3`: com `if_abs_above`, compara o comprimento de 2 ou 3 floats seguidos no endereço da condição, por exemplo um vetor de velocidade. |
| `if_minus_address`, `if_minus_offsets` | Plugin 1.6.0 ou mais novo. Com `if_vector`: usa a diferença até este segundo vetor, ou seja, a distância entre dois pontos (ex.: explosão e jogador). |
| `if_track` | Plugin 1.6.0 ou mais novo. `1` = continua seguindo o valor enquanto a condição `if_` está desligada, para contar uma mudança no mesmo quadro em que a condição liga. |
| `if2_address`, `if2_offsets`, `if2_type`, `if2_mask`, `if2_value`, `if2_abs_above`, `if2_vector` | Plugin 1.6.0 ou mais novo. Segunda condição, com as mesmas chaves do `if_*`. A regra só roda quando as duas valem (ex.: carro andando e não é moto). |
| `if3_address`, `if3_offsets`, ... | Plugin 1.6.3 ou mais novo. Terceira condição, com as mesmas chaves do `if2_*`. A regra só roda quando todas valem. |

**Outras**

| Chave | Significado |
| --- | --- |
| `enabled` | `0` desliga a regra. |
| `version` | Plugin 1.5.0 ou mais novo. Só para estas versões do disco (`DISC_VERSION` no `PARAM.SFO`, mostrada no log): `3.00`, `1.05, 2.00`, ou `!3.00` para todas menos a 3.00. Também vale em `[patch]`. |

As chaves do `[main]` estão explicadas no `TEMPLATE.ini`.

**Limites** (plugin 1.6.4): 160 regras e 96 KB por arquivo, 3 condições por
regra, 8 valores numa lista do `if_value`, 8 patches, cada um com até 16 linhas
`check` e 400 linhas `write` (16 antes do 1.6.4). As regras acima do limite são
ignoradas, e o log avisa; um arquivo com mais de 96 KB é cortado. As linhas
`check` e `write` a mais são ignoradas **sem** aviso, então divida um patch maior
em vários blocos. O plugin 1.6.0 para em 64 regras e 64 KB. Uma regra de outra
versão do disco (`version`) também conta.

As forças vão de 0 a 100%: 100% num arquivo de regras equivale a 50% da força
máxima do motor do controle.

### Quando o valor já é a força: `trigger = level`

Plugin 1.6.4 ou mais novo. Os outros gatilhos reagem a uma mudança; o `level`
segue um valor que já é uma força, como o que o jogo ou um `[patch]` calcula a
cada quadro:

```ini
[rule]
name = jogo
address = 0x08803000       ; onde fica a força
type = float
trigger = level
scale = 100                ; 1,0 na memória = 100%
motor = strong
frames = 6                 ; para 6 quadros depois da última mudança
settle_frames = 0
```

- A força é o valor absoluto × `scale`, limitada pelo `max_strength`. O sinal é
  ignorado.
- A vibração só continua enquanto o valor muda: depois de `frames` quadros sem
  mudança (jogo em pausa ou carregando, por exemplo), ela para. Se a força pode
  ficar igual por mais tempo, faça o patch trocar o sinal a cada quadro, para
  mostrar que o valor ainda é atual.
- Com `log = 1`, o log mostra quando ela liga e desliga, quanto durou e a maior
  força.

### Discos diferentes com o mesmo ID

Quando duas versões do disco têm o mesmo ID mas endereços diferentes, mantenha
uma cópia de cada regra por versão, marcada com `version`.

### Patches: quando o jogo não guarda um ponteiro utilizável

Alguns valores não podem ser alcançados a partir de um endereço fixo: o GTA
VCS, por exemplo, não guarda num lugar fixo um ponteiro para o veículo atual
do jogador. Os autores de CWCheat resolvem isso com um pequeno desvio no
código do jogo que grava o ponteiro num lugar fixo, e um arquivo de regras
pode fazer o mesmo com um bloco `[patch]`:

```ini
[patch]
name = carro_atual
check = 0x08953AE8 0x8C900000   ; a instrução original tem que ser esta
write = 0x08802014 0x8C900000   ; o código do desvio...
write = 0x08953AE8 0x0A200805   ; ...e o salto para ele
```

As escritas acontecem uma vez, depois que o plugin inicia, e só se todos os
`check` baterem; senão o log diz que o patch não foi aplicado (normalmente
outra versão do jogo). As palavras que também são conferidas são escritas por último, para
o desvio só passar a valer com o código dele completo.

Patches exigem assembly MIPS; sempre que possível, copie de códigos CWCheat
testados.

### Jogos que ainda pedem vibração

Alguns jogos de PSP que também saíram para consoles ainda fazem os chamados de
vibração, mas as funções que os atenderiam estão vazias. Nesse caso, um
`[patch]` pode preencher essas funções e gravar a força pedida num endereço
fixo, e uma única regra com `trigger = level` faz a vibração. Assim ela sai com a
força e a duração que o próprio jogo pede, sem uma regra por evento. As regras
dos GTA funcionam desse jeito: veja o arquivo do GTA VCS (Europa),
`ULES00502.ini`.

Quando o jogo não faz esses chamados, um patch ainda pode calcular a vibração a
partir de outra coisa que o jogo calcula. As regras do God of War usam o tremor
da câmera e os golpes.

## 3. Teste

- Primeiro `test = 1`: se o controle não vibrar a cada 3 s, arrume a
  configuração antes das regras.
- O log vem desligado (`log = 0`) nas regras publicadas. `log = 1` mostra o ID do
  jogo, a versão do disco e cada vibração; ligue antes de abrir o jogo.
- `log = 2` grava cada mudança de valor em `PSP/PLUGINS/rumble/rumble.log`, com
  o número do quadro; `log = 3` também mostra cada passo dos ponteiros uma vez
  por segundo.
- `dump = N` no `[main]` (plugin 1.5.0 ou mais novo): mude N com o jogo aberto
  (o arquivo é relido a cada segundo) e a RAM do jogo é salva em
  `PSP/PLUGINS/rumble/ram_N.bin`, a partir de 0x08800000. Faça dois dumps (por
  exemplo, antes e depois de atirar) e compare num editor hexadecimal ou numa
  ferramenta de busca de memória para achar endereços. O valor de N ao iniciar
  nunca gera dump.
- Teste carregar um save, morrer, cenas e menus: eles costumam mudar valores
  sem o jogador fazer nada. `max_delta`, `settle_frames` e `if_*` servem para
  filtrar isso.
- Quando terminar, volte para `log = 0`.

## Usando um assistente de IA

Dá para fazer as regras com a ajuda de um assistente de IA (Claude, ChatGPT,
Gemini...). A maioria das regras do GTA Vice City Stories foi feita assim. A
IA não roda o jogo: ela lê o que você manda, escreve as regras e lê os logs, e
você testa no jogo e diz o que está certo ou errado.

**O que mandar para a IA no começo:**

- este arquivo (`CONTRIBUTING.pt-BR.md`) e o `TEMPLATE.ini`, para ela saber
  todas as chaves;
- um arquivo de regras que funciona, como exemplo, do zip do
  [archive.org](https://archive.org/details/ppsspp_rumble_plugin) (o
  `ULUS10160.ini` tem os dois tipos: uma regra por evento e os chamados do
  próprio jogo);
- o ID do jogo e, se tiver, códigos CWCheat do jogo (eles mostram onde ficam
  vida, munição, dinheiro e o ponteiro do jogador);
- o que você quer que vibre, e como é na versão de console, se puder comparar
  (por exemplo, a versão de PS2).

**Uma primeira mensagem para copiar:**

> Quero adicionar vibração do controle ao jogo de PSP `<nome do jogo>`
> (`<ID>`) com o PPSSPP Rumble Plugin. Em anexo estão o CONTRIBUTING.pt-BR.md
> e o TEMPLATE.ini do plugin, um arquivo de regras de exemplo e os códigos
> CWCheat do jogo. Escreva um `<ID>.ini` com `log = 2`, começando por: dano
> no jogador e tiros. Não invente
> endereços: se algum não estiver nos códigos, me diga como achá-lo com `log` e
> `dump`.

**Depois trabalhe em rodadas:**

1. Coloque o arquivo que a IA escreveu em `PSP/PLUGINS/rumble/rules/`, jogue
   e faça o que deveria vibrar (levar um tiro, atirar, bater...).
2. Mande para a IA o `PSP/PLUGINS/rumble/rumble.log` e diga o que aconteceu:
   "vibrou quando levei tiro, mas também quando carreguei o save", "nada
   vibrou quando bati o carro".
3. Quando faltar um endereço, use `dump = N` antes e depois do acontecimento
   e mande para a IA os arquivos `ram_N.bin` (compactados). Ela pode
   compará-los e achar o valor que mudou. Os dumps têm só a memória do jogo
   emulado.
4. Uma mudança de cada vez: peça exatamente o que quer ("deixe o tiro mais
   longo", "não vibre na areia") e teste de novo.

**Dicas:**

- Logs valem mais que descrições: com `log = 2` a IA vê cada valor e o quadro
  exato em que ele mudou.
- Peça para a IA testar o que puder (por exemplo, conferir o seu log com a
  regra nova) antes de você jogar de novo.
- A IA pode errar com toda a confiança. Nunca fique com uma regra que você não
  viu funcionando no jogo e no `rumble.log`.
- Se a IA pedir um recurso novo no plugin, tente antes com as chaves que já
  existem: quase tudo dá para fazer com `if_*`, `min_delta`, `ignore_below`,
  `frames` e `delay_frames`.

## 4. Envie

Mande o seu `<ID>.ini` por e-mail para **misaelvieira93@vivaldi.net**, com o
assunto `Regras de vibracao - <nome do jogo> (<ID>)`. Diga:

- o nome do jogo, a região e a versão do disco (ela aparece no `rumble.log` com `log = 1`);
- o que vibra (dano, tiros, batidas...);
- o que você testou no jogo e o que não testou.

Os arquivos de regras são publicados em
[archive.org/details/ppsspp_rumble_plugin](https://archive.org/details/ppsspp_rumble_plugin),
e não neste repositório: não abra pull requests com regras de jogos.

# Contribuindo com código

Correções e novidades no plugin (novos tipos de gatilho, diagnósticos
melhores, suporte a mais configurações do PPSSPP...) são bem-vindas como pull
requests.

**Organização:**

- `src/main.c`: o plugin inteiro (C, SDK do PSP).
- `src/Makefile`, `src/exports.exp`: a compilação.
- `release/`: o que vai no zip da release além do `rumble.prx` (o
  `plugin.ini`, o modelo de regras, o arquivo de teste e os guias para quem
  contribui).

**Compilar:** instale a [toolchain pspdev](https://github.com/pspdev/pspdev) e
rode `make` em `src/`. Também dá para só enviar ao seu fork: o fluxo *Build*
compila o plugin e oferece o resultado para baixar na aba *Actions*.

**Testar:** copie o `rumble.prx` e a pasta `release/PSP` para a pasta `saves`
do RetroArch (o Memory Stick do core PPSSPP) ou para a pasta do Memory Stick do
PPSSPP próprio e confira:

- o arquivo de teste (`teste/default.ini` copiado para `rules/`): o controle
  tem que vibrar a cada 3 segundos;
- as regras de um jogo que você tenha (do archive.org), com `log = 2` ou
  `log = 3`;
- um jogo sem regras: o plugin não pode fazer nada.

**Pull request:**

1. Faça um fork deste repositório e crie um branch para a sua mudança.
2. Mantenha o formato dos arquivos de regras compatível: os arquivos que já
   existem precisam continuar funcionando. Se acrescentar uma chave, documente
   em `CONTRIBUTING.md`, `CONTRIBUTING.pt-BR.md`,
   `release/HOW-TO-CONTRIBUTE.txt`, `release/COMO-CONTRIBUIR.txt` e
   `TEMPLATE.ini`.
3. Abra o pull request dizendo o que mudou, por quê e como você testou
   (versão do RetroArch ou do PPSSPP, sistema, controle, jogos). A verificação *Build*
   precisa passar.
