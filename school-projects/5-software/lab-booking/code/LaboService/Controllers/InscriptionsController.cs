using LaboService.Dtos;
using LaboService.Exceptions;
using LaboService.Services;
using Microsoft.AspNetCore.Mvc;

namespace LaboService.Controllers;

[ApiController]
[Route("api/inscriptions")]
public class InscriptionsController : ControllerBase
{
    private readonly InscriptionService _service;

    public InscriptionsController(InscriptionService service)
    {
        _service = service;
    }

    [HttpPost("{id}/annulation")]
    public ActionResult<InscriptionDto> Annuler(int id)
    {
        try
        {
            var inscription = _service.Annuler(id);
            return Ok(InscriptionDto.FromModel(inscription));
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

    [HttpPost("{id}/presence")]
    public ActionResult<InscriptionDto> Pointer(int id, PresenceDto dto)
    {
        try
        {
            var inscription = _service.Pointer(id, dto.Present);
            return Ok(InscriptionDto.FromModel(inscription));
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
