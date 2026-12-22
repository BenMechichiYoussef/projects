"""Plot a LabVIEW recording and compute the mean power in the load resistor.

Usage: python analyse.py recording.txt [--resistance 1.8e6]
The file has one header line, then two tab-separated columns: time (s), voltage (V).
"""
import argparse

import matplotlib.pyplot as plt


def read_recording(path):
    times, voltages = [], []
    with open(path) as f:
        next(f)  # header
        for line in f:
            if not line.strip():
                continue
            t, u = line.replace(",", ".").split("\t")[:2]
            times.append(float(t))
            voltages.append(float(u))
    return times, voltages


def mean_power(times, voltages, resistance):
    """Trapezoidal integration of u(t)^2 / R, divided by the duration."""
    energy = 0.0
    for i in range(1, len(times)):
        dt = times[i] - times[i - 1]
        energy += (voltages[i] ** 2 + voltages[i - 1] ** 2) / 2 * dt / resistance
    return energy / (times[-1] - times[0])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("recording")
    parser.add_argument("--resistance", type=float, help="load in ohms")
    args = parser.parse_args()

    times, voltages = read_recording(args.recording)
    if args.resistance:
        print(f"Mean power: {mean_power(times, voltages, args.resistance):.3e} W")

    plt.plot(times, voltages)
    plt.xlabel("Time (s)")
    plt.ylabel("Voltage (V)")
    plt.grid(True)
    plt.show()
