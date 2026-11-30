#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Projeto #1 - Dump da flash do ESP32 (ataque de acesso fisico)
-------------------------------------------------------------
Le a flash inteira do chip para um arquivo .bin, sem precisar de
nenhuma ferramenta especial: so o cabo USB e o bootloader.

Uso:
    python tools/dump_flash.py --port COM5
    python tools/dump_flash.py --port COM5 --out dump.bin --baud 921600

Requisito:
    pip install esptool
    (o script tambem tenta usar o esptool que o PlatformIO ja baixou)
"""

import argparse
import re
import shutil
import subprocess
import sys
from pathlib import Path


def resolver_esptool():
    """Descobre uma forma valida de chamar o esptool."""
    candidatos = []

    for nome in ("esptool.py", "esptool"):
        caminho = shutil.which(nome)
        if caminho:
            candidatos.append([caminho])

    candidatos.append([sys.executable, "-m", "esptool"])

    # PlatformIO costuma instalar o esptool em ~/.platformio/packages
    base = Path.home() / ".platformio" / "packages"

    # PlatformIO 6+ (pacote tool-esptool, executavel nativo)
    for padrao in ("tool-esptool/esptool.exe", "tool-esptool/esptool"):
        for exe in base.glob(padrao):
            if exe.exists():
                candidatos.append([str(exe)])

    # PlatformIO antigo (pacote tool-esptoolpy, script Python)
    for padrao in ("tool-esptoolpy", "tool-esptoolpy@*"):
        for pasta in base.glob(padrao):
            script = pasta / "esptool.py"
            if script.exists():
                candidatos.append([sys.executable, str(script)])

    for cmd in candidatos:
        try:
            teste = subprocess.run(cmd + ["version"],
                                   capture_output=True, text=True, timeout=30)
            if teste.returncode == 0:
                return cmd
        except Exception:
            continue
    return None


def rodar(cmd):
    print(">>", " ".join(cmd))
    return subprocess.run(cmd, capture_output=True, text=True)


def detectar_tamanho(esptool, port):
    resultado = rodar(esptool + ["--port", port, "flash_id"])
    saida = resultado.stdout + resultado.stderr

    if resultado.returncode != 0:
        print(saida)
        raise SystemExit("[!] flash_id falhou. Verifique a porta e o cabo USB.")

    casamento = re.search(r"Detected flash size:\s*(\d+)\s*MB", saida)
    if not casamento:
        print(saida)
        raise SystemExit("[!] Nao consegui detectar o tamanho da flash.")
    return int(casamento.group(1)) * 1024 * 1024


def main():
    parser = argparse.ArgumentParser(
        description="Le a flash inteira do ESP32 para um arquivo .bin")
    parser.add_argument("--port", required=True, help="porta serial, ex.: COM5")
    parser.add_argument("--out", default="dump.bin",
                        help="arquivo de saida (padrao: dump.bin)")
    parser.add_argument("--baud", default="921600",
                        help="baud rate (padrao: 921600)")
    args = parser.parse_args()

    esptool = resolver_esptool()
    if not esptool:
        raise SystemExit("[!] esptool nao encontrado. Instale com: pip install esptool")

    print("[i] esptool:", " ".join(esptool))

    tamanho = detectar_tamanho(esptool, args.port)
    print(f"[i] flash detectada: {tamanho // (1024 * 1024)} MB")

    resultado = rodar(esptool + [
        "--port", args.port,
        "--baud", args.baud,
        "read_flash", "0", hex(tamanho), args.out,
    ])
    print(resultado.stdout)
    if resultado.stderr.strip():
        print(resultado.stderr)

    if resultado.returncode != 0:
        raise SystemExit("[!] falha ao ler a flash")

    destino = Path(args.out).resolve()
    print(f"[OK] dump salvo em {destino} ({destino.stat().st_size} bytes)")


if __name__ == "__main__":
    main()
