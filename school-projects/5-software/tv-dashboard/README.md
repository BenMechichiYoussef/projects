[All projects](../../../README.md) / [School projects](../../README.md) / [Software and web](../README.md)

# TV dashboard

A web application for the TV in the school hall. It shows the current class and the next one for each group, plus announcements added from an admin page.

| | |
|---|---|
| **Context** | School project, web development course, May 2026, team of 2 |
| **My role** | Database, PHP API and its tests. My teammate built the React interface. |
| **Tools** | PHP, MySQL, React |

## In short

- **Goal:** students see where their next class is as they walk through the hall.
- **Method:** a database stores classes and announcements, an API reads them, and a web page shows them on the TV.
- **Result:** the full chain works, from the admin form to the screen.

<img src="images/tv.jpg" width="760" alt="TV view: current classes, next classes and announcements">

*Top of the TV page, with made-up sample data: today's classes on the left, announcements on the right.*

## Documents

| Document | Content |
|---|---|
| [Presentation (PDF, in French)](docs/slides-fr.pdf) | Architecture, database and results, 24 slides |
| [API](api) and [database](sql/tv.sql) | My part of the code |

## How it works

> Technical part: [presentation](docs/slides-fr.pdf), slides 5 to 11 (in French). The PHP files are on slides 18 to 24.

```mermaid
flowchart LR
  A[React<br>TV and admin pages] <-->|JSON| B[PHP API]
  B <-->|SQL| C[(MySQL)]
```

| Route | Method | Role |
|---|---|---|
| [`cours.php`](api/cours.php) | GET | Classes in progress |
| [`prochain_cours.php`](api/prochain_cours.php) | GET | Next class of each group |
| [`annonces.php`](api/annonces.php) | GET | Active announcements, within their dates |
| [`ajouter_cours.php`](api/ajouter_cours.php) | POST | Add a class |
| [`ajouter_annonce.php`](api/ajouter_annonce.php) | POST | Add an announcement |

The TV page asks the API for new data every minute.

**Example, an announcement:** someone fills in the form, the API saves it in the database, and the TV shows it at its next update. It disappears by itself after its end date.

| Table | Content |
|---|---|
| `cours` | Subject, teacher, room, group, day, start and end time |
| `annonce` | Title, text, image, start and end date, visible or not, display order |
| `admin` | Planned for the login, not used yet |

## The hardest part

Finding the next class of every group in one request. A subquery finds the earliest start time for each group, then a join gets the subject, the room and the teacher.

```sql
SELECT c.*
FROM cours AS c
INNER JOIN (
    SELECT groupe, MIN(heure_debut) AS prochaine_heure
    FROM cours
    WHERE jour_semaine = :today AND heure_debut > :now
    GROUP BY groupe
) AS prochains
  ON c.groupe = prochains.groupe
 AND c.heure_debut = prochains.prochaine_heure
```

*Simplified version. The full one is in [`prochain_cours.php`](api/prochain_cours.php).*

## Admin page

<img src="images/admin.jpg" width="560" alt="Admin page with two forms: add an announcement and add a class">

The two forms use prepared statements, which protect the database against SQL injection.

## What was difficult

- **Three layers to debug.** A bug could come from React, PHP or MySQL, so we had to test each one alone.
- **Two branches in parallel.** Renaming one field in the database broke the interface.

## Limits and next steps

- Weather, tram times and the canteen menu were optional in the brief and were not done.
- The admin page has no login yet.
- Classes are entered by hand. The next step would be to import them from the school timetable.

## Code

This folder contains my part: the [API](api) and the [database](sql/tv.sql). Comments are in French.

To try it with XAMPP: put the folder in `htdocs`, create a database called `tv`, import `sql/tv.sql`, then open `api/annonces.php` in the browser. The sample classes are dated 12 to 19 May 2026, so the class routes answer "no class" on other days.
