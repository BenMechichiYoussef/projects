using LaboService.Dtos;
using LaboService.Exceptions;
using LaboService.Models;
using LaboService.Services;
using Microsoft.AspNetCore.Mvc;

namespace LaboService.Controllers;

[ApiController]
[Route("api/participants")]
public class ParticipantsController : ControllerBase
{
    private readonly ParticipantService _service;

    public ParticipantsController(ParticipantService service)
    {
        _service = service;
    }

    [HttpGet]
    public ActionResult<List<ParticipantDto>> GetParticipants()
    {
        List<ParticipantDto> resultat = new List<ParticipantDto>();
        foreach (Participant p in _service.GetListeParticipant())
        {
            resultat.Add(ParticipantDto.FromModel(p));
        }
        return Ok(resultat);
    }

    [HttpGet("{id}")]
    public ActionResult<ParticipantDto> GetParticipant(int id)
    {
        try
        {
            Participant p = _service.GetParticipantID(id);
            return Ok(ParticipantDto.FromModel(p));
        }
        catch (NotFoundException ex)
        {
            return NotFound(ex.Message);
        }
    }

    [HttpPost]
    public ActionResult<ParticipantDto> CreerParticipant(CreationParticipantDto dto)
    {
        try
        {
            Participant p = _service.CreerParticipant(dto.Prenom, dto.Nom, dto.DateNaissance);
            ParticipantDto res = ParticipantDto.FromModel(p);
            return Created($"/api/participants/{p.Id}", res);
        }
        catch (LaboException ex)
        {
            return new ContentResult
            {
                StatusCode = 400,
                Content = ex.Message,
                ContentType = "text/plain; charset=utf-8",
            };
        }
    }
}
