using LaboService.Models;
using Microsoft.EntityFrameworkCore;

namespace LaboService.Data;

public static class SeedData
{
    public static void Initialiser(LaboContext context, DateOnly jour)
    {
        Vider(context);
        var tempsReaction = new Experience("Temps de réaction", 10, 18, 30);
        var chargeMentale = new Experience("Charge mentale", 15, 18, 60);
        var oculometrie = new Experience("Oculométrie", 20, 20, 40);

        var tempsReactionPasse = AjouterCreneau(tempsReaction, jour.AddDays(-3), 2);
        var tempsReactionFutur = AjouterCreneau(tempsReaction, jour.AddDays(2), 2);
        var chargeMentaleHier = AjouterCreneau(chargeMentale, jour.AddDays(-1), 4);
        AjouterCreneau(chargeMentale, jour.AddDays(2), 1);
        AjouterCreneau(oculometrie, jour.AddDays(5), 2);

        var alice = new Participant("Alice", "Martin", new DateOnly(2004, 5, 12), jour);
        var bruno = new Participant("Bruno", "Petit", new DateOnly(1979, 6, 3), jour);
        var chloe = new Participant("Chloé", "Roux", new DateOnly(2007, 7, 20), jour);
        var david = new Participant("David", "Leroy", new DateOnly(2001, 8, 30), jour);
        var emma = new Participant("Emma", "Garnier", new DateOnly(1998, 4, 15), jour);
        var francois = new Participant("François", "Morel", new DateOnly(2000, 6, 10), jour);

        var dateInscription = jour.AddDays(-10);

        var aliceTempsReaction = new Inscription(alice, tempsReactionPasse, dateInscription);
        aliceTempsReaction.Pointer(true, jour);

        var davidTempsReaction = new Inscription(david, tempsReactionPasse, dateInscription);
        davidTempsReaction.Pointer(false, jour);

        new Inscription(alice, chargeMentaleHier, dateInscription);
        new Inscription(david, chargeMentaleHier, dateInscription);
        new Inscription(emma, chargeMentaleHier, dateInscription);
        new Inscription(emma, tempsReactionFutur, dateInscription);

        context.Experiences.AddRange(tempsReaction, chargeMentale, oculometrie);
        context.Participants.AddRange(alice, bruno, chloe, david, emma, francois);
        context.SaveChanges();
    }

    private static Creneau AjouterCreneau(Experience experience, DateOnly date, int capacite)
    {
        var creneau = new Creneau(experience, date, capacite);
        experience.AjouterCreneau(creneau);
        return creneau;
    }

    private static void Vider(LaboContext context)
    {
        context.Inscriptions.ExecuteDelete();
        context.Creneaux.ExecuteDelete();
        context.Experiences.ExecuteDelete();
        context.Participants.ExecuteDelete();
    }
}
