// =====================================================================================
//  vision.h : detection et suivi de la source lumineuse (flash, LED)
//
//  A chaque image RGB565 (320 x 240) :
//   1. image reduite 160 x 120 : on garde le MAX de luminance de chaque bloc 2 x 2
//      (un point lumineux de 1 pixel n'est pas dilue) ;
//   2. fond local (moyenne par tuiles de 8 x 8) : une petite source brillante ressort du fond,
//      un grand mur eclaire non ;
//   3. taches par seuil a hysteresis : un germe tres brillant (germeAbs) qui depasse le fond (germeRel),
//      puis on agrandit la tache sur les pixels qui depassent le fond de agrandRel ;
//   4. barycentre en pleine resolution et couleur du halo ;
//   5. suivi : chaque tache est associee a une piste, et on mesure la lumiere de chaque piste a chaque
//      image (meme quand la source est eteinte) ;
//   6. si la source clignote a la frequence f : amplitude du signal de la piste a f
//      (une lampe ou un reflet fixe donnent ~0) ;
//   7. score (forme, luminosite, continuite, couleur, clignotement) et choix de la cible :
//      on ne change de cible que si une autre est nettement meilleure plusieurs images de suite.
// =====================================================================================
#pragma once
#include <stdint.h>
#include <string.h>
#include <math.h>

namespace vision {

static const int MAX_TACHES = 32;
static const int MAX_PISTES = 16;
static const int TAILLE_HISTO = 64;

struct Parametres {
  int   germeAbs = 200;
  int   germeRel = 60;
  int   agrandRel = 25;
  int   surfaceMax = 1500;
  float freq = 0.0f;
  float bonusCouleur = 1.0f;
  float scoreMin = 0.55f;
  float modulationMin = 0.30f;
  float rayonAssoc = 18.0f;
  float dureeGrace = 0.4f;
  int   imagesConfirm = 3;
};

struct Tache {
  float u, v;
  int   x0, y0, x1, y1;
  int   surface;
  int   pic;
  int   nSatures;
  float compacite;
  float allongement;
  float partBleu;
  bool  tropGrande;
  int   piste;
};

struct Piste {
  bool     utilisee;
  int      id;
  float    u, v;
  float    vitesseU, vitesseV;
  uint32_t creeeA, vueA, majA;
  int      nbVues;
  float    demiTaille;
  uint32_t histoTemps[TAILLE_HISTO];
  float    histoFlux[TAILLE_HISTO];
  int      histoNb, histoPos;
  int      surface, pic, nSatures;
  float    compacite, allongement, partBleu;
  float    modulation;
  float    tauxAllume;
  float    histoDuree;
  float    noteForme, noteLumiere, noteClignote, noteContinuite, noteCouleur, score;
  char     raison;
  bool     pasLaCible;
};

struct Resultat {
  bool  ok;
  int   idPiste;
  float u, v;
  float score, modulation;
  float freqMesuree;
};

class Suiveur {
 public:
  Parametres param;

  // W, H = taille de l'image. Les tampons sont alloues par l'appelant.
  // tailles : imgReduite, imgFond, masqueTaches = CW*CH octets, pile = CW*CH uint16 (CW = W/2, CH = H/2)
  void initialiser(int W_, int H_, uint8_t* img_, uint8_t* fond_, uint8_t* masque_, uint16_t* pile_) {
    W = W_; H = H_; CW = W / 2; CH = H / 2;
    imgReduite = img_; imgFond = fond_; masqueTaches = masque_; pile = pile_;
    nbTuilesX = CW / TUILE; nbTuilesY = CH / TUILE;
    construireTables();
    for (int x = 0; x < CW && x < 256; x++) {
      int fx = ((x - TUILE / 2) << 8) / TUILE; if (fx < 0) fx = 0;
      int tx0 = fx >> 8, wx = fx & 255;
      if (tx0 >= nbTuilesX - 1) { tx0 = nbTuilesX - 1; wx = 0; }
      tuileGauche[x] = (uint8_t)tx0; tuileDroite[x] = (uint8_t)(tx0 + 1 < nbTuilesX ? tx0 + 1 : tx0); poidsTuile[x] = (uint16_t)wx;
    }
    memset(pistes, 0, sizeof(pistes));
    prochainId = 1; idCible = -1; nbChangement = 0; nbTaches = 0;
    memset(&resultat, 0, sizeof(resultat));
    glissementRotation = 0; freqMesuree = 0; nbImages = 0;
  }

  void fixerGlissementRotation(float du) { glissementRotation = du; }
  // Apres un petit pas de rotation, l'image saute d'environ du pixels : on deplace les pistes d'autant
  // et on elargit la fenetre d'association pendant 1 s (le pas reel n'est jamais exactement celui prevu).
  void appliquerSaut(float du, uint32_t now) {
    glissementTotal += du;
    for (int t = 0; t < MAX_PISTES; t++) if (pistes[t].utilisee) pistes[t].u += du;
    choisieU += du;
    margeSaut = 0.6f * fabsf(du) + 10.0f; tempsSaut = now;
  }
  float margeSaut = 0; uint32_t tempsSaut = 0;
  float glissementTotal = 0;
  uint32_t cibleInvalideDepuis = 0; int idCandidat = -1, nbCandidat = 0;

  void reinitialiser() { for (int i = 0; i < MAX_PISTES; i++) pistes[i].utilisee = false; idCible = -1; idChoisie = -1; attentePres = false; chercherPartout = false; }

  const Resultat& traiterImage(const uint8_t* buf, uint32_t nowMs) {
    nbImages++;
    reduireImage(buf);
    calculerFond();
    trouverTaches();
    for (int i = 0; i < nbTaches; i++) if (!taches[i].tropGrande) affiner(buf, taches[i]);
    majPistes(nowMs);
    noterPistes();
    choisirCible(nowMs);
    return resultat;
  }

  int  CW = 0, CH = 0, W = 0, H = 0;
  uint8_t* imgReduite = nullptr;
  uint8_t* imgFond = nullptr;
  uint8_t* masqueTaches = nullptr;
  int nbTaches = 0;
  Tache  taches[MAX_TACHES];
  Piste pistes[MAX_PISTES];
  Resultat resultat;
  int   idCible;
  float freqMesuree;

  // ---- cible choisie a la main (clic sur l'image de la page)
  // choisir(u, v) : prend la piste la plus proche du clic. Ensuite seule cette piste peut etre la cible.
  // Si elle disparait : on la cherche autour de son dernier point pendant dureeAttentePres, puis dans toute
  // l'image (chercherPartout) en la reconnaissant a sa luminosite, sa couleur et son clignotement.
  int   idChoisie = -1;
  bool  attentePres = false;
  float choisieU = 0, choisieV = 0;
  uint32_t tempsPerte = 0, dernierChoix = 0;
  int   evenementChoix = 0;
  float rayonProche = 30.0f;
  float rayonProcheMax = 90.0f;
  float dureeAttentePres = 1.0f;
  bool  chercherPartout = false;
  bool  refConnue = false;
  float refPic = 0, refSurface = 0, refPartBleu = 0.33f, refModulation = 0;
  int   candidatRetrouve = -1, nbRetrouve = 0, imagesRetrouve = 3;
  void choisir(float u, float v, uint32_t now) {
    choisieU = u; choisieV = v; idChoisie = -1; attentePres = true; tempsPerte = now; chercherPartout = false; refConnue = false;
    for (int t = 0; t < MAX_PISTES; t++) pistes[t].pasLaCible = false;
    essayerChoixProche(60.0f);
  }
  void choixAuto() { idChoisie = -1; attentePres = false; chercherPartout = false; refConnue = false; }
  // 0 = choix automatique, 1 = cible choisie visible, 2 = attente autour du dernier point, 3 = recherche partout
  int modeChoix() const { return idChoisie >= 0 ? 1 : (attentePres ? 2 : (chercherPartout ? 3 : 0)); }

  int cible() const { return idCible; }
  const Piste* trouverPiste(int id) const {
    for (int i = 0; i < MAX_PISTES; i++) if (pistes[i].utilisee && pistes[i].id == id) return &pistes[i];
    return nullptr;
  }

  static inline void lireRGB(const uint8_t* p, int& r, int& g, int& b) {
    uint16_t v = ((uint16_t)p[0] << 8) | p[1];
    r = (v >> 11) & 31; g = (v >> 5) & 63; b = v & 31;
    r = (r << 3) | (r >> 2); g = (g << 2) | (g >> 4); b = (b << 3) | (b >> 2);
  }
  static inline int luminance(const uint8_t* p) {
    int r, g, b; lireRGB(p, r, g, b);
    return (77 * r + 150 * g + 29 * b) >> 8;
  }

 private:
  static const int TUILE = 8;
  int nbTuilesX = 0, nbTuilesY = 0;
  uint16_t* pile = nullptr;
  uint16_t  moyenneTuile[32 * 32];
  uint16_t  tuileLissee[32 * 32];
  int32_t   valeursLigne[32];
  uint8_t   tuileGauche[256], tuileDroite[256]; uint16_t poidsTuile[256];
  int   prochainId, nbChangement;
  float glissementRotation;
  uint32_t nbImages;

  static inline float borner01(float x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }

  // 1. image reduite : max de luminance par bloc 2x2
  // Version rapide : luminance = (tableHaut[octet fort] + tableBas[octet faible]) >> 8 (meme resultat que
  // luminance()), et lecture de 2 pixels a la fois.
  uint16_t tableHaut[256], tableBas[256];
  void construireTables() {
    for (int h = 0; h < 256; h++) {
      int r = h >> 3; r = (r << 3) | (r >> 2);
      int gh = h & 7;
      tableHaut[h] = (uint16_t)(77 * r + 150 * (32 * gh + (gh >> 1)));
    }
    for (int l = 0; l < 256; l++) {
      int b = l & 31; b = (b << 3) | (b >> 2);
      tableBas[l] = (uint16_t)(150 * 4 * (l >> 5) + 29 * b);
    }
  }
  void reduireImage(const uint8_t* buf) {
    const int octetsParLigne = W * 2;
    for (int y = 0; y < CH; y++) {
      const uint32_t* r0 = (const uint32_t*)(buf + (size_t)(2 * y) * octetsParLigne);
      const uint32_t* r1 = (const uint32_t*)((const uint8_t*)r0 + octetsParLigne);
      uint8_t* o = imgReduite + (size_t)y * CW;
      for (int x = 0; x < CW; x++) {
        uint32_t p = r0[x], q = r1[x];
        unsigned a = tableHaut[p & 255] + tableBas[(p >> 8) & 255], b = tableHaut[(p >> 16) & 255] + tableBas[p >> 24];
        unsigned c = tableHaut[q & 255] + tableBas[(q >> 8) & 255], d = tableHaut[(q >> 16) & 255] + tableBas[q >> 24];
        unsigned m = a > b ? a : b; if (c > m) m = c; if (d > m) m = d;
        o[x] = (uint8_t)(m >> 8);
      }
    }
  }

  // 2. fond local : moyenne par tuile, lissage 3x3 des tuiles, interpolation bilineaire
  void calculerFond() {
    for (int ty = 0; ty < nbTuilesY; ty++)
      for (int tx = 0; tx < nbTuilesX; tx++) {
        uint32_t s = 0;
        for (int y = 0; y < TUILE; y++) {
          const uint8_t* r = imgReduite + (size_t)(ty * TUILE + y) * CW + tx * TUILE;
          for (int x = 0; x < TUILE; x++) s += r[x];
        }
        moyenneTuile[ty * nbTuilesX + tx] = (uint16_t)(s / (TUILE * TUILE));
      }
    for (int ty = 0; ty < nbTuilesY; ty++)
      for (int tx = 0; tx < nbTuilesX; tx++) {
        uint32_t s = 0; int n = 0;
        for (int dy = -1; dy <= 1; dy++)
          for (int dx = -1; dx <= 1; dx++) {
            int X = tx + dx, Y = ty + dy;
            if (X < 0 || Y < 0 || X >= nbTuilesX || Y >= nbTuilesY) continue;
            s += moyenneTuile[Y * nbTuilesX + X]; n++;
          }
        tuileLissee[ty * nbTuilesX + tx] = (uint16_t)(s / n);
      }
    for (int y = 0; y < CH; y++) {
      int fy = ((y - TUILE / 2) << 8) / TUILE; if (fy < 0) fy = 0;
      int ty0 = fy >> 8; int wy = fy & 255;
      if (ty0 >= nbTuilesY - 1) { ty0 = nbTuilesY - 1; wy = 0; }
      int ty1 = ty0 + 1 < nbTuilesY ? ty0 + 1 : ty0;
      for (int tx = 0; tx < nbTuilesX; tx++)
        valeursLigne[tx] = (int32_t)tuileLissee[ty0 * nbTuilesX + tx] * (256 - wy) + (int32_t)tuileLissee[ty1 * nbTuilesX + tx] * wy;
      uint8_t* o = imgFond + (size_t)y * CW;
      for (int x = 0; x < CW; x++)
        o[x] = (uint8_t)((valeursLigne[tuileGauche[x]] * (256 - poidsTuile[x]) + valeursLigne[tuileDroite[x]] * poidsTuile[x]) >> 16);
    }
  }

  // Priorite d'une tache (plus grand = ressemble plus a une LED) : pas trop grande, pas allongee,
  // brillante, petite. Sert a choisir les taches gardees et l'ordre de creation des pistes.
  static int prioriteTache(const Tache& b) {
    int k = 0;
    if (!b.tropGrande) k += 1 << 20;
    if (b.allongement <= 3.0f) k += 1 << 19;
    k += b.pic << 8;
    k += 255 - (b.surface < 255 ? b.surface : 255);
    return k;
  }

  // 3. taches par seuil a hysteresis + remplissage (4-connexite)
  void trouverTaches() {
    nbTaches = 0;
    memset(masqueTaches, 0, (size_t)CW * CH);
    const int N = CW * CH;
    for (int i = 0; i < N; i++) {
      if (masqueTaches[i]) continue;
      int y = imgReduite[i], b = imgFond[i];
      if (y < param.germeAbs || y - b < param.germeRel) continue;
      int sp = 0; pile[sp++] = (uint16_t)i; masqueTaches[i] = 1;
      int surface = 0, pic = 0, nSatures = 0, minx = CW, maxx = -1, miny = CH, maxy = -1;
      float sommePoids = 0, sx = 0, sy = 0;
      while (sp > 0) {
        int k = pile[--sp];
        int kx = k % CW, ky = k / CW;
        int yy = imgReduite[k], w = yy - imgFond[k]; if (w < 1) w = 1;
        surface++; sommePoids += w; sx += w * kx; sy += w * ky;
        if (yy > pic) pic = yy;
        if (yy >= 250) nSatures++;
        if (kx < minx) minx = kx;
        if (kx > maxx) maxx = kx;
        if (ky < miny) miny = ky;
        if (ky > maxy) maxy = ky;
        const int nbr[4] = {k - 1, k + 1, k - CW, k + CW};
        const bool okn[4] = {kx > 0, kx < CW - 1, ky > 0, ky < CH - 1};
        for (int q = 0; q < 4; q++) {
          if (!okn[q]) continue;
          int j = nbr[q];
          if (masqueTaches[j]) continue;
          int yj = imgReduite[j];
          if (yj - imgFond[j] >= param.agrandRel || yj >= param.germeAbs) {
            masqueTaches[j] = 1;
            if (sp < N) pile[sp++] = (uint16_t)j;
          }
        }
      }
      Tache bl; memset(&bl, 0, sizeof(bl));
      bl.surface = surface; bl.pic = pic; bl.nSatures = nSatures;
      bl.x0 = 2 * minx; bl.x1 = 2 * maxx + 1; bl.y0 = 2 * miny; bl.y1 = 2 * maxy + 1;
      int bw = maxx - minx + 1, bh = maxy - miny + 1;
      bl.compacite = (float)surface / (float)(bw * bh);
      bl.allongement = bw > bh ? (float)bw / bh : (float)bh / bw;
      bl.tropGrande = surface > param.surfaceMax;
      bl.u = 2.0f * sx / sommePoids + 0.5f; bl.v = 2.0f * sy / sommePoids + 0.5f;
      bl.partBleu = 0.333f; bl.piste = -1;
      // si trop de taches, on garde celles qui ressemblent le plus a une LED (sinon, dans une salle pleine
      // de neons, la LED pouvait etre ignoree)
      int cle = prioriteTache(bl);
      if (nbTaches < MAX_TACHES) taches[nbTaches++] = bl;
      else {
        int pire = 0, pireCle = 1 << 30;
        for (int q = 0; q < nbTaches; q++) {
          int kq = prioriteTache(taches[q]);
          if (kq < pireCle) { pireCle = kq; pire = q; }
        }
        if (cle > pireCle) taches[pire] = bl;
      }
    }
  }

  void affiner(const uint8_t* buf, Tache& bl) {
    int x0 = bl.x0 - 2, x1 = bl.x1 + 2, y0 = bl.y0 - 2, y1 = bl.y1 + 2;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > W - 1) x1 = W - 1;
    if (y1 > H - 1) y1 = H - 1;
    float sommePoids = 0, su = 0, sv = 0, sr = 0, sg = 0, sb = 0; int nbHalo = 0;
    for (int y = y0; y <= y1; y++) {
      const uint8_t* ligne = buf + (size_t)y * W * 2;
      const uint8_t* ligneFond = imgFond + (size_t)(y / 2) * CW;
      for (int x = x0; x <= x1; x++) {
        int r, g, b; lireRGB(ligne + 2 * x, r, g, b);
        int L = (77 * r + 150 * g + 29 * b) >> 8;
        int valFond = ligneFond[x / 2];
        float w = (float)(L - valFond - param.agrandRel / 2);
        if (w <= 0) continue;
        sommePoids += w; su += w * (x + 0.5f); sv += w * (y + 0.5f);
        if (L < 245 && L - valFond >= param.agrandRel) { sr += r; sg += g; sb += b; nbHalo++; }
      }
    }
    if (sommePoids > 0) { bl.u = su / sommePoids; bl.v = sv / sommePoids; }
    if (nbHalo >= 3 && sr + sg + sb > 0) bl.partBleu = sb / (sr + sg + sb);
  }

  float fluxLumiere(float u, float v, float demi) const {
    int cx = (int)(u * 0.5f), cy = (int)(v * 0.5f);
    int r = (int)(demi + 1.5f); if (r < 2) r = 2; if (r > 10) r = 10;
    float s = 0;
    for (int y = cy - r; y <= cy + r; y++) {
      if (y < 0 || y >= CH) continue;
      const uint8_t* a = imgReduite + (size_t)y * CW;
      const uint8_t* b = imgFond + (size_t)y * CW;
      for (int x = cx - r; x <= cx + r; x++) {
        if (x < 0 || x >= CW) continue;
        int d = (int)a[x] - (int)b[x] - param.agrandRel / 2;
        if (d > 0) s += d;
      }
    }
    return s;
  }

  float dureeGardePiste() const { return param.freq > 0.05f ? (2.0f / param.freq > 0.6f ? 2.0f / param.freq : 0.6f) : 0.4f; }

  void majPistes(uint32_t now) {
    for (int t = 0; t < MAX_PISTES; t++) {
      Piste& T = pistes[t];
      if (!T.utilisee) continue;
      float dt = (now - T.majA) * 0.001f; if (dt > 0.5f) dt = 0.5f;
      T.u += (T.vitesseU + glissementRotation) * dt; T.v += T.vitesseV * dt;
      T.vitesseU *= 0.9f; T.vitesseV *= 0.9f;
      T.majA = now;
    }
    bool pisteprise[MAX_PISTES] = {false};
    for (int i = 0; i < nbTaches; i++) taches[i].piste = -1;
    for (int passe = 0; passe < MAX_TACHES; passe++) {
      float plusPetiteDist = 1e9f; int bi = -1, bt = -1;
      for (int i = 0; i < nbTaches; i++) {
        if (taches[i].tropGrande || taches[i].piste >= 0) continue;
        for (int t = 0; t < MAX_PISTES; t++) {
          if (!pistes[t].utilisee || pisteprise[t]) continue;
          float dtVue = (now - pistes[t].vueA) * 0.001f;
          float agrand = 120.0f * dtVue; if (agrand > 30.0f) agrand = 30.0f;
          float porte = param.rayonAssoc + agrand + 0.5f * fabsf(glissementRotation) * dtVue + pistes[t].demiTaille * 2 +
                       (now - tempsSaut < 1000 ? margeSaut : 0);
          float du = taches[i].u - pistes[t].u, dv = taches[i].v - pistes[t].v;
          float d = sqrtf(du * du + dv * dv);
          if (d < porte && d < plusPetiteDist) { plusPetiteDist = d; bi = i; bt = t; }
        }
      }
      if (bi < 0) break;
      Piste& T = pistes[bt]; Tache& B = taches[bi];
      float dt = (now - T.vueA) * 0.001f;
      if (dt > 0.02f && dt < 0.5f) {
        float mu = (B.u - T.u) / dt, mv = (B.v - T.v) / dt;
        T.vitesseU = 0.6f * T.vitesseU + 0.4f * mu; T.vitesseV = 0.6f * T.vitesseV + 0.4f * mv;
      }
      T.u = B.u; T.v = B.v; T.vueA = now; T.nbVues++;
      T.surface = B.surface; T.pic = B.pic; T.nSatures = B.nSatures; T.compacite = B.compacite; T.allongement = B.allongement;
      T.partBleu = 0.8f * T.partBleu + 0.2f * B.partBleu;
      float demi = 0.5f * sqrtf((float)B.surface) + 1.0f;
      T.demiTaille = T.demiTaille < demi ? demi : 0.9f * T.demiTaille + 0.1f * demi;
      B.piste = T.id; pisteprise[bt] = true;
    }
    int ordre[MAX_TACHES]; int nbOrdre = 0;
    for (int i = 0; i < nbTaches; i++) if (!taches[i].tropGrande && taches[i].piste < 0) ordre[nbOrdre++] = i;
    for (int a = 1; a < nbOrdre; a++) {
      int x = ordre[a], kx = prioriteTache(taches[x]), b = a - 1;
      while (b >= 0 && prioriteTache(taches[ordre[b]]) < kx) { ordre[b + 1] = ordre[b]; b--; }
      ordre[b + 1] = x;
    }
    for (int idx = 0; idx < nbOrdre; idx++) {
      Tache& B = taches[ordre[idx]];
      int place = -1;
      for (int t = 0; t < MAX_PISTES; t++) if (!pistes[t].utilisee) { place = t; break; }
      if (place < 0) {
        // Plus de place : on remplace seulement une piste deja jugee mauvaise, jamais une piste encore
        // en observation (raison 'h' ou '?'), sinon une LED clignotante n'aurait jamais le temps d'etre mesuree.
        float pireScore = 1e9f;
        for (int t = 0; t < MAX_PISTES; t++) {
          const Piste& T = pistes[t];
          if (T.id == idCible || T.id == idChoisie || T.raison == '-' || T.raison == 'h' || T.raison == '?') continue;
          if (T.creeeA == now) continue;
          float k = T.score - (T.raison == 'm' ? 1.0f : 0.0f);
          if (k < pireScore) { pireScore = k; place = t; }
        }
        if (place < 0) continue;
      }
      Piste& T = pistes[place]; memset(&T, 0, sizeof(T));
      T.utilisee = true; T.id = prochainId++; T.u = B.u; T.v = B.v;
      T.creeeA = T.vueA = T.majA = now; T.nbVues = 1;
      T.surface = B.surface; T.pic = B.pic; T.nSatures = B.nSatures; T.compacite = B.compacite; T.allongement = B.allongement;
      T.partBleu = B.partBleu; T.demiTaille = 0.5f * sqrtf((float)B.surface) + 1.0f; T.raison = '?';
      B.piste = T.id;
    }
    float garde = dureeGardePiste();
    for (int t = 0; t < MAX_PISTES; t++) {
      Piste& T = pistes[t];
      if (!T.utilisee) continue;
      if ((now - T.vueA) * 0.001f > garde || T.u < -20 || T.u > W + 20 || T.v < -20 || T.v > H + 20) {
        T.utilisee = false; continue;
      }
      T.histoTemps[T.histoPos] = now; T.histoFlux[T.histoPos] = fluxLumiere(T.u, T.v, T.demiTaille);
      T.histoPos = (T.histoPos + 1) % TAILLE_HISTO; if (T.histoNb < TAILLE_HISTO) T.histoNb++;
    }
  }

  float amplitudeClignotement(const Piste& T, float f, float fenetre, float* histoDuree, float* tauxAllume, int* nbUtilises) const {
    if (T.histoNb < 4 || f <= 0) { if (histoDuree) *histoDuree = 0; return 0; }
    uint32_t tNew = T.histoTemps[(T.histoPos + TAILLE_HISTO - 1) % TAILLE_HISTO];
    float s = 0, fluxMax = 0; int n = 0; float tOld = 0;
    for (int k = 0; k < T.histoNb; k++) {
      int j = (T.histoPos + TAILLE_HISTO - 1 - k) % TAILLE_HISTO;
      float age = (tNew - T.histoTemps[j]) * 0.001f;
      if (age > fenetre) break;
      s += T.histoFlux[j]; if (T.histoFlux[j] > fluxMax) fluxMax = T.histoFlux[j]; n++; tOld = age;
    }
    if (n < 4 || fluxMax <= 0) { if (histoDuree) *histoDuree = tOld; return 0; }
    float moyenne = s / n, I = 0, Q = 0, w = 6.2831853f * f; int on = 0;
    for (int k = 0; k < n; k++) {
      int j = (T.histoPos + TAILLE_HISTO - 1 - k) % TAILLE_HISTO;
      float age = (tNew - T.histoTemps[j]) * 0.001f;
      float x = T.histoFlux[j] - moyenne;
      I += x * cosf(w * age); Q += x * sinf(w * age);
      if (T.histoFlux[j] > 0.5f * fluxMax) on++;
    }
    if (histoDuree) *histoDuree = tOld;
    if (tauxAllume) *tauxAllume = (float)on / n;
    if (nbUtilises) *nbUtilises = n;
    return 2.0f * sqrtf(I * I + Q * Q) / n / fluxMax;
  }

  void noterPistes() {
    float fenetre = param.freq > 0.05f ? 3.0f / param.freq : 1.0f;
    if (fenetre < 0.8f) fenetre = 0.8f;
    if (fenetre > 2.5f) fenetre = 2.5f;
    for (int t = 0; t < MAX_PISTES; t++) {
      Piste& T = pistes[t];
      if (!T.utilisee) continue;
      float forme = borner01((T.compacite - 0.30f) / 0.40f);
      if (T.allongement > 3.0f) forme *= 0.3f;
      T.noteForme = forme;
      T.noteLumiere = borner01((T.pic - 150) / 100.0f) * (T.nSatures > 0 ? 1.0f : 0.8f);
      T.noteContinuite = borner01(T.nbVues / 10.0f);
      T.noteCouleur = borner01((T.partBleu - 0.31f) / 0.08f);
      int n = 0; float histoDuree = 0, tauxAllume = 0;
      T.modulation = amplitudeClignotement(T, param.freq, fenetre, &histoDuree, &tauxAllume, &n);
      T.histoDuree = histoDuree; T.tauxAllume = tauxAllume;
      T.noteClignote = borner01(T.modulation / 0.35f);
      float s;
      if (param.freq > 0.05f) {
        s = 0.45f * T.noteClignote + 0.20f * T.noteForme + 0.15f * T.noteLumiere + 0.10f * T.noteContinuite + 0.10f * (param.bonusCouleur > 0 ? T.noteCouleur : 0.5f);
        if (histoDuree < 0.75f * fenetre) s *= 0.6f;
      } else {
        s = 0.40f * T.noteLumiere + 0.30f * T.noteForme + 0.20f * T.noteContinuite + 0.10f * (param.bonusCouleur > 0 ? T.noteCouleur : 0.5f);
      }
      if (T.id == idCible) s += 0.10f;
      T.score = s;
      T.raison = '-';
      if (param.freq > 0.05f && histoDuree < 0.75f * fenetre) T.raison = 'h';
      else if (param.freq > 0.05f && T.modulation < param.modulationMin) T.raison = 'm';
      else if (T.noteForme < 0.3f) T.raison = 'f';
      else if (T.noteLumiere < 0.2f) T.raison = 'l';
      else if (s < param.scoreMin) T.raison = 's';
    }
  }

  void essayerChoixProche(float rayon) {
    int bi = -1; float bd = rayon * rayon;
    for (int t = 0; t < MAX_PISTES; t++) {
      if (!pistes[t].utilisee || pistes[t].pasLaCible) continue;
      float du = pistes[t].u - choisieU, dv = pistes[t].v - choisieV, d = du * du + dv * dv;
      if (refConnue && d > rayonProche * rayonProche && pistes[t].raison != '-' && ressemblance(pistes[t]) < 0.3f) continue;
      // source clignotante : une lumiere qui ne clignote pas (raison 'm') doit etre 2 fois plus proche du
      // clic pour etre choisie (clic sur la LED pendant qu'elle est eteinte, a cote d'un neon)
      if (param.freq > 0.05f && pistes[t].raison == 'm') d *= 4.0f;
      if (d < bd) { bd = d; bi = t; }
    }
    if (bi >= 0) { idChoisie = pistes[bi].id; attentePres = false; idCible = idChoisie; evenementChoix = 1; }
  }

 public:
  float ressemblance(const Piste& T) const {
    if (!refConnue) return 0;
    float rapportPic = refPic > 1 ? T.pic / refPic : 1;
    float ressPic = borne01(1.0f - fabsf(logf(fmaxf(rapportPic, 0.05f))) / 0.7f);
    float rapportSurface = refSurface > 0.5f ? (T.surface + 1.0f) / (refSurface + 1.0f) : 1;
    float ressSurface = borne01(1.0f - fabsf(logf(fmaxf(rapportSurface, 0.01f))) / 2.0f);
    float ressCouleur = borne01(1.0f - fabsf(T.partBleu - refPartBleu) / 0.08f);
    float ressClignote = 1;
    // clignotement : seulement si la cible clignotait vraiment (avec un flash fixe, la modulation
    // mesuree n'est que du bruit)
    if (param.freq > 0.05f && refModulation >= param.modulationMin) ressClignote = borne01(T.modulation / (0.6f * refModulation));
    return ressPic * ressSurface * ressCouleur * ressClignote;
  }
  static float borne01(float x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }

 private:
  void apprendreCible(const Piste& T) {
    if (!refConnue) { refPic = T.pic; refSurface = T.surface; refPartBleu = T.partBleu; refModulation = T.modulation; refConnue = true; return; }
    const float a = 0.1f;
    refPic += a * (T.pic - refPic); refSurface += a * (T.surface - refSurface);
    refPartBleu += a * (T.partBleu - refPartBleu); refModulation += a * (T.modulation - refModulation);
  }

  void chercherDansImage() {
    int meilleure = -1; float meilleurScore = 0;
    for (int t = 0; t < MAX_PISTES; t++) {
      const Piste& T = pistes[t];
      if (!T.utilisee || T.nbVues < 3 || T.pasLaCible) continue;
      float ress = ressemblance(T);
      bool autoOk = T.raison == '-';
      if (!autoOk && ress < 0.6f) continue;
      float s = (autoOk ? T.score : 0) + ress;
      if (s > meilleurScore) { meilleurScore = s; meilleure = t; }
    }
    int id = meilleure >= 0 ? pistes[meilleure].id : -1;
    if (id >= 0 && id == candidatRetrouve) nbRetrouve++;
    else { candidatRetrouve = id; nbRetrouve = id >= 0 ? 1 : 0; }
    if (id >= 0 && nbRetrouve >= imagesRetrouve) {
      idChoisie = id; chercherPartout = false; idCible = id; evenementChoix = 3; candidatRetrouve = -1; nbRetrouve = 0;
      choisieU = pistes[meilleure].u; choisieV = pistes[meilleure].v;
    }
  }

  void choisirCible(uint32_t now) {
    float dtChoix = dernierChoix ? (now - dernierChoix) * 0.001f : 0; dernierChoix = now;
    glissementTotal += glissementRotation * dtChoix;
    bool manuel = idChoisie >= 0 || attentePres || chercherPartout;
    if (manuel) {
      const Piste* L = idChoisie >= 0 ? trouverPiste(idChoisie) : nullptr;
      if (L) {
        choisieU = L->u; choisieV = L->v;
        if (L->vueA == now) {
          apprendreCible(*L);
          for (int t = 0; t < MAX_PISTES; t++)
            if (pistes[t].utilisee && pistes[t].id != L->id && pistes[t].nbVues >= 3) pistes[t].pasLaCible = true;
        }
      }
      else {
        if (idChoisie >= 0) { idChoisie = -1; attentePres = true; tempsPerte = now; }
        choisieU += glissementRotation * dtChoix;
        if (attentePres) {
          // 1) attente autour du dernier point, avec un rayon qui s'agrandit
          float k = borne01((now - tempsPerte) * 0.001f / dureeAttentePres);
          essayerChoixProche(rayonProche + k * (rayonProcheMax - rayonProche));
          if (idChoisie < 0 && (now - tempsPerte) * 0.001f > dureeAttentePres) {
            attentePres = false; chercherPartout = true; evenementChoix = 2; candidatRetrouve = -1; nbRetrouve = 0;
          }
        } else {
          // 2) recherche dans toute l'image (jusqu'a "Choix automatique" ou un nouveau clic)
          chercherDansImage();
        }
      }
      idCible = idChoisie; nbChangement = 0;
    }
    if (!manuel) choixAutomatique(now);
    finaliserCible(now, manuel);
  }

  void choixAutomatique(uint32_t now) {
    int meilleure = -1; float meilleurScore = -1;
    for (int t = 0; t < MAX_PISTES; t++) {
      Piste& T = pistes[t];
      if (!T.utilisee || T.raison != '-') continue;
      if (T.score > meilleurScore) { meilleurScore = T.score; meilleure = t; }
    }
    const Piste* actuelle = trouverPiste(idCible);
    bool actuelleOk = actuelle && actuelle->raison == '-';
    if (!actuelle) {
      idCible = meilleure >= 0 ? pistes[meilleure].id : -1;
      nbChangement = 0; idCandidat = -1; nbCandidat = 0; cibleInvalideDepuis = 0;
    } else if (!actuelleOk) {
      // La cible existe encore mais ne passe plus les criteres (flou pendant un pas, reflet...) :
      // on la garde dureeGrace secondes (le robot attend), et une autre piste ne prend la place que si
      // elle est la meilleure imagesConfirm images de suite.
      if (cibleInvalideDepuis == 0) cibleInvalideDepuis = now;
      int idMeilleure = meilleure >= 0 ? pistes[meilleure].id : -1;
      if (idMeilleure >= 0 && idMeilleure == idCandidat) nbCandidat++; else { idCandidat = idMeilleure; nbCandidat = idMeilleure >= 0 ? 1 : 0; }
      if ((now - cibleInvalideDepuis) * 0.001f >= param.dureeGrace && idMeilleure >= 0 && nbCandidat >= param.imagesConfirm) {
        idCible = idMeilleure; idCandidat = -1; nbCandidat = 0; cibleInvalideDepuis = 0;
      }
      nbChangement = 0;
    } else {
      cibleInvalideDepuis = 0; idCandidat = -1; nbCandidat = 0;
      int plusClignotante = -1;
      for (int t = 0; t < MAX_PISTES; t++)
        if (pistes[t].utilisee && pistes[t].raison == '-' && pistes[t].id != idCible && (plusClignotante < 0 || pistes[t].modulation > pistes[plusClignotante].modulation)) plusClignotante = t;
      if (param.freq > 0.05f && plusClignotante >= 0 && pistes[plusClignotante].modulation >= param.modulationMin && pistes[plusClignotante].modulation > actuelle->modulation + 0.2f) meilleure = plusClignotante;
      if (meilleure >= 0 && pistes[meilleure].id != idCible) {
        bool clignoteNettement = param.freq > 0.05f && pistes[meilleure].modulation >= param.modulationMin && pistes[meilleure].modulation > actuelle->modulation + 0.2f;
        int besoin = clignoteNettement ? param.imagesConfirm : 5;
        if (clignoteNettement || pistes[meilleure].score > actuelle->score + 0.15f) {
          if (++nbChangement >= besoin) { idCible = pistes[meilleure].id; nbChangement = 0; }
        }
        else nbChangement = 0;
      } else nbChangement = 0;
    }
  }

  void finaliserCible(uint32_t now, bool manuel) {
    const Piste* T = trouverPiste(idCible);
    resultat.ok = T != nullptr && (manuel || T->raison == '-');
    if (resultat.ok) {
      float ageMax = param.freq > 0.05f ? 1.2f / param.freq : 0.25f;
      if ((now - T->vueA) * 0.001f > ageMax) resultat.ok = false;
    }
    resultat.idPiste = T ? T->id : -1;
    resultat.u = T ? T->u : 0; resultat.v = T ? T->v : 0;
    resultat.score = T ? T->score : 0; resultat.modulation = T ? T->modulation : 0;
    if (T && param.freq > 0.05f && nbImages % 10 == 0) {
      float meilleureAmp = 0, meilleureFreq = 0;
      float f0 = param.freq - 1.5f; if (f0 < 0.5f) f0 = 0.5f;
      for (float f = f0; f <= param.freq + 1.5f; f += 0.05f) {
        float a = amplitudeClignotement(*T, f, 2.5f, nullptr, nullptr, nullptr);
        if (a > meilleureAmp) { meilleureAmp = a; meilleureFreq = f; }
      }
      freqMesuree = meilleureAmp > 0.15f ? meilleureFreq : 0;
    }
    if (!T) freqMesuree = 0;
    resultat.freqMesuree = freqMesuree;
  }
};

}
