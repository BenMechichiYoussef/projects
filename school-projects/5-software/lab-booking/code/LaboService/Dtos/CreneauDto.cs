using LaboService.Models;

namespace LaboService.Dtos;

public record CreneauDto(
    int Id,
    string Experience,
    DateOnly Date,
    int Capacite,
    int PlacesRestantes
)
{
    public static CreneauDto Depuis(Creneau creneau)
    {
        return new CreneauDto(
            creneau.Id,
            creneau.Experience.Titre,
            creneau.Date,
            creneau.Capacite,
            creneau.PlacesRestantes()
        );
    }
}
