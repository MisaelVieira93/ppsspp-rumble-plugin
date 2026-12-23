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
trigger = decrease         ; decrease increase change nonzero above below
motor = weak               ; strong weak both
strength = 80              ; % (ou scale = % por unidade de mudança)
max_delta = 1              ; ignora saltos maiores (recarga, carregamento)
frames = 3                 ; quanto tempo um gatilho vibra
settle_frames = 0          ; espera desta regra quando o endereço aparece
```

Todas as chaves:

| Chave | Significado |
| --- | --- |
| `address`, `offsets` | Onde fica o valor. Com `offsets`, `address` guarda um ponteiro; cada offset, menos o último, é mais um passo de ponteiro. |
| `type` | Tamanho e tipo do valor. |
| `trigger` | `decrease`/`increase`/`change` disparam quando o valor muda pelo menos `min_delta` (e no máximo `max_delta`, se houver). `nonzero`, `above`, `below` (com `threshold`) vibram enquanto valerem. |
| `motor` | `strong` = motor esquerdo/grande, `weak` = direito/pequeno, `both` = os dois. |
| `strength` | Força fixa, em %. |
| `scale` | No lugar de `strength`: % por unidade de mudança (10 de dano × `scale = 3` = 30%). |
| `min_strength` | Com `scale`: a força mínima de um gatilho, em %, para mudanças pequenas ainda serem sentidas. |
| `max_strength` | A força máxima desta regra, em %. No `[main]`, vale como teto para todas as regras. |
| `ignore_below` | Gatilhos de mudança: ignora mudanças que começam abaixo deste valor (ex.: carro pegando fogo perdendo lataria sozinho). |
| `min_delta`, `max_delta` | Menor e maior mudança que contam. |
| `frames` | Duração de um gatilho, em quadros (60 = 1 s). |
| `settle_frames` | Quando o endereço aparece ou muda (início, carregar save, veículo novo), só observa por esse tempo antes de reagir. Valores indo no sentido "contrário" (subindo, numa regra `decrease`) recomeçam a espera. Padrão: o do `[main]`. |
| `if_address`, `if_offsets`, `if_type`, `if_mask` | Condição opcional: a regra só vale enquanto este valor não for zero (ou enquanto `valor & if_mask` não for zero). O GTA VCS usa para "o jogador está num veículo". |
| `enabled` | `0` desliga a regra. |
| `version` | Plugin 1.5.0 ou mais novo. Só para estas versões do disco (`DISC_VERSION` no `PARAM.SFO`, mostrada no log): `3.00`, `1.05, 2.00`, ou `!3.00` para todas menos a 3.00. Também vale em `[patch]`. |

As chaves do `[main]` estão explicadas no `TEMPLATE.ini`.

Todas as forças são relativas ao máximo do plugin: 100% num arquivo de
regras equivale a 60% do motor do controle, nível calibrado pelos GTAs de PS2.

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
outra versão do jogo). As palavras que também são conferidas são escritas por
último, para o desvio só passar a valer com o código dele completo. Patches
exigem assembly MIPS; sempre que possível, copie de códigos CWCheat testados
e diga isso no arquivo.

## 3. Teste

- Primeiro `test = 1`: se o controle não vibrar a cada 3 s, arrume a
  configuração antes das regras.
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

## 4. Envie

Mande o seu `<ID>.ini` por e-mail para **misaelvieira93@vivaldi.net**, com o
assunto `Regras de vibracao - <nome do jogo> (<ID>)`. Diga:

- o que vibra (dano, tiros, batidas...).

Os arquivos de regras são publicados em
[archive.org/details/ppsspp_rumble_plugin](https://archive.org/details/ppsspp_rumble_plugin),
e não neste repositório: não abra pull requests com regras de jogos.
Envie só regras testadas no jogo, ou avise que não foram testadas.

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
do RetroArch (o Memory Stick do core PPSSPP) e confira:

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
   (versão do RetroArch, sistema, controle, jogos). A verificação *Build*
   precisa passar.
