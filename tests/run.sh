#!/bin/sh
# Checks that need no hardware. Needs g++.
# The radio messages and the payload formatter are tested in the receiver's repository.
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
cd firmware/plant_waterer
cp plant_waterer.ino water_plan.h soil_math.h config.h sensor_link.h "$out"
cd ../..
cp tests/fake_node/*.h tests/test_sketch.cpp "$out"
g++ -std=c++11 -Wall -Wextra -I"$out" tests/test_soil_math.cpp -o "$out/soil"
"$out/soil"
# The sketch itself, with stand-ins for the board and for sensor_node.h, and a pretend pot
g++ -std=c++11 -Wall -Wextra -I"$out" "$out/test_sketch.cpp" -o "$out/sketch"
"$out/sketch"
