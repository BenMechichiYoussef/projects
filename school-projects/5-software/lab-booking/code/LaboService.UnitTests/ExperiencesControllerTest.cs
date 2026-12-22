using LaboService.Controllers;
using LaboService.Dtos;
using LaboService.Models;
using LaboService.Services;
using LaboService.UnitTests.Repositories;
using Microsoft.AspNetCore.Mvc;

namespace LaboService.UnitTests;

[TestClass]
public class ExperiencesControllerTest
{
    private LaboRepositoryBouchon _repository = null!;
    private ExperiencesController _controller = null!;

    [TestInitialize]
    public void Initialiser()
    {
        _repository = new LaboRepositoryBouchon();
        var service = new ExperienceService(_repository);
        _controller = new ExperiencesController(service);
    }

    [TestMethod]
    public void ListerExperiences_Valide()
    {
        var experience = new Experience("Test", 10, 18, 30);

        _repository.AjouterExperience(experience);
        _repository.Enregistrer();

        var resultat = (OkObjectResult)_controller.ListerExperiences();

        var liste = (List<ExperienceDto>)resultat.Value!;

        Assert.AreEqual(1, liste.Count);
        Assert.AreEqual("Test", liste[0].Titre);
    }

    [TestMethod]
    public void ListerExperiences_ListeVide()
    {
        var resultat = (OkObjectResult)_controller.ListerExperiences();

        var liste = (List<ExperienceDto>)resultat.Value!;

        Assert.AreEqual(0, liste.Count);
    }

    [TestMethod]
    public void TrouverExperience_Existante()
    {
        var experience = new Experience("Test", 10, 18, 30);

        _repository.AjouterExperience(experience);
        _repository.Enregistrer();

        var resultat = (OkObjectResult)_controller.TrouverExperience(experience.Id);

        var dto = (ExperienceDto)resultat.Value!;

        Assert.AreEqual("Test", dto.Titre);
    }

    [TestMethod]
    public void TrouverExperience_Inconnue()
    {
        var resultat = _controller.TrouverExperience(999999);

        Assert.IsInstanceOfType(resultat, typeof(NotFoundResult));
    }

    [TestMethod]
    public void CreerExperience_Valide()
    {
        var dto = new CreationExperienceDto("Test", 10, 18, 30);

        var resultat = (CreatedAtActionResult)_controller.CreerExperience(dto);

        Assert.AreEqual(201, resultat.StatusCode);
        Assert.AreEqual(1, _repository.ListerExperiences().Count);
    }

    [TestMethod]
    public void CreerExperience_TitreVide()
    {
        var dto = new CreationExperienceDto("", 10, 18, 30);

        var resultat = (ContentResult)_controller.CreerExperience(dto);

        Assert.AreEqual(400, resultat.StatusCode);
        Assert.AreEqual("titre vide", resultat.Content);
    }

    [TestMethod]
    public void CreerCreneau_Valide()
    {
        var experience = new Experience("Test", 10, 18, 30);

        _repository.AjouterExperience(experience);
        _repository.Enregistrer();

        var dto = new CreationCreneauDto(new DateOnly(2027, 1, 10), 3);

        var resultat = (ObjectResult)_controller.CreerCreneau(experience.Id, dto);

        Assert.AreEqual(201, resultat.StatusCode);
        Assert.AreEqual(1, experience.Creneaux.Count);
    }

    [TestMethod]
    public void CreerCreneau_ExperienceInconnue()
    {
        var dto = new CreationCreneauDto(new DateOnly(2027, 1, 10), 3);

        var resultat = _controller.CreerCreneau(999999, dto);

        Assert.IsInstanceOfType(resultat, typeof(NotFoundResult));
    }

    [TestMethod]
    public void CreerCreneau_CapaciteInsuffisante()
    {
        var experience = new Experience("Test", 10, 18, 30);

        _repository.AjouterExperience(experience);
        _repository.Enregistrer();

        var dto = new CreationCreneauDto(new DateOnly(2027, 1, 10), 0);

        var resultat = (ContentResult)_controller.CreerCreneau(experience.Id, dto);

        Assert.AreEqual(400, resultat.StatusCode);
        Assert.AreEqual("capacité insuffisante", resultat.Content);
    }
}
