# PPSSPP Rumble Plugin

*[Read in English](README.md)*

Vibração no controle para jogos de PSP jogados no RetroArch com o core PPSSPP.

> **Precisa do RetroArch com o core PPSSPP.** O programa PPSSPP próprio não é
> suportado (veja [Requisitos](#requisitos)).

## O que ele faz

O PSP não tem motor de vibração, então os jogos de PSP nunca pedem vibração.
Este plugin roda dentro do PSP emulado, acompanha valores na memória do jogo
(vida, munição, dano no veículo, dinheiro...) e faz o controle vibrar quando
eles mudam, como faziam as versões de PS2 de muitos desses jogos.

O projeto tem três partes:

| Parte | O que é | Onde conseguir |
| --- | --- | --- |
| **Core PPSSPP** | Repassa a vibração para o controle. O suporte a vibração entrou no core oficial em dezembro de 2026. | *Atualizador Online* do RetroArch |
| **Plugin** (`rumble.prx`) | Lê a memória do jogo e decide quando vibrar. O mesmo arquivo serve para todos os jogos. | [Releases](../../releases) nesta página |
| **Arquivos de regras** (`<ID>.ini`) | Um pequeno arquivo de texto por jogo: quais valores acompanhar e a força de cada vibração. Todos os jogos suportados vêm juntos num zip só. | [archive.org/details/ppsspp_rumble_plugin](https://archive.org/details/ppsspp_rumble_plugin) |

Sem um arquivo de regras para o jogo, o plugin não faz nada.

## Jogos suportados

As regras de todos estes jogos vêm num zip só em
**[archive.org/details/ppsspp_rumble_plugin](https://archive.org/details/ppsspp_rumble_plugin)**.

| Jogo | ID | Vibra com | Situação |
| --- | --- | --- | --- |
| GTA: Vice City Stories (Europa) | ULES-00502 | dano, tiros, batidas no carro, meio-fio e grama (carro e moto), granadas, explosões de míssil e de carro, estrelas de suborno, dinheiro, vida, colete e armas ganhos | testado |
| GTA: Vice City Stories (EUA) | ULUS-10160 | dano, tiros, dinheiro, vida, colete e armas ganhos | não testado |
| GTA: Liberty City Stories (Europa) | ULES-00151 | dano, tiros, dinheiro ganho, batidas no carro (disco 3.00) | testado (disco 3.00) |
| GTA: Liberty City Stories (EUA) | ULUS-10041 | dano, tiros, dinheiro ganho | não testado |

"Testado" quer dizer que as regras foram jogadas e conferidas no jogo de
verdade.

## Requisitos

- **RetroArch** (qualquer sistema) com o **core PPSSPP** de dezembro de 2026
  ou mais novo. Atualize o core em *Atualizador Online → Atualizar núcleos*.
  Um core com suporte a vibração tem a opção *Cheats Refresh Interval*.
- **Plugin 1.6.0 ou mais novo.** As regras atuais usam recursos que
  entraram na 1.5.0 (versão do disco, para o Liberty City Stories) e na 1.6.0
  (diferenciar as armas pesadas, para o Vice City Stories).
- Um controle com vibração, com a vibração ligada no RetroArch.

O programa PPSSPP próprio não é suportado: no Linux, no macOS e no Android ele
nunca repassa a vibração para o controle. No Windows pode funcionar com
controles estilo Xbox (XInput), mas isso nunca foi testado.

## Instalação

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

Depois de cada atualização do plugin, repita essa reinicialização: a linha
muda a cada versão, e o plugin a atualiza sozinho.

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
