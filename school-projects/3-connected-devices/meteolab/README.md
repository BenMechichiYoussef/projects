[All projects](../../../README.md) / [School projects](../../README.md) / [Connected devices](../README.md)

# MétéoLab

A connected weather station, and a website that explains how the current weather can affect mood and concentration.

| | |
|---|---|
| **Context** | School project, autumn 2025, team of 8 |
| **My role** | I took part in the design of the weather station |
| **Tools** | MicroPython, Raspberry Pi Pico, SQL, React |

## In short

- **Goal:** help students understand how the weather affects how they feel and work.
- **Method:** a small weather station, a review of scientific articles, and a website that links the two.
- **Result:** a working website with 7 weather profiles. The station could not use the school network, so a backup weather service fills the gaps.

## Documents

| Document | Content |
|---|---|
| [Report (PDF, in French)](docs/report-fr.pdf) | Station, website, user tests and project management, 17 pages |

## How it works

> Technical part: [full report](docs/report-fr.pdf), pages 8 to 11 (in French): station, connection, website.

```mermaid
flowchart LR
  A[Weather station<br>Raspberry Pi Pico] -->|WiFi, every 15 min| B[(SQL database)]
  B -->|JSON| C[React website]
  D[Backup weather API] --> C
```

- **Station:** a Raspberry Pi Pico in MicroPython reads temperature, humidity, pressure and light every 15 minutes (BME680, SI1145 and TH02 sensors, I2C bus). It uses existing sensor libraries.
- **Server:** the data is sent over WiFi (HTTP POST) and stored in an SQL database.
- **Website:** a React site picks one of 7 weather profiles, based on a review of scientific articles, and shows the matching advice.

<img src="images/website.jpg" width="420" alt="Website page shown when the weather matches no profile">

*The page shown when the weather matches none of the profiles.*

## The 7 weather profiles

> Technical part: [full report](docs/report-fr.pdf), review of the scientific articles, pages 5 to 7 (in French).

| Profile | Temperature | Humidity | Other condition |
|---|---|---|---|
| Damp and grey | below 16 °C | 70 to 100% | |
| Rising pressure | | below 70% | +5 hPa in 6 hours |
| Cool and stable | 5 to 23 °C | 40 to 70% | |
| Cold and sharp | below 4 °C | 40 to 70% | |
| Comfortably warm | above 24 °C | 40 to 70% | more than 15,000 lux |
| Dry heat | above 29 °C | below 40% | |
| Tropical | above 29 °C | above 70% | |

When nothing matches, the site says so instead of guessing.

## User tests

Six students tried the mock-up and were interviewed. The team then made the icons easier to read, the texts simpler and the titles clearer.

## What was difficult

- Many articles only say "sunnier" or "more humid", without numbers. Turning them into precise thresholds took almost twice the planned time.
- The school WiFi needs a login, which our setup on the Pico could not handle, so the station could not use that network. A backup API with Météo-France models covers missing data.
- The case was first planned in laser cutting, then changed to a 3D-printed weather shelter, which took longer.
