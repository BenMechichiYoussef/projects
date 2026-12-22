using LaboService.Dtos;
using LaboService.Exceptions;
using LaboService.Models;
using LaboService.Services;
using Microsoft.AspNetCore.Mvc;

namespace LaboService.Controllers;

[ApiController]
[Route("api/creneaux")]
public class CreneauxController : ControllerBase
{
    private readonly InscriptionService _service;

    public CreneauxController(InscriptionService service)
    {
        _service = service;
    }

    [HttpPost("{id}/inscriptions")]
    public ActionResult<InscriptionDto> Inscrire(int id, CreationInscriptionDto dto)
    {
        try
        {
            Inscription inscription = _service.Inscrire(id, dto.ParticipantId);
            InscriptionDto res = InscriptionDto.FromModel(inscription);
            return Created($"/api/inscriptions/{inscription.Id}", res);
        }
        catch (NotFoundException ex)
        {
            return NotFound(ex.Message);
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
