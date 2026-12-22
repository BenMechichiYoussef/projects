[All projects](../../../README.md) / [School projects](../../README.md) / [Brain-computer interfaces](../README.md)

# BCI and fatigue

A study of mental fatigue while typing with a brain-computer interface (BCI), for a researcher at the University of Málaga.

| | |
|---|---|
| **Context** | School project, 2025–2026, team of 4 |
| **My role** | Protocol, sessions with the EEG headset, write-up and final presentation. Two teammates did the statistical analysis. |
| **Tools** | EEG headset, UMA-BCI, adapted NASA-TLX |

<img src="images/eeg-session.jpg" width="340" alt="A person wearing the EEG headset types with their brain signals, seen from behind">

## In short

- **Question:** does typing with your brain signals tire you, and do you make more mistakes over time?
- **Method:** volunteers typed 36 letters with an EEG headset and rated their fatigue three times.
- **Result:** fatigue rises clearly after the first part, then stays stable. We saw no clear increase in mistakes. Only 7 of the 15 sessions could be used, so this is a first trend.

## Documents

| Document | Content |
|---|---|
| [Article (PDF, in French)](docs/article-fr.pdf) | Method, results and discussion, 3 pages |
| [Final presentation (PDF, in French)](docs/slides-fr.pdf) | Overview of the project, 15 slides |
| [Experiment guide (PDF, in French)](docs/protocol-fr.pdf) | Steps of a session, word lists, comparison of fatigue questionnaires |
| [Specification (PDF, in French)](docs/specification-fr.pdf) | Goals, constraints and risks |

## Why it matters

These systems let people who cannot move or speak write a text. If they tire the user quickly, they are hard to use every day. Earlier studies found fatigue with the classic letter grid. We looked at another display, where letters appear one at a time.

## How it works

The participant wears an EEG headset and types without moving. Letters flash one after another at the same place on the screen (RSVP). When the wanted letter appears, the brain produces a small signal called P300, about a third of a second later. The software (UMA-BCI) uses it to find the letter.

<img src="images/rcp-vs-rsvp.png" width="520" alt="Letters in a grid (RCP) compared with letters shown one by one (RSVP)">

*Left: the classic letter grid (RCP). Right: one letter at a time (RSVP), the method we studied.*

## Protocol

> Technical part: [article](docs/article-fr.pdf), section 3, and the [experiment guide](docs/protocol-fr.pdf) (in French).

We compared nine fatigue questionnaires and chose an adapted NASA-TLX, which is short and measures mental effort. To choose a letter, the participant silently counts each time it appears.

1. First fatigue questionnaire (adapted NASA-TLX)
2. Calibration: two 6-letter words
3. First writing block: 18 letters
4. Second questionnaire
5. Second writing block: 18 letters
6. Third questionnaire

<img src="images/questionnaire.png" width="480" alt="Fatigue scale from very low to very high">

*The fatigue questionnaire, in French: the participant marks their mental effort from "very low" to "very high".*

One block is a single 18-letter word, the other is three 6-letter words. The order changes from one participant to the next.

## Results

> Technical part: [article](docs/article-fr.pdf), sections 4 and 5, pages 2 and 3 (in French).

15 participants, 7 usable sessions.

- **Fatigue rises after the first block** (Wilcoxon signed-rank test, p = 0.03).
- No significant change between the first and second blocks.
- No clear increase in the number of errors.

![Median fatigue score during the session](images/fatigue.png)

| Order of the blocks | Sessions | Fatigue after block 1 | Fatigue after block 2 |
|---|---|---|---|
| Long word first | 3 | 67 | 70 |
| Short words first | 4 | 58 | 50 |

*Median scores. A higher score means more fatigue.*

Fatigue seems to drop in the second block when short words come first. With 7 sessions, this is only a trend.

## Limits and next steps

- More than half of the sessions could not be used, often because of the equipment or the calibration.
- More participants are needed to confirm the trend.
- Next: look at the EEG signal itself (brain rhythms, P300), not only the questionnaires.

The participants' data is not published here.
