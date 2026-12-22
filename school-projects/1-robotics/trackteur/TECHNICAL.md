# Track'Teur: technical details

[Back to the project page](README.md)

This page is a short English version of our [project report](report/trackteur-report-fr.pdf). It follows the information from the beacon to the wheels.

```mermaid
flowchart LR
  A[White LED beacon] --> B[Camera<br>320 x 240]
  B --> C[Detection<br>vision.h]
  C --> D[Bearing and distance<br>geometry.h]
  D --> E[Control<br>control.h]
  E --> F[L298N and 4 motors]
  U[Ultrasonic sensor] --> D
  W[Web page over Wi-Fi] <--> C
```

## 1. The beacon

> Full details: [full report](report/trackteur-report-fr.pdf), section 2, pages 5 and 6 (in French).

We tried four beacons.

| Beacon | Result |
|---|---|
| Small infrared diodes (940 nm) | too weak, the camera does not see them |
| Phone flash | seen at once, still our backup |
| 3 W infrared LED (850 nm) | very small dot, almost lost at 2.5 m |
| **3 W white LED** | large, clear spot: kept |

The camera has a filter that blocks most infrared light, which is why the white LED works better.

The LED runs on 4 AA batteries with 7.6 Ω in series:

$$I = \frac{U_{batteries} - V_F}{R} = \frac{5.8 - 3.2}{7.6} \approx 0.34\ \text{A}$$

The battery voltage is an estimate, not a measurement. The LED gets about 1 W and is glued to an aluminium plate that keeps it cool.

## 2. Finding the LED in the image

> Full details: [full report](report/trackteur-report-fr.pdf), section 4, pages 7 to 9 (in French).

The exposure is short and fixed, so the room looks dark and the LED stays bright.

**Smaller image.** Each 2 × 2 block becomes one pixel. We keep the maximum, not the average, because a distant LED can be only one pixel wide.

**Local contrast.** We estimate the background $F$ around each pixel and subtract it from the brightness $Y_r$:

$$C(x, y) = Y_r(x, y) - F(x, y)$$

A small bright LED gives a large $C$. A large bright wall raises its own background, so $C$ stays close to 0.

**Two thresholds.** A spot starts on a pixel with $Y_r \ge 200$ and $C \ge 90$. It then grows over its neighbours while $C \ge 25$. Spots that are too large, such as windows, are removed.

**Centre of the spot.** The centre is an average weighted by brightness, on the full-size image. It is more precise than one pixel.

![Raw view and processed view, with the chosen target circled](images/raw-and-processed.jpg)

## 3. Choosing the right light

Each light is followed from one image to the next. When the robot turns, the code predicts how far the image will slide. Each light then gets a score:

$$S = 0.40\,S_{brightness} + 0.30\,S_{shape} + 0.20\,S_{continuity} + 0.10\,S_{colour}$$

- A light needs at least 0.55 to be accepted.
- The current target gets a bonus of 0.10, so the robot does not switch at the slightest noise.
- If the target weakens for a moment, it is kept for 0.4 s.

A ceiling light is as bright as the LED, but it is long, so it loses most of its shape points.

<img src="images/robot-view.jpg" width="420" alt="The beacon is chosen, the lit door below is rejected">

*The beacon is chosen (green and blue circles). The lit door below it is rejected (yellow circle).*

## 4. From pixel to bearing and distance

> Full details: [full report](report/trackteur-report-fr.pdf), section 5, pages 10 and 11 (in French).

We use a pinhole camera model with a focal length $f$ of 234 px. The camera is tilted 15.9° upwards, and the code corrects its three mounting angles. Without these angles, the bearing is simply:

$$\theta = \arctan\frac{u - c_x}{f}$$

**Distance.** The ultrasonic sensor is used first, if the LED is less than 15° off-centre and three readings agree within 5 cm. Otherwise, the distance comes from the angle $\gamma$ at which the camera sees the LED:

$$\rho = \frac{h_{LED} - h_{cam}}{\tan\gamma}$$

![Side view: distance from the elevation angle](images/distance.png)

This only works if the LED really is at the height we set. The error also grows with the square of the distance. That is why stopping does not rely on this value.

**Calibration.** We placed the beacon at 7 known positions and fitted the camera model by least squares. Remaining error: 1.8 px.

## 5. Moving the robot

> Full details: [full report](report/trackteur-report-fr.pdf), section 6, pages 12 to 14 (in French).

The left and right wheels receive $V + \Omega$ and $V - \Omega$, where $V$ is the forward speed and $\Omega$ the rotation.

**Turning.** Near the centre, a PD controller keeps the LED in the middle, with a 3° dead zone:

$$\Omega = K_p\,\theta + K_d\,\dot\theta \qquad K_p = 0.7,\ K_d = 0.05$$

If the LED is more than 8° off-centre, the robot turns in small steps instead. It corrects 75% of the angle, then waits 250 ms for a sharp image.

**Moving forward.** The camera is fixed and looks up, so the LED rises in the image as the robot gets closer. The robot slows down, stops when the LED reaches the stop line, and backs away if it goes higher.

![Forward speed against the LED height in the image](images/speed.png)

**Motor dead zone.** The motors do not start below a certain power. The robot can test this by itself: it raises the power until the camera sees the image move. It started at a PWM of about 80 out of 255, so the minimum is set to 90.

**If the LED is lost.** The robot waits 2 s, looks 35° then 70° to each side, starting where the LED disappeared, and stops if it finds nothing.

## 6. Check by hand

We took one real image and redid the whole calculation by hand.

| Step | Result |
|---|---|
| LED position | $u$ = 185.4, $v$ = 91.7 |
| Bearing | 5.7° to the right |
| Elevation | 23.1° |
| Distance (ultrasonic) | 0.97 m |
| Wheel commands | left 0.29, right 0.15 |

The robot displayed the same values. The left wheels turn faster, so it moves forward while turning slightly right, towards the LED.

## 7. Speed

We timed each step on the robot before changing anything.

| Change | Before | After |
|---|---|---|
| Lookup tables and precomputed weights | 86 ms per image | 35 ms per image |
| Faster camera clock | 11.1 images/s | 13.9 images/s |

With the web page open, which also uses computing time, our filmed trials ran at 7 to 10 images per second.

## About the code

- This is the final version of the code. The settings on this page are its default values, and they can all be changed on the robot's web page.
- The code can also look for a blinking light. We did not use this option: our beacon does not blink.
