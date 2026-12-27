#!/bin/sh
# Builds the on-screen keyboard file. Needs only python3.
# make_rcc.py is from https://github.com/vivimage/remarkable-russian-keyboard (MIT).
set -e
python3 make_bg.py phonetic bg_phonetic.json
python3 make_rcc.py build bulgarian-keyboard-phonetic.rcc misc/keyboards/bg_BG/keyboard_layout.json=bg_phonetic.json
echo "Built bulgarian-keyboard-phonetic.rcc"
