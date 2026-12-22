using LaboService.Controllers;
using LaboService.Dtos;
using LaboService.Models;
using LaboService.Services;
using LaboService.UnitTests.Repositories;
using Microsoft.AspNetCore.Mvc;

namespace LaboService.UnitTests.Controllers;

[TestClass]
public class CreneauxControllerTests
{
    private readonly LaboRepositoryBouchon _repo;
    private readonly CreneauxController _controller;

    public CreneauxControllerTests()
    {
        _repo = new LaboRepositoryBouchon();
        InscriptionService service = new InscriptionService(_repo);
        _controller = new CreneauxController(service);
    }

    [TestMethod]
    public void Inscrire_CreneauInexistant_Renvoie404()
    {
        CreationInscriptionDto dto = new CreationInscriptionDto { ParticipantId = 1 };

        ActionResult<InscriptionDto> resultat = _controller.Inscrire(99, dto);

        Assert.IsInstanceOfType(resultat.Result, typeof(NotFoundObjectResult));
    }

    [TestMethod]
    public void Inscrire_Valide_Renvoie201()
    {
        DateOnly auj = DateOnly.FromDateTime(DateTime.Today);
        Experience exp = new Experience("Test mémoire", 20, 18, 60);
        _repo.AjouterExperience(exp);
        Creneau creneau = new Creneau(exp, auj.AddDays(7), 5);
        _repo.AjouterCreneau(creneau);

        Participant alice = new Participant("Alice", "Martin", new DateOnly(2000, 3, 15), auj);
        _repo.AjouterParticipant(alice);

        CreationInscriptionDto dto = new CreationInscriptionDto { ParticipantId = 1 };

        ActionResult<InscriptionDto> res = _controller.Inscrire(1, dto);
        Assert.IsInstanceOfType(res.Result, typeof(CreatedResult));
    }

    [TestMethod]
    public void Inscrire_ParticipantInexistant_Renvoie404()
    {
        DateOnly auj = DateOnly.FromDateTime(DateTime.Today);
        Experience exp = new Experience("Test mémoire", 20, 18, 60);
        _repo.AjouterExperience(exp);
        Creneau creneau = new Creneau(exp, auj.AddDays(7), 5);
        _repo.AjouterCreneau(creneau);

        CreationInscriptionDto dto = new CreationInscriptionDto { ParticipantId = 99 };

        ActionResult<InscriptionDto> resultat = _controller.Inscrire(1, dto);

        Assert.IsInstanceOfType(resultat.Result, typeof(NotFoundObjectResult));
    }

    [TestMethod]
    public void DejaInscrit400()
    {
        DateOnly auj = DateOnly.FromDateTime(DateTime.Today);
        Experience exp = new Experience("Test mémoire", 20, 18, 60);
        _repo.AjouterExperience(exp);
        Creneau creneau = new Creneau(exp, auj.AddDays(7), 5);
        _repo.AjouterCreneau(creneau);

        Participant alice = new Participant("alice", "martin", new DateOnly(2000, 3, 15), auj);

        _repo.AjouterParticipant(alice);

        CreationInscriptionDto dto = new CreationInscriptionDto { ParticipantId = 1 };

        _controller.Inscrire(1, dto);

        ActionResult<InscriptionDto> res = _controller.Inscrire(1, dto);

        Assert.IsInstanceOfType(res.Result, typeof(ContentResult));
    }
}
