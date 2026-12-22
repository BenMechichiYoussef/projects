using LaboService.Dtos;
using LaboService.Models;
using LaboService.Repositories;

namespace LaboService.Services;

public class ExperienceService
{
    private readonly ILaboRepository _repository;

    public ExperienceService(ILaboRepository repository)
    {
        _repository = repository;
    }

    public List<ExperienceDto> ListerExperiences()
    {
        return _repository
            .ListerExperiences()
            .OrderBy(e => e.Id)
            .Select(e => ExperienceDto.Depuis(e))
            .ToList();
    }

    public ExperienceDto? TrouverExperience(int id)
    {
        var experience = _repository.TrouverExperience(id);

        if (experience == null)
        {
            return null;
        }

        return ExperienceDto.Depuis(experience);
    }

    public ExperienceDto CreerExperience(CreationExperienceDto dto)
    {
        var experience = new Experience(
            dto.Titre ?? "",
            dto.Indemnite,
            dto.AgeMinimum,
            dto.AgeMaximum
        );

        _repository.AjouterExperience(experience);
        _repository.Enregistrer();

        return ExperienceDto.Depuis(experience);
    }

    public CreneauDto? CreerCreneau(int id, CreationCreneauDto dto)
    {
        var experience = _repository.TrouverExperience(id);

        if (experience == null)
        {
            return null;
        }

        var creneau = new Creneau(experience, dto.Date, dto.Capacite);

        experience.AjouterCreneau(creneau);

        _repository.AjouterCreneau(creneau);
        _repository.Enregistrer();

        return CreneauDto.Depuis(creneau);
    }
}
