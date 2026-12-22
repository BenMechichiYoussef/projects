// =====================================================================================
//  zonemorte.h : test de la zone morte des moteurs
//
//  Probleme : en dessous d'un certain PWM, les moteurs "chantent" mais les roues ne tournent pas
//  (frottements, tapis, 4 roues). Ce PWM de demarrage sert a regler pwmmin et pwmstep.
//
//  Principe du test :
//   1. robot immobile pendant 0,6 s : on mesure le "mouvement" de l'image au repos (bruit de la camera) ;
//   2. rampe : le PWM monte de pasPwm toutes les dureePalierMs ms, jusqu'a 255 ;
//   3. on s'arrete des que le robot bouge, et on note le PWM :
//        - automatiquement si l'image bouge nettement (2 images de suite), robot au sol ;
//        - ou quand on clique "Ca bouge !" sur la page (robot au sol ou sur cales).
//  Mouvement de l'image = moyenne de |luminance - luminance de l'image precedente| (image 160 x 120,
//  1 pixel sur 2). Quand le robot tourne, tout le decor glisse : cette moyenne monte nettement.
// =====================================================================================
#pragma once
#include <stdint.h>
#include <string.h>
#include <math.h>

namespace zonemorte {

enum Mouvement { TOURNER_DROITE = 0, TOURNER_GAUCHE = 1, AVANCER = 2, GAUCHE_SEULE = 3, DROITE_SEULE = 4 };
static const char* const NOMS_MODES[] = {"rotation droite", "rotation gauche", "avancer", "roues gauches seules", "roues droites seules"};

inline float mouvementImage(const uint8_t* a, const uint8_t* b, int n) {
  uint32_t s = 0; int k = 0;
  for (int i = 0; i < n; i += 2) { int d = (int)a[i] - (int)b[i]; s += d < 0 ? -d : d; k++; }
  return k ? (float)s / k : 0;
}

struct TestZoneMorte {
  int mouvement = TOURNER_DROITE, pwmDepart = 60, pasPwm = 5, dureePalierMs = 400;
  bool enCours = false;
  int  pwm = 0;
  int  trouve = -1;
  bool trouveAuto = false;
  float repos = 0, reposMax = 0, valeurMouvement = 0, seuil = 0;
  const char* message = "";
  uint32_t t0 = 0, debutPalier = 0;
  int nbImagesRepos = 0, nbDepassements = 0;

  void demarrer(int mouvement_, int pwmDepart_, int pasPwm_, int dureePalierMs_, uint32_t now) {
    mouvement = mouvement_ < 0 || mouvement_ > 4 ? 0 : mouvement_;
    pwmDepart = pwmDepart_ < 0 ? 0 : (pwmDepart_ > 250 ? 250 : pwmDepart_);
    pasPwm = pasPwm_ < 1 ? 1 : (pasPwm_ > 50 ? 50 : pasPwm_);
    dureePalierMs = dureePalierMs_ < 150 ? 150 : (dureePalierMs_ > 3000 ? 3000 : dureePalierMs_);
    enCours = true; pwm = 0; trouve = -1; trouveAuto = false;
    repos = reposMax = valeurMouvement = 0; seuil = 0; nbImagesRepos = 0; nbDepassements = 0;
    t0 = debutPalier = now;
    message = "zone morte : robot immobile, je mesure le bruit de l'image";
  }

  void aBouge(bool automatique) {
    if (!enCours) return;
    trouve = pwm; trouveAuto = automatique; enCours = false; pwm = 0;
    message = automatique ? "zone morte : mouvement vu par la camera" : "zone morte : mouvement signale (clic)";
  }
  void arreter() { if (enCours) { enCours = false; pwm = 0; message = "zone morte : test arrete"; } }

  int mettreAJour(uint32_t now, float m) {
    if (!enCours) return 0;
    valeurMouvement = m;
    if (pwm == 0) {
      if (nbImagesRepos > 0) { repos += (m - repos) / (nbImagesRepos + 1); if (m > reposMax) reposMax = m; }
      else { repos = reposMax = m; }
      nbImagesRepos++;
      if (now - t0 >= 600 && nbImagesRepos >= 3) {
        seuil = reposMax + fmaxf(1.0f, 0.2f * repos);
        pwm = pwmDepart; debutPalier = now;
        message = "zone morte : rampe de PWM en cours";
      }
      return pwm;
    }
    if (m > seuil) { if (++nbDepassements >= 2) { aBouge(true); return 0; } }
    else nbDepassements = 0;
    if (now - debutPalier >= (uint32_t)dureePalierMs) {
      debutPalier = now;
      if (pwm >= 255) { enCours = false; pwm = 0; trouve = -1; message = "zone morte : aucun mouvement jusqu'a 255 (cliquer si les roues tournaient)"; return 0; }
      pwm += pasPwm; if (pwm > 255) pwm = 255;
    }
    return pwm;
  }

  void pwmRoues(int p, int& l, int& r) const {
    switch (mouvement) {
      case TOURNER_DROITE:   l = p;  r = -p; break;
      case TOURNER_GAUCHE:   l = -p; r = p;  break;
      case AVANCER:   l = p;  r = p;  break;
      case GAUCHE_SEULE: l = p;  r = 0;  break;
      default:      l = 0;  r = p;  break;
    }
  }
};

}
