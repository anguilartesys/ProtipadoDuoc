#!/bin/sh
# 10 corridas de 5 minutos con distinta semilla. Deja los resultados en corridas.csv
g++ -std=gnu++17 -O1 -I. -o simular simular.cpp || exit 1
echo "corrida;esquivados;roces;ms_contacto;cobertura_pct" > corridas.csv
for n in 1 2 3 4 5 6 7 8 9 10; do
  SEMILLA=$n ./simular | sed -n 's/Automático 5 min: \([0-9]*\) obstáculos esquivados, \([0-9]*\) roces (\([0-9]*\) ms en contacto), cobertura \([0-9.]*\) %/'"$n"';\1;\2;\3;\4/p' >> corridas.csv
done
cat corridas.csv
