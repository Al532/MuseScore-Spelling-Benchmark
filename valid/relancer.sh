#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
python3 ../corpus.py --check
unset MODEL RARE LIMIT KEY HOM SOFT
g++ -std=c++17 -O2 moteur/standard.cpp -o std
g++ -std=c++17 -O3 validate.cpp moteur/model.cpp -o val
python3 inputs.py >buildlog
printf '%s\n' *.in | xargs -P 5 -n1 sh -c './val "$0" > "${0%.in}.out"'
python3 stats.py > bilan
bash actuel/run.sh
