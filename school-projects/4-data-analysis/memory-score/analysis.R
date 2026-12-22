# Chargement des donnees
library(readxl)
donnees <- read_excel("donnees-projet-modelisation-stat-2026-2027.xlsx")
donnees <- as.data.frame(donnees)
donnees <- donnees[,-1]   # on retire la colonne ID (numero du participant)

head(donnees)
dim(donnees)
summary(donnees)
colnames(donnees)

attach(donnees)
pairs(donnees)

cor(donnees)  # calcul de la matrice des correlations lineaires des donnees
cor(donnees[,1],donnees[,-1])  # calcul uniquement des corr. entre les xk et y

# Mise en oeuvre de l'ACP
require(PCAmixdata)
res<-PCAmix(donnees,graph=FALSE)
round(res$eig,digit=2)
barplot(res$eig[,1],main="Eigenvalues",names.arg=1:nrow(res$eig))
abline(h=1,col=2,lwd=2)
plot(res,axes=c(1,2),choice="cor")

# Methode 1 : elimination a la main (tests de Student)
res <- lm(Score_memoire~.,data=donnees)
summary(res)
res <- lm(Score_memoire~Sommeil_h+Qualite_sommeil+Stress+Attention+Charge_cognitive+Age+Activite_physique+Motivation+Cafeine_tasses+Reseaux_sociaux_h+Chronotype,data=donnees)
summary(res)
res <- lm(Score_memoire~Sommeil_h+Qualite_sommeil+Stress+Attention+Charge_cognitive+Age+Activite_physique+Motivation+Reseaux_sociaux_h+Chronotype,data=donnees)
summary(res)
res <- lm(Score_memoire~Sommeil_h+Qualite_sommeil+Stress+Attention+Charge_cognitive+Age+Activite_physique+Motivation+Chronotype,data=donnees)
summary(res)
res <- lm(Score_memoire~Sommeil_h+Qualite_sommeil+Stress+Attention+Charge_cognitive+Age+Activite_physique+Motivation,data=donnees)
summary(res)

# Methode 2 : selection descendante avec le critere AIC (modele complet)
res <- lm(Score_memoire~.,data=donnees)
step(res)

# Methode 3 : selection ascendante avec le critere AIC (modele sans variable)
res <- lm(Score_memoire~1,data=donnees)
step(res,~Sommeil_h+Qualite_sommeil+Stress+Attention+Charge_cognitive+Age+Activite_physique+Motivation+Cafeine_tasses+Reseaux_sociaux_h+Chronotype+Fratrie_nombre,trace=TRUE)

# Modele final selectionne
res2 <- lm(Score_memoire~Sommeil_h+Qualite_sommeil+Stress+Attention+Charge_cognitive+Age+Activite_physique+Motivation,data=donnees)
summary(res2)

# Verification de l'homoscedasticite (variance constante)
plot(res2$fitted,res2$residuals)
abline(h=0,col=2)

# Verification de la normalite
shapiro.test(res2$residuals)
hist(res2$residuals)

# Recherche d'individus atypiques
residus.stud<-rstudent(res2)
plot(residus.stud,ylab="res. student.",ylim=c(-3.5,3.5))
abline(h=c(-2,0,2),lty=c(2,1,2))

# Prediction avec le modele
x0<-data.frame(Attention=64,Sommeil_h=7,Stress=5,Motivation=6,Charge_cognitive=5,Age=42,Activite_physique=2.5,Qualite_sommeil=6)
predict(res2,new=x0,interval="pred",level=0.95) # estimation de y0
predict(res2,new=x0,interval="conf",level=0.95) # estimation de E[y sachant que x=x0]
