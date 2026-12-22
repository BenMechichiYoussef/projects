using LaboService.Data;
using LaboService.Exceptions;
using LaboService.Models;
using Microsoft.EntityFrameworkCore;

namespace LaboService;

public static class Scenario
{
    public static void Executer(LaboContext db, DateOnly aujourdhui)
    {
        Console.WriteLine("----- Données initiales -----");
        SeedData.Initialiser(db, aujourdhui);

        var experiences = db.Experiences.Include(e => e.Creneaux).OrderBy(e => e.Id).ToList();
        var participants = db.Participants.OrderBy(p => p.Prenom).ThenBy(p => p.Nom).ToList();
        db.Inscriptions.Load();

        Participant TrouverParticipant(string nomComplet) =>
            participants.Single(p => $"{p.Prenom} {p.Nom}" == nomComplet);

        Creneau TrouverCreneau(string titre, int decalageJours) =>
            experiences
                .Single(e => e.Titre == titre)
                .Creneaux.Single(c => c.Date == aujourdhui.AddDays(decalageJours));

        StatutInscription Inscrire(Participant p, Creneau c, DateOnly jour)
        {
            var inscription = new Inscription(p, c, jour);
            db.Inscriptions.Add(inscription);
            db.SaveChanges();
            return inscription.Statut;
        }

        Inscription TrouverInscription(Participant p, Creneau c) =>
            p.Inscriptions.Single(i => i.Creneau == c);

        StatutInscription Annuler(Participant p, Creneau c, DateOnly jour)
        {
            var inscription = TrouverInscription(p, c);
            inscription.Annuler(jour);
            db.SaveChanges();
            return inscription.Statut;
        }

        StatutInscription Pointer(Participant p, Creneau c, bool present, DateOnly jour)
        {
            var inscription = TrouverInscription(p, c);
            inscription.Pointer(present, jour);
            db.SaveChanges();
            return inscription.Statut;
        }

        void Operation(
            string nomParticipant,
            string titre,
            int decalageJours,
            Func<Participant, Creneau, StatutInscription> action
        )
        {
            var creneau = TrouverCreneau(titre, decalageJours);
            var prefixe = $"{nomParticipant}, {titre} le {FormaterDate(creneau.Date)}";
            try
            {
                var statut = action(TrouverParticipant(nomParticipant), creneau);
                Console.WriteLine($"{prefixe} : {statut}");
            }
            catch (LaboException e)
            {
                Console.WriteLine($"{prefixe} : refus ({e.Message})");
            }
        }

        void Refus(string libelle, Action creation)
        {
            try
            {
                creation();
                Console.WriteLine($"{libelle} : accepté (anormal)");
            }
            catch (LaboException e)
            {
                Console.WriteLine($"{libelle} : refus ({e.Message})");
            }
        }

        Console.WriteLine("----- Créneaux -----");
        foreach (var experience in experiences)
        {
            Console.WriteLine(
                $"{experience.Titre} ({experience.Indemnite} €, de {experience.AgeMinimum} à {experience.AgeMaximum} ans)"
            );
            foreach (var creneau in experience.Creneaux.OrderBy(c => c.Date))
                Console.WriteLine(
                    $"  {FormaterDate(creneau.Date)}, places restantes : {creneau.PlacesRestantes()}"
                );
        }

        Console.WriteLine("----- Données invalides -----");
        var naissanceValide = new DateOnly(2000, 1, 1);
        Refus("Expérience sans titre", () => new Experience("", 10, 18, 30));
        Refus("Expérience à -5 €", () => new Experience("Test", -5, 18, 30));
        Refus("Expérience de 40 à 30 ans", () => new Experience("Test", 10, 40, 30));
        Refus("Créneau sans place", () => new Creneau(experiences[0], aujourdhui, 0));
        Refus(
            "Participant sans prénom",
            () => new Participant("", "Dupont", naissanceValide, aujourdhui)
        );
        Refus(
            "Participant sans nom",
            () => new Participant("Jean", "", naissanceValide, aujourdhui)
        );
        Refus(
            "Participant né demain",
            () => new Participant("Jean", "Dupont", aujourdhui.AddDays(1), aujourdhui)
        );

        Console.WriteLine("----- Inscriptions -----");
        foreach (
            var (nom, titre, decalage) in new[]
            {
                ("Alice Martin", "Temps de réaction", 2),
                ("Chloé Roux", "Temps de réaction", 2),
                ("François Morel", "Temps de réaction", 2),
                ("Chloé Roux", "Charge mentale", 2),
                ("Chloé Roux", "Oculométrie", 5),
                ("Chloé Roux", "Charge mentale", -1),
                ("Bruno Petit", "Charge mentale", 2),
                ("Emma Garnier", "Oculométrie", 5),
            }
        )
            Operation(nom, titre, decalage, (p, c) => Inscrire(p, c, aujourdhui));

        Console.WriteLine("----- Annulations -----");
        foreach (
            var (nom, titre, decalage) in new[]
            {
                ("Bruno Petit", "Charge mentale", 2),
                ("Bruno Petit", "Charge mentale", 2),
                ("Emma Garnier", "Charge mentale", -1),
            }
        )
            Operation(nom, titre, decalage, (p, c) => Annuler(p, c, aujourdhui));

        Console.WriteLine("----- Pointage -----");
        foreach (
            var (nom, titre, decalage, present) in new[]
            {
                ("Alice Martin", "Charge mentale", -1, true),
                ("David Leroy", "Charge mentale", -1, false),
                ("Emma Garnier", "Charge mentale", -1, true),
                ("Chloé Roux", "Temps de réaction", 2, true),
                ("Alice Martin", "Temps de réaction", -3, false),
            }
        )
            Operation(nom, titre, decalage, (p, c) => Pointer(p, c, present, aujourdhui));

        Console.WriteLine("----- Nouvelles inscriptions -----");
        Operation("François Morel", "Charge mentale", 2, (p, c) => Inscrire(p, c, aujourdhui));
        Operation("David Leroy", "Oculométrie", 5, (p, c) => Inscrire(p, c, aujourdhui));

        Console.WriteLine("----- Trois jours plus tard -----");
        var plusTard = aujourdhui.AddDays(3);
        foreach (
            var (nom, titre, decalage, present) in new[]
            {
                ("Emma Garnier", "Temps de réaction", 2, true),
                ("Chloé Roux", "Temps de réaction", 2, false),
                ("François Morel", "Charge mentale", 2, true),
            }
        )
            Operation(nom, titre, decalage, (p, c) => Pointer(p, c, present, plusTard));

        Console.WriteLine("----- Bilan des participants -----");
        foreach (var participant in participants)
        {
            var suspendu = participant.EstSuspendu() ? ", suspendu" : "";
            Console.WriteLine(
                $"{participant.Prenom} {participant.Nom} : {participant.CalculerIndemnites()} €, {participant.NombreAbsences()} absence(s){suspendu}"
            );
        }
    }

    private static string FormaterDate(DateOnly date) => date.ToString("yyyy-MM-dd");
}
