[Back to the project page](../README.md)

# Conception de LaboService

Le diagramme de classes complet est dans [`class-diagram.puml`](class-diagram.puml) (format PlantUML).

## Diagramme de séquence : inscription réussie

```mermaid
sequenceDiagram
  actor Client
  participant C as CreneauxController
  participant S as InscriptionService
  participant R as ILaboRepository
  participant I as Inscription
  Client->>C: POST /api/creneaux/{id}/inscriptions
  C->>S: Inscrire(id, participantId)
  S->>R: TrouverCreneau(id)
  R-->>S: creneau
  S->>R: TrouverParticipant(participantId)
  R-->>S: participant
  S->>I: new Inscription(participant, creneau, dateJour)
  Note over I: VerifierInscription :<br/>participant non suspendu, date, places,<br/>âge, pas déjà inscrit, pas le même jour
  I-->>S: inscription (statut Inscrite)
  S->>R: AjouterInscription(inscription)
  S->>R: Enregistrer()
  S-->>C: inscription
  C-->>Client: 201 Created + InscriptionDto
```

## Choix de conception

### 1. Architecture en couches

Les contrôleurs gèrent les requêtes et les réponses HTTP, les services orchestrent les opérations et les repositories assurent l'accès aux données. Cette séparation facilite la maintenance et évite de mélanger la logique métier avec la persistance.

### 2. Centralisation des règles métier

Les règles métier sont implémentées dans les classes du modèle, notamment Experience, Participant, Creneau et Inscription. Elles restent ainsi indépendantes du service web et peuvent être utilisées aussi bien dans le scénario console que dans les services.

### 3. Utilisation de DTO

Les DTO permettent de séparer les formats JSON exposés par l'API du modèle métier. Ils évitent notamment les références circulaires lors de la sérialisation des relations entre les entités.

### 4. Réutilisation des règles d'inscription pour l'éligibilité

La méthode statique Inscription.VerifierInscription est utilisée par le constructeur d'Inscription et par EligibiliteService. Elle permet de déterminer les créneaux accessibles à un participant sans créer d'inscription et sans dupliquer les règles métier.

### 5. Abstraction de la persistance et tests

Les services dépendent de l'interface ILaboRepository et non directement de LaboContext. Une implémentation bouchon permet ainsi de tester les contrôleurs et les services sans utiliser de base de données SQLite.
