#!/bin/sh
# Checks that need no hardware. Needs g++.
# The radio messages and the payload formatter are tested in the receiver's repository.
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
# The sketch itself, with stand-ins for the board and for sensor_node.h
cp firmware/tilt_sensor/tilt_sensor.ino firmware/tilt_sensor/tilt_math.h firmware/tilt_sensor/tilt_chip.h firmware/tilt_sensor/config.h firmware/tilt_sensor/sensor_link.h "$out"
cp tests/fake_node/*.h tests/test_sketch.cpp "$out"
g++ -std=c++14 -O1 -Wall -Wextra -I"$out" "$out/test_sketch.cpp" -o "$out/sketch"
"$out/sketch"
