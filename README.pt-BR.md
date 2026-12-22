# PPSSPP Rumble Plugin

*[Read in English](README.md)*

Vibração no controle para jogos de PSP no [PPSSPP](https://www.ppsspp.org/).

O PSP não tem motor de vibração, então os jogos de PSP nunca pedem vibração.
Este plugin acompanha valores na memória do jogo (vida, munição, dano no
veículo...) e faz o controle vibrar quando eles mudam, como faziam as versões
de PS2 de muitos desses jogos.

Cada jogo precisa de um pequeno arquivo de regras dizendo quais valores
acompanhar. Jogos sem esse arquivo não são afetados.

## Regras de cada jogo

O plugin vem sem regras de jogos. Baixe as regras do seu jogo em
**[archive.org/details/ppsspp_rumble_plugin](https://archive.org/details/ppsspp_rumble_plugin)**.

| Jogo | ID | Vibra com | Situação |
| --- | --- | --- | --- |
| GTA: Vice City Stories (Europa) | ULES-00502 | dano, tiros, explosões, batidas de carro | testado |
| GTA: Vice City Stories (EUA) | ULUS-10160 | dano, tiros, explosões, batidas de carro | não testado |

O seu jogo não está na lista? Você pode criar as regras dele e mandar por
e-mail. Melhorias no código do plugin são bem-vindas como pull requests. Veja
o [CONTRIBUTING.pt-BR.md](CONTRIBUTING.pt-BR.md) para as duas coisas.

## Requisitos

O PPSSPP precisa repassar a vibração emulada para o controle:

- **RetroArch** (qualquer sistema): core PPSSPP libretro compilado depois que
  o suporte a vibração entrou, em dezembro de 2026. Atualize o core em
  *Atualizador Online → Atualizar núcleos*. O core tem suporte quando aparece
  a opção *Cheats Refresh Interval*.
- **PPSSPP para Windows** (programa próprio): a vibração chega a controles
  XInput (estilo Xbox). Ainda não testado com este plugin.

## Instalação

1. Baixe o zip mais recente em [Releases](../../releases) e as regras do seu
   jogo no [archive.org](https://archive.org/details/ppsspp_rumble_plugin).
2. Copie a pasta `PSP` de cada zip para a pasta do Memory Stick do PPSSPP,
   juntando com a que já existe (as regras ficam em
   `PSP/PLUGINS/rumble/rules/`):
   - RetroArch: a pasta **saves** (por exemplo `~/.config/retroarch/saves/` no
     Linux, `RetroArch\saves\` no Windows). Se "Organizar saves por núcleo"
     estiver ligado, use `saves/PPSSPP/`.
   - PPSSPP: a pasta `memstick` (*Configurações → Sistema → Pasta do Memory
     Stick*).
3. Ligue os cheats:
   - Opções do core no RetroArch: **Internal Cheats Support** ligado e
     **Cheats Refresh Interval** em 16 ms.
   - PPSSPP: ative os cheats nas configurações e coloque o intervalo de
     atualização dos cheats em 16 ms.
4. Ligue a vibração no seu emulador (RetroArch: *Configurações → Entrada →
   Vibração*; no Linux, use o driver de controle `udev` ou `sdl2`).
5. Abra o jogo **uma vez e feche**, depois abra de novo. Na primeira vez o
   plugin escreve a linha de vibração em `PSP/Cheats/<ID>.ini`, e o PPSSPP só
   lê esse arquivo ao iniciar o jogo.

Repita essa reinicialização depois de cada atualização do plugin: a linha muda
a cada versão, e o plugin a corrige sozinho.

## Problemas comuns

- **Não vibra nada:** coloque `test = 1` no `[main]` do arquivo de regras do
  jogo (`PSP/PLUGINS/rumble/rules/<ID>.ini`; ele é relido a cada segundo), ou
  use o arquivo de teste em `PSP/PLUGINS/rumble/teste/`. O controle deve vibrar
  a cada 3 segundos. Se não vibrar, o problema está na
  configuração dos cheats, do core ou do controle, e não nas regras.
- **Vibra sem parar:** há uma linha de vibração antiga ativa. Apague de
  `PSP/Cheats/<ID>.ini` as linhas `_L 0xA1000000 ...` que não estejam embaixo
  de `Vibracao (plugin rumble)`, remova cheats aplicados pelo menu de cheats do
  RetroArch e reinicie o jogo. Não coloque a linha de vibração pelo menu do
  RetroArch: ela fica com um endereço antigo.
- **Algo não vibra:** coloque `log = 3` e veja o
  `PSP/PLUGINS/rumble/rumble.log`. Ele mostra cada ponteiro que as regras
  seguem e o que leem.

## Compilação

O fluxo *Build* compila o plugin a cada envio. Para compilar no seu
computador, instale a [toolchain pspdev](https://github.com/pspdev/pspdev) e
rode `make` em `src/`.

## Licença

MIT, veja [LICENSE](LICENSE).

O código foi escrito com a ajuda de um assistente de IA (Claude). A coluna
"Situação" da tabela diz se as regras de cada jogo foram testadas no jogo de
verdade.
