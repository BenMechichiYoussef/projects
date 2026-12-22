using LaboService.Exceptions;

namespace LaboService.Models;

public class Experience
{
    public int Id { get; private set; }
    public string Titre { get; private set; } = "";
    public int Indemnite { get; private set; }
    public int AgeMinimum { get; private set; }
    public int AgeMaximum { get; private set; }
    public List<Creneau> Creneaux { get; private set; } = [];

    private Experience() { }

    public Experience(string titre, int indemnite, int ageMinimum, int ageMaximum)
    {
        if (string.IsNullOrWhiteSpace(titre))
        {
            throw new DonneesInvalidesException("titre vide");
        }

        if (indemnite < 0)
        {
            throw new DonneesInvalidesException("indemnité négative");
        }

        if (ageMinimum > ageMaximum)
        {
            throw new DonneesInvalidesException("âges incohérents");
        }

        Titre = titre;
        Indemnite = indemnite;
        AgeMinimum = ageMinimum;
        AgeMaximum = ageMaximum;
    }

    public void AjouterCreneau(Creneau creneau)
    {
        Creneaux.Add(creneau);
    }

    public void VerifierAge(Participant participant, DateOnly dateCreneau)
    {
        int age = participant.CalculerAge(dateCreneau);
        if (age < AgeMinimum || age > AgeMaximum)
        {
            throw new AgeNonAutoriseException();
        }
    }
}
