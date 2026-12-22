using System.Linq.Expressions;
using LaboService.Exceptions;
using LaboService.Models;

namespace LaboService.UnitTests;

[TestClass]
public class CreneauTest
{
    [TestMethod]
    public void CreneauNeuf_ToutesLesPlacesLibres()
    {
        Experience experience = new Experience("Test", 10, 18, 30);
        Creneau creneau = new Creneau(experience, new DateOnly(2026, 12, 1), 3);

        Assert.AreEqual(3, creneau.PlacesRestantes());
    }

    [TestMethod]
    public void CreeauComplet_Refuse()
    {
        DateOnly dateJour = new DateOnly(2026, 11, 20);
        Experience experience = new Experience("Test", 10, 18, 30);
        Creneau creneau = new Creneau(experience, new DateOnly(2026, 12, 1), 1);
        Participant alice = new Participant("Alice", "Martin", new DateOnly(2004, 5, 12), dateJour);
        Participant bob = new Participant("Bob", "Durand", new DateOnly(2003, 3, 8), dateJour);

        new Inscription(alice, creneau, dateJour);

        try
        {
            new Inscription(bob, creneau, dateJour);
            Assert.Fail("L'inscription aurait du etre refusée");
        }
        catch (CreneauCompletException) { }
    }

    [TestMethod]
    public void CasLimite_DernierePlace_Acceptee()
    {
        DateOnly dateJour = new DateOnly(2026, 11, 20);
        Experience experience = new Experience("Test", 10, 18, 30);
        Creneau creneau = new Creneau(experience, new DateOnly(2026, 12, 1), 2);
        Participant alice = new Participant("Alice", "Martin", new DateOnly(2004, 5, 12), dateJour);
        Participant bob = new Participant("Bob", "Durand", new DateOnly(2003, 3, 8), dateJour);

        new Inscription(alice, creneau, dateJour);
        new Inscription(bob, creneau, dateJour);

        Assert.AreEqual(0, creneau.PlacesRestantes());
    }

    [TestMethod]
    public void Annulation_LibereLaPlace()
    {
        DateOnly dateJour = new DateOnly(2026, 11, 20);
        Experience experience = new Experience("Test", 10, 18, 30);
        Creneau creneau = new Creneau(experience, new DateOnly(2026, 12, 1), 1);
        Participant alice = new Participant("Alice", "Martin", new DateOnly(2004, 5, 12), dateJour);

        Inscription inscription = new Inscription(alice, creneau, dateJour);
        inscription.Annuler(dateJour);

        Assert.AreEqual(1, creneau.PlacesRestantes());
    }
}
