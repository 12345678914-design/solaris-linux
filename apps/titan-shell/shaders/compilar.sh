#!/bin/bash
# Compila los shaders de titan-shell a .qsb (Qt 6). Hace falta qt6-shadertools.
cd "$(dirname "$0")" || exit 1
QSB=$(command -v qsb || echo /usr/lib/qt6/bin/qsb)
for f in *.frag; do
    "$QSB" --glsl "100 es,120,150" --hlsl 50 --msl 12 -o "$f.qsb" "$f" || exit 1
done
