using System.Linq.Expressions;
using LaboService.Exceptions;
using LaboService.Models;

namespace LaboService.UnitTests;

[TestClass]
public class ExperienceTest
{
    [TestMethod]
    public void ExperienceValide()
    {
        var experience = new Experience("Temps de réaction", 10, 18, 30);
        Assert.AreEqual("Temps de réaction", experience.Titre);
        Assert.AreEqual(10, experience.Indemnite);
    }

    [TestMethod]
    public void ExperienceSansTitre_Refusee()
    {
        try
        {
            new Experience("", 10, 18, 30);
            Assert.Fail("L'expérience aurait du etre refuse");
        }
        catch (DonneesInvalidesException erreur)
        {
            Assert.AreEqual("titre vide", erreur.Message);
        }
    }

    [TestMethod]
    public void ExperienceIndemniteNegative_Refusee()
    {
        try
        {
            new Experience("TEST", -5, 18, 30);
            Assert.Fail("L'expérience aurait du etre refusée");
        }
        catch (DonneesInvalidesException erreur)
        {
            Assert.AreEqual("indemnité négative", erreur.Message);
        }
    }

    [TestMethod]
    public void ExperienceAgesIncoherents_refusee()
    {
        try
        {
            new Experience("Test", 10, 40, 30);
            Assert.Fail("L'expérience aurait dû être refusée");
        }
        catch (DonneesInvalidesException erreur)
        {
            Assert.AreEqual("âges incohérents", erreur.Message);
        }
    }

    [TestMethod]
    public void CreneauSansPlace_Refuse()
    {
        Experience experience = new Experience("Test", 10, 18, 30);

        try
        {
            new Creneau(experience, new DateOnly(2026, 12, 1), 0);
            Assert.Fail("Le créneau aurait du être refusé");
        }
        catch (DonneesInvalidesException erreur)
        {
            Assert.AreEqual("capacité insuffisante", erreur.Message);
        }
    }

    [TestMethod]
    public void AgeDansLaTranche_Accepte()
    {
        Experience experience = new Experience("Test", 10, 18, 30);
        DateOnly dateCreneau = new DateOnly(2026, 12, 1);
        Participant participant = new Participant(
            "Alice",
            "Martin",
            new DateOnly(2004, 5, 12),
            dateCreneau
        );

        experience.VerifierAge(participant, dateCreneau);
    }

    [TestMethod]
    public void AgeTropJeune_Refuse()
    {
        Experience experience = new Experience("Test", 10, 18, 30);
        DateOnly dateCreneau = new DateOnly(2026, 12, 1);
        Participant participant = new Participant(
            "Alice",
            "Martin",
            new DateOnly(2010, 5, 12),
            dateCreneau
        );

        try
        {
            experience.VerifierAge(participant, dateCreneau);
            Assert.Fail("Le participant aurait dû être refusé");
        }
        catch (AgeNonAutoriseException) { }
    }

    [TestMethod]
    public void AgeTropVieux_Refuse()
    {
        Experience experience = new Experience("Test", 10, 18, 30);
        DateOnly dateCreneau = new DateOnly(2026, 12, 1);
        Participant participant = new Participant(
            "Alice",
            "Martin",
            new DateOnly(1990, 5, 12),
            dateCreneau
        );
        try
        {
            experience.VerifierAge(participant, dateCreneau);
            Assert.Fail("le participant aurait du etre refusé");
        }
        catch (AgeNonAutoriseException) { }
    }

    [TestMethod]
    public void CasLimite_AgePileMinimum_Accepte()
    {
        Experience experience = new Experience("Test", 10, 18, 30);
        DateOnly dateCreneau = new DateOnly(2026, 12, 1);
        DateOnly dateNaissance = new DateOnly(2008, 12, 1);
        Participant participant = new Participant("Alice", "Martin", dateNaissance, dateCreneau);

        experience.VerifierAge(participant, dateCreneau);
    }

    [TestMethod]
    public void CasLimite_AgePileMaximum_Accepte()
    {
        Experience experience = new Experience("Test", 10, 18, 30);
        DateOnly dateCreneau = new DateOnly(2026, 12, 1);
        DateOnly dateNaissance = new DateOnly(1996, 12, 1);
        Participant participant = new Participant("Alice", "Martin", dateNaissance, dateCreneau);

        experience.VerifierAge(participant, dateCreneau);
    }
}
