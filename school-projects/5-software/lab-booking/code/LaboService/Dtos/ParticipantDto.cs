using LaboService.Models;

namespace LaboService.Dtos;

public class ParticipantDto
{
    public int Id { get; set; }
    public string Prenom { get; set; } = string.Empty;

    public string Nom { get; set; } = string.Empty;

    public DateOnly DateNaissance { get; set; }

    public int Absences { get; set; }

    public bool Suspendu { get; set; }

    public int Indemnites { get; set; }
    public List<InscriptionDto> Inscriptions { get; set; } = new List<InscriptionDto>();

    public static ParticipantDto FromModel(Participant participant)
    {
        ParticipantDto dto = new ParticipantDto
        {
            Id = participant.Id,
            Prenom = participant.Prenom,
            Nom = participant.Nom,
            DateNaissance = participant.DateNaissance,
            Absences = participant.NombreAbsences(),
            Suspendu = participant.EstSuspendu(),
            Indemnites = participant.CalculerIndemnites(),
        };
        foreach (Inscription inscr in participant.Inscriptions)
        {
            dto.Inscriptions.Add(InscriptionDto.FromModel(inscr));
        }
        dto.Inscriptions.Sort(ComparerParDate);
        return dto;
    }

    private static int ComparerParDate(InscriptionDto a, InscriptionDto b)
    {
        return a.Date.CompareTo(b.Date);
    }
}
