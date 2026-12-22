namespace LaboService.Dtos;

public class CreationParticipantDto
{
    public string Prenom { get; set; } = string.Empty;
    public string Nom { get; set; } = string.Empty;

    public DateOnly DateNaissance { get; set; }
}
