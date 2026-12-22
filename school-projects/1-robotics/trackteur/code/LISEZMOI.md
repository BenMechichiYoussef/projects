# TRACK'TEUR : robot qui suit une source lumineuse

Robot 4x4 (kit CAM4WDCAR) avec une ESP32-CAM. La caméra repère la source lumineuse (flash ou LED),
le robot calcule sa direction et sa distance, puis commande les roues pour la viser et s'en approcher.

## Fichiers

| Fichier | Rôle |
|---|---|
| `src/main.cpp` | programme principal : caméra, moteurs, ultrason, tâches FreeRTOS, serveur web, réglages |
| `src/vision.h` | détection et suivi de la source dans l'image |
| `src/geometry.h` | modèle de la caméra : pixel → cap, élévation, distance |
| `src/control.h` | commande des roues à partir du cap et de la distance |
| `src/stats.h` | compteurs d'essai (temps où la cible est vue, pertes…) |
| `src/zonemorte.h` | test du PWM à partir duquel les roues démarrent |
| `src/page.h` | page web du robot (images, boutons, réglages, étalonnage) |

## Compiler et téléverser

- **PlatformIO (VS Code)** : ouvrir le dossier, environnement `esp32cam`, bouton Upload (port série à adapter dans `platformio.ini`).
  Par Wi-Fi : PC connecté au réseau `TRACKTEUR`, environnement `ota`.

## Utilisation

1. Allumer le robot : il crée le Wi-Fi `TRACKTEUR` (mot de passe `change-me`).
2. Ouvrir `http://192.168.4.1`.
3. **VISER** : le robot tourne seulement vers la source. **SUIVRE** : il tourne et avance. **STOP** arrête tout.
4. On peut cliquer sur une lumière dans l'image pour la choisir comme cible.
5. Les réglages se modifient sur la page, puis « Enregistrer les réglages » (ils restent dans la mémoire du robot).

## Branchements

- Moteurs (driver L298N) : IN1 → GPIO 2, IN2 → GPIO 14, IN3 → GPIO 15, IN4 → GPIO 13.
- Ultrason Grove (optionnel) : SIG → GPIO 4, VCC → 3,3 V, GND → GND. Sans ultrason, mettre le réglage `us` à 0.
