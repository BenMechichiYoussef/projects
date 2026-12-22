[All projects](../../../README.md) / [School projects](../../README.md) / [Software and web](../README.md)

# Spaceship game

A console game in C#. The player has 10 minutes to find a lost key in a 10-floor spaceship, then bring it back to the cockpit.

| | |
|---|---|
| **Context** | School project, advanced programming course, May 2026, team of 2 |
| **My role** | Menu, main game loop, keyboard controls and victory condition |
| **Tools** | C#, .NET 9 |

## In short

- **Goal of the game:** find the key hidden on one of the floors, then start the ship before time runs out.
- **What it shows:** object-oriented programming (inheritance, abstract classes), random generation, saving to a file.
- **Result:** a complete game, with a menu, saves, best scores and a test mode.

```
========================   Étage  : 1 - Salle Machine
|   PLAN DU VAISSEAU   |
========================   Modules :
|  Étage  9  [VIE   ]  |     ►[0] Couchette-1
|  Étage  8  [VIE   ]  |      [1] Coffre-1
|  Étage  7  [MACHIN]  |      [2] Moteur-1
|  Étage  6  [MACHIN]  |
|  Étage  5  [VIE   ]  |   Clé    : non trouvée
|  Étage  4  [MACHIN]  |   Temps  : 09:58
|  Étage  3  [MACHIN]  |   Module : Couchette-1
|  Étage  2  [MACHIN]  |
|► Étage  1  [MACHIN]  |
|  Étage  0  [PILOTE]  |
========================
```

*The game screen: map of the ship on the left, current floor on the right.*

## How it works

- The ship is random: floors, rooms and the position of the key change with each game.
- The key is always in a bunk or an engine, never in a chest.
- The arrow keys move the player between floors and rooms. Enter interacts with the room.
- Teleporters send the player to a random destination.
- Only one of the two cockpit controls starts the ship.

| Key | Action |
|---|---|
| Up, down | Change floor |
| Left, right | Change room |
| Enter | Interact with the room |
| S | Save |
| Escape | Back to the menu |

## Object-oriented design

```mermaid
classDiagram
  Vaisseau "1" *-- "10" Etage
  Etage "1" *-- "1..*" Module
  Etage <|-- PostePilotage
  Etage <|-- SalleMachine
  Etage <|-- LieuDeVie
  Module <|-- ModuleCouchette
  Module <|-- ModuleCoffre
  Module <|-- ModuleMoteur
  Module <|-- ModulePilotage
  Module <|-- ModuleteleportationDepart
  Module <|-- ModuleteleportationArrivee
  Joueur --> Module : is in
  Joueur --> Etage : is on
```

| Abstract class | Classes that inherit from it |
|---|---|
| [`Etage`](code/Etage.cs) (floor) | Cockpit, engine room, living area |
| [`Module`](code/Module/Module.cs) (room) | Bunk, chest, engine, controls, teleporter entry and exit |

Each room has its own `Interagir` method, so the game loop makes the same call whatever the room.

## Other features

- Three save slots
- Best scores in a lightly scrambled file (XOR)
- A test mode with 3 floors and a hint showing where the key is

## Limits and next steps

- A save keeps the player, the key and the time, but not the ship. Loading a game builds a new random ship.
- Hiding the scores with XOR only stops casual editing. It is not real security.
- The game has no automatic tests.

## Code

The full code is in [`code`](code). Names and comments are in French. To play, with .NET 9 installed:

```bash
cd code
dotnet run
```
