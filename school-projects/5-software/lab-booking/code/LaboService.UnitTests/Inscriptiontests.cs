using LaboService.Exceptions;
using LaboService.Models;

namespace LaboService.UnitTests;

[TestClass]
public class InscriptionTests
{
    private static readonly DateOnly Aujourdhui = new(2026, 11, 1);
    private static readonly DateOnly DateCreneau = new(2026, 11, 10);

    private static Participant NouveauParticipant() =>
        new("Alice", "Martin", new DateOnly(2000, 1, 1), Aujourdhui);

    private static Creneau NouveauCreneau(DateOnly date, string titre = "Temps de réaction") =>
        new(new Experience(titre, 10, 18, 30), date, 3);

    [TestMethod]
    public void Inscription_StatutInitialInscrite()
    {
        var i = new Inscription(NouveauParticipant(), NouveauCreneau(DateCreneau), Aujourdhui);
        Assert.AreEqual(StatutInscription.Inscrite, i.Statut);
    }

    [TestMethod]
    public void Inscription_LaVeilleDuCreneau_Acceptee()
    {
        var i = new Inscription(
            NouveauParticipant(),
            NouveauCreneau(DateCreneau),
            DateCreneau.AddDays(-1)
        );
        Assert.AreEqual(StatutInscription.Inscrite, i.Statut);
    }

    [TestMethod]
    public void Inscription_LeJourDuCreneau_Refusee()
    {
        var e = Assert.ThrowsException<DateLimiteDepasseeException>(() =>
            new Inscription(NouveauParticipant(), NouveauCreneau(DateCreneau), DateCreneau)
        );
        Assert.AreEqual("créneau passé", e.Message);
    }

    [TestMethod]
    public void Annuler_Valide()
    {
        var i = new Inscription(NouveauParticipant(), NouveauCreneau(DateCreneau), Aujourdhui);
        i.Annuler(Aujourdhui);
        Assert.AreEqual(StatutInscription.Annulee, i.Statut);
    }

    [TestMethod]
    public void Annuler_LaVeille_Accepte()
    {
        var i = new Inscription(NouveauParticipant(), NouveauCreneau(DateCreneau), Aujourdhui);
        i.Annuler(DateCreneau.AddDays(-1));
        Assert.AreEqual(StatutInscription.Annulee, i.Statut);
    }

    [TestMethod]
    public void Annuler_LeJourDuCreneau_Refuse()
    {
        var i = new Inscription(NouveauParticipant(), NouveauCreneau(DateCreneau), Aujourdhui);
        var e = Assert.ThrowsException<DateLimiteDepasseeException>(() => i.Annuler(DateCreneau));
        Assert.AreEqual("trop tard pour annuler", e.Message);
    }

    [TestMethod]
    public void Annuler_Deux_Fois_Refuse()
    {
        var i = new Inscription(NouveauParticipant(), NouveauCreneau(DateCreneau), Aujourdhui);
        i.Annuler(Aujourdhui);
        var e = Assert.ThrowsException<TransitionStatutInvalideException>(() =>
            i.Annuler(Aujourdhui)
        );
        Assert.AreEqual("statut définitif", e.Message);
    }

    [TestMethod]
    public void Pointer_Present()
    {
        var i = new Inscription(NouveauParticipant(), NouveauCreneau(DateCreneau), Aujourdhui);
        i.Pointer(true, DateCreneau);
        Assert.AreEqual(StatutInscription.Presente, i.Statut);
    }

    [TestMethod]
    public void Pointer_Absent()
    {
        var i = new Inscription(NouveauParticipant(), NouveauCreneau(DateCreneau), Aujourdhui);
        i.Pointer(false, DateCreneau);
        Assert.AreEqual(StatutInscription.Absente, i.Statut);
    }

    [TestMethod]
    public void Pointer_LaVeille_Refuse()
    {
        var i = new Inscription(NouveauParticipant(), NouveauCreneau(DateCreneau), Aujourdhui);
        var e = Assert.ThrowsException<DateLimiteDepasseeException>(() =>
            i.Pointer(true, DateCreneau.AddDays(-1))
        );
        Assert.AreEqual("trop tôt pour pointer", e.Message);
    }

    [TestMethod]
    public void Pointer_InscriptionAnnulee_Refuse()
    {
        var i = new Inscription(NouveauParticipant(), NouveauCreneau(DateCreneau), Aujourdhui);
        i.Annuler(Aujourdhui);
        Assert.ThrowsException<TransitionStatutInvalideException>(() =>
            i.Pointer(true, DateCreneau)
        );
    }

    [TestMethod]
    public void Pointer_DejaPointee_Refuse()
    {
        var i = new Inscription(NouveauParticipant(), NouveauCreneau(DateCreneau), Aujourdhui);
        i.Pointer(true, DateCreneau);
        Assert.ThrowsException<TransitionStatutInvalideException>(() =>
            i.Pointer(false, DateCreneau)
        );
    }

    [TestMethod]
    public void Inscription_MemeJour_Refusee()
    {
        var p = NouveauParticipant();
        _ = new Inscription(p, NouveauCreneau(DateCreneau, "Expérience 1"), Aujourdhui);
        var e = Assert.ThrowsException<InscriptionMemeJourException>(() =>
            new Inscription(p, NouveauCreneau(DateCreneau, "Expérience 2"), Aujourdhui)
        );
        Assert.AreEqual("déjà un créneau ce jour-là", e.Message);
    }

    [TestMethod]
    public void Inscription_MemeJour_AutoriseeSiPremiereAnnulee()
    {
        var p = NouveauParticipant();
        var premiere = new Inscription(p, NouveauCreneau(DateCreneau, "Expérience 1"), Aujourdhui);
        premiere.Annuler(Aujourdhui);
        var seconde = new Inscription(p, NouveauCreneau(DateCreneau, "Expérience 2"), Aujourdhui);
        Assert.AreEqual(StatutInscription.Inscrite, seconde.Statut);
    }

    [TestMethod]
    public void Suspension_ApresDeuxAbsences()
    {
        var p = NouveauParticipant();
        var d1 = new DateOnly(2026, 11, 10);
        var d2 = new DateOnly(2026, 11, 12);
        new Inscription(p, NouveauCreneau(d1, "E1"), Aujourdhui).Pointer(false, d1);
        Assert.IsFalse(p.EstSuspendu());
        new Inscription(p, NouveauCreneau(d2, "E2"), Aujourdhui).Pointer(false, d2);
        Assert.AreEqual(2, p.NombreAbsences());
        Assert.IsTrue(p.EstSuspendu());
        var e = Assert.ThrowsException<ParticipantSuspenduException>(() =>
            new Inscription(p, NouveauCreneau(new DateOnly(2026, 11, 20), "E3"), Aujourdhui)
        );
        Assert.AreEqual("participant suspendu", e.Message);
    }

    [TestMethod]
    public void Indemnites_SeulementPresences()
    {
        var p = NouveauParticipant();
        var d1 = new DateOnly(2026, 11, 10);
        var d2 = new DateOnly(2026, 11, 12);
        new Inscription(p, NouveauCreneau(d1, "E1"), Aujourdhui).Pointer(true, d1);
        new Inscription(p, NouveauCreneau(d2, "E2"), Aujourdhui).Pointer(false, d2);
        Assert.AreEqual(10, p.CalculerIndemnites());
    }

    [TestMethod]
    public void Indemnites_AucunePresence_Zero()
    {
        Assert.AreEqual(0, NouveauParticipant().CalculerIndemnites());
    }

    [TestMethod]
    public void Annuler_LibereUnePlace()
    {
        var p = NouveauParticipant();
        var c = NouveauCreneau(DateCreneau);

        var i = new Inscription(p, c, Aujourdhui);

        Assert.AreEqual(2, c.PlacesRestantes());

        i.Annuler(Aujourdhui);

        Assert.AreEqual(3, c.PlacesRestantes());
        Assert.AreEqual(1, p.Inscriptions.Count);
        Assert.AreEqual(1, c.Inscriptions.Count);
    }

    [TestMethod]
    public void Inscription_MemeExperience_Refusee()
    {
        var p = NouveauParticipant();

        var experience = new Experience("Test", 10, 18, 30);

        var c1 = new Creneau(experience, DateCreneau, 3);

        var c2 = new Creneau(experience, DateCreneau.AddDays(2), 3);

        new Inscription(p, c1, Aujourdhui);

        Assert.ThrowsException<DejaInscritException>(() => new Inscription(p, c2, Aujourdhui));
    }

    [TestMethod]
    public void Inscription_MemeExperience_AutoriseeSiAnnulee()
    {
        var p = NouveauParticipant();

        var experience = new Experience("Test", 10, 18, 30);

        var c1 = new Creneau(experience, DateCreneau, 3);

        var c2 = new Creneau(experience, DateCreneau.AddDays(2), 3);

        var i1 = new Inscription(p, c1, Aujourdhui);

        i1.Annuler(Aujourdhui);

        var i2 = new Inscription(p, c2, Aujourdhui);

        Assert.AreEqual(StatutInscription.Inscrite, i2.Statut);
    }

    [TestMethod]
    public void Pointer_ApresLeCreneau_Accepte()
    {
        var i = new Inscription(NouveauParticipant(), NouveauCreneau(DateCreneau), Aujourdhui);

        i.Pointer(true, DateCreneau.AddDays(1));

        Assert.AreEqual(StatutInscription.Presente, i.Statut);
    }

    [TestMethod]
    public void Indemnites_PlusieursPresences()
    {
        var p = NouveauParticipant();

        var e1 = new Experience("E1", 10, 18, 30);
        var e2 = new Experience("E2", 15, 18, 30);

        var c1 = new Creneau(e1, DateCreneau, 3);

        var c2 = new Creneau(e2, DateCreneau.AddDays(2), 3);

        new Inscription(p, c1, Aujourdhui).Pointer(true, c1.Date);

        new Inscription(p, c2, Aujourdhui).Pointer(true, c2.Date);

        Assert.AreEqual(25, p.CalculerIndemnites());
    }

    [TestMethod]
    public void VerificationInscription_NeCreePasInscription()
    {
        var participant = NouveauParticipant();
        var creneau = NouveauCreneau(DateCreneau);

        Inscription.VerifierInscription(participant, creneau, Aujourdhui);

        Assert.AreEqual(0, participant.Inscriptions.Count);
        Assert.AreEqual(0, creneau.Inscriptions.Count);
    }

    [TestMethod]
    public void VerificationInscription_CreneauPasse_Refusee()
    {
        var participant = NouveauParticipant();
        var creneau = NouveauCreneau(DateCreneau);

        var erreur = Assert.ThrowsException<DateLimiteDepasseeException>(() =>
            Inscription.VerifierInscription(participant, creneau, DateCreneau)
        );

        Assert.AreEqual("créneau passé", erreur.Message);
        Assert.AreEqual(0, participant.Inscriptions.Count);
        Assert.AreEqual(0, creneau.Inscriptions.Count);
    }
}
