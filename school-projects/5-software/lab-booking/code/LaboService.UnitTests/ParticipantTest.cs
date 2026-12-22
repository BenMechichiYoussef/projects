using LaboService.Exceptions;
using LaboService.Models;
using Microsoft.EntityFrameworkCore.Design;

namespace LaboService.UnitTests;

[TestClass]
public class ParticipantTest
{
    [TestMethod]
    public void ParticipantValide()
    {
        Participant participant = new Participant(
            "Alice",
            "Martin",
            new DateOnly(2004, 5, 12),
            new DateOnly(2026, 10, 8)
        );
        Assert.AreEqual("Alice", participant.Prenom);
        Assert.AreEqual("Martin", participant.Nom);
        Assert.AreEqual(new DateOnly(2004, 5, 12), participant.DateNaissance);
    }

    [TestMethod]
    public void ParticipantSansPrenom_Refusee()
    {
        try
        {
            new Participant("", "Martin", new DateOnly(2004, 5, 12), new DateOnly(2026, 10, 8));
            Assert.Fail("Le participant aurait dû être refusé");
        }
        catch (DonneesInvalidesException erreur)
        {
            Assert.AreEqual("prénom vide", erreur.Message);
        }
    }

    [TestMethod]
    public void ParticipantSansNom_Refuse()
    {
        try
        {
            new Participant("Alice", "", new DateOnly(2004, 5, 12), new DateOnly(2026, 10, 8));
            Assert.Fail("Le participant aurait dû être refusé");
        }
        catch (DonneesInvalidesException erreur)
        {
            Assert.AreEqual("nom vide", erreur.Message);
        }
    }

    [TestMethod]
    public void ParticipantNeDemain()
    {
        DateOnly auj = new DateOnly(2026, 10, 8);

        try
        {
            new Participant("Alice", "Martin", auj.AddDays(1), auj);
            Assert.Fail("le participant aurait du eter refusé");
        }
        catch (DonneesInvalidesException erreur)
        {
            Assert.AreEqual("date de naissance future", erreur.Message);
        }
    }

    [TestMethod]
    public void CasLimite_ParticipantNeLeJourMeme_Accepte()
    {
        DateOnly dateDujour = new DateOnly(2026, 10, 8);
        DateOnly dateDeNaissance = new DateOnly(2026, 10, 8);

        Participant participant = new Participant("Alice", "Martin", dateDeNaissance, dateDujour);
    }

    [TestMethod]
    public void DejaInscritALExperience_Refuse()
    {
        DateOnly dateJour = new DateOnly(2026, 11, 20);
        Experience experience = new Experience("Test", 10, 18, 30);
        Creneau creneau1 = new Creneau(experience, new DateOnly(2026, 12, 1), 5);
        Creneau creneau2 = new Creneau(experience, new DateOnly(2026, 12, 2), 5);
        Participant alice = new Participant("Alice", "Martin", new DateOnly(2004, 5, 12), dateJour);

        new Inscription(alice, creneau1, dateJour);

        try
        {
            new Inscription(alice, creneau2, dateJour);
            Assert.Fail("L'inscription aurait dû être refusée");
        }
        catch (DejaInscritException) { }
    }

    [TestMethod]
    public void ReinscriptionApresAnnulation_Accepte()
    {
        DateOnly dateJour = new DateOnly(2026, 11, 20);
        Experience experience = new Experience("Test", 10, 18, 30);
        Creneau creneau1 = new Creneau(experience, new DateOnly(2026, 12, 1), 5);
        Creneau creneau2 = new Creneau(experience, new DateOnly(2026, 12, 2), 5);

        Participant alice = new Participant("Alice", "Martin", new DateOnly(2004, 5, 12), dateJour);

        Inscription premiere = new Inscription(alice, creneau1, dateJour);

        premiere.Annuler(dateJour);

        Inscription seconde = new Inscription(alice, creneau2, dateJour);

        Assert.AreEqual(StatutInscription.Inscrite, seconde.Statut);
    }
}
