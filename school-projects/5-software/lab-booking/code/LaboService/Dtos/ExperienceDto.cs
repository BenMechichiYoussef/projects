using LaboService.Models;

namespace LaboService.Dtos;

public record ExperienceDto(
    int Id,
    string Titre,
    int Indemnite,
    int AgeMinimum,
    int AgeMaximum,
    List<CreneauDto> Creneaux
)
{
    public static ExperienceDto Depuis(Experience experience)
    {
        return new ExperienceDto(
            experience.Id,
            experience.Titre,
            experience.Indemnite,
            experience.AgeMinimum,
            experience.AgeMaximum,
            experience
                .Creneaux.OrderBy(c => c.Date)
                .ThenBy(c => c.Id)
                .Select(c => CreneauDto.Depuis(c))
                .ToList()
        );
    }
}
