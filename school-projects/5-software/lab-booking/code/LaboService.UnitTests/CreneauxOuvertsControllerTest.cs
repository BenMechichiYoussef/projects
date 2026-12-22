using LaboService.Controllers;
using LaboService.Dtos;
using LaboService.Models;
using LaboService.Services;
using LaboService.UnitTests.Repositories;
using Microsoft.AspNetCore.Mvc;

namespace LaboService.UnitTests;

[TestClass]
public class CreneauxOuvertsControllerTest
{
    private LaboRepositoryBouchon _repository = null!;
    private CreneauxOuvertsController _controller = null!;
    private DateOnly _dateJour;

    [TestInitialize]
    public void Initialiser()
    {
        _dateJour = DateOnly.FromDateTime(DateTime.Today);

        _repository = new LaboRepositoryBouchon();

        var service = new EligibiliteService(_repository);

        _controller = new CreneauxOuvertsController(service);
    }

    [TestMethod]
    public void CreneauxOuverts_ParticipantEligible()
    {
        var participant = new Participant("Alice", "Martin", _dateJour.AddYears(-25), _dateJour);

        var experience = new Experience("Test", 10, 18, 30);

        var creneau = new Creneau(experience, _dateJour.AddDays(5), 3);

        experience.AjouterCreneau(creneau);

        _repository.AjouterParticipant(participant);
        _repository.AjouterExperience(experience);
        _repository.AjouterCreneau(creneau);
        _repository.Enregistrer();

        var resultat = (OkObjectResult)_controller.ListerCreneauxOuverts(participant.Id);

        var liste = (List<CreneauDto>)resultat.Value!;

        Assert.AreEqual(1, liste.Count);

        // Vérifier qu'aucune inscription n'a été créée.
        Assert.AreEqual(0, participant.Inscriptions.Count);
        Assert.AreEqual(0, creneau.Inscriptions.Count);
    }

    [TestMethod]
    public void CreneauxOuverts_ParticipantInconnu()
    {
        var resultat = _controller.ListerCreneauxOuverts(999999);

        Assert.IsInstanceOfType(resultat, typeof(NotFoundResult));
    }

    [TestMethod]
    public void CreneauxOuverts_AgeNonAutorise()
    {
        var participant = new Participant("Alice", "Martin", _dateJour.AddYears(-40), _dateJour);

        var experience = new Experience("Test", 10, 18, 30);

        var creneau = new Creneau(experience, _dateJour.AddDays(5), 3);

        experience.AjouterCreneau(creneau);

        _repository.AjouterParticipant(participant);
        _repository.AjouterExperience(experience);
        _repository.AjouterCreneau(creneau);
        _repository.Enregistrer();

        var resultat = (OkObjectResult)_controller.ListerCreneauxOuverts(participant.Id);

        var liste = (List<CreneauDto>)resultat.Value!;

        Assert.AreEqual(0, liste.Count);
    }
}
