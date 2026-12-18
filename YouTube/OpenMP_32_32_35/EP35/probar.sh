#!/bin/bash
# Compila y ejecuta todos los ejemplos desde Ubuntu sin dejar binarios en Git.
set -e
cd "$(dirname "$0")"
export OMP_DYNAMIC=false
carpeta=$(mktemp -d)
for fuente in [0-9][0-9]_*.c
do
    echo "=== $fuente ==="
    gcc -Wall -Wextra -fopenmp "$fuente" -o "$carpeta/ejemplo"
    "$carpeta/ejemplo"
done
rm "$carpeta/ejemplo"
rmdir "$carpeta"
