// =====================================================================================
//  control.h : asservissement visuel (le robot vise la source et s'en approche)
//
//  Principe (commande continue, a chaque image) :
//   - rotation  w = Kp * psi + Kd * dpsi/dt   (psi = cap de la source, zone morte de quelques degres)
//   - avance    v = vmax * sat((rho - dstop) / dslow), reduite quand la source n'est pas droit devant
//               -> si la source est trop sur le cote, le robot tourne d'abord sur place.
//   - si la distance est inconnue (pas d'ultrason, hauteur inconnue) : avance prudente, et arret quand
//     la source approche du bord HAUT de l'image (camera fixe inclinee : de pres, la source sort par le haut).
//   - roues : gauche = v + w, droite = v - w, puis compensation de la zone morte des moteurs.
// =====================================================================================
#pragma once
#include <math.h>

namespace commande {

struct Parametres {
  float kp = 1.2f;
  float kd = 0.08f;
  float zoneMorteDeg = 2.5f;
  float rotationMax = 0.55f;
  float vitesseMax = 0.6f;
  float vitesseAveugle = 0.35f;
  float distArret = 0.40f;
  float distRalenti = 0.60f;
  float capSurPlaceDeg = 25.0f;
  float margeHaut = 0.10f;
  float distUrgence = 0.12f;
  // La camera est fixe : la hauteur de la LED dans l'image ne depend que de la distance. On s'arrete
  // quand la LED atteint la ligne ligneArret, meme si la distance est inconnue.
  float ligneArret = 0.22f;
  float bandeRalenti = 0.20f;
  float reculActif = 1;
  float ligneRecul = 0.12f;
  float vitesseRecul = 0.20f;
};

struct Entree {
  bool  cible;
  float psi;
  float vitessePsi;
  float distance;
  float hauteurImage;
  float ultrason;
  bool  avancerPermis;
};

struct Sortie {
  float l, r;
  float v, w;
  const char* raison;
};

inline float borner(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

inline Sortie calculerCommande(const Parametres& param, const Entree& entree) {
  Sortie sortie; sortie.l = sortie.r = sortie.v = sortie.w = 0; sortie.raison = "pas de cible";
  if (!entree.cible) return sortie;
  float psiDeg = entree.psi / 0.017453293f;
  float w = 0;
  if (fabsf(psiDeg) > param.zoneMorteDeg) w = param.kp * entree.psi + param.kd * entree.vitessePsi;
  w = borner(w, -param.rotationMax, param.rotationMax);

  float v = 0;
  if (entree.distance > 0) {
    v = param.vitesseMax * borner((entree.distance - param.distArret) / param.distRalenti, 0, 1);
    sortie.raison = v > 0 ? "approche (distance connue)" : "arrive (distance)";
  } else {
    v = param.vitesseAveugle; sortie.raison = "approche prudente (distance inconnue)";
  }
  float vitesseImage = param.vitesseMax * borner((entree.hauteurImage - param.ligneArret) / param.bandeRalenti, 0, 1);
  if (vitesseImage < v) { v = vitesseImage; sortie.raison = v > 0 ? "approche : la LED monte, je ralentis" : "arrive : LED a la ligne d'arret"; }
  if (entree.hauteurImage < param.margeHaut && v > 0) { v = 0; sortie.raison = "source en haut de l'image : arret"; }
  v *= borner(1.0f - fabsf(psiDeg) / param.capSurPlaceDeg, 0, 1);
  if (param.reculActif > 0.5f && entree.hauteurImage < param.ligneRecul && fabsf(psiDeg) < param.capSurPlaceDeg) {
    v = -param.vitesseRecul; sortie.raison = "trop pres : la LED sort par le haut, je recule doucement";
  }
  if (fabsf(psiDeg) >= param.capSurPlaceDeg && v == 0 && fabsf(w) > 0) sortie.raison = "rotation sur place";
  if (entree.ultrason > 0 && entree.ultrason < param.distUrgence && v > 0) { v = 0; sortie.raison = "obstacle tout pres (ultrason)"; }
  if (!entree.avancerPermis) { v = 0; sortie.raison = "visee seulement"; }

  float l = v + w, r = v - w;
  float m = fabsf(l) > fabsf(r) ? fabsf(l) : fabsf(r);
  if (m > 1) { l /= m; r /= m; }
  sortie.l = l; sortie.r = r; sortie.v = v; sortie.w = w;
  return sortie;
}

inline int versPwm(float c, int pwmMin, int pwmMax) {
  if (fabsf(c) < 0.03f) return 0;
  int p = pwmMin + (int)(fabsf(c) * (pwmMax - pwmMin) + 0.5f);
  if (p > 255) p = 255;
  return c > 0 ? p : -p;
}

}
