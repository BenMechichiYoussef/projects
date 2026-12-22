/*
  TRACK'TEUR : robot 4x4 ESP32-CAM qui suit une source lumineuse (flash ou LED)

  Materiel : kit Futura CAM4WDCAR, ESP32-CAM AI-Thinker (capteur OV3660 ou OV2640),
             driver L298N (IN1 -> GPIO 2, IN2 -> GPIO 14, IN3 -> GPIO 15, IN4 -> GPIO 13),
             capteur ultrason Grove (optionnel) : SIG -> GPIO 4.

  Wi-Fi : le robot cree le reseau TRACKTEUR (mot de passe change-me), page sur http://192.168.4.1
  Au demarrage le robot ne bouge pas. Boutons : VISER (tourne seulement), SUIVRE (tourne et avance), STOP.

  Fichiers :
    vision.h     detection et suivi de la source
    geometry.h   modele de camera : cap, elevation, distance
    control.h    commande des roues
    stats.h      compteurs d'essai
    zonemorte.h  test du PWM de demarrage des moteurs
    page.h       page web
    main.cpp     camera, moteurs, ultrason, taches, serveur web, reglages

  Taches FreeRTOS :
    coeur 1 : "vision" (image -> detection -> geometrie -> commande -> moteurs)
    coeur 0 : "web" (serveur + mise a jour par Wi-Fi), "ultrason", "moteurs" (fin des mouvements
              temporises + securite : arret si plus d'image)
*/
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoOTA.h>
#include <Preferences.h>
#include "esp_camera.h"
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"
#include "img_converters.h"
#include "vision.h"
#include "geometry.h"
#include "control.h"
#include "stats.h"
#include "zonemorte.h"
#include "page.h"

// ======================= A ADAPTER SI BESOIN =======================
static const char* AP_SSID = "TRACKTEUR";
static const char* AP_PASS = "change-me";
static const int   PIN_IN1 = 2, PIN_IN2 = 14;
static const int   PIN_IN3 = 15, PIN_IN4 = 13;
static const int   PIN_US = 4;
static const int   PWM_FREQ = 1000;
// ===================================================================

#define PWDN_GPIO_NUM 32
#define RESET_GPIO_NUM -1
#define XCLK_GPIO_NUM 0
#define SIOD_GPIO_NUM 26
#define SIOC_GPIO_NUM 27
#define Y9_GPIO_NUM 35
#define Y8_GPIO_NUM 34
#define Y7_GPIO_NUM 39
#define Y6_GPIO_NUM 36
#define Y5_GPIO_NUM 21
#define Y4_GPIO_NUM 19
#define Y3_GPIO_NUM 18
#define Y2_GPIO_NUM 5
#define VSYNC_GPIO_NUM 25
#define HREF_GPIO_NUM 23
#define PCLK_GPIO_NUM 22

static const float DEG = 0.017453293f;

// ---------------------------------------------------------------- reglages (page web + memoire)
// Valeurs par defaut = valeurs reglees sur ce robot (camera montee tete en bas).
float reglExpo = 30, reglExpoMax = 120;
float reglFreq = 0.0f, reglGermeAbs = 200, reglGermeRel = 90, reglAgrandRel = 25, reglSurfaceMax = 300;
float reglScoreMin = 0.55f, reglModulationMin = 0.30f, reglBonusCouleur = 1, reglDureeGrace = 0.4f, reglImagesConfirm = 5;
float reglFx = 234, reglFy = 234, reglCx = 160, reglCy = 120, reglK1 = 0, reglK2 = 0, reglFisheye = 0;
float reglInclinaison = 15.9f, reglRoulis = 3.7f, reglLacet = -0.5f, reglHauteurCam = 0.10f;
float reglHauteurSource = 1.00f;
float reglKp = 0.7f, reglKd = 0.05f, reglZoneMorteDeg = 3.0f, reglRotationMax = 0.25f, reglVitesseMax = 0.35f;
float reglDistArret = 0.40f, reglVitesseRotation = 200;
float reglLigneArret = 0.22f, reglBandeRalenti = 0.20f, reglReculActif = 1, reglLigneRecul = 0.12f, reglVitesseRecul = 0.20f;
float reglPasDeg = 8, reglPwmPas = 120, reglPauseMs = 250;
float reglUltrasonActif = 1;
float reglPwmMin = 90, reglPwmTest = 170;

// Valeurs fixes (plus sur la page : on ne les change jamais)
const int   HORLOGE_CAMERA_MHZ = 20;
const float VITESSE_SANS_DISTANCE = 0.25f;
const float DIST_RALENTI = 0.60f;
const float CAP_TOURNER_SUR_PLACE = 25;
const float MARGE_HAUT_IMAGE = 0.10f;
const float PART_DU_CAP_PAR_PAS = 0.75f;
const float ATTENTE_SI_TOUT_PRES = 4.0f;
const float ATTENTE_AVANT_RECHERCHE = 2.0f;
const float ANGLE_RECHERCHE_1 = 35, ANGLE_RECHERCHE_2 = 70;
const float DUREE_REGARD = 1.5f;
const float DIST_URGENCE = 0.12f;
const float CAP_MAX_ULTRASON = 15;
const int   PWM_MAX = 230;

struct Reglage { const char* cle; float* valeur; float valMin, valMax; const char* groupe; const char* texte; };
// {cle, variable, min, max, groupe, texte}. La cle est le nom du reglage sur la page ET dans la memoire
// du robot : la changer ferait perdre la valeur enregistree.
Reglage REGLAGES[] = {
  {"expo", &reglExpo, 1, 2000, "Camera", "Exposition (le plus bas possible : decor sombre, flash blanc)"},
  {"expomax", &reglExpoMax, 20, 2000, "Camera", "Exposition max de l'auto-exposition (plus bas = plus d'images/s, moins de flou)"},
  {"freq", &reglFreq, 0, 10, "Detection", "Frequence de clignotement de la source (Hz). 0 = source fixe"},
  {"seedabs", &reglGermeAbs, 60, 255, "Detection", "Luminance mini d'un germe de tache (0-255)"},
  {"seedrel", &reglGermeRel, 10, 200, "Detection", "Ecart mini germe - fond local"},
  {"growrel", &reglAgrandRel, 5, 150, "Detection", "Ecart mini pour agrandir une tache (hysteresis)"},
  {"maxarea", &reglSurfaceMax, 20, 5000, "Detection", "Surface max d'une tache (pixels 160x120)"},
  {"accept", &reglScoreMin, 0.2f, 0.95f, "Detection", "Score mini pour accepter la cible"},
  {"mmin", &reglModulationMin, 0.05f, 0.6f, "Detection", "Modulation mini (mode clignotant)"},
  {"color", &reglBonusCouleur, 0, 1, "Detection", "Bonus couleur LED blanche (1 = flash, 0 = balise IR)"},
  {"grace", &reglDureeGrace, 0, 2, "Detection", "Cible qui faiblit un instant : gardee ce temps (s) avant de passer a une autre lumiere"},
  {"confirm", &reglImagesConfirm, 1, 10, "Detection", "Une autre lumiere doit etre la meilleure ce nombre d'images de suite pour prendre la place"},
  {"fx", &reglFx, 100, 2000, "Geometrie", "Focale horizontale (px, image 320x240)"},
  {"fy", &reglFy, 100, 2000, "Geometrie", "Focale verticale (px)"},
  {"cx", &reglCx, 0, 320, "Geometrie", "Centre optique x (px)"},
  {"cy", &reglCy, 0, 240, "Geometrie", "Centre optique y (px)"},
  {"k1", &reglK1, -2, 2, "Geometrie", "Distorsion k1"},
  {"k2", &reglK2, -2, 2, "Geometrie", "Distorsion k2"},
  {"fisheye", &reglFisheye, 0, 1, "Geometrie", "Modele fisheye (1) ou classique (0)"},
  {"pitch", &reglInclinaison, -30, 60, "Geometrie", "Inclinaison camera vers le haut (deg)"},
  {"roll", &reglRoulis, -20, 20, "Geometrie", "Roulis camera (deg)"},
  {"yaw0", &reglLacet, -20, 20, "Geometrie", "Decalage de cap camera (deg)"},
  {"hc", &reglHauteurCam, 0, 1, "Geometrie", "Hauteur de l'objectif au-dessus du sol (m)"},
  {"hs", &reglHauteurSource, 0, 2.5f, "Geometrie", "Hauteur de la source au-dessus du sol (m)"},
  {"kp", &reglKp, 0, 5, "Pilotage", "Gain de rotation"},
  {"kd", &reglKd, 0, 1, "Pilotage", "Gain derive de rotation"},
  {"dead", &reglZoneMorteDeg, 0, 15, "Pilotage", "Zone morte de cap (deg)"},
  {"turnmax", &reglRotationMax, 0.1f, 1, "Pilotage", "Rotation max (0-1)"},
  {"vmax", &reglVitesseMax, 0, 1, "Pilotage", "Avance max (0-1)"},
  {"dstop", &reglDistArret, 0.1f, 3, "Pilotage", "Distance d'arret (m)"},
  {"vstop", &reglLigneArret, 0.05f, 0.9f, "Pilotage", "Ligne d'arret : hauteur de la LED dans l'image ou le robot s'arrete (0 = haut, 0,5 = milieu)"},
  {"vband", &reglBandeRalenti, 0.05f, 0.6f, "Pilotage", "Bande de ralentissement sous la ligne d'arret (fraction)"},
  {"backon", &reglReculActif, 0, 1, "Pilotage", "1 = reculer doucement si la LED monte trop (personne qui s'approche)"},
  {"vback", &reglLigneRecul, 0, 0.5f, "Pilotage", "Ligne de recul (fraction, au-dessus de la ligne d'arret)"},
  {"backv", &reglVitesseRecul, 0, 0.6f, "Pilotage", "Vitesse de recul (0-1)"},
  {"rot", &reglVitesseRotation, 30, 720, "Pilotage", "Vitesse de rotation a pleine commande (deg/s) (apprise en roulant)"},
  {"stepdeg", &reglPasDeg, 2, 40, "Pilotage", "Cap au-dela duquel on tourne par petits pas (deg)"},
  {"pwmstep", &reglPwmPas, 60, 255, "Pilotage", "PWM des petits pas de rotation"},
  {"settle", &reglPauseMs, 100, 1500, "Pilotage", "Pause apres chaque pas, pour une image nette (ms)"},
  {"us", &reglUltrasonActif, 0, 1, "Ultrason", "Capteur ultrason branche (1) ou non (0)"},
  {"pwmmin", &reglPwmMin, 0, 255, "Moteurs", "PWM mini qui fait tourner les roues"},
  {"pwmtest", &reglPwmTest, 50, 255, "Moteurs", "PWM des tests moteurs"},
};
const int NB_REGLAGES = sizeof(REGLAGES) / sizeof(REGLAGES[0]);

// ---------------------------------------------------------------- etats
enum Etat { ST_IDLE, ST_AIM, ST_FOLLOW, ST_SEARCH, ST_LOST, ST_TEST, ST_ZM };
const char* NOMS_ETATS[] = {"ARRET", "VISEE", "SUIVI", "RECHERCHE", "PERDU", "TEST MOTEURS", "TEST ZONE MORTE"};

WebServer serveur(80);
Preferences prefs;
vision::Suiveur suiveur;
SemaphoreHandle_t verrouDonnees;

volatile Etat etat = ST_IDLE;
volatile Etat etatApresRecherche = ST_FOLLOW;
volatile bool  mouvementMinute = false;
volatile uint32_t finMouvementMs = 0;
volatile uint32_t derniereImageMs = 0;
volatile bool  majWifiEnCours = false;
volatile int   commandeEnAttente = 0;
volatile bool  paramChanges = true, cameraChangee = false, effacerPistes = false;
volatile float cmdGauche = 0, cmdDroite = 0, cmdRotation = 0;
float pwmPas = 0;
bool pasDemande = false;

int W = 320, H = 240;
uint16_t idCapteur = 0;

volatile float distUltrason = -1;
volatile float ecartUltrason = 1;
volatile uint32_t tempsUltrason = 0;
volatile int nbEchecsUltrason = 0;
volatile uint32_t debutEcho = 0, finEcho = 0;
volatile bool echoRecu = false;

uint8_t* jpgBrute = nullptr;  size_t tailleJpgBrute = 0;
uint8_t* jpgTraitee = nullptr; size_t tailleJpgTraitee = 0;
volatile uint32_t bruteDemandeeMs = 0, traiteeDemandeeMs = 0;
volatile int modeTraitee = 0;
uint8_t* imgTraitee = nullptr;
uint8_t* tamponEnvoi = nullptr;
const size_t TAILLE_JPG_MAX = 60000;

struct ApercuPiste { int id; float u, v, taille, modulation, score; char raison; int nbVues; };
struct ApercuTache { int x0, y0, x1, y1; bool tropGrande; };
struct Apercu {
  int etat; char message[80];
  float imagesParSec; int tempsCalculMs;
  bool ok; int idCible; float u, v, score, modulation, freqMesuree;
  bool geomOk; float psi, gamma, distance, sigma; char sourceDistance[16];
  float ultrason; bool ultrasonOk;
  float l, r;
  int nbPistes; ApercuPiste c[vision::MAX_PISTES];
  int nbTachesApercu; ApercuTache b[vision::MAX_TACHES];
  bool etalEnCours; int etalVoulu, etalNb; float etalU, etalV, etalSu, etalSv;
  int expo; bool expoAutoEnCours;
  int modeChoixCible; float choisieU, choisieV;
  essai::Compteurs compteurs;
  bool zmEnCours; int zmMouvement, zmPwm, zmTrouve; bool zmAuto; float zmMouvementImg, zmSeuil;
};
Apercu apercu;
essai::Compteurs compteursEssai;
volatile bool effacerCompteurs = false;

volatile int etalVoulu = 0;
int etalNb = 0; double etalSu = 0, etalSv = 0, etalSu2 = 0, etalSv2 = 0; uint32_t etalDebut = 0;
volatile bool etalDemande = false; volatile int etalNbDemande = 30;
volatile bool choixDemande = false, choixAutoDemande = false; volatile float choixU = 0, choixV = 0;
volatile int etapesExpoAuto = 0;
zonemorte::TestZoneMorte testZoneMorte;
volatile bool zmDemande = false, zmClic = false;
volatile int zmMouvementDemande = 0, zmPwmDepart = 60, zmPasPwm = 5, zmPalierMs = 400;
uint8_t* imgReduitePrec = nullptr;

char message[80] = "pret : appuyer sur VISER ou SUIVRE";
void afficherMessage(const char* m) { strncpy(message, m, sizeof(message) - 1); message[sizeof(message) - 1] = 0; }

// ---------------------------------------------------------------- moteurs
const int BROCHES_MOTEURS[4] = {PIN_IN1, PIN_IN2, PIN_IN3, PIN_IN4};
const int CANAUX_MOTEURS[4] = {4, 5, 6, 7};

void ecrirePwm(int i, int tauxAllume) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(BROCHES_MOTEURS[i], tauxAllume);
#else
  ledcWrite(CANAUX_MOTEURS[i], tauxAllume);
#endif
}

void initMoteurs() {
  for (int i = 0; i < 4; i++) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttachChannel(BROCHES_MOTEURS[i], PWM_FREQ, 8, CANAUX_MOTEURS[i]);
#else
    ledcSetup(CANAUX_MOTEURS[i], PWM_FREQ, 8);
    ledcAttachPin(BROCHES_MOTEURS[i], CANAUX_MOTEURS[i]);
#endif
    ecrirePwm(i, 0);
  }
}

void commanderCote(int iA, int iB, int pwm) {
  int d = pwm < 0 ? -pwm : pwm;
  if (d > 255) d = 255;
  if (pwm > 0) { ecrirePwm(iA, d); ecrirePwm(iB, 0); }
  else if (pwm < 0) { ecrirePwm(iA, 0); ecrirePwm(iB, d); }
  else { ecrirePwm(iA, 0); ecrirePwm(iB, 0); }
}

void commanderMoteursPwm(int l, int r) {
  commanderCote(0, 1, r);   // cotes croises au cablage
  commanderCote(2, 3, -l);  // roues gauches montees a l'envers
}

void commanderMoteurs(float l, float r) {
  cmdGauche = l; cmdDroite = r; cmdRotation = (l - r) * 0.5f;
  commanderMoteursPwm(commande::versPwm(l, (int)reglPwmMin, PWM_MAX), commande::versPwm(r, (int)reglPwmMin, PWM_MAX));
}
void arreterMoteurs() { mouvementMinute = false; commanderMoteurs(0, 0); }
float demiChampDeg() { return atanf(160.0f / fmaxf(reglFx, 50)) / DEG; }
bool pasEnCours() { if (!mouvementMinute) pasDemande = false; return pasDemande; }

void bougerPendant(int l, int r, uint32_t ms) {
  cmdGauche = l / 255.0f; cmdDroite = r / 255.0f; cmdRotation = (cmdGauche - cmdDroite) * 0.5f;
  commanderMoteursPwm(l, r);
  finMouvementMs = millis() + ms;
  mouvementMinute = true;
}

void tacheMoteurs(void*) {
  for (;;) {
    uint32_t now = millis();
    if (mouvementMinute && (int32_t)(now - finMouvementMs) >= 0) { mouvementMinute = false; commanderMoteurs(0, 0); }
    if ((etat == ST_AIM || etat == ST_FOLLOW || etat == ST_SEARCH || etat == ST_ZM) && now - derniereImageMs > 600) commanderMoteurs(0, 0);
    if (majWifiEnCours) commanderMoteurs(0, 0);
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

// ---------------------------------------------------------------- ultrason (une seule broche SIG)
void IRAM_ATTR interruptionEcho() {
  if (digitalRead(PIN_US)) debutEcho = micros();
  else { finEcho = micros(); echoRecu = true; }
}

void tacheUltrason(void*) {
  float histo[3] = {-1, -1, -1};
  int histoPos = 0;
  bool ultrasonEtaitActif = false;
  for (;;) {
    if (reglUltrasonActif < 0.5f || majWifiEnCours) {
      if (ultrasonEtaitActif) { detachInterrupt(PIN_US); pinMode(PIN_US, OUTPUT); digitalWrite(PIN_US, LOW); ultrasonEtaitActif = false; }
      distUltrason = -1;
      vTaskDelay(pdMS_TO_TICKS(200));
      continue;
    }
    ultrasonEtaitActif = true;
    pinMode(PIN_US, OUTPUT);
    digitalWrite(PIN_US, LOW); delayMicroseconds(2);
    digitalWrite(PIN_US, HIGH); delayMicroseconds(10);
    digitalWrite(PIN_US, LOW);
    echoRecu = false; debutEcho = 0;
    pinMode(PIN_US, INPUT);
    attachInterrupt(PIN_US, interruptionEcho, CHANGE);
    vTaskDelay(pdMS_TO_TICKS(35));
    detachInterrupt(PIN_US);
    float d = -1;
    if (echoRecu && debutEcho != 0) {
      uint32_t dt = finEcho - debutEcho;
      d = dt * 0.0001715f;
      if (d < 0.02f || d > 4.0f) d = -1;
    }
    if (d > 0) {
      histo[histoPos] = d; histoPos = (histoPos + 1) % 3; nbEchecsUltrason = 0;
      float a = histo[0] > 0 ? histo[0] : d, b = histo[1] > 0 ? histo[1] : d, c = histo[2] > 0 ? histo[2] : d;
      float mediane = fmaxf(fminf(a, b), fminf(fmaxf(a, b), c));
      distUltrason = mediane; tempsUltrason = millis();
      ecartUltrason = (histo[0] > 0 && histo[1] > 0 && histo[2] > 0) ? fmaxf(a, fmaxf(b, c)) - fminf(a, fminf(b, c)) : 1;
    } else {
      nbEchecsUltrason++;
      if (nbEchecsUltrason > 3) { distUltrason = -1; histo[0] = histo[1] = histo[2] = -1; }
    }
    vTaskDelay(pdMS_TO_TICKS(35));
  }
}

// ---------------------------------------------------------------- camera
bool initCamera() {
  camera_config_t c;
  memset(&c, 0, sizeof(c));
  c.ledc_channel = LEDC_CHANNEL_0;
  c.ledc_timer = LEDC_TIMER_0;
  c.pin_d0 = Y2_GPIO_NUM; c.pin_d1 = Y3_GPIO_NUM; c.pin_d2 = Y4_GPIO_NUM; c.pin_d3 = Y5_GPIO_NUM;
  c.pin_d4 = Y6_GPIO_NUM; c.pin_d5 = Y7_GPIO_NUM; c.pin_d6 = Y8_GPIO_NUM; c.pin_d7 = Y9_GPIO_NUM;
  c.pin_xclk = XCLK_GPIO_NUM; c.pin_pclk = PCLK_GPIO_NUM; c.pin_vsync = VSYNC_GPIO_NUM; c.pin_href = HREF_GPIO_NUM;
  c.pin_sscb_sda = SIOD_GPIO_NUM; c.pin_sscb_scl = SIOC_GPIO_NUM;
  c.pin_pwdn = PWDN_GPIO_NUM; c.pin_reset = RESET_GPIO_NUM;
  c.xclk_freq_hz = HORLOGE_CAMERA_MHZ * 1000000;
  c.pixel_format = PIXFORMAT_RGB565;
  c.frame_size = FRAMESIZE_QVGA;
  c.jpeg_quality = 12;
  c.fb_count = 2;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;
  esp_err_t ecart = esp_camera_init(&c);
  if (ecart != ESP_OK) { Serial.printf("Erreur camera 0x%x\n", ecart); return false; }
  sensor_t* s = esp_camera_sensor_get();
  idCapteur = s ? s->id.PID : 0;
  Serial.printf("Capteur camera : PID 0x%04x (%s)\n", idCapteur,
                idCapteur == OV3660_PID ? "OV3660" : idCapteur == OV2640_PID ? "OV2640" : "autre");
  return true;
}

// Horloge interne du capteur OV3660 x1,25 : ~14 images/s au lieu de ~11
void accelererCapteur() {
  sensor_t* s = esp_camera_sensor_get();
  if (!s || idCapteur != OV3660_PID || !s->set_pll) return;
  s->set_pll(s, 0, 10, 1, 0, 0, 2, 1, 4);
}

void appliquerCapteur() {
  sensor_t* s = esp_camera_sensor_get();
  if (!s) return;
  s->set_exposure_ctrl(s, 0);
  s->set_aec2(s, 0);
  s->set_aec_value(s, (int)reglExpo);
  s->set_gain_ctrl(s, 0);
  s->set_agc_gain(s, 0);
  s->set_whitebal(s, 0);
  s->set_awb_gain(s, 0);
  s->set_bpc(s, 1);
  s->set_wpc(s, 1);
  s->set_brightness(s, 0);
  s->set_contrast(s, 0);
  s->set_saturation(s, 0);
  s->set_vflip(s, 0);
  s->set_hmirror(s, 1);
}

// ---------------------------------------------------------------- reglages
void appliquerParam() {
  vision::Parametres& param = suiveur.param;
  param.germeAbs = (int)reglGermeAbs; param.germeRel = (int)reglGermeRel; param.agrandRel = (int)reglAgrandRel; param.surfaceMax = (int)reglSurfaceMax;
  param.freq = reglFreq; param.bonusCouleur = reglBonusCouleur; param.scoreMin = reglScoreMin; param.modulationMin = reglModulationMin;
  param.dureeGrace = reglDureeGrace; param.imagesConfirm = (int)(reglImagesConfirm + 0.5f);
}

geom::ModeleCamera creerModeleCamera() {
  geom::ModeleCamera m;
  m.fx = reglFx; m.fy = reglFy; m.cx = reglCx; m.cy = reglCy; m.k1 = reglK1; m.k2 = reglK2; m.fisheye = reglFisheye > 0.5f ? 1 : 0;
  m.pitch = reglInclinaison * DEG; m.roll = reglRoulis * DEG; m.yaw0 = reglLacet * DEG; m.hauteurCam = reglHauteurCam;
  return m;
}

commande::Parametres creerParamCommande() {
  commande::Parametres c;
  c.kp = reglKp; c.kd = reglKd; c.zoneMorteDeg = reglZoneMorteDeg; c.rotationMax = reglRotationMax; c.vitesseMax = reglVitesseMax; c.vitesseAveugle = VITESSE_SANS_DISTANCE;
  c.distArret = reglDistArret; c.distRalenti = DIST_RALENTI; c.capSurPlaceDeg = CAP_TOURNER_SUR_PLACE; c.margeHaut = MARGE_HAUT_IMAGE; c.distUrgence = DIST_URGENCE;
  c.ligneArret = reglLigneArret; c.bandeRalenti = reglBandeRalenti; c.reculActif = reglReculActif; c.ligneRecul = reglLigneRecul; c.vitesseRecul = reglVitesseRecul;
  return c;
}

void chargerReglages() {
  prefs.begin("trackteur", true);
  for (int i = 0; i < NB_REGLAGES; i++) *REGLAGES[i].valeur = prefs.getFloat(REGLAGES[i].cle, *REGLAGES[i].valeur);
  prefs.end();
}
void enregistrerReglages() {
  prefs.begin("trackteur", false);
  for (int i = 0; i < NB_REGLAGES; i++) prefs.putFloat(REGLAGES[i].cle, *REGLAGES[i].valeur);
  prefs.end();
}

// ---------------------------------------------------------------- vue traitee (160 x 120, niveaux de gris)
// mode 0 : luminance - fond local (x2) ; mode 1 : taches en blanc sur le decor assombri
void creerImageTraitee() {
  int n = suiveur.CW * suiveur.CH;
  if (modeTraitee == 1) {
    for (int i = 0; i < n; i++) imgTraitee[i] = suiveur.masqueTaches[i] ? 255 : (suiveur.imgReduite[i] >> 2);
  } else {
    for (int i = 0; i < n; i++) {
      int d = ((int)suiveur.imgReduite[i] - (int)suiveur.imgFond[i]) * 2;
      imgTraitee[i] = d < 0 ? 0 : (d > 255 ? 255 : d);
    }
  }
  uint8_t* j = nullptr; size_t jl = 0;
  if (fmt2jpg(imgTraitee, n, suiveur.CW, suiveur.CH, PIXFORMAT_GRAYSCALE, 70, &j, &jl)) {
    xSemaphoreTake(verrouDonnees, portMAX_DELAY);
    if (jpgTraitee) free(jpgTraitee);
    jpgTraitee = j; tailleJpgTraitee = jl;
    xSemaphoreGive(verrouDonnees);
  }
}

void creerImageBrute(camera_fb_t* fb) {
  uint8_t* j = nullptr; size_t jl = 0;
  if (frame2jpg(fb, 25, &j, &jl)) {
    xSemaphoreTake(verrouDonnees, portMAX_DELAY);
    if (jpgBrute) free(jpgBrute);
    jpgBrute = j; tailleJpgBrute = jl;
    xSemaphoreGive(verrouDonnees);
  }
}

// ---------------------------------------------------------------- auto-exposition (sur demande)
// But : decor sombre (99e centile hors taches vers 45 / 255) pour que la source ressorte, et pose
// courte (au plus reglExpoMax) : une pose longue fait baisser les images/s et rend l'image floue.
void etapeExpoAuto() {
  static uint32_t histo[256];
  memset(histo, 0, sizeof(histo));
  int n = suiveur.CW * suiveur.CH;
  for (int i = 0; i < n; i++) if (!suiveur.masqueTaches[i]) histo[suiveur.imgReduite[i]]++;
  uint32_t total = 0;
  for (int k = 0; k < 256; k++) total += histo[k];
  uint32_t cumul = 0; int p99 = 255;
  for (int k = 0; k < 256; k++) { cumul += histo[k]; if (cumul >= total * 99 / 100) { p99 = k; break; } }
  if (p99 < 5) p99 = 5;
  float rapport = 45.0f / p99;
  if (rapport > 2) rapport = 2;
  if (rapport < 0.5f) rapport = 0.5f;
  float e = reglExpo * rapport;
  if (e < 1) e = 1;
  if (e > reglExpoMax) e = reglExpoMax;
  reglExpo = e;
  cameraChangee = true;
}

// ---------------------------------------------------------------- tache vision + commande
void tacheVision(void*) {
  uint32_t imagesCetteSeconde = 0, debutFps = millis(), nbImages = 0;
  float imagesParSec = 0, psiPrec = 0, vitessePsi = 0; uint32_t tempsPsiPrec = 0;
  float dernierPsi = 0; uint32_t perdueDepuis = 0;
  float vitesseCible = 0, psiImmobileDeg = 0; uint32_t tempsImmobile = 0;
  float derniereDistance = -1, derniereHauteur = 0.5f;
  uint32_t debutPhaseRecherche = 0; bool rechercheTourne = false;
  int etapeRecherche = 0; float capRecherche = 0;
  uint32_t finPasMs = 0; float psiAvantPas = 0, angleAttendu = 0; bool verifierPas = false;
  uint32_t dureePasMs = 0;
  int dernierCote = 1;
  int imagesAIgnorer = 0;

  for (;;) {
    if (majWifiEnCours) { vTaskDelay(pdMS_TO_TICKS(100)); continue; }
    if (cameraChangee) { cameraChangee = false; appliquerCapteur(); imagesAIgnorer = 2; }
    if (paramChanges) { paramChanges = false; appliquerParam(); }
    if (effacerPistes) { effacerPistes = false; suiveur.reinitialiser(); }
    if (etalDemande) {
      etalDemande = false; etalNb = 0; etalSu = etalSv = etalSu2 = etalSv2 = 0; etalDebut = millis();
      etalVoulu = etalNbDemande < 5 ? 5 : etalNbDemande;
    }

    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) { vTaskDelay(pdMS_TO_TICKS(10)); continue; }
    if (fb->format != PIXFORMAT_RGB565 || (int)fb->width != W || (int)fb->height != H) { esp_camera_fb_return(fb); continue; }
    if (imagesAIgnorer > 0) { imagesAIgnorer--; esp_camera_fb_return(fb); continue; }

    uint32_t debutCalcul = micros();
    uint32_t now = millis();
    derniereImageMs = now;
    nbImages++;

    // Compensation de la rotation : quand le robot tourne, l'image glisse horizontalement.
    // Vitesse de rotation = reglVitesseRotation x PWM reel / 255.
    float omega = pasEnCours() ? 0 : reglVitesseRotation * DEG * 0.5f *
        (commande::versPwm(cmdGauche, (int)reglPwmMin, PWM_MAX) - commande::versPwm(cmdDroite, (int)reglPwmMin, PWM_MAX)) / 255.0f;
    suiveur.fixerGlissementRotation(-reglFx * (float)W / 320.0f * omega);
    if (choixAutoDemande) { choixAutoDemande = false; suiveur.choixAuto(); afficherMessage("cible : choix automatique"); }
    if (choixDemande) { choixDemande = false; suiveur.choisir(choixU * W / 320.0f, choixV * H / 240.0f, now); }
    const vision::Resultat& resultat = suiveur.traiterImage(fb->buf, now);
    if (suiveur.evenementChoix == 1) { char m[60]; snprintf(m, sizeof(m), "cible choisie : piste %d (verrouillee)", suiveur.idChoisie); afficherMessage(m); }
    else if (suiveur.evenementChoix == 2) afficherMessage("cible choisie perdue : je la cherche seul dans toute l'image");
    else if (suiveur.evenementChoix == 3) { compteursEssai.nbRaccrochages++; char m[60]; snprintf(m, sizeof(m), "cible retrouvee automatiquement (piste %d)", suiveur.idChoisie); afficherMessage(m); }
    suiveur.evenementChoix = 0;

    // ---- geometrie : cap, elevation, distance
    geom::ModeleCamera modeleCam = creerModeleCamera();
    bool geomOk = false;
    float psi = 0, elevation = 0, distance = -1, sigma = -1;
    const char* sourceDistance = "-";
    float ultrason = (reglUltrasonActif > 0.5f && distUltrason > 0 && now - tempsUltrason < 300) ? (float)distUltrason : -1;
    if (resultat.ok) {
      float ray[3];
      geom::pixelVersRayon(modeleCam, resultat.u, resultat.v, W, H, ray);
      geom::Polaire p = geom::versPolaire(ray);
      psi = p.psi; elevation = p.gamma; geomOk = true;
      // distance : ultrason si la source est dans l'axe et la mesure stable (3 mesures a moins de 5 cm),
      // sinon par l'angle d'elevation et la hauteur de la source.
      if (ultrason > 0 && fabsf(psi) < CAP_MAX_ULTRASON * DEG && ecartUltrason < 0.05f) {
        distance = ultrason; sourceDistance = "ultrason"; sigma = 0.02f;
      } else {
        distance = geom::distanceParHauteur(elevation, reglHauteurSource, reglHauteurCam, 1.0f / reglFy, &sigma);
        sourceDistance = distance > 0 ? "hauteur" : "inconnue";
      }
      if (tempsPsiPrec != 0 && now - tempsPsiPrec < 300) {
        float r = (psi - psiPrec) / ((now - tempsPsiPrec) * 0.001f);
        vitessePsi = 0.7f * vitessePsi + 0.3f * r;
      } else vitessePsi = 0;
      psiPrec = psi; tempsPsiPrec = now; dernierPsi = psi;
      bool immobile = !mouvementMinute && fabsf(cmdRotation) < 0.01f && fabsf(cmdGauche) < 0.01f && now - finPasMs > 120;
      if (immobile && tempsImmobile != 0 && now - tempsImmobile < 400) {
        float r = (psi / DEG - psiImmobileDeg) / ((now - tempsImmobile) * 0.001f);
        vitesseCible = 0.5f * vitesseCible + 0.5f * fminf(fmaxf(r, -120), 120);
      } else if (!immobile) tempsImmobile = 0;
      if (immobile) { psiImmobileDeg = psi / DEG; tempsImmobile = now; }
      derniereDistance = distance; derniereHauteur = resultat.v / H;
      dernierCote = psi >= 0 ? 1 : -1;
    }

    // ---- etalonnage : moyenne de la position de la cible
    if (etalVoulu > 0) {
      if (resultat.ok) { etalSu += resultat.u; etalSv += resultat.v; etalSu2 += resultat.u * resultat.u; etalSv2 += resultat.v * resultat.v; etalNb++; }
      if (etalNb >= etalVoulu || now - etalDebut > 15000) etalVoulu = -etalVoulu;
    }

    if (etapesExpoAuto > 0 && (nbImages % 3 == 0)) {
      etapeExpoAuto();
      etapesExpoAuto--;
      if (etapesExpoAuto == 0) afficherMessage("exposition reglee (pensez a ENREGISTRER)");
    }

    int cmd = commandeEnAttente; commandeEnAttente = 0;
    if (cmd == 1) { etat = ST_AIM; etatApresRecherche = ST_AIM; perdueDepuis = 0; afficherMessage("visee : le robot tourne vers la source"); }
    if (cmd == 2) { etat = ST_FOLLOW; etatApresRecherche = ST_FOLLOW; perdueDepuis = 0; afficherMessage("suivi : le robot vise et s'approche"); }
    if (cmd == 3) { etat = ST_IDLE; testZoneMorte.arreter(); arreterMoteurs(); afficherMessage("arret"); }
    if (zmDemande) {
      zmDemande = false; arreterMoteurs();
      testZoneMorte.demarrer(zmMouvementDemande, zmPwmDepart, zmPasPwm, zmPalierMs, now); etat = ST_ZM;
      memcpy(imgReduitePrec, suiveur.imgReduite, (size_t)suiveur.CW * suiveur.CH);
    }

    // ---- machine a etats
    switch (etat) {
      case ST_IDLE:
      case ST_LOST:
        if (!mouvementMinute) commanderMoteurs(0, 0);
        break;
      case ST_TEST:
        testZoneMorte.arreter();
        if (!mouvementMinute) { etat = ST_IDLE; afficherMessage("test termine"); }
        break;
      case ST_ZM: {
        float mouvementImg = zonemorte::mouvementImage(suiveur.imgReduite, imgReduitePrec, suiveur.CW * suiveur.CH);
        memcpy(imgReduitePrec, suiveur.imgReduite, (size_t)suiveur.CW * suiveur.CH);
        if (zmClic) { zmClic = false; testZoneMorte.aBouge(false); }
        int p = testZoneMorte.mettreAJour(now, mouvementImg);
        int pwmG, pwmD; testZoneMorte.pwmRoues(p, pwmG, pwmD);
        cmdGauche = pwmG / 255.0f; cmdDroite = pwmD / 255.0f; cmdRotation = 0;
        commanderMoteursPwm(pwmG, pwmD);
        afficherMessage(testZoneMorte.message);
        if (!testZoneMorte.enCours) {
          arreterMoteurs(); etat = ST_IDLE;
          if (testZoneMorte.trouve > 0) {
            char m[80]; snprintf(m, sizeof(m), "zone morte (%s) : demarre a PWM %d%s", zonemorte::NOMS_MODES[testZoneMorte.mouvement],
                                 testZoneMorte.trouve, testZoneMorte.trouveAuto ? " (camera)" : " (clic)");
            afficherMessage(m);
          }
        }
        break;
      }
      case ST_AIM:
      case ST_FOLLOW: {
        if (resultat.ok) {
          perdueDepuis = 0;
          float psiDeg = psi / DEG;
          if (verifierPas && !mouvementMinute && now - finPasMs >= (uint32_t)reglPauseMs) {
            verifierPas = false;
            float angleTourne = psiAvantPas - psiDeg;
            float rapport = fabsf(angleAttendu) > 3 ? angleTourne / angleAttendu : 1;
            if (fabsf(angleAttendu) > 3 && rapport < 0.3f && dureePasMs >= 100) {
              // le robot n'a presque pas tourne : on augmente le PWM des pas (au plus reglPwmPas + 45).
              // Seulement pour un pas d'au moins 100 ms : un pas plus court ne fait jamais demarrer les roues.
              pwmPas = fminf(pwmPas + 15, fminf(reglPwmPas + 45, 255));
              char m[70]; snprintf(m, sizeof(m), "le pas n'a pas fait tourner : PWM des pas -> %.0f", pwmPas); afficherMessage(m);
            } else if (rapport > 1.6f && pwmPas > reglPwmPas) pwmPas = fmaxf(pwmPas - 5, reglPwmPas);
            if (fabsf(angleAttendu) > 3 && angleTourne * angleAttendu > 0 && rapport >= 0.3f) {
              rapport = fminf(fmaxf(rapport, 0.4f), 2.5f);
              reglVitesseRotation = fminf(fmaxf(reglVitesseRotation * sqrtf(rapport), 30), 720);
            }
          }
          commande::Entree entree;
          entree.cible = true; entree.psi = psi; entree.vitessePsi = vitessePsi; entree.distance = distance;
          entree.hauteurImage = resultat.v / H; entree.ultrason = ultrason; entree.avancerPermis = (etat == ST_FOLLOW);
          commande::Sortie sortieCmd = commande::calculerCommande(creerParamCommande(), entree);
          // Sans avance (VISER, ou arrive), on ne tourne pas en continu : a cause de la zone morte, une petite
          // commande donne quand meme un PWM eleve et le robot depasse la LED. On corrige par petits pas,
          // jusqu'a une tolerance qui depend du plus petit pas possible.
          float plusPetitPasDeg = reglVitesseRotation * (fmaxf(pwmPas, reglPwmPas) / 255.0f) * 0.07f;
          float toleranceVisee = fmaxf(reglZoneMorteDeg, 0.6f * plusPetitPasDeg);
          bool sansAvance = fabsf(sortieCmd.v) < 0.01f;
          if (fabsf(psiDeg) > reglPasDeg || (sansAvance && fabsf(psiDeg) > toleranceVisee)) {
            // ---- cible loin du centre : rotation par petits pas (image nette entre deux pas)
            if (mouvementMinute) { /* pas en cours */ }
            else if (now - finPasMs < (uint32_t)reglPauseMs) commanderMoteurs(0, 0);
            else {
              if (pwmPas < reglPwmPas) pwmPas = reglPwmPas;
              float vitesseDeg = reglVitesseRotation * (pwmPas / 255.0f);
              // angle du pas = fraction du cap + avance si la cible se deplace (plafonnee a 5 deg, seulement
              // si elle bouge nettement), sur la duree d'un cycle (pas + pause + une image)
              float anticipation = (reglPauseMs + 250.0f) * 0.001f;
              float anticipationDeg = fabsf(vitesseCible) > 8 ? vitesseCible * anticipation : 0;
              if (anticipationDeg > 5) anticipationDeg = 5;
              if (anticipationDeg < -5) anticipationDeg = -5;
              float angleVoulu = PART_DU_CAP_PAR_PAS * psiDeg + anticipationDeg;
              if (angleVoulu * psiDeg < 0.3f * psiDeg * psiDeg) angleVoulu = 0.3f * psiDeg;
              if (fabsf(angleVoulu) > fabsf(psiDeg)) angleVoulu = psiDeg;
              uint32_t ms = (uint32_t)fminf(fmaxf(fabsf(angleVoulu) / vitesseDeg * 1000.0f, 70), 400);
              int sens = angleVoulu > 0 ? 1 : -1;
              bougerPendant(sens * (int)pwmPas, -sens * (int)pwmPas, ms); pasDemande = true;
              finPasMs = now + ms; dureePasMs = ms; psiAvantPas = psiDeg; angleAttendu = sens * vitesseDeg * ms * 0.001f; verifierPas = true;
              suiveur.appliquerSaut(-reglFx * (float)W / 320.0f * tanf(angleAttendu * DEG), now);
              char m[70]; snprintf(m, sizeof(m), "petit pas de rotation (cap %.0f deg, %u ms)", psiDeg, (unsigned)ms); afficherMessage(m);
            }
          } else if (mouvementMinute || now - finPasMs < (uint32_t)reglPauseMs) {
            if (!mouvementMinute) commanderMoteurs(0, 0);
          } else {
            // ---- cible proche du centre : commande continue (et avance en mode SUIVRE)
            if (sansAvance) { commanderMoteurs(0, 0); afficherMessage(etat == ST_AIM ? "visee : LED centree" : sortieCmd.raison); }
            else { commanderMoteurs(sortieCmd.l, sortieCmd.r); afficherMessage(sortieCmd.raison); }
          }
        } else {
          verifierPas = false;
          if (perdueDepuis == 0) perdueDepuis = now;
          float garde = reglFreq > 0.05f ? fmaxf(1.5f / reglFreq, 0.5f) : 0.5f;
          if (suiveur.modeChoix() == 2) {
            commanderMoteurs(0, 0);
            afficherMessage("cible choisie cachee : immobile, je la cherche autour du dernier point (1 s)");
          } else if ((now - perdueDepuis) * 0.001f < garde) {
            commanderMoteurs(0, 0);
          } else if (fabsf(dernierPsi) / DEG < 0.65f * demiChampDeg() &&
                     ((derniereDistance > 0 && derniereDistance < reglDistArret + 0.35f) || derniereHauteur < MARGE_HAUT_IMAGE + 0.05f || derniereHauteur > 0.88f ||
                      (ultrason > 0 && ultrason < reglDistArret + 0.25f)) && (now - perdueDepuis) * 0.001f < garde + ATTENTE_SI_TOUT_PRES) {
            // la source est sortie par le haut de l'image parce qu'on est tout pres : on est arrive,
            // on attend sans chercher (si elle sort par le cote, on cherche tout de suite)
            commanderMoteurs(0, 0);
            afficherMessage("source sortie du champ (tout pres) : arret, j'attends un peu avant de chercher");
          } else {
            etat = ST_SEARCH; rechercheTourne = false; debutPhaseRecherche = now;
            etapeRecherche = 0; capRecherche = 0;
            commanderMoteurs(0, 0);
            afficherMessage("source perdue : immobile, je regarde");
          }
        }
        break;
      }
      case ST_SEARCH: {
        if (resultat.ok) { etat = etatApresRecherche; perdueDepuis = 0; arreterMoteurs(); afficherMessage("source retrouvee"); break; }
        if (ultrason > 0 && ultrason < reglDistArret + 0.25f) {
          if (mouvementMinute) arreterMoteurs();
          commanderMoteurs(0, 0); rechercheTourne = false; debutPhaseRecherche = now;
          afficherMessage("tout pres (ultrason) : j'attends sans chercher");
          break;
        }
        // Recherche :
        //   1) immobile 2 s (la source est peut-etre juste cachee) ;
        //   2) regards 35° du cote ou elle a disparu, puis de l autre cote, puis 70° de chaque cote ;
        //   3) retour au cap de depart, puis arret (PERDU).
        {
          const int NB_REGARDS = 6;
          float anglesRegard[NB_REGARDS] = {0, ANGLE_RECHERCHE_1, -ANGLE_RECHERCHE_1, ANGLE_RECHERCHE_2, -ANGLE_RECHERCHE_2, 0};
          float dureeRegard = fmaxf(DUREE_REGARD, reglFreq > 0.05f ? 2.0f / reglFreq : 0.3f);
          if (etapeRecherche >= NB_REGARDS) { etat = ST_LOST; arreterMoteurs(); afficherMessage("source introuvable a gauche et a droite : arret"); break; }
          if (rechercheTourne) {
            if (!mouvementMinute) { rechercheTourne = false; debutPhaseRecherche = now; }
            break;
          }
          float dureeAttente = etapeRecherche == 0 ? ATTENTE_AVANT_RECHERCHE : dureeRegard;
          float angleVise = dernierCote * anglesRegard[etapeRecherche];
          float ecart = angleVise - capRecherche;
          if (fabsf(ecart) > 4) {
            if (now - debutPhaseRecherche < (uint32_t)reglPauseMs) break;
            if (pwmPas < reglPwmPas) pwmPas = reglPwmPas;
            float vitesseDeg = reglVitesseRotation * (pwmPas / 255.0f);
            float pasDeg = fminf(fabsf(ecart), 20.0f);
            uint32_t ms = (uint32_t)fminf(fmaxf(pasDeg / vitesseDeg * 1000.0f, 70), 300);
            int sens = ecart > 0 ? 1 : -1;
            bougerPendant(sens * (int)pwmPas, -sens * (int)pwmPas, ms); pasDemande = true;
            suiveur.appliquerSaut(-reglFx * (float)W / 320.0f * tanf(sens * vitesseDeg * ms * 0.001f * DEG), now);
            capRecherche += sens * vitesseDeg * ms * 0.001f;
            rechercheTourne = true;
            char m[70]; snprintf(m, sizeof(m), "recherche : je tourne vers %+.0f deg", angleVise); afficherMessage(m);
          } else {
            commanderMoteurs(0, 0);
            char m[70];
            if (etapeRecherche == 0) snprintf(m, sizeof(m), "source perdue : immobile, je regarde (%.1f s)", dureeAttente);
            else snprintf(m, sizeof(m), "recherche : je regarde a %+.0f deg", angleVise);
            afficherMessage(m);
            if ((now - debutPhaseRecherche) * 0.001f >= dureeAttente) { etapeRecherche++; debutPhaseRecherche = now; }
          }
        }
        break;
      }
    }

    if (effacerCompteurs) { effacerCompteurs = false; compteursEssai.reinitialiser(); }
    compteursEssai.mettreAJour(now, etat == ST_AIM || etat == ST_FOLLOW || etat == ST_SEARCH, etat == ST_FOLLOW,
                      etat == ST_SEARCH, etat == ST_LOST, resultat.ok, resultat.idPiste, resultat.u, resultat.v, distance, W, suiveur.glissementTotal);

    // ---- images pour la page : une image sur 4 chacune (la compression JPEG est lente)
    if (now - traiteeDemandeeMs < 1000 && (nbImages % 4 == 0)) creerImageTraitee();
    if (now - bruteDemandeeMs < 1000 && (nbImages % 4 == 2)) creerImageBrute(fb);
    esp_camera_fb_return(fb);

    imagesCetteSeconde++;
    if (now - debutFps >= 1000) { imagesParSec = imagesCetteSeconde * 1000.0f / (now - debutFps); imagesCetteSeconde = 0; debutFps = now; }
    xSemaphoreTake(verrouDonnees, portMAX_DELAY);
    Apercu& s = apercu;
    s.etat = etat; strncpy(s.message, message, sizeof(s.message) - 1); s.message[sizeof(s.message) - 1] = 0;
    s.imagesParSec = imagesParSec; s.tempsCalculMs = (micros() - debutCalcul) / 1000;
    s.ok = resultat.ok; s.idCible = resultat.idPiste; s.u = resultat.u; s.v = resultat.v; s.score = resultat.score; s.modulation = resultat.modulation; s.freqMesuree = resultat.freqMesuree;
    s.geomOk = geomOk; s.psi = psi / DEG; s.gamma = elevation / DEG; s.distance = distance; s.sigma = sigma;
    strncpy(s.sourceDistance, sourceDistance, sizeof(s.sourceDistance) - 1); s.sourceDistance[sizeof(s.sourceDistance) - 1] = 0;
    s.ultrason = distUltrason; s.ultrasonOk = ultrason > 0;
    s.l = cmdGauche; s.r = cmdDroite;
    s.nbPistes = 0;
    for (int i = 0; i < vision::MAX_PISTES; i++) {
      const vision::Piste& T = suiveur.pistes[i];
      if (!T.utilisee) continue;
      ApercuPiste& c = s.c[s.nbPistes++];
      c.id = T.id; c.u = T.u; c.v = T.v; c.taille = T.demiTaille * 2; c.modulation = T.modulation; c.score = T.score; c.raison = T.raison; c.nbVues = T.nbVues;
    }
    s.nbTachesApercu = suiveur.nbTaches;
    for (int i = 0; i < suiveur.nbTaches; i++) {
      s.b[i].x0 = suiveur.taches[i].x0; s.b[i].y0 = suiveur.taches[i].y0;
      s.b[i].x1 = suiveur.taches[i].x1; s.b[i].y1 = suiveur.taches[i].y1; s.b[i].tropGrande = suiveur.taches[i].tropGrande;
    }
    s.etalEnCours = etalVoulu > 0; s.etalVoulu = etalVoulu < 0 ? -etalVoulu : etalVoulu; s.etalNb = etalNb;
    if (etalNb > 0) {
      s.etalU = etalSu / etalNb; s.etalV = etalSv / etalNb;
      s.etalSu = sqrt(fmax(0.0, etalSu2 / etalNb - (double)s.etalU * s.etalU));
      s.etalSv = sqrt(fmax(0.0, etalSv2 / etalNb - (double)s.etalV * s.etalV));
    }
    s.expo = (int)reglExpo; s.expoAutoEnCours = etapesExpoAuto > 0;
    s.modeChoixCible = suiveur.modeChoix(); s.choisieU = suiveur.choisieU; s.choisieV = suiveur.choisieV;
    s.compteurs = compteursEssai;
    s.zmEnCours = testZoneMorte.enCours; s.zmMouvement = testZoneMorte.mouvement; s.zmPwm = testZoneMorte.pwm; s.zmTrouve = testZoneMorte.trouve;
    s.zmAuto = testZoneMorte.trouveAuto; s.zmMouvementImg = testZoneMorte.valeurMouvement; s.zmSeuil = testZoneMorte.seuil;
    xSemaphoreGive(verrouDonnees);
  }
}

// ---------------------------------------------------------------- serveur web
void pageRacine() { serveur.send_P(200, "text/html", PAGE); }

void envoyerJpg(uint8_t** buf, size_t* len) {
  size_t n = 0;
  xSemaphoreTake(verrouDonnees, portMAX_DELAY);
  if (*buf && *len <= TAILLE_JPG_MAX) { memcpy(tamponEnvoi, *buf, *len); n = *len; }
  xSemaphoreGive(verrouDonnees);
  if (!n) { serveur.send(204, "text/plain", ""); return; }
  serveur.sendHeader("Cache-Control", "no-store");
  serveur.send_P(200, "image/jpeg", (const char*)tamponEnvoi, n);
}
void pageImageBrute() { bruteDemandeeMs = millis(); envoyerJpg(&jpgBrute, &tailleJpgBrute); }
void pageImageTraitee() {
  traiteeDemandeeMs = millis();
  if (serveur.hasArg("m")) modeTraitee = serveur.arg("m").toInt();
  envoyerJpg(&jpgTraitee, &tailleJpgTraitee);
}

void pageEtat() {
  static Apercu s;
  xSemaphoreTake(verrouDonnees, portMAX_DELAY);
  s = apercu;
  xSemaphoreGive(verrouDonnees);
  String j;
  j.reserve(3000);
  char b[1100];
  snprintf(b, sizeof(b),
    "{\"state\":\"%s\",\"msg\":\"%s\",\"fps\":%.1f,\"proc\":%d,\"pid\":\"%04x\",\"W\":%d,\"H\":%d,"
    "\"ok\":%d,\"tid\":%d,\"u\":%.2f,\"v\":%.2f,\"score\":%.2f,\"mod\":%.2f,\"fest\":%.2f,"
    "\"geo\":%d,\"psi\":%.2f,\"gamma\":%.2f,\"range\":%.3f,\"sigma\":%.3f,\"rsrc\":\"%s\","
    "\"us\":%.3f,\"usok\":%d,\"l\":%.2f,\"r\":%.2f,\"expo\":%d,\"aexp\":%d,"
    "\"cal\":{\"on\":%d,\"n\":%d,\"cnt\":%d,\"u\":%.2f,\"v\":%.2f,\"su\":%.2f,\"sv\":%.2f},\"lk\":%d,\"lku\":%.1f,\"lkv\":%.1f,",
    NOMS_ETATS[s.etat], s.message, s.imagesParSec, s.tempsCalculMs, idCapteur, W, H,
    s.ok, s.idCible, s.u, s.v, s.score, s.modulation, s.freqMesuree,
    s.geomOk, s.psi, s.gamma, s.distance, s.sigma, s.sourceDistance,
    s.ultrason, s.ultrasonOk, s.l, s.r, s.expo, s.expoAutoEnCours,
    s.etalEnCours, s.etalVoulu, s.etalNb, s.etalU, s.etalV, s.etalSu, s.etalSv, s.modeChoixCible, s.choisieU * 320.0f / W, s.choisieV * 240.0f / H);
  j += b;
  {
    const essai::Compteurs& T = s.compteurs;
    snprintf(b, sizeof(b),
      "\"tst\":{\"act\":%.1f,\"seen\":%.1f,\"pct\":%.1f,\"loss\":%d,\"short\":%d,\"back\":%d,\"re\":%.2f,\"remax\":%.2f,"
      "\"sw\":%d,\"rl\":%d,\"srch\":%d,\"lost\":%d,\"dm\":%.2f,\"dmin\":%.2f,\"gap\":%d,\"fq\":%.2f},",
      T.tempsActif, T.tempsVue, T.pourcentVue(), T.nbPertes, T.nbCoupures, T.nbRetrouvees, T.tempsRetrouveMoyen(), T.tempsRetrouveMax,
      T.nbSauts, T.nbRaccrochages, T.nbRecherches, T.nbArretsPerdu, T.distMoyenne(), T.distMin, T.enPerte ? 1 : 0, reglFreq);
    j += b;
  }
  snprintf(b, sizeof(b), "\"zm\":{\"on\":%d,\"mode\":%d,\"pwm\":%d,\"found\":%d,\"auto\":%d,\"mot\":%.2f,\"thr\":%.2f},",
           s.zmEnCours, s.zmMouvement, s.zmPwm, s.zmTrouve, s.zmAuto, s.zmMouvementImg, s.zmSeuil);
  j += b;
  j += "\"cand\":[";
  for (int i = 0; i < s.nbPistes; i++) {
    snprintf(b, sizeof(b), "%s{\"id\":%d,\"u\":%.1f,\"v\":%.1f,\"s\":%.1f,\"m\":%.2f,\"sc\":%.2f,\"w\":\"%c\",\"h\":%d}",
             i ? "," : "", s.c[i].id, s.c[i].u, s.c[i].v, s.c[i].taille, s.c[i].modulation, s.c[i].score, s.c[i].raison, s.c[i].nbVues);
    j += b;
  }
  j += "],\"blobs\":[";
  for (int i = 0; i < s.nbTachesApercu; i++) {
    snprintf(b, sizeof(b), "%s[%d,%d,%d,%d,%d]", i ? "," : "", s.b[i].x0, s.b[i].y0, s.b[i].x1, s.b[i].y1, s.b[i].tropGrande ? 1 : 0);
    j += b;
  }
  j += "]}";
  serveur.sendHeader("Cache-Control", "no-store");
  serveur.send(200, "application/json", j);
}

void pageReglages() {
  String j = "[";
  char b[320];
  for (int i = 0; i < NB_REGLAGES; i++) {
    snprintf(b, sizeof(b), "%s{\"n\":\"%s\",\"v\":%.5g,\"mn\":%g,\"mx\":%g,\"g\":\"%s\",\"l\":\"%s\"}",
             i ? "," : "", REGLAGES[i].cle, *REGLAGES[i].valeur, REGLAGES[i].valMin, REGLAGES[i].valMax, REGLAGES[i].groupe, REGLAGES[i].texte);
    j += b;
  }
  j += "]";
  serveur.send(200, "application/json", j);
}

void pageModifier() {
  String n = serveur.arg("n");
  float v = serveur.arg("v").toFloat();
  for (int i = 0; i < NB_REGLAGES; i++) {
    if (n == REGLAGES[i].cle) {
      if (v < REGLAGES[i].valMin) v = REGLAGES[i].valMin;
      if (v > REGLAGES[i].valMax) v = REGLAGES[i].valMax;
      *REGLAGES[i].valeur = v;
      if (n == "expo") cameraChangee = true;
      if (n == "freq" || n == "seedabs" || n == "seedrel" || n == "growrel") effacerPistes = true;
      paramChanges = true;
      serveur.send(200, "text/plain", "ok");
      return;
    }
  }
  serveur.send(404, "text/plain", "inconnu");
}

void pageEnregistrer() { enregistrerReglages(); serveur.send(200, "text/plain", "enregistre"); }

void pageCommande() {
  String m = serveur.arg("m");
  uint32_t ms = serveur.hasArg("ms") ? serveur.arg("ms").toInt() : 800;
  if (ms < 50) ms = 50;
  if (ms > 3000) ms = 3000;
  if (m == "stop") { etat = ST_IDLE; arreterMoteurs(); commandeEnAttente = 3; }
  else if (m == "aim") commandeEnAttente = 1;
  else if (m == "follow") commandeEnAttente = 2;
  else if (m == "aexp") { etapesExpoAuto = 12; afficherMessage("reglage automatique de l'exposition..."); }
  else if (m == "factory") {
    etat = ST_IDLE; arreterMoteurs();
    prefs.begin("trackteur", false); prefs.clear(); prefs.end();
    serveur.send(200, "text/plain", "reglages effaces, redemarrage");
    delay(400); ESP.restart(); return;
  }
  else if (m == "pick") { choixU = serveur.arg("u").toFloat(); choixV = serveur.arg("v").toFloat(); choixDemande = true; }
  else if (m == "unpick") choixAutoDemande = true;
  else if (m == "streset") effacerCompteurs = true;
  else if (m == "zm") {
    zmMouvementDemande = serveur.arg("mode").toInt();
    zmPwmDepart = serveur.hasArg("p0") ? serveur.arg("p0").toInt() : 60;
    zmPasPwm = serveur.hasArg("dp") ? serveur.arg("dp").toInt() : 5;
    zmPalierMs = serveur.hasArg("zms") ? serveur.arg("zms").toInt() : 400;
    zmDemande = true;
  }
  else if (m == "zmok") zmClic = true;
  else if (m == "cal") { etalNbDemande = serveur.hasArg("n") ? serveur.arg("n").toInt() : 30; etalDemande = true; }
  else {
    int p = (int)reglPwmTest, l = 0, r = 0;
    if (m == "fwd") { l = p; r = p; }
    else if (m == "back") { l = -p; r = -p; }
    else if (m == "lf") l = p;
    else if (m == "lb") l = -p;
    else if (m == "rf") r = p;
    else if (m == "rb") r = -p;
    else if (m == "tl") { l = -p; r = p; }
    else if (m == "tr") { l = p; r = -p; }
    else { serveur.send(400, "text/plain", "commande inconnue"); return; }
    etat = ST_TEST;
    bougerPendant(l, r, ms);
  }
  serveur.send(200, "text/plain", "ok");
}

void tacheWeb(void*) {
  for (;;) {
    serveur.handleClient();
    ArduinoOTA.handle();
    vTaskDelay(pdMS_TO_TICKS(2));
  }
}

// ---------------------------------------------------------------- demarrage
void setup() {
  // Au demarrage, la camera puis le Wi-Fi tirent de gros pics de courant : sur l'USB du PC la tension
  // chute et la carte redemarre en boucle ("brownout"). On coupe cette protection pendant le demarrage.
  uint32_t registreBrownout = READ_PERI_REG(RTC_CNTL_BROWN_OUT_REG);
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
  for (int i = 0; i < 4; i++) { pinMode(BROCHES_MOTEURS[i], OUTPUT); digitalWrite(BROCHES_MOTEURS[i], LOW); }
  pinMode(PIN_US, OUTPUT);
  digitalWrite(PIN_US, LOW);
  Serial.begin(115200);
  delay(200);
  verrouDonnees = xSemaphoreCreateMutex();
  chargerReglages();
  if (!psramFound()) Serial.println("ATTENTION : PSRAM non detectee");
  if (!initCamera()) { Serial.println("Arret : camera."); while (true) delay(1000); }
  accelererCapteur();
  appliquerCapteur();

  camera_fb_t* fb = esp_camera_fb_get();
  if (fb) { W = fb->width; H = fb->height; esp_camera_fb_return(fb); }
  int largeurReduite = W / 2, hauteurReduite = H / 2;
  uint8_t* imgReduite = (uint8_t*)malloc(largeurReduite * hauteurReduite);
  uint8_t* tamponFond = (uint8_t*)malloc(largeurReduite * hauteurReduite);
  uint8_t* tamponMasque = (uint8_t*)malloc(largeurReduite * hauteurReduite);
  if (!imgReduite) imgReduite = (uint8_t*)ps_malloc(largeurReduite * hauteurReduite);
  if (!tamponFond) tamponFond = (uint8_t*)ps_malloc(largeurReduite * hauteurReduite);
  if (!tamponMasque) tamponMasque = (uint8_t*)ps_malloc(largeurReduite * hauteurReduite);
  uint16_t* tamponPile = (uint16_t*)ps_malloc(largeurReduite * hauteurReduite * 2);
  imgTraitee = (uint8_t*)ps_malloc(largeurReduite * hauteurReduite);
  tamponEnvoi = (uint8_t*)ps_malloc(TAILLE_JPG_MAX);
  imgReduitePrec = (uint8_t*)ps_malloc(largeurReduite * hauteurReduite);
  if (!imgReduite || !tamponFond || !tamponMasque || !tamponPile || !imgTraitee || !tamponEnvoi || !imgReduitePrec) { Serial.println("Memoire insuffisante"); while (true) delay(1000); }
  suiveur.initialiser(W, H, imgReduite, tamponFond, tamponMasque, tamponPile);
  appliquerParam();

  initMoteurs();
  commanderMoteurs(0, 0);

  delay(300);
  WiFi.mode(WIFI_AP);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  WiFi.softAP(AP_SSID, AP_PASS);
  delay(200);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  delay(500);
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, registreBrownout);
  serveur.on("/", pageRacine);
  serveur.on("/raw.jpg", pageImageBrute);
  serveur.on("/proc.jpg", pageImageTraitee);
  serveur.on("/status", pageEtat);
  serveur.on("/params", pageReglages);
  serveur.on("/set", pageModifier);
  serveur.on("/save", pageEnregistrer);
  serveur.on("/cmd", pageCommande);
  serveur.begin();

  ArduinoOTA.setHostname("trackteur");
  ArduinoOTA.setPassword(AP_PASS);
  ArduinoOTA.onStart([]() { majWifiEnCours = true; etat = ST_IDLE; commanderMoteurs(0, 0); });
  ArduinoOTA.onEnd([]() { majWifiEnCours = false; });
  ArduinoOTA.onError([](ota_error_t) { majWifiEnCours = false; });
  ArduinoOTA.begin();

  xTaskCreatePinnedToCore(tacheMoteurs, "moteurs", 3072, nullptr, 4, nullptr, 0);
  xTaskCreatePinnedToCore(tacheUltrason, "ultrason", 3072, nullptr, 2, nullptr, 0);
  xTaskCreatePinnedToCore(tacheWeb, "web", 8192, nullptr, 1, nullptr, 0);
  xTaskCreatePinnedToCore(tacheVision, "vision", 12288, nullptr, 2, nullptr, 1);

  Serial.printf("Wi-Fi %s -> http://%s\n", AP_SSID, WiFi.softAPIP().toString().c_str());
}

void loop() { vTaskDelay(pdMS_TO_TICKS(1000)); }
