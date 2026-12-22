using LaboService.Controllers;
using LaboService.Dtos;
using LaboService.Models;
using LaboService.Services;
using LaboService.UnitTests.Repositories;
using Microsoft.AspNetCore.Mvc;

namespace LaboService.UnitTests.Controllers;

[TestClass]
public class ParticipantsControllerTests
{
    private readonly LaboRepositoryBouchon _repo;
    private readonly ParticipantsController _controller;

    public ParticipantsControllerTests()
    {
        _repo = new LaboRepositoryBouchon();
        ParticipantService service = new ParticipantService(_repo);
        _controller = new ParticipantsController(service);
    }

    [TestMethod]
    public void GetParticipant_Inexistant_Renvoie404()
    {
        ActionResult<ParticipantDto> res = _controller.GetParticipant(99);

        Assert.IsInstanceOfType(res.Result, typeof(NotFoundObjectResult));

        var reponse = (NotFoundObjectResult)res.Result!;

        Assert.AreEqual(404, reponse.StatusCode);
    }

    [TestMethod]
    public void GetParticipant_Existant_Renvoie200()
    {
        DateOnly auj = DateOnly.FromDateTime(DateTime.Today);

        Participant alice = new Participant("Alice", "Martin", new DateOnly(2000, 3, 15), auj);

        _repo.AjouterParticipant(alice);

        ActionResult<ParticipantDto> res = _controller.GetParticipant(alice.Id);

        Assert.IsInstanceOfType(res.Result, typeof(OkObjectResult));

        var reponse = (OkObjectResult)res.Result!;
        var participantDto = (ParticipantDto)reponse.Value!;

        Assert.AreEqual(200, reponse.StatusCode);
        Assert.AreEqual(alice.Id, participantDto.Id);
        Assert.AreEqual("Alice", participantDto.Prenom);
        Assert.AreEqual("Martin", participantDto.Nom);
        Assert.AreEqual(alice.DateNaissance, participantDto.DateNaissance);
        Assert.AreEqual(0, participantDto.Absences);
        Assert.IsFalse(participantDto.Suspendu);
        Assert.AreEqual(0, participantDto.Indemnites);
        Assert.AreEqual(0, participantDto.Inscriptions.Count);
    }

    [TestMethod]
    public void GetParticipants_Renvoie200()
    {
        DateOnly auj = DateOnly.FromDateTime(DateTime.Today);

        Participant alice = new Participant("Alice", "Martin", new DateOnly(2000, 3, 15), auj);

        Participant bob = new Participant("Bob", "Durand", new DateOnly(1998, 3, 15), auj);

        _repo.AjouterParticipant(alice);
        _repo.AjouterParticipant(bob);

        ActionResult<List<ParticipantDto>> res = _controller.GetParticipants();

        Assert.IsInstanceOfType(res.Result, typeof(OkObjectResult));

        var reponse = (OkObjectResult)res.Result!;
        var participants = (List<ParticipantDto>)reponse.Value!;

        Assert.AreEqual(200, reponse.StatusCode);
        Assert.AreEqual(2, participants.Count);
        Assert.AreEqual(alice.Id, participants[0].Id);
        Assert.AreEqual(bob.Id, participants[1].Id);
    }

    [TestMethod]
    public void GetParticipants_ListeVide_Renvoie200()
    {
        ActionResult<List<ParticipantDto>> res = _controller.GetParticipants();

        Assert.IsInstanceOfType(res.Result, typeof(OkObjectResult));

        var reponse = (OkObjectResult)res.Result!;
        var participants = (List<ParticipantDto>)reponse.Value!;

        Assert.AreEqual(200, reponse.StatusCode);
        Assert.AreEqual(0, participants.Count);
    }

    [TestMethod]
    public void CreerParticipant_Valide_Renvoie201()
    {
        CreationParticipantDto dto = new CreationParticipantDto
        {
            Prenom = "Alice",
            Nom = "Martin",
            DateNaissance = new DateOnly(2000, 3, 15),
        };

        ActionResult<ParticipantDto> res = _controller.CreerParticipant(dto);

        Assert.IsInstanceOfType(res.Result, typeof(CreatedResult));

        var reponse = (CreatedResult)res.Result!;
        var participantDto = (ParticipantDto)reponse.Value!;

        Assert.AreEqual(201, reponse.StatusCode);
        Assert.AreEqual("Alice", participantDto.Prenom);
        Assert.AreEqual("Martin", participantDto.Nom);
        Assert.AreEqual(dto.DateNaissance, participantDto.DateNaissance);
        Assert.AreEqual($"/api/participants/{participantDto.Id}", reponse.Location);

        Assert.IsNotNull(_repo.TrouverParticipant(participantDto.Id));
    }

    [TestMethod]
    public void CreerParticipant_PrenomVide_Renvoie400()
    {
        CreationParticipantDto dto = new CreationParticipantDto
        {
            Prenom = "",
            Nom = "Martin",
            DateNaissance = new DateOnly(2000, 3, 15),
        };

        ActionResult<ParticipantDto> res = _controller.CreerParticipant(dto);

        Assert.IsInstanceOfType(res.Result, typeof(ContentResult));

        var erreur = (ContentResult)res.Result!;

        Assert.AreEqual(400, erreur.StatusCode);
        Assert.AreEqual("prénom vide", erreur.Content);
        Assert.AreEqual(0, _repo.ListerParticipants().Count);
    }
}
