# Spike

Firmware ESP32 (Robopoly) qui pilote un mécanisme motorisé commandé par une plaque de pression, avec un ruban de LEDs pour indiquer l'état et le temps de parcours restant.

Tant que la plaque est pressée, le moteur pas à pas monte jusqu'en haut. Si on relâche avant, il redescend. Une fois en haut, le mécanisme reste en place jusqu'à un reset par double appui. Un parcours dure 5 minutes : pendant l'attente, l'animation LED accélère au fil du temps, puis passe au rouge fixe quand le temps est écoulé.

## Matériel

| Élément | Détail | Broche(s) ESP32 |
|---|---|---|
| Carte | NodeMCU-32S (ESP32) | — |
| Moteur pas à pas | 4 fils, piloté en demi-pas (`HALF4WIRE`) via un driver à 4 entrées | IN1 → GPIO27, IN2 → GPIO26, IN3 → GPIO25, IN4 → GPIO33 |
| Plaque de pression | Entrée analogique, considérée pressée quand la valeur est **< 1000** | GPIO13 (ADC) |
| Ruban LED | WS2811, 50 LEDs, ordre RGB | GPIO32 |
| LED intégrée | Allumée dès que l'état n'est pas « attente » | GPIO2 |

> GPIO13 fait partie de l'ADC2, qui ne fonctionne pas quand le Wi-Fi de l'ESP32 est actif. Il faudra déplacer l'entrée sur une broche ADC1 (GPIO32–39) si on ajoute du Wi-Fi.

## Compilation et téléversement

Le projet utilise [PlatformIO](https://platformio.org/) (extension VS Code ou CLI).

```bash
pio run                  # compiler
pio run -t upload        # téléverser
pio device monitor       # moniteur série (115200 bauds)
```

Le port est fixé à `COM9` dans [platformio.ini](platformio.ini) (`upload_port` et `monitor_port`) : adaptez-le à votre machine.

Dépendances, installées automatiquement par PlatformIO :
- [AccelStepper](https://www.airspayce.com/mikem/arduino/AccelStepper/)
- [FastLED](https://github.com/FastLED/FastLED)

## Fonctionnement

### Machine à états

| État | Moteur | LEDs | Transitions |
|---|---|---|---|
| `ST_IDLE` (attente) | Coupé | Animation : cercle rotatif sur les LEDs 0–31, clignotement sur les LEDs 32–49, de plus en plus rapide | Appui → `ST_RISING` · 5 min écoulées → `ST_TIME_UP` |
| `ST_RISING` (montée) | Monte vers `POS_TOP` | Rouge | Relâché → `ST_DESCENDING` · Arrivé en haut → `ST_AT_TOP` |
| `ST_AT_TOP` (en haut) | Coupé | Bleu | Double appui → `ST_RESET` |
| `ST_DESCENDING` (descente) | Descend vers `POS_BOTTOM` | Jaune | Appui → `ST_RISING` · Arrivé en bas → `ST_IDLE` |
| `ST_RESET` | Descend vers `POS_BOTTOM` | Blanc | Arrivé en bas → `ST_IDLE` |
| `ST_TIME_UP` (temps écoulé) | Coupé | Rouge fixe | Double appui → `ST_RESET` |

**Double appui** : deux appuis dont le second arrive entre 200 ms et 1 s après le premier.

**Chronomètre du parcours** : il démarre au boot, puis redémarre à l'arrivée en haut (`ST_AT_TOP`) et à la fin d'un reset (retour en `ST_IDLE` depuis `ST_RESET`).

**Anti-rebond** : l'état de la plaque n'est pris en compte qu'après 50 ms stables.

### Calibrer la plaque de pression

La valeur brute de l'ADC (0–4095) s'affiche sur le port série toutes les 200 ms. Ouvrez le moniteur série, relevez les valeurs plaque libre et plaque pressée, puis ajustez `PRESSURE_THRESHOLD` en conséquence.

## Paramètres

Tous les réglages sont des `#define` ou des constantes en haut de [src/main.cpp](src/main.cpp) :

| Paramètre | Valeur | Rôle |
|---|---|---|
| `POS_BOTTOM` / `POS_TOP` | 0 / 8800 | Positions basse et haute du moteur (en demi-pas) |
| `PRESSURE_THRESHOLD` | 1000 | Seuil ADC en dessous duquel la plaque est pressée |
| `RACE_DURATION_SEC` | 300 | Durée d'un parcours (s) |
| `NUM_LEDS` | 50 | Nombre de LEDs du ruban |
| `CIRCLE_LEDS` | 32 | LEDs utilisées pour le cercle rotatif (les suivantes clignotent) |
| `CHASE_WIDTH` | 3 | Largeur du segment allumé du cercle |
| `CHASE_SLOW_MS` / `CHASE_FAST_MS` | 150 / 5 | Période de l'animation au début et à la fin du parcours (ms) |
| `COLOR_*` | — | Couleur de chaque état |
| `DISABLE_LEDS_MOTION` | commenté | Si défini, éteint les LEDs en attente, montée et descente |

Vitesse et accélération du moteur (`setMaxSpeed(1500)`, `setAcceleration(4000)`) et luminosité des LEDs (`setBrightness(150)`) se règlent dans `setup()`.

> La position du moteur est supposée être `POS_BOTTOM` au démarrage (pas de capteur de fin de course). Mettez le mécanisme en position basse avant d'allumer la carte.

## Structure

```
platformio.ini   Configuration PlatformIO (carte, librairies, ports)
src/main.cpp     Tout le firmware
include/ lib/ test/   Dossiers PlatformIO par défaut (vides)
```
