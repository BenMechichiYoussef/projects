[All projects](../../../README.md) / [School projects](../../README.md) / [Robotics](../README.md)

# Track'Teur

A small 4×4 robot that follows a person wearing a light beacon. One camera, one ESP32 board.

| | |
|---|---|
| **Context** | School project, 2026–2027, team of 7 |
| **My role** | Two friends and I led the project. I worked mainly on the code and image processing. |
| **Tools** | C++, ESP32-CAM, PlatformIO, FreeRTOS |

| The robot in action | The robot | The beacon |
|---|---|---|
| <img src="images/demo.gif" width="240" alt="The robot follows a person wearing the beacon on their belt"> | <img src="images/robot.jpg" width="260" alt="Robot seen from above: camera board, motor driver, battery holder and four wheels"> | <img src="images/beacon.jpg" width="260" alt="White LED on its aluminium plate"> |

## In short

- **Goal:** a robot that follows one person on its own, keeps its distance, and ignores the other lights in the room.
- **Method:** the camera finds the beacon, the code turns its position into a direction and a distance, then drives the wheels.
- **Result:** the robot follows a person along a whole lecture hall, stops in front of them, and backs away if they come closer.

**On this page:** [Documents](#documents) · [The robot](#the-robot) · [The beacon](#the-beacon-from-infrared-to-white) · [How it works](#how-it-works) · [Problems we solved](#problems-we-solved) · [Results](#results) · [Limits](#limits-and-next-steps) · [Code](#code)

## Documents

| Document | Content |
|---|---|
| [Technical details](TECHNICAL.md) | Image processing, equations, motor control |
| [Full report (PDF, in French)](report/trackteur-report-fr.pdf) | Models, equations and results, 22 pages |
| [Final presentation (PDF, in French)](report/trackteur-slides-fr.pdf) | Beacon trials, problems, planning and risks, 24 slides |
| [Source code](code) | Final robot program and web page |
| [Video 1](videos/1-beacon-on-belt.mp4) | The beacon is worn on the belt |
| [Video 2](videos/2-forward-back-turn.mp4) | The robot moves forward, backs away and turns |

## The robot

We started from a 4×4 robot kit with an ESP32-CAM and added an ultrasonic sensor. At first we could only drive it from a phone. All the tracking had to be built.

<img src="images/robot-front.jpg" width="560" alt="Robot seen from the front: camera board in the middle, two wheels on the sides">

| Camera board | Motor driver | Wheel and motor |
|---|---|---|
| <img src="images/camera-board.jpg" height="280" alt="ESP32-CAM board with its camera, mounted at the front of the robot"> | <img src="images/motor-driver.jpg" height="280" alt="Red L298N motor driver board, with its screw terminals"> | <img src="images/wheel-and-motor.jpg" height="280" alt="Yellow DC gear motor and its wheel"> |

| Part | Reference | Use |
|---|---|---|
| Board and camera | ESP32-CAM, OV3660 sensor | Sees the beacon and runs the whole program |
| Motors | 4 DC motors, 2 per side | Turn by driving the left and right sides differently |
| Motor driver | L298N | Powers the motors |
| Ultrasonic sensor | Seeed Grove V2.0 | Measures the distance and stops the robot before an obstacle |

## The beacon: from infrared to white

> Technical part: [full report](report/trackteur-report-fr.pdf), section 2, pages 5 and 6 (in French).

The beacon is the light that the person wears. If the camera sees it badly, no program can find it. We tested four light sources.

| 1. Infrared diodes | 2. Phone flash | 3. Infrared 3 W LED | 4. White 3 W LED |
|---|---|---|---|
| <img src="images/beacon-1-ir-diodes.jpg" width="200" alt="Three small infrared diodes on a breadboard"> | <img src="images/beacon-2-phone-flash.jpg" width="200" alt="Phone with its flash on"> | <img src="images/beacon-3-ir-led.jpg" width="200" alt="Infrared LED on its aluminium plate, seen pink by a phone camera"> | <img src="images/beacon-4-white-led.jpg" width="200" alt="White LED switched on, very bright"> |
| Not seen by the camera | Seen at once | Small dot, almost lost at 2.5 m | Large bright spot, seen up to 3 to 4 m |
| Dropped | Used to develop the code | Dropped | **Kept** |

And this is what the robot sees:

| 1. Infrared diodes | 2. Phone flash | 3. Infrared 3 W LED |
|---|---|---|
| <img src="images/view-window.jpg" width="260" alt="Robot view: only the window appears, the beacon is not seen"> | <img src="images/view-flash.jpg" width="260" alt="Robot view: the flash is a bright spot, circled as the target"> | <img src="images/view-ir-led.jpg" width="260" alt="Robot view: the infrared LED is only a small dot"> |
| Only the window appears | The flash is a clear target | The LED is only a small dot |

**Why white and not infrared?** The camera has a filter that blocks most of the infrared light. An infrared beacon would be more discreet, but this camera hardly sees it.

| Infrared LED, 3 W | White LED, 3 W |
|---|---|
| <img src="images/led-infrared.jpg" width="240" alt="Close-up of the infrared LED, with a clear chip"> | <img src="images/led-white.jpg" width="240" alt="Close-up of the white LED, with a yellow chip"> |

<img src="images/infrared-test.jpg" width="300" alt="The infrared beacon held in front of the robot during a test">

*Test of the infrared beacon, held in front of the robot.*

The two 3 W beacons use the same circuit: 4 AA batteries, four resistors in series (7.6 Ω in total) and the LED, glued on an aluminium plate that keeps it cool. The white LED receives about 0.34 A, so about 1.1 W, more than ten times the power of the first diodes.

<img src="images/white-beacon.jpg" width="520" alt="White beacon seen from above: LED on its plate, resistors and wires on a breadboard, battery holder underneath">

*The final beacon, switched off: the LED on its plate, and the resistors on the right.*

## How it works

> Technical part: [full report](report/trackteur-report-fr.pdf), sections 3 to 6, pages 7 to 14 (in French), or the [short English version](TECHNICAL.md).

```mermaid
flowchart LR
  A[Take a<br>dark image] --> B[Find the<br>bright spots] --> C[Score them,<br>keep the best] --> D[Compute angle<br>and distance] --> E[Drive the<br>wheels] --> A
```

**1. Take a dark image.** The camera is set very dark. The room disappears and the LED stays.

| Normal exposure | Dark exposure |
|---|---|
| <img src="images/exposure-high.jpg" width="220" alt="Normal image: the room, the person and the robot are visible"> | <img src="images/exposure-low.jpg" width="220" alt="Dark image: only the LED is visible"> |

**2. Find the bright spots.** Each point is compared with what surrounds it. An LED is much brighter than its surroundings, a lit wall is not.

**3. Score them.** Each light gets a score for its brightness, shape, stability and colour. The best one is the target. Below, the beacon is tracked and the other light is rejected.

<img src="images/robot-view.jpg" width="420" alt="Robot view: the beacon is tracked, another light is rejected">

**4. Compute the angle and the distance.** The position of the LED in the image gives its direction. Its height gives the distance: the closer the person, the higher the LED appears.

![Side view: distance from the height of the LED](images/distance.png)

**5. Drive the wheels.** A PD controller turns the robot towards the beacon. If the beacon is far to the side, the robot turns in small steps and waits 0.25 s after each one to take a sharp picture.

### The four modes

| Mode | What the robot does |
|---|---|
| Aim | Turns to keep the beacon in the centre, without moving forward |
| Follow | Aims and moves forward, or slowly backs away if the person is too close |
| Search | After a loss, waits 2 seconds, then looks to each side, up to 70° |
| Lost | Stops if the search finds nothing |

### Safety and phone control

- The robot never moves by itself when switched on.
- It stops if an obstacle is closer than 12 cm.
- The motors are cut if no image arrives for 600 ms.
- It creates its own Wi-Fi network. A web page shows what it sees and lets us change the settings, choose a target or run the motor tests.

One core of the ESP32 runs the images and the wheel control. The other runs the web page, the ultrasonic sensor and the safety stop.

## Problems we solved

| Problem | Solution |
|---|---|
| The camera could not see our first infrared beacon, for about two weeks | Work with a phone flash first, then compare two 3 W LEDs |
| Windows, lamps and reflections were taken for the beacon | Very dark image, and each point compared with what surrounds it |
| The robot jumped from one light to another | A score for each light. The target only changes if another light stays clearly better for 5 images in a row |
| The robot reacted too late | Faster code: 86 ms, then 35 ms per image |
| The image was blurred when turning | Small turns, with a 0.25 s pause to take a sharp picture |
| The motors did not start at low power | A test finds the starting power, and the code skips the range below it |
| Weak batteries restarted the robot | Fully charged batteries |

## Results

> Technical part: [full report](report/trackteur-report-fr.pdf), section 7, pages 15 and 16 (in French).

The robot sees the LED well and follows it correctly. It lines up with the LED, moves towards it, and backs away when the person gets too close.

| Follows the beacon on the belt | Turns to keep it in view | Stops in front of the person |
|---|---|---|
| <img src="images/belt.jpg" height="330" alt="The person walks with the beacon on their belt, the robot follows"> | <img src="images/turns.jpg" height="330" alt="The robot turns towards the beacon"> | <img src="images/stops.jpg" height="330" alt="The robot has stopped in front of the person"> |

| Requirement | Result |
|---|---|
| Follow the person alone | Yes, along the whole lecture hall |
| Keep a good distance | Stops at a little over 1 m (robot's own estimate) and backs away if needed |
| Ignore other lights | Yes in a dark room, less reliable in a bright one |
| Find the person again | Looks to each side, then stops if nothing is found |
| Discreet infrared beacon | No, replaced by the white LED |

| Measure | Value |
|---|---|
| Frame rate | about 14 images per second, 7 to 10 with the web page open |
| Computing time per image | 86 ms, then 35 ms with lookup tables |
| Camera calibration error | 1.8 px on 7 points |
| Range of the white beacon | seen up to 3 to 4 m |

## Limits and next steps

- Detection works less well in a bright room.
- The real stopping distance has not been measured.
- A small, round, bright light can still be mistaken for the beacon.
- The small turns are safe but slow.
- Next: remove the infrared filter of the camera and add one that blocks visible light. The room would disappear and an infrared beacon would become easy to see. A blinking beacon would also help to ignore the other lights.

## Code

> Technical part: [full report](report/trackteur-report-fr.pdf), appendices A to C, pages 18 to 22 (in French): settings, code extracts and code review.

The firmware is in [`code`](code) (PlatformIO, Arduino framework). Names and comments are in French.

| File | Role |
|---|---|
| `src/main.cpp` | Camera, motors, ultrasonic sensor, modes, web server |
| `src/vision.h` | Beacon detection and tracking |
| `src/geometry.h` | Camera model: pixel to bearing and distance |
| `src/control.h` | Wheel speed control |
| `src/zonemorte.h` | Motor dead-zone test |
| `src/page.h` | Web page to watch and tune the robot |
| `src/stats.h` | Trial counters: target seen, lost, found again |

How to build and use it: [`LISEZMOI.md`](code/LISEZMOI.md) (in French).

Set your own Wi-Fi password (`change-me`) in `src/main.cpp` and `platformio.ini` before flashing.
