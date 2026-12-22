// =====================================================================================
//  geometry.h : modele de camera, passage pixel -> direction, distance
//
//  Reperes
//   - Camera : x vers la droite de l'image, y vers le BAS, z vers l'avant (axe optique).
//   - Robot  : X vers la droite, Y vers le HAUT, Z vers l'avant. Origine = aplomb de l'objectif au sol.
//
//  Modele (le meme est code en JavaScript dans la page, pour l'etalonnage) :
//   1. pixel (u, v) -> coordonnees normalisees distordues : xd = (u - cx) / fx, yd = (v - cy) / fy
//   2. correction de distorsion :
//        - "pinhole" : xd = xn * (1 + k1 r^2 + k2 r^4),  r^2 = xn^2 + yn^2
//        - "fisheye" (equidistant) : rd = a * (1 + k1 a^2 + k2 a^4),  a = atan(r)   (objectifs > 100 deg)
//   3. rayon camera (xn, yn, 1) -> repere robot par roulis (roll), inclinaison (pitch, positif = vers le haut),
//      puis lacet (yaw0, camera pas tout a fait dans l'axe du robot).
//   4. cap      psi   = atan2(X, Z)                 (positif = source a droite)
//      elevation gamma = atan2(Y, sqrt(X^2 + Z^2))   (positif = source au-dessus de l'objectif)
//      distance au sol rho = (hs - hc) / tan(gamma), si la hauteur de la source hs est connue.
//
//  Les parametres sont exprimes pour une image de reference refW x refH (320 x 240).
// =====================================================================================
#pragma once
#include <math.h>

namespace geom {

static const float DEG = 0.017453293f;

struct ModeleCamera {
  float fx = 246.0f, fy = 246.0f;
  float cx = 160.0f, cy = 120.0f;
  float k1 = 0.0f, k2 = 0.0f;
  int   fisheye = 0;
  float pitch = 12.0f * DEG;
  float roll = 0.0f;
  float yaw0 = 0.0f;
  float hauteurCam = 0.10f;
  int   refW = 320, refH = 240;
};

inline void cameraVersRobot(const ModeleCamera& m, float xc, float yc, float zc, float sortie[3]) {
  float x = xc, y = -yc, z = zc;
  float cr = cosf(m.roll), sr = sinf(m.roll);
  float x1 = x * cr - y * sr, y1 = x * sr + y * cr, z1 = z;
  float cp = cosf(m.pitch), sp = sinf(m.pitch);
  float y2 = y1 * cp + z1 * sp, z2 = -y1 * sp + z1 * cp, x2 = x1;
  float cosLacet = cosf(m.yaw0), sy = sinf(m.yaw0);
  sortie[0] = x2 * cosLacet + z2 * sy;
  sortie[1] = y2;
  sortie[2] = -x2 * sy + z2 * cosLacet;
}

inline void corrigerDistorsion(const ModeleCamera& m, float xd, float yd, float& xn, float& yn) {
  float rd = sqrtf(xd * xd + yd * yd);
  if (rd < 1e-9f) { xn = xd; yn = yd; return; }
  float r;
  if (m.fisheye) {
    float a = rd;
    for (int i = 0; i < 12; i++) {
      float a2 = a * a;
      float f = a * (1 + m.k1 * a2 + m.k2 * a2 * a2) - rd;
      float df = 1 + 3 * m.k1 * a2 + 5 * m.k2 * a2 * a2;
      if (fabsf(df) < 1e-6f) break;
      a -= f / df;
      if (a < 0) a = 0;
      if (a > 1.55f) a = 1.55f;
    }
    r = tanf(a);
  } else {
    r = rd;
    for (int i = 0; i < 12; i++) {
      float r2 = r * r;
      float f = r * (1 + m.k1 * r2 + m.k2 * r2 * r2) - rd;
      float df = 1 + 3 * m.k1 * r2 + 5 * m.k2 * r2 * r2;
      if (fabsf(df) < 1e-6f) break;
      r -= f / df;
      if (r < 0) r = 0;
    }
  }
  xn = xd * r / rd; yn = yd * r / rd;
}

inline void pixelVersRayon(const ModeleCamera& m, float u, float v, int W, int H, float rayon[3]) {
  float sx = (float)m.refW / W, sy = (float)m.refH / H;
  float xd = (u * sx - m.cx) / m.fx, yd = (v * sy - m.cy) / m.fy;
  float xn, yn; corrigerDistorsion(m, xd, yd, xn, yn);
  cameraVersRobot(m, xn, yn, 1.0f, rayon);
}

struct Polaire {
  float psi;
  float gamma;
};

inline Polaire versPolaire(const float r[3]) {
  Polaire p;
  p.psi = atan2f(r[0], r[2]);
  p.gamma = atan2f(r[1], sqrtf(r[0] * r[0] + r[2] * r[2]));
  return p;
}

// distance au sol a partir de l'elevation, si la hauteur de la source est connue.
// Renvoie -1 si le calcul n'a pas de sens (source quasi a la hauteur de la camera, ou du mauvais cote).
// sigma = incertitude (m) pour une erreur d'angle dGamma (rad).
inline float distanceParHauteur(float gamma, float hauteurSource, float hauteurCam, float dGamma, float* sigma) {
  float dh = hauteurSource - hauteurCam, t = tanf(gamma);
  if (fabsf(dh) < 0.12f || fabsf(t) < 0.02f || dh * t <= 0) { if (sigma) *sigma = -1; return -1; }
  float rho = dh / t;
  if (sigma) *sigma = rho * rho / fabsf(dh) * dGamma * (1 + t * t);
  return rho;
}

}
