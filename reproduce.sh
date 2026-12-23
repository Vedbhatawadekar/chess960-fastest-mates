#!/bin/bash
# Rebuilds every result from nothing. Needs: a C++17 compiler (clang++ or g++), Python 3 with the "chess" package, curl.
# Takes several minutes on a 10-core laptop. Works in ./build and leaves the published files alone, then compares.
set -euo pipefail
cd "$(dirname "$0")"; PY=${PYTHON:-python3}; CXX=${CXX:-c++}
rm -rf build; mkdir -p build/games build/data
$CXX -O3 -march=native -std=c++17 -pthread src/mates.cpp  -o build/mates
$CXX -O3 -march=native -std=c++17 -pthread src/check2.cpp -o build/check2
$PY src/make_starts.py > build/starts.txt; cmp build/starts.txt data/starts.txt
echo "1. Move generator against published counts (960 positions, depth 5)"
curl -sfL https://raw.githubusercontent.com/AndyGrant/Ethereal/master/src/perft/fischer.epd -o build/fischer.epd
awk -F' ;' '{print NR-1" "$1}' build/fischer.epd > build/perft_in.txt
awk -F' ;' '{s=NR-1; for(i=2;i<=6;i++){split($i,a," "); s=s" "a[2]} print s}' build/fischer.epd > build/perft_expected.txt
./build/mates perft 5 < build/perft_in.txt | sort -n > build/perft_ours.txt
cmp build/perft_ours.txt build/perft_expected.txt; echo "   ok"
echo "2. Exhaustive search"
./build/mates search 1 6 build/games < build/starts.txt | sort -n > build/search.txt
awk '{split($(NF-2),x,"y");split($NF,a,"=");print $1,x[2],a[2]}' build/search.txt > build/mates_counts.txt
cmp build/mates_counts.txt tests/mates_counts.txt; echo "   ok"
echo "3. Second program"
./build/check2 5 < build/starts.txt | sort -n > build/c5.txt
awk 'NR==FNR{if($3==0)a[$1];next} $1 in a' build/c5.txt build/starts.txt | ./build/check2 6 > build/c6.txt
awk '$3>0' build/c5.txt | cat - build/c6.txt | sort -n > build/check2_counts.txt
cmp build/check2_counts.txt build/mates_counts.txt; echo "   ok"
echo "4. Replay all games with python-chess; mirror test"
$PY src/build_data.py build/games build/data > build/stats.txt
$PY src/mirror_check.py build/games
cmp build/data/summary.csv data/summary.csv
gzip -dc build/data/all_games.csv.gz | cmp - <(gzip -dc data/all_games.csv.gz)
echo "ALL CHECKS PASSED"
