# PPSSPP Rumble Plugin

*[Read in English](README.md)*

Vibração no controle para jogos de PSP jogados no RetroArch (core PPSSPP) ou no
programa PPSSPP próprio no Linux e no Windows.

> **Funciona no RetroArch com o core PPSSPP e no PPSSPP próprio para Linux** (a
> partir da versão 2.0.3) **e Windows** (com controles estilo Xbox). O macOS usa
> o mesmo código do Linux e também deve funcionar, mas não foi testado. Veja
> [Requisitos](#requisitos).

## O que ele faz

O PSP não tem motor de vibração, então os jogos dele nunca vibram. Este plugin
roda dentro do PSP emulado e faz o controle vibrar, seguindo o arquivo de regras
de cada jogo. Nos jogos suportados hoje, a vibração vem do próprio jogo:

- **GTA:** as versões de PSP ainda fazem os próprios chamados de vibração, mas o
  PSP não faz nada com eles. As regras usam esses chamados, com a força e a
  duração que o jogo pede.
- **God of War:** o jogo não faz chamados de vibração. Ela é calculada a partir
  do tremor da câmera e dos golpes do próprio jogo.

Um arquivo de regras também pode acompanhar valores na memória do jogo (vida,
munição, dano no veículo...) e vibrar quando eles mudam.

O projeto tem três partes:

| Parte | O que é | Onde conseguir |
| --- | --- | --- |
| **PPSSPP** (core do RetroArch ou programa próprio) | Repassa a vibração para o controle. | *Atualizador Online* do RetroArch ou [ppsspp.org](https://www.ppsspp.org) |
| **Plugin** (`rumble.prx`) | Lê a memória do jogo e decide quando vibrar. O mesmo arquivo serve para todos os jogos. | [Releases](../../releases) nesta página |
| **Arquivos de regras** (`<ID>.ini`) | Um arquivo de texto por jogo: de onde vem a vibração dele e com que força. Todos os jogos suportados vêm juntos num zip só. | [archive.org/details/ppsspp_rumble_plugin](https://archive.org/details/ppsspp_rumble_plugin) |

Sem um arquivo de regras para o jogo, o plugin não faz nada.

## Jogos suportados

As regras de todos estes jogos vêm num zip só em
**[archive.org/details/ppsspp_rumble_plugin](https://archive.org/details/ppsspp_rumble_plugin)**.

| Jogo | ID | Disco | Situação |
| --- | --- | --- | --- |
| GTA: Vice City Stories (Europa) | ULES-00502 | — | **testado** |
| GTA: Vice City Stories (Alemanha) | ULES-00503 | 1.02 | não testado no jogo |
| GTA: Vice City Stories (EUA) | ULUS-10160 | 1.03 e 1.02 ¹ (o 1.01 não é suportado) | não testado no jogo |
| GTA: Liberty City Stories (Europa) | ULES-00151 | 3.00 (Platinum) | **testado** |
| GTA: Liberty City Stories (Europa) | ULES-00151 | 1.05, 2.00 e 4.00 | não testado no jogo |
| GTA: Liberty City Stories (EUA) | ULUS-10041 | 1.05, 2.00, 3.00 e 4.00 | não testado no jogo |
| GTA: Liberty City Stories (EUA) | ULUS-10041 | 1.02 e 1.04 ¹ | não testado no jogo |
| God of War: Chains of Olympus (Europa) | UCES-00842 | — | **testado** |
| God of War: Chains of Olympus (EUA) | UCUS-98653 | — | não testado no jogo |
| God of War: Ghost of Sparta (Europa) | UCES-01401 | — | **testado** |
| God of War: Ghost of Sparta (EUA) | UCUS-98737 | — | não testado no jogo |

¹ Estes discos usam regras mais simples, uma por evento, em vez dos chamados de
vibração do próprio jogo.

"Testado" quer dizer que as regras foram jogadas e conferidas no jogo de
verdade. As outras versões só foram conferidas numa simulação no PC. Para ver o
ID do jogo e a versão do disco, coloque `log = 1` no arquivo de regras do jogo,
abra o jogo e veja as primeiras linhas do `PSP/PLUGINS/rumble/rumble.log`.

## Requisitos

- Um destes emuladores:
  - **RetroArch** (qualquer sistema) com o **core PPSSPP** de dezembro de 2026
    ou mais novo. Atualize o core em *Atualizador Online → Atualizar núcleos*.
    Um core com suporte a vibração tem a opção *Cheats Refresh Interval*.
  - **PPSSPP próprio**, dependendo do sistema (veja a tabela abaixo).
- **Plugin 1.6.4 ou mais novo.** As regras atuais não funcionam nas versões
  antigas.
- Um controle com vibração. No RetroArch, a vibração precisa estar ligada.

### PPSSPP próprio

| Sistema | Vibração |
| --- | --- |
| Linux | Precisa do PPSSPP 2.0.3 ou mais novo. **Testado** |
| macOS | Deve funcionar a partir da mesma versão, mas não foi testado. |
| Windows | Funciona com controles estilo Xbox (XInput). **Testado** no Windows 10. O DualSense ainda não vibra: uma mudança que acrescenta isso, testada por cabo USB e Bluetooth, foi enviada ao PPSSPP e aguarda aprovação. |
| Android | Não suportado. |

## Instalação

### RetroArch

1. Baixe o zip do plugin em [Releases](../../releases) e o zip de regras
   (todos os jogos suportados) no
   [archive.org](https://archive.org/details/ppsspp_rumble_plugin).
2. Copie a pasta `PSP` de cada zip para a pasta **saves** do RetroArch (o
   Memory Stick do core PPSSPP), juntando com a que já existe:
   - Linux: `~/.config/retroarch/saves/`
   - Windows: `RetroArch\saves\`
   - Se "Organizar saves por núcleo" estiver ligado, use `saves/PPSSPP/`.

   O plugin fica em `PSP/PLUGINS/rumble/` e as regras em
   `PSP/PLUGINS/rumble/rules/`.
3. Nas opções do core PPSSPP, ligue **Internal Cheats Support** e coloque
   **Cheats Refresh Interval** em 16 ms.
4. Ligue a vibração no RetroArch (*Configurações → Entrada → Vibração*). No
   Linux, use o driver de controle `udev` ou `sdl2`.
5. Abra o jogo **uma vez e feche**, depois abra de novo. Na primeira vez o
   plugin escreve a linha de vibração em `PSP/Cheats/<ID>.ini`, e o PPSSPP só
   lê esse arquivo quando um jogo começa.

### PPSSPP próprio

1. Baixe os mesmos dois zips.
2. Copie a pasta `PSP` de cada zip para a pasta do Memory Stick do PPSSPP,
   juntando com a que já existe:
   - Linux: normalmente `~/.config/ppsspp/`
   - Windows: a pasta `memstick` ao lado do `PPSSPPWindows64.exe`, ou
     `Documentos\PPSSPP\` se o PPSSPP foi instalado pelo instalador.
3. Em *Configurações → Sistema*, ligue **Ativar trapaças** e confira se **Ativar
   plugins** está ligado.
4. Abra o jogo, vá ao menu de pausa, entre em **Trapaças** e coloque **Intervalo
   da atualização** em 16 ms. No padrão, 77 ms, a vibração sai falhada.
5. Feche o jogo e abra de novo.

## Atualização

Atualize primeiro o plugin e depois as regras.

- **Plugin:** copie a pasta `PSP` do zip novo por cima da antiga. Depois abra o
  jogo, feche e abra de novo: a linha de vibração muda a cada versão, e o
  plugin a atualiza sozinho.
- **Regras:** copie a pasta `PSP` do zip de regras novo por cima da antiga. Os
  arquivos são substituídos, então guarde uma cópia se você mudou algum.

## Ajustando a vibração

Abra o arquivo de regras do jogo (`PSP/PLUGINS/rumble/rules/<ID>.ini`) num
editor de texto. Ele é relido a cada segundo, então dá para ajustar com o jogo
aberto.

- **Tudo mais fraco:** diminua `strength` no `[main]` (100 é o padrão e o
  máximo).
- **GTA:** o `[rule]` chamado `jogo` cuida de todos os chamados de vibração do
  jogo. O `scale` dele muda todos juntos (100 = a força que o jogo pede).
- **God of War:** o `[rule]` chamado `forte` é o motor forte e o `fraco` é o
  motor fraco. Mude o `scale` de cada um (100 = normal).
- **Discos do GTA marcados com ¹ acima:** cada vibração tem o seu `[rule]`. Mude
  `strength` (força) ou `frames` (duração; 60 = 1 segundo) nele, ou acrescente
  `enabled = 0` para desligar.

As regras chamadas `pedido_...` e `log_...` não vibram: só escrevem no log.

## Problemas comuns

- **Não vibra nada:** coloque `test = 1` no `[main]` do arquivo de regras do
  jogo (`PSP/PLUGINS/rumble/rules/<ID>.ini`; ele é relido a cada segundo), ou
  use o arquivo de teste em `PSP/PLUGINS/rumble/teste/`. O controle deve vibrar
  a cada 3 segundos. Se não vibrar, o problema está na configuração dos
  cheats, do core ou do controle, e não nas regras.
- **Vibra sem parar:** há uma linha de vibração antiga ativa. Apague de
  `PSP/Cheats/<ID>.ini` as linhas `_L 0xA1000000 ...` que não estejam embaixo
  de `Vibracao (plugin rumble)`, remova cheats aplicados pelo menu de cheats do
  RetroArch e reinicie o jogo. Não coloque a linha de vibração pelo menu do
  RetroArch: ela fica com um endereço antigo.
- **DualSense no Windows:** veja [PPSSPP próprio](#ppsspp-próprio). Se ele vibra
  de um jeito estranho por cabo USB, o som do Windows está saindo pelo DualSense,
  que vibra com o áudio. Escolha outra saída de som.
- **Parou de funcionar no Vice City Stories (EUA, disco 1.02):** não use junto os
  cheats "Current Car" do CWCheat. Eles mudam a mesma parte do jogo que as
  regras.
- **Algo não vibra:** o log vem desligado. Coloque `log = 1` no arquivo de
  regras, abra o jogo e veja o `PSP/PLUGINS/rumble/rumble.log`. As primeiras
  linhas mostram o ID do jogo e a versão do disco; depois vem cada vibração. Uma
  linha com `not applied` quer dizer que as regras não conhecem essa versão do
  jogo. `log = 3` também mostra cada valor e ponteiro que as regras seguem.
  Volte para 0 quando terminar.

## Como contribuir

- **Regras para um jogo novo:** não precisa programar, só editar um arquivo
  de texto. O zip do plugin traz o guia completo e um modelo, e o mesmo guia
  está no [CONTRIBUTING.pt-BR.md](CONTRIBUTING.pt-BR.md), inclusive como fazer
  as regras com um assistente de IA. Mande o arquivo pronto por e-mail; ele é
  publicado no archive.org.
- **Código:** melhorias no plugin são bem-vindas como pull requests. Veja o
  [CONTRIBUTING.pt-BR.md](CONTRIBUTING.pt-BR.md).

## Compilação

O fluxo *Build* compila o plugin a cada envio e publica um release para cada
tag `v*`. Para compilar no seu computador, instale a
[toolchain pspdev](https://github.com/pspdev/pspdev) e rode `make` em `src/`.

## Licença

MIT, veja [LICENSE](LICENSE).

O código foi escrito com a ajuda de um assistente de IA (Claude).
