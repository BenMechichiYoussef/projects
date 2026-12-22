[All projects](../../../README.md) / [School projects](../../README.md) / [Data analysis](../README.md)

# Internet speed and development

Does a country's internet speed reflect its level of development? A statistical study of 177 countries, in R.

| | |
|---|---|
| **Context** | School project, 2026, team of 4 |
| **Tools** | R |

## In short

- **Question:** can you guess how developed a country is from its internet speed?
- **Method:** compare speed, wealth and development for 177 countries, with charts and statistical tests.
- **Result:** yes, to a large extent. The most developed countries are about three times faster.

## Documents

| Document | Content |
|---|---|
| [Report (PDF, in French)](docs/report-fr.pdf) | Full study, 12 pages |
| [Presentation (PDF, in French)](docs/slides-fr.pdf) | 22 slides |
| [Script](analysis.R) and [data](internet.csv) | To redo every number and chart on this page |

## Data

[`internet.csv`](internet.csv): broadband speed, GDP per person, population density, monthly cost, Human Development Index (HDI) and area, for 2022. The speeds come from the Ookla Speedtest Global Index.

## Results

> Technical part: [full report](docs/report-fr.pdf), pages 3 to 9 (in French). The R code is on pages 10 to 12.

**Most countries are slow, a few are very fast.** The median is 34 Mbps and the maximum is 193 Mbps (Monaco). 112 countries are below 50 Mbps.

![Distribution of the speed](images/distribution.png)

**Speed goes with development.** Spearman correlation: 0.81 with the HDI and 0.80 with GDP per person. The price of a subscription is only weakly linked to the speed (0.28).

![Speed and HDI](images/speed-hdi.png)

**The speed rises at each level of development.**

| HDI level | Countries | Median speed |
|---|---|---|
| Low (below 0.55) | 28 | 9 Mbps |
| Medium (0.55 to 0.70) | 32 | 14 Mbps |
| High (0.70 to 0.80) | 46 | 34 Mbps |
| Very high (0.80 or more) | 71 | 80 Mbps |

There are exceptions. Chile and Thailand are 3rd and 4th in the world, ahead of much richer countries.

**Above an HDI of 0.9, countries are about three times faster than the others.**

| Group | Countries | Average speed |
|---|---|---|
| HDI of 0.9 or more | 32 | 103 Mbps |
| HDI below 0.9 | 145 | 35 Mbps |

The difference is significant (Mann-Whitney test, W = 4266, p = 6 × 10⁻¹⁴). We use this test because the second group is not normally distributed.

**One axis sums up almost half of the information.** In the principal component analysis, the first axis (49%) groups speed, HDI and GDP.

<img src="images/pca.png" width="460" alt="PCA correlation circle">

## Limits

- A national average hides the gaps between cities and the countryside.
- A correlation does not show that development causes faster internet, or the reverse.

## Run it

```
Rscript analysis.R
```

Only base R is needed. The script was cleaned up from the version used during the project.

Every number was checked again after the report. Two of them differ from the PDF: the correlation with GDP (the report's table used Pearson instead of Spearman) and the Student test value. The conclusions are the same.
