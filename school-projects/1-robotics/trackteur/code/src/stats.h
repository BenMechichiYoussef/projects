// Compteurs d'essai : mesurent la qualite du suivi pendant VISER / SUIVRE, pour comparer des reglages
// (balise fixe ou clignotante, exposition, salle...) avec des chiffres.
#pragma once
#include <math.h>
#include <string.h>
#include <stdint.h>

namespace essai {

struct Compteurs {
  float tempsActif = 0;
  float tempsVue = 0;
  int nbPertes = 0;
  int nbCoupures = 0;
  int nbRetrouvees = 0;
  float sommeTempsRetrouve = 0;
  float tempsRetrouveMax = 0;
  int nbSauts = 0;
  int nbRaccrochages = 0;
  int nbRecherches = 0;
  int nbArretsPerdu = 0;
  double sommeDist = 0; int nbDist = 0; float distMin = -1;
  bool enPerte = false;

  uint32_t tempsPrec = 0, debutPerte = 0, tempsPrecOk = 0;
  bool precOk = false, perteComptee = false, precActif = false, precRecherche = false, precPerdu = false;
  int idPrec = -1; float uPrec = 0, vPrec = 0, glissementPrec = 0;

  void reinitialiser() { *this = Compteurs(); }

  // A appeler une fois par image.
  // act : VISEE, SUIVI ou RECHERCHE ; suivi : SUIVI ; recherche : RECHERCHE ; perdu : PERDU
  // ok, id, u, v : cible de l'image (coordonnees en pixels de l'image traitee, largeur W)
  // distance : distance estimee (m, <= 0 si inconnue)
  // glissementTotal : glissement de l'image du a la rotation du robot (px), pour ne pas compter un saut
  void mettreAJour(uint32_t now, bool actif, bool suivi, bool recherche, bool perdu,
              bool ok, int id, float u, float v, float distance, int W, float glissementTotal = 0) {
    float dt = tempsPrec ? (now - tempsPrec) * 0.001f : 0;
    if (dt > 0.5f) dt = 0.5f;
    tempsPrec = now;
    if (actif) { tempsActif += dt; if (ok) tempsVue += dt; }
    if (recherche && !precRecherche) nbRecherches++;
    if (perdu && !precPerdu) nbArretsPerdu++;
    precRecherche = recherche; precPerdu = perdu;

    bool surveille = actif || perdu;
    if (!surveille) {
      debutPerte = 0; perteComptee = false; enPerte = false;
    } else {
      if (!ok && (precOk || !precActif) && debutPerte == 0) { debutPerte = now; perteComptee = false; }
      if (!ok && debutPerte && !perteComptee && now - debutPerte >= 500) { nbPertes++; perteComptee = true; }
      enPerte = !ok && perteComptee;
      if (ok && debutPerte) {
        float g = (now - debutPerte) * 0.001f;
        if (perteComptee) { nbRetrouvees++; sommeTempsRetrouve += g; if (g > tempsRetrouveMax) tempsRetrouveMax = g; }
        else nbCoupures++;
        debutPerte = 0; perteComptee = false;
      }
      if (ok && idPrec >= 0 && id != idPrec && now - tempsPrecOk < 500) {
        float j = hypotf(u - (uPrec + glissementTotal - glissementPrec), v - vPrec) * 320.0f / (float)W;
        if (j > 25) nbSauts++;
      }
      if (ok && suivi && distance > 0) {
        sommeDist += distance; nbDist++;
        if (distMin < 0 || distance < distMin) distMin = distance;
      }
    }
    if (ok) { idPrec = id; uPrec = u; vPrec = v; tempsPrecOk = now; glissementPrec = glissementTotal; }
    precOk = ok; precActif = surveille;
  }

  float pourcentVue() const { return tempsActif > 0 ? 100.0f * tempsVue / tempsActif : 0; }
  float tempsRetrouveMoyen() const { return nbRetrouvees ? sommeTempsRetrouve / nbRetrouvees : 0; }
  float distMoyenne() const { return nbDist ? (float)(sommeDist / nbDist) : -1; }
};

}
