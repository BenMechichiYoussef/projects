[All projects](../../../README.md) / [School projects](../../README.md) / [Data analysis](../README.md)

# Memory score

What explains a person's score on a memory test? A multiple linear regression on 300 participants, in R.

| | |
|---|---|
| **Context** | School project, 2026, team of 4 |
| **Tools** | R |

## In short

- **Question:** among 12 habits and traits, which ones really matter for memory?
- **Method:** build a statistical model, then remove what does not help.
- **Result:** 8 of the 12 are enough. Attention comes first, then stress. Caffeine, social media and number of siblings have no proven effect.

## Documents

| Document | Content |
|---|---|
| [Report (PDF, in French)](docs/report-fr.pdf) | Full study with the R outputs, 10 pages |
| [Presentation (PDF, in French)](docs/slides-fr.pdf) | 12 slides |
| [Script](analysis.R) | Full R script |

## The 12 variables

The goal is the simplest model that still predicts the score well. We started from age, hours and quality of sleep, stress, physical activity, caffeine, social media, chronotype (morning or evening person), attention, motivation, cognitive load and number of siblings.

## Method

> Technical part: [full report](docs/report-fr.pdf), pages 2 to 5 (in French).

1. **Explore:** correlations and a principal component analysis. The variables overlap very little, so they can all go in the same model.
2. **Select:** three methods compared, one with Student tests and two with the AIC criterion (backward and forward).
3. **Check:** residuals, normality and unusual participants.
4. **Predict:** a score with its 95% interval.

## Results

> Technical part: [full report](docs/report-fr.pdf), pages 5 to 7 (in French). The R code is on pages 9 and 10.

**8 variables out of 12 are enough.** The three methods agree on them. They only differ on the chronotype, which we removed because its effect is not significant (p = 0.115).

| Model | R² | Adjusted R² | Typical error |
|---|---|---|---|
| 12 variables | 0.592 | 0.575 | 6.69 points |
| **8 variables** | **0.585** | **0.573** | **6.71 points** |

**Attention matters most.** Stress, cognitive load and age lower the score.

![Effect of each variable](images/effects.png)

All else being equal:

| Change | Effect on the score |
|---|---|
| 10 more points of attention | +3.2 |
| 1 more hour of sleep | +2.0 |
| 1 more point of stress | −1.4 |
| 1 more point of cognitive load | −1.3 |
| 1 more point of motivation | +1.2 |
| 1 more point of sleep quality | +1.1 |
| 1 more unit of physical activity | +1.0 |
| 10 more years of age | −1.5 |

**The model explains 58% of the differences between people.**

<img src="images/observed-predicted.png" width="560" alt="Observed score against predicted score">

*Predicted score (horizontal) and observed score (vertical).*

**The assumptions hold.** The residuals are normally distributed (Shapiro-Wilk, p = 0.65) and no participant had to be removed.

**Example.** For an average profile (42 years old, 7 hours of sleep, attention of 64), the model predicts a score of 54.8. For one person with this profile, the real score should be between 42 and 68.

## Limits

- The prediction for one person is only accurate to about ±13 points.
- 42% of the differences between people are not explained.
- Stress and sleep quality are rated by the participants themselves.
- The data shows links, not causes.

## Code

[`analysis.R`](analysis.R) is the full script, with comments in French. It uses the `readxl` and `PCAmixdata` packages. The data file is not included.
