#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
python3 ../../corpus.py --check
g++ -std=c++17 -O3 -I../moteur compare.cpp spellingoptimizer.cpp -o compare
python3 prep.py > buildlog
printf '%s\n' *.in | xargs -P 2 -n1 sh -c './compare "$0" > "${0%.in}.res"'
python3 report.py
python3 analyse.py
