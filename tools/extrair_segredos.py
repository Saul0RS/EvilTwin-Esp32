#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Projeto #1 - Procura segredos no dump da flash
----------------------------------------------
Varre o .bin gerado pelo dump_flash.py procurando padroes de
credenciais e, opcionalmente, lista todas as strings legiveis.

Uso:
    python tools/extrair_segredos.py dump.bin
    python tools/extrair_segredos.py dump.bin --todos
    python tools/extrair_segredos.py dump.bin --segredo "Senha_WiFi_Do_Lab_2026"
"""

import argparse
import re
from pathlib import Path

# Padroes comuns de segredo que aparecem em firmware mal feito.
PADROES = [
    ("chave estilo Stripe", rb"sk_live_[A-Za-z0-9_\-]{8,}"),
    ("token de dispositivo", rb"tok_[A-Za-z0-9_\-]{6,}"),
    ("AWS access key", rb"AKIA[0-9A-Z]{16}"),
    ("JWT", rb"eyJ[A-Za-z0-9_\-]{8,}\.[A-Za-z0-9_\-]{8,}\.[A-Za-z0-9_\-]{8,}"),
    ("Bearer token", rb"Bearer\s+[A-Za-z0-9_\-\.]{10,}"),
]


def imprimir_strings(dados, minimo):
    for casamento in re.finditer(rb"[\x20-\x7e]{%d,}" % minimo, dados):
        yield casamento.start(), casamento.group().decode("latin-1")


def main():
    parser = argparse.ArgumentParser(
        description="Procura segredos e strings no dump da flash")
    parser.add_argument("dump", help="arquivo .bin gerado pelo dump_flash.py")
    parser.add_argument("--segredo", action="append", default=[],
                        help="valor conhecido a procurar (pode repetir)")
    parser.add_argument("--min", type=int, default=6,
                        help="tamanho minimo das strings (padrao: 6)")
    parser.add_argument("--todos", action="store_true",
                        help="lista todas as strings legiveis")
    args = parser.parse_args()

    dados = Path(args.dump).read_bytes()
    print(f"[i] {len(dados)} bytes lidos de {args.dump}\n")

    achou = False

    for nome, regex in PADROES:
        for casamento in re.finditer(regex, dados):
            achou = True
            print(f"[{nome}] 0x{casamento.start():06X}  "
                  f"{casamento.group().decode('latin-1')}")

    for valor in args.segredo:
        alvo = valor.encode("utf-8")
        inicio = 0
        while True:
            indice = dados.find(alvo, inicio)
            if indice < 0:
                break
            achou = True
            print(f"[informado] 0x{indice:06X}  {valor}")
            inicio = indice + 1

    if not achou:
        print("[!] nenhum padrao conhecido encontrado; use --todos ou --segredo")

    if args.todos:
        print("\n--- strings ---")
        for offset, texto in imprimir_strings(dados, args.min):
            print(f"0x{offset:06X}  {texto}")


if __name__ == "__main__":
    main()
