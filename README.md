# GSM with DualShock 3 USB support

Versão modificada do **GSModeSelector (GSM)** antigo com suporte a **controle de PS3 (DualShock 3) via USB**.

Baseado no gsm-master original + driver `ds34usb` do Open PS2 Loader.

## O que vem no build

Depois que o GitHub Actions terminar, no artefato **GSM-DS3USB** você encontra:

| Arquivo | Descrição |
|---------|-----------|
| `GSM.ELF` | O GSM modificado (ou `uncompressed GSM.ELF`) |
| `ds34usb.irx` | Driver do DualShock 3/4 USB |
| `USBD.IRX` | Stack USB (necessário) |

## Como usar no PS2

1. Coloque apenas o `GSM.ELF` onde quiser (USB, MC ou host).
   `USBD` e `DS34USB` já vão **embutidos** no ELF — não precisa copiar os `.IRX`.

2. Conecte o DualShock 3 no USB do PS2 (pode precisar pressionar o botão PS uma vez para ativar).

3. Rode o `GSM.ELF`.

O menu do GSM aceita tanto DualShock 2 nativo quanto DualShock 3 USB ao mesmo tempo.

## Compilar no GitHub

1. Crie um repositório novo no GitHub.
2. Faça upload de **todo o conteúdo desta pasta** (incluindo `.github/`).
3. Vá em **Actions** → workflow **Build GSM + DS3 USB** → **Run workflow**.
4. Quando terminar, baixe o artefato **GSM-DS3USB**.

O workflow usa a imagem oficial `ghcr.io/ps2homebrew/ps2homebrew:main` (mesma do OPL).

## Compilar local (PS2SDK + gsKit)

```bash
# 1) Compilar o IRX
cd ds34usb_src/iop
make

# 2) Compilar o GSM
cd ../..
make
```

Requisitos: PS2SDK, gsKit, ps2-packer (opcional).

## Arquivos principais modificados

- `pad.c` / `pad.h` — leitura do DS3 + merge com pad nativo
- `libds34usb.c` / `libds34usb.h` — cliente EE do driver
- `gsm_api.c` — carrega USBD + DS34USB e chama `setupDS3USB()`
- `Makefile` — inclui `libds34usb.o`
- `ds34usb_src/` — fontes do IRX (do OPL)

## Observações

- Se os botões do DS3 aparecerem invertidos, avise para ajustar a polaridade.
- O DS3 precisa estar em modo USB (cabo). Bluetooth não está habilitado neste build.
