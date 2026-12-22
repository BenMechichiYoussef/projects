# Internet speed and development: 177 countries, 2022 data.
# Run from this folder: Rscript analysis.R
internet <- read.csv("internet.csv", row.names = "country")
dir.create("images", showWarnings = FALSE)
blue <- "steelblue"

# 1. Distribution of the speed
print(summary(internet$speed))
png("images/distribution.png", 900, 450, res = 110)
hist(internet$speed, breaks = 20, col = blue, border = "white",
     main = "Average broadband speed by country", xlab = "Speed (Mbps)", ylab = "Countries")
invisible(dev.off())

# 2. Spearman correlations (the speed is not normally distributed)
corr <- cor(internet, method = "spearman", use = "pairwise.complete.obs")
print(round(corr["speed", ], 2))
png("images/speed-hdi.png", 900, 550, res = 110)
plot(internet$hdi, internet$speed, pch = 19, col = adjustcolor(blue, 0.6),
     main = "Speed and human development", xlab = "Human Development Index", ylab = "Speed (Mbps)")
abline(v = 0.9, lty = 2, col = "firebrick")
invisible(dev.off())

# 3. Principal component analysis on standardised variables
# (176 countries: the area of Saint Kitts and Nevis is missing)
pca <- prcomp(na.omit(internet), scale. = TRUE)
share <- 100 * pca$sdev^2 / sum(pca$sdev^2)
print(round(share, 1))
load <- pca$rotation[, 1:2] %*% diag(pca$sdev[1:2])
if (load["speed", 1] < 0) load[, 1] <- -load[, 1]
png("images/pca.png", 700, 700, res = 110)
plot(0, 0, type = "n", xlim = c(-1.15, 1.15), ylim = c(-1.15, 1.15), asp = 1, main = "PCA: correlation circle",
     xlab = sprintf("Axis 1 (%.1f%%)", share[1]), ylab = sprintf("Axis 2 (%.1f%%)", share[2]))
symbols(0, 0, circles = 1, inches = FALSE, add = TRUE, fg = "grey")
abline(h = 0, v = 0, lty = 3, col = "grey")
arrows(0, 0, load[, 1], load[, 2], length = 0.08, col = blue)
text(load[, 1], load[, 2], rownames(load), cex = 0.9,
     pos = c(rank = 3, speed = 3, gdp = 3, density = 4, cost = 2, hdi = 1, area = 1)[rownames(load)])
invisible(dev.off())

# 4. Speed by level of development (UN thresholds)
level <- cut(internet$hdi, c(0, 0.55, 0.7, 0.8, 1), right = FALSE, labels = c("low", "medium", "high", "very high"))
print(table(level))
print(round(tapply(internet$speed, level, median), 1))
cat("below 50 Mbps:", sum(internet$speed < 50), "\n")

# 5. Are countries with a high HDI faster?
high <- internet$speed[internet$hdi >= 0.9]
other <- internet$speed[internet$hdi < 0.9]
cat("n:", length(high), length(other), " means:", mean(high), mean(other), "\n")
print(shapiro.test(high)$p.value)
print(shapiro.test(other)$p.value)
print(t.test(high, other, alternative = "greater"))        # Welch
print(wilcox.test(high, other, alternative = "greater", exact = FALSE))   # main test: no normality needed
print(t.test(internet$speed)$conf.int)
