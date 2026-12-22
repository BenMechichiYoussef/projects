using LaboService.Controllers;
using LaboService.Dtos;
using LaboService.Models;
using LaboService.Services;
using LaboService.UnitTests.Repositories;
using Microsoft.AspNetCore.Mvc;

namespace LaboService.UnitTests.Controllers;

[TestClass]
public class InscriptionsControllerTests
{
    private readonly LaboRepositoryBouchon _repo;
    private readonly InscriptionsController _controller;

    public InscriptionsControllerTests()
    {
        _repo = new LaboRepositoryBouchon();
        InscriptionService service = new InscriptionService(_repo);
        _controller = new InscriptionsController(service);
    }

    private Inscription CreerInscription(DateOnly dateCreneau, DateOnly dateInscription)
    {
        Experience experience = new Experience("Test mémoire", 20, 18, 60);
        _repo.AjouterExperience(experience);

        Creneau creneau = new Creneau(experience, dateCreneau, 5);
        experience.AjouterCreneau(creneau);
        _repo.AjouterCreneau(creneau);

        Participant alice = new Participant(
            "Alice",
            "Martin",
            dateInscription.AddYears(-25),
            dateInscription
        );

        _repo.AjouterParticipant(alice);

        Inscription inscription = new Inscription(alice, creneau, dateInscription);

        _repo.AjouterInscription(inscription);

        return inscription;
    }

    [TestMethod]
    public void Annuler_Inexistante_Renvoie404()
    {
        ActionResult<InscriptionDto> res = _controller.Annuler(99);

        Assert.IsInstanceOfType(res.Result, typeof(NotFoundObjectResult));

        var reponse = (NotFoundObjectResult)res.Result!;

        Assert.AreEqual(404, reponse.StatusCode);
    }

    [TestMethod]
    public void Pointer_Inexistante_Renvoie404()
    {
        PresenceDto dto = new PresenceDto { Present = true };

        ActionResult<InscriptionDto> res = _controller.Pointer(99, dto);

        Assert.IsInstanceOfType(res.Result, typeof(NotFoundObjectResult));

        var reponse = (NotFoundObjectResult)res.Result!;

        Assert.AreEqual(404, reponse.StatusCode);
    }

    [TestMethod]
    public void Annuler_Valide_Renvoie200()
    {
        DateOnly auj = DateOnly.FromDateTime(DateTime.Today);

        Inscription inscription = CreerInscription(auj.AddDays(7), auj);

        ActionResult<InscriptionDto> res = _controller.Annuler(inscription.Id);

        Assert.IsInstanceOfType(res.Result, typeof(OkObjectResult));

        var reponse = (OkObjectResult)res.Result!;
        var inscriptionDto = (InscriptionDto)reponse.Value!;

        Assert.AreEqual(200, reponse.StatusCode);
        Assert.AreEqual(inscription.Id, inscriptionDto.Id);
        Assert.AreEqual("Annulee", inscriptionDto.Statut);
        Assert.AreEqual("Alice Martin", inscriptionDto.Participant);
        Assert.AreEqual(StatutInscription.Annulee, inscription.Statut);
    }

    [TestMethod]
    public void Annuler_TropTard_Renvoie400()
    {
        DateOnly auj = DateOnly.FromDateTime(DateTime.Today);

        Inscription inscription = CreerInscription(auj, auj.AddDays(-1));

        ActionResult<InscriptionDto> res = _controller.Annuler(inscription.Id);

        Assert.IsInstanceOfType(res.Result, typeof(ContentResult));

        var erreur = (ContentResult)res.Result!;

        Assert.AreEqual(400, erreur.StatusCode);
        Assert.AreEqual("trop tard pour annuler", erreur.Content);
        Assert.AreEqual(StatutInscription.Inscrite, inscription.Statut);
    }

    [TestMethod]
    [DataRow(true, "Presente")]
    [DataRow(false, "Absente")]
    public void Pointer_Valide_Renvoie200(bool present, string statutAttendu)
    {
        DateOnly auj = DateOnly.FromDateTime(DateTime.Today);

        Inscription inscription = CreerInscription(auj, auj.AddDays(-1));

        PresenceDto dto = new PresenceDto { Present = present };

        ActionResult<InscriptionDto> res = _controller.Pointer(inscription.Id, dto);

        Assert.IsInstanceOfType(res.Result, typeof(OkObjectResult));

        var reponse = (OkObjectResult)res.Result!;
        var inscriptionDto = (InscriptionDto)reponse.Value!;

        Assert.AreEqual(200, reponse.StatusCode);
        Assert.AreEqual(inscription.Id, inscriptionDto.Id);
        Assert.AreEqual(statutAttendu, inscriptionDto.Statut);
        Assert.AreEqual("Alice Martin", inscriptionDto.Participant);
        Assert.AreEqual("Test mémoire", inscriptionDto.Experience);
        Assert.AreEqual(auj, inscriptionDto.Date);
        Assert.AreEqual(statutAttendu, inscription.Statut.ToString());
    }

    [TestMethod]
    public void Pointer_TropTot_Renvoie400()
    {
        DateOnly auj = DateOnly.FromDateTime(DateTime.Today);

        Inscription inscription = CreerInscription(auj.AddDays(5), auj);

        PresenceDto dto = new PresenceDto { Present = true };

        ActionResult<InscriptionDto> res = _controller.Pointer(inscription.Id, dto);

        Assert.IsInstanceOfType(res.Result, typeof(ContentResult));

        var erreur = (ContentResult)res.Result!;

        Assert.AreEqual(400, erreur.StatusCode);
        Assert.AreEqual("trop tôt pour pointer", erreur.Content);
        Assert.AreEqual(StatutInscription.Inscrite, inscription.Statut);
    }
}
