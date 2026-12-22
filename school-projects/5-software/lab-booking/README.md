[All projects](../../../README.md) / [School projects](../../README.md) / [Software and web](../README.md)

# Lab booking service

A web service that manages volunteers for research experiments: time slots, bookings, attendance and payments.

| | |
|---|---|
| **Context** | School project, software engineering course, autumn 2026, team of 2 |
| **My role** | Experiment and participant models, booking checks (capacity, age), routes to create and view participants, to book, to cancel and to record attendance. My teammate wrote the scenario, the data access and the experiment routes. |
| **Tools** | C#, .NET 9, ASP.NET Core, Entity Framework, SQLite, MSTest |

## In short

- **Goal:** a research lab can manage its volunteers without double bookings or broken rules.
- **Method:** a web service with clear layers, and every rule written once.
- **Result:** the service runs, and its 74 unit tests pass.

## Documents

| Document | Content |
|---|---|
| [Design document (in French)](docs/conception-fr.md) | Design choices and sequence diagram |
| [Class diagram](docs/class-diagram.puml) | Full diagram, PlantUML source |
| [Source code](code) | Service and unit tests |

## Booking rules

A booking is refused if:

- the slot is full, or its date has passed;
- the participant's age is outside the limits of the experiment;
- the participant already has a booking for this experiment, or on the same day;
- the participant has missed two sessions, which suspends them.

Participants can cancel until the day before. They are paid only for the sessions they attended. Attendance can only be recorded from the day of the session, and it is final.

## How it works

> Technical part: [design document](docs/conception-fr.md) (in French).

```mermaid
flowchart LR
  A[Controllers<br>HTTP requests] --> B[Services<br>operations]
  B --> C[Models<br>business rules]
  B --> D[Repository<br>data access]
  D --> E[(SQLite)]
```

| Route | Role |
|---|---|
| `GET /api/experiences` | Experiments and their slots |
| `POST /api/creneaux/{id}/inscriptions` | Book a slot |
| `POST /api/inscriptions/{id}/annulation` | Cancel a booking |
| `POST /api/inscriptions/{id}/presence` | Record attendance |
| `GET /api/participants/{id}/creneaux-ouverts` | Slots open to a participant |
| `GET` and `POST /api/participants` | List and create participants |
| `POST /api/experiences` | Create an experiment |
| `POST /api/experiences/{id}/creneaux` | Add a slot to an experiment |

## The main objects

```mermaid
classDiagram
  Experience "1" --> "0..*" Creneau : slots
  Creneau "1" --> "0..*" Inscription : bookings
  Participant "1" --> "0..*" Inscription : bookings
  class Experience {
    title, payment
    minimum and maximum age
  }
  class Creneau {
    date, capacity
    PlacesRestantes()
  }
  class Participant {
    name, birth date
    EstSuspendu()
    CalculerIndemnites()
  }
  class Inscription {
    status
    Annuler()
    Pointer()
  }
```

*Class names are in French, as in the code: `Creneau` is a slot, `Inscription` is a booking.*

A booking starts as "booked", then becomes "present", "absent" or "cancelled". These last three states are final.

## Design choices

- **Rules in the models.** The console scenario and the web service use the same code.
- **One check, used twice.** The same method validates a booking and lists the open slots.
- **Replaceable data access.** Services depend on an interface, so the tests run without a database.

## Tests

74 unit tests cover the rules and the web routes, including the limit cases. All of them pass.

## Code

The full code is in [`code`](code). Names and comments are in French. To run it, with .NET 9:

```bash
cd code/LaboService
dotnet tool install --global dotnet-ef --version "9.*"
dotnet ef database update
dotnet run
```

The API documentation is then at `http://localhost:5000/scalar/`. The people in the sample data are fictional.
