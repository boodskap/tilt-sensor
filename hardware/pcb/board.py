"""Tilt sensor board for the shared solar case. x and y are the case's own (middle of the base = 0, 0)."""
from boardkit import Board, run
# The left end of the tray stays free for the plugs' wires and the tilt board's lead, which comes up there.
# The board lies on foam tape, and a foam pad between the LoRa board and the hood's roof holds it down (see the README)
b = Board("tilt_sensor", "Tilt sensor board", version="0.1", date="2026-12-26",
          outline=[(-9.5, -20, 0.4), (34, -20, 4.5), (34, 20, 4.5), (-9.5, 20), (-9.5, 10), (-17, 10), (-17, -18.8), (-9.5, -18.8, 0.4)],
          notes=["Pins as in tilt_sensor.ino: D6 SCL, D7 SDA. D0 is free.",
                 "The tilt board (EVAL-ADXL355-PMDZ) sits in the mount below the case, on a lead of four wires.",
                 "On the tilt board, join its pins 3 (MISO) and 4 (SCLK) to pin 5 (GND). That chooses I2C and address 0x1D."])
# The radio boards' pins keep clear of the tray's two steel screw heads at (31, 15.5) and (31, -15.5): don't move them outward
b.core(xiao=(20.3, 9.6), wio=(20.3, -9.0), rot=-90, d0=None, d6="SCL", d7="SDA")
b.battery(plug=(-5.2, 14.5), fet=(13.9, 10.4), res=(14.1, 6.8), plug_rot=90)
b.solar(panel=(-4.5, 2.0), switch=(5.0, 9.0), zener=(16.3, -6.4), schottky=(19.9, -6.4), panel_rot=90, switch_rot=90, zener_rot=90, schottky_rot=90)
B = "Tilt board (EVAL-ADXL355-PMDZ), in the mount"
b.jst("J4", "XH", 4, "TILT", {1: "+3V3", 2: "GND", 3: "SCL", 4: "SDA"}, (5.0, -13.0), 90, {1: "3V", 2: "G", 3: "CL", 4: "DA"}, B)
# Pull-ups of the two data wires. The tilt board has none
b.res("R2", "4.7k", {1: "+3V3", 2: "SCL"}, (24.2, -12.4), 90, block=B)
b.res("R3", "4.7k", {1: "+3V3", 2: "SDA"}, (27.4, -12.4), 90, block=B)
b.cap("C3", "1uF", {1: "+3V3", 2: "GND"}, (-4.2, -13.0), 90, "0805", "X7R 16 V", B)
b.radio_caps(c10u=(28.1, -5.0), c100n=(24.2, -6.0), rot10=90)
run(b)
