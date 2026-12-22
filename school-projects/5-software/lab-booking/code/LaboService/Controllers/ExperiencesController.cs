using LaboService.Dtos;
using LaboService.Exceptions;
using LaboService.Services;
using Microsoft.AspNetCore.Mvc;

namespace LaboService.Controllers;

[ApiController]
[Route("api/experiences")]
public class ExperiencesController : ControllerBase
{
    private readonly ExperienceService _service;

    public ExperiencesController(ExperienceService service)
    {
        _service = service;
    }

    [HttpGet]
    public IActionResult ListerExperiences()
    {
        return Ok(_service.ListerExperiences());
    }

    [HttpGet("{id}")]
    public IActionResult TrouverExperience(int id)
    {
        var experience = _service.TrouverExperience(id);

        if (experience == null)
        {
            return NotFound();
        }

        return Ok(experience);
    }

    [HttpPost]
    public IActionResult CreerExperience(CreationExperienceDto dto)
    {
        try
        {
            var experience = _service.CreerExperience(dto);

            return CreatedAtAction(
                nameof(TrouverExperience),
                new { id = experience.Id },
                experience
            );
        }
        catch (LaboException erreur)
        {
            return ErreurMetier(erreur);
        }
    }

    private static ContentResult ErreurMetier(LaboException erreur)
    {
        return new ContentResult
        {
            StatusCode = 400,
            Content = erreur.Message,
            ContentType = "text/plain; charset=utf-8",
        };
    }

    [HttpPost("{id}/creneaux")]
    public IActionResult CreerCreneau(int id, CreationCreneauDto dto)
    {
        try
        {
            var creneau = _service.CreerCreneau(id, dto);

            if (creneau == null)
            {
                return NotFound();
            }

            return StatusCode(201, creneau);
        }
        catch (LaboException erreur)
        {
            return ErreurMetier(erreur);
        }
    }
}
