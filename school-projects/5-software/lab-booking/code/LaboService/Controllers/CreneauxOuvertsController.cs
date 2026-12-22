using LaboService.Services;
using Microsoft.AspNetCore.Mvc;

namespace LaboService.Controllers;

[ApiController]
[Route("api/participants/{id}/creneaux-ouverts")]
public class CreneauxOuvertsController : ControllerBase
{
    private readonly EligibiliteService _service;

    public CreneauxOuvertsController(EligibiliteService service)
    {
        _service = service;
    }

    [HttpGet]
    public IActionResult ListerCreneauxOuverts(int id)
    {
        var dateJour = DateOnly.FromDateTime(DateTime.Today);

        var creneaux = _service.ListerCreneauxOuverts(id, dateJour);

        if (creneaux == null)
        {
            return NotFound();
        }

        return Ok(creneaux);
    }
}
