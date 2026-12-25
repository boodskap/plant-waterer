"""Plant waterer board for the shared solar case. x and y are the case's own (middle of the base = 0, 0)."""
from boardkit import Board, run
# The missing corner leaves the tray's wire opening free, and one of the holes for a cable tie
b = Board("plant_waterer", "Plant waterer board",
          outline=[(-34, -19.2, 4.5), (34, -19.2, 4.5), (34, 20, 4.5), (-11, 20), (-11, 10.2), (-34, 10.2)],
          notes=["Pins as in plant_waterer.ino: D0 probe signal, D6 probe power (LOW = on), D7 pump.",
                 "The pump runs only while D7 keeps changing: C3 and C5 block a steady level.",
                 "Q3 and Q4 are in series, each with its own drive, so that one failed transistor cannot keep the pump on."])
# The radio boards' pins keep clear of the tray's steel screw heads at (31, 15.5) and (31, -15.5): don't move them outward
b.core(xiao=(20.3, 9.6), wio=(20.3, -9.0), rot=-90, d0="PROBE_OUT", d6="PROBE_ON", d7="PUMP_DRIVE")
b.battery(plug=(-31.0, 5.2), fet=(13.9, 10.4), res=(14.1, 6.4))
b.solar(panel=(-7.8, 13.9), switch=(0.6, 13.9), zener=(16.7, -6.4), schottky=(20.3, -6.4), zener_rot=90, schottky_rot=90)
B = "Power switch and plug for the soil probe"
b.pnp_switch(2, "PROBE_ON", "PROBE_PWR", q=(21.5, -12.4), rb=(24.9, -12.4), rp=(27.5, -12.4), rb_rot=90, rp_rot=90, block=B)
b.jst("J4", "XH", 4, "PROBE", {1: "PROBE_PWR", 2: "PROBE_OUT", 3: "GND", 4: None}, (-6.6, -13.8), 0, {1: "V+", 2: "OUT", 3: "G"}, B)
B = "Pump switch: two transistors in series, each on only while D7 keeps changing"
for r1, c1, d, c2, r2, q, at in (("R6", "C3", "D3", "C4", "R7", "Q3", [(-23.2, 7.4), (-19.2, 7.4), (-19.2, 3.6), (-23.4, 4.2), (-23.4, 1.4)]),
                                 ("R8", "C5", "D4", "C6", "R9", "Q4", [(-7.6, 3.4), (-3.4, 3.4), (1.2, 3.0), (-3.4, -0.4), (-7.6, -0.4)])):
    b.res(r1, "1k", {1: "PUMP_DRIVE", 2: f"{q}_AC"}, at[0], block=B)
    b.cap(c1, "1uF", {1: f"{q}_AC", 2: f"{q}_X"}, at[1], block=B)
    b.add(d, "Diode:BAT54S", "Package_TO_SOT_SMD:SOT-23", "BAT54S", {1: "GND", 2: f"{q}_GATE", 3: f"{q}_X"}, at[2], 0, "BAT54S", "Two Schottky diodes in series, SOT-23", B)
    b.cap(c2, "1uF", {1: f"{q}_GATE", 2: "GND"}, at[3], block=B)
    b.res(r2, "100k", {1: f"{q}_GATE", 2: "GND"}, at[4], block=B)
b.add("Q3", "Transistor_FET:AO3400A", "Package_TO_SOT_SMD:SOT-23", "AO3400A", {1: "Q3_GATE", 2: "GND", 3: "MID_PWR"}, (-18.0, -1.4), 0, "AO3400A", "N-channel MOSFET, SOT-23", B)
b.add("Q4", "Transistor_FET:AO3400A", "Package_TO_SOT_SMD:SOT-23", "AO3400A", {1: "Q4_GATE", 2: "MID_PWR", 3: "PUMP-_PWR"}, (-18.0, -6.0), 0, "AO3400A", "N-channel MOSFET, SOT-23", B)
b.add("F1", "Device:Polyfuse", "Fuse:Fuse_1206_3216Metric", "500mA", {1: "BAT+", 2: "PUMP+_PWR"}, (-31.6, -2.0), 90, "PTC 500 mA hold 1206", "Resettable fuse, 500 mA hold, at least 6 V, 1206", B)
b.add("D5", "Diode:1N5819", "Diode_SMD:D_SMA", "SS14", {1: "PUMP+_PWR", 2: "PUMP-_PWR"}, (-25.6, -2.4), 0, "SS14", "Schottky diode 40 V 1 A, SMA (1N5819 type)", B)
b.cap("C7", "100nF", {1: "PUMP+_PWR", 2: "PUMP-_PWR"}, (-25.6, -6.0), block=B)
b.jst("J5", "XH", 5, "PUMP", {1: "PUMP+_PWR", 2: "PUMP+_PWR", 3: None, 4: "PUMP-_PWR", 5: "PUMP-_PWR"}, (-30.4, -13.8), 0, {1: "+", 2: "+", 4: "-", 5: "-"}, B)
b.radio_caps(c10u=(28.5, -5.0), c100n=(24.6, -9.2), rot10=90)
run(b)
