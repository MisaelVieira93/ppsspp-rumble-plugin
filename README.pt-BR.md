# PPSSPP Rumble Plugin

*[Read in English](README.md)*

Vibração no controle para jogos de PSP jogados no RetroArch (core PPSSPP) ou no
programa PPSSPP próprio no Linux.

> **Funciona no RetroArch com o core PPSSPP e no PPSSPP próprio para Linux**,
> a partir da versão 2.0.3. O macOS usa o mesmo código e também deve funcionar,
> mas não foi testado. Veja [Requisitos](#requisitos).

## O que ele faz

O PSP não tem motor de vibração, então os jogos de PSP nunca pedem vibração.
Este plugin roda dentro do PSP emulado, acompanha valores na memória do jogo
(vida, munição, dano no veículo, dinheiro...) e faz o controle vibrar quando
eles mudam, como faziam as versões de PS2 de muitos desses jogos.

O projeto tem três partes:

| Parte | O que é | Onde conseguir |
| --- | --- | --- |
| **PPSSPP** (core do RetroArch ou programa próprio) | Repassa a vibração para o controle. | *Atualizador Online* do RetroArch ou [ppsspp.org](https://www.ppsspp.org) |
| **Plugin** (`rumble.prx`) | Lê a memória do jogo e decide quando vibrar. O mesmo arquivo serve para todos os jogos. | [Releases](../../releases) nesta página |
| **Arquivos de regras** (`<ID>.ini`) | Um pequeno arquivo de texto por jogo: quais valores acompanhar e a força de cada vibração. Todos os jogos suportados vêm juntos num zip só. | [archive.org/details/ppsspp_rumble_plugin](https://archive.org/details/ppsspp_rumble_plugin) |

Sem um arquivo de regras para o jogo, o plugin não faz nada.

## Jogos suportados

As regras de todos estes jogos vêm num zip só em
**[archive.org/details/ppsspp_rumble_plugin](https://archive.org/details/ppsspp_rumble_plugin)**.

| Jogo | ID | Disco | Situação |
| --- | --- | --- | --- |
| GTA: Vice City Stories (Europa) | ULES-00502 | — | **testado** |
| GTA: Vice City Stories (EUA) | ULUS-10160 | 1.03 (o 1.01 não é suportado) | não testado no jogo |
| GTA: Liberty City Stories (Europa) | ULES-00151 | 3.00 (Platinum) | **testado** |
| GTA: Liberty City Stories (Europa) | ULES-00151 | 2.00 | não testado no jogo |
| GTA: Liberty City Stories (EUA) | ULUS-10041 | 3.00 e 4.00 | não testado no jogo |
| GTA: Liberty City Stories (EUA) | ULUS-10041 | mais antigos | não testado no jogo |

"Testado" quer dizer que as regras foram jogadas e conferidas no jogo de
verdade. As outras versões só foram conferidas numa simulação no PC. O ID do
jogo e a versão do disco aparecem nas primeiras linhas do log
(`PSP/PLUGINS/rumble/rumble.log`).

### O que vibra em cada versão

VCS = Vice City Stories, LCS = Liberty City Stories.

| Vibra com | VCS Europa | VCS EUA | LCS 3.00 / 4.00 | LCS outros discos |
| --- | :---: | :---: | :---: | :---: |
| Dano no jogador (vida e colete) | ✅ | ✅ | ✅ | ✅ |
| Tiros, por arma | ✅ | ✅ | ✅ | ✅ |
| Dinheiro, vida, colete e armas ganhos | ✅ | ✅ | ✅ | ✅ |
| Batidas do veículo | ✅ | ✅ | ✅ | ✅ ¹ |
| Meio-fio (carro e moto) | ✅ | ✅ | ✅ | ✅ ¹ |
| Grama e outros chãos, de moto | ✅ | ✅ | ✅ | ✅ ¹ |
| Grama e outros chãos, de carro | ✅ | ✅ | ✅ | — |
| Ondulações da rua e saltos de carro | — | — | ✅ | ✅ ¹ |
| Atropelamento | ✅ | ✅ | ✅ | — |
| Granada comum | ✅ | ✅ | ✅ | ✅ ¹ |
| Granada remota e explosão de míssil | ✅ | ✅ | ✅ | — |
| Explosão de carro | ✅ | — | ✅ | — |
| Estrela de suborno | ✅ | ✅ | ✅ | ✅ ¹ ² |

¹ Menos no disco americano 1.02.<br>
² A última estrela de procurado só vibra quando o jogador está a pé.

## Requisitos

- Um destes emuladores:
  - **RetroArch** (qualquer sistema) com o **core PPSSPP** de dezembro de 2026
    ou mais novo. Atualize o core em *Atualizador Online → Atualizar núcleos*.
    Um core com suporte a vibração tem a opção *Cheats Refresh Interval*.
  - **PPSSPP próprio**, dependendo do sistema (veja a tabela abaixo).
- **Plugin 1.6.3 ou mais novo.** As regras atuais usam uma terceira condição
  por regra (`if3_*`), e os arquivos do Liberty City Stories têm mais regras do
  que as versões antigas aceitam. Um arquivo pode ter até 160 regras e 96 KB.
- Um controle com vibração. No RetroArch, a vibração precisa estar ligada.

### PPSSPP próprio

| Sistema | Vibração |
| --- | --- |
| Linux | **Testado** com DualSense e 8BitDo Ultimate 2C Wired. Precisa do PPSSPP 2.0.3 ou mais novo, que inclui o [pull request 23637](https://github.com/hrydgard/ppsspp/pull/23637). Até a 2.0.3 sair, use as [versões de desenvolvimento](https://www.ppsspp.org/devbuilds/). |
| macOS | Deve funcionar a partir da mesma versão, mas não foi testado. |
| Windows | Pode funcionar com controles estilo Xbox (XInput), mas não foi testado. |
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
   juntando com a que já existe. No Linux, normalmente é `~/.config/ppsspp/`.
3. Em *Configurações → Sistema*, ligue **Ativar trapaças** e confira se **Ativar
   plugins** está ligado.
4. Abra o jogo, vá ao menu de pausa, entre em **Trapaças** e coloque **Intervalo
   da atualização** em 16 ms. No padrão, 77 ms, a vibração sai falhada.
5. Feche o jogo e abra de novo.

## Atualização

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
- **Só uma vibração:** procure o `[rule]` dela pelo nome e mude `strength`
  (força) ou `frames` (duração; 60 = 1 segundo).
- **Desligar uma vibração:** acrescente `enabled = 0` no `[rule]` dela.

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
- **Parou de funcionar no Vice City Stories:** não use junto os cheats
  "Current Car" do CWCheat. Eles mudam a mesma parte do jogo que as regras.
- **Algo não vibra:** coloque `log = 3` no arquivo de regras e veja o
  `PSP/PLUGINS/rumble/rumble.log`. As primeiras linhas mostram o ID do jogo e
  a versão do disco; depois vêm cada ponteiro que as regras seguem e o que
  leem.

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
