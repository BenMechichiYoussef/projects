using LaboService.Models;

namespace LaboService.Dtos;

public class InscriptionDto
{
    public int Id { get; set; }

    public string Participant { get; set; } = string.Empty;

    public string Experience { get; set; } = string.Empty;

    public DateOnly Date { get; set; }

    public string Statut { get; set; } = string.Empty;

    public static InscriptionDto FromModel(Inscription inscription)
    {
        return new InscriptionDto
        {
            Id = inscription.Id,
            Participant = $"{inscription.Participant.Prenom} {inscription.Participant.Nom}",
            Experience = inscription.Creneau.Experience.Titre,
            Date = inscription.Creneau.Date,
            Statut = inscription.Statut.ToString(),
        };
    }
}
