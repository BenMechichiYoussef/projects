[All projects](../../../README.md) / [School projects](../../README.md) / [Robotics](../README.md)

# Energy-harvesting swing

A wooden swing prototype that turns its motion into electricity through a freewheel, a bicycle chain and a small DC generator.

| | |
|---|---|
| **Context** | TIPE, the research project of French preparatory classes, 2024–2025, team of 2 |
| **My role** | We did everything together: design, build, measurements and analysis |
| **Tools** | LabVIEW, NI USB-6009, Arduino, Python |

## In short

- **Question:** can the back-and-forth motion of a swing produce electricity?
- **Method:** build a small swing, connect it to a generator, then measure its motion and the voltage.
- **Result:** it works, but the power is tiny. The measurements show where the energy is lost.

<img src="images/final-prototype.jpg" width="320" alt="Final prototype">

## Documents

| Document | Content |
|---|---|
| [Presentation (PDF, in French)](docs/slides-fr.pdf) | Design, theory, measurements and results, 32 slides |
| [Code](code) | Angle sensor (Arduino), plots and power (Python) |

## How it works

> Technical part: [presentation](docs/slides-fr.pdf), slides 4 to 8 (in French).

```mermaid
flowchart LR
  A[Swing] --> B[Main axle] --> C[Freewheel<br>one direction only] --> D[Chain and<br>small sprocket] --> E[Generator] --> F[Voltage]
```

The swing turns the main axle. A freewheel passes the motion on in one direction only, a chain drives a smaller sprocket, and the sprocket spins the generator. A pulley keeps the chain tight.

| Chain drive | Swing arm with a 2.7 kg mass | Generator and NI USB-6009 |
|---|---|---|
| <img src="images/chain-drive.jpg" width="240" alt="Large sprocket, chain and tension pulley"> | <img src="images/swing-arm-with-mass.jpg" width="240" alt="Swing arm with a round mass at its end"> | <img src="images/generator-and-daq.jpg" width="240" alt="Generator next to the white NI USB-6009 box"> |

## Building it

| 1. Take a freewheel from a bicycle wheel | 2. Build the wooden frame | 3. Fix the generator |
|---|---|---|
| <img src="images/bicycle-wheel.jpg" width="240" alt="Bicycle wheel used for its freewheel"> | <img src="images/frame.jpg" width="240" alt="Wooden frame in the workshop"> | <img src="images/generator.jpg" width="240" alt="Generator on its wooden support"> |

Three problems had to be solved:

- **Balance:** the weight of the wheel unbalanced the frame.
- **Friction:** the axle rubbed on the frame, and the chain added its own friction.
- **Gear ratio:** the generator has to spin much faster than the swing, so the size of the two sprockets had to be chosen carefully.

The generator was tested alone first, with an optical tachometer: 1570 rpm at 13.3 V and 0.5 A.

## What we measured

> Technical part: [presentation](docs/slides-fr.pdf), slides 11 to 15 (in French).

A potentiometer on the axle gives the angle. Every test starts with a release at 90°.

| Angle sensor on the axle | First try with an Arduino |
|---|---|
| <img src="images/angle-sensor.jpg" width="240" alt="Potentiometer mounted on the axle"> | <img src="images/arduino-test.jpg" width="240" alt="Angle sensor connected to an Arduino board"> |

- **First try, Arduino:** we could not get a usable real-time plot of the angle.
- **Second try, LabVIEW with an NI USB-6009:** this worked, for both the angle and the generator voltage.

## Results

> Technical part: [presentation](docs/slides-fr.pdf), slides 16 to 24 (in French). The power calculation is on slide 31.

**The chain is the main brake.** With the same mass, the swing oscillates longer once the chain is removed.

<img src="images/chain-effect.png" width="560" alt="Angle sensor voltage with and without the chain">

**The 2.7 kg mass gives more oscillations.**

A small weight at the end of an arm behaves like a simple pendulum, and a bare arm like a solid rod. We compared the measured period with both models.

| Case | Measured period | Simple pendulum model | Solid rod model |
|---|---|---|---|
| Without the mass | 1.32 s | 1.46 s | 1.02 s |
| With the 2.7 kg mass | 1.55 s | 1.46 s | 1.02 s |

The simple pendulum is the closer model, mostly when the mass is on: the weight is then concentrated at the end of the arm.

<img src="images/oscillations-with-mass.png" width="560" alt="Swing motion with the mass">

**The generator itself brakes the swing very little.** Removing it changes the motion much less than removing the chain.

**The generator only produces voltage in short pulses**, because the freewheel lets go on the way back.

<img src="images/generator-voltage.png" width="560" alt="Generator voltage with the mass">

**The measured power is tiny.** Across a 1.8 MΩ resistor, the voltage peaks at 0.12 V, so about 8 nW at peak and 0.9 nW on average.

<img src="images/load-voltage.png" width="560" alt="Voltage across the resistor during five seconds">

## Limits and next steps

- 1.8 MΩ is far above the generator's internal resistance (0.73 Ω), so almost no current flows. A test with a much smaller load would show what the generator can really deliver.
- Friction in the chain and the gear ratio are the first things to improve.
- Storing the energy in a battery was not tested.

## Code

- [`code/potentiometer.ino`](code/potentiometer.ino): reads the angle sensor.
- [`code/analyse.py`](code/analyse.py): plots a recording and computes the mean power.

Both were cleaned up from the versions used during the project. The raw recordings are not included.
