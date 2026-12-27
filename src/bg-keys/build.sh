#!/bin/sh
# Builds bg-keys.so for the reMarkable Paper Pro (aarch64) on Debian/Ubuntu.
# Needs: g++-aarch64-linux-gnu, qt6-base-dev (headers only), python3, and xovi's xovigen.py:
#   git clone https://github.com/asivery/xovi
set -e
XOVI=${XOVI:-../../../xovi}
Q=${QT_INCLUDE:-/usr/include/x86_64-linux-gnu/qt6}
mkdir -p build
python3 gen_tables.py keymaps.h
python3 "$XOVI/util/xovigen.py" -a aarch64 -o build/xovi.c -H build/xovi.h bg-keys.xovi
aarch64-linux-gnu-gcc -D_GNU_SOURCE -fPIC -O2 -c build/xovi.c -o build/xovi.o
aarch64-linux-gnu-g++ -std=c++17 -fPIC -O2 -Wall -Wextra -DQT_NO_VERSION_TAGGING -DQT_NO_DEBUG \
  -fno-exceptions -fno-stack-protector -I build -I"$Q" -I"$Q/QtCore" -I"$Q/QtGui" -c main.cpp -o build/main.o
aarch64-linux-gnu-g++ -shared -s -o bg-keys.so build/main.o build/xovi.o
echo "Built bg-keys.so"
