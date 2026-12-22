using LaboService.Exceptions;

namespace LaboService.Models;

public class Participant
{
    public int Id { get; private set; }

    public string Prenom { get; private set; } = "";

    public string Nom { get; private set; } = "";

    public DateOnly DateNaissance { get; private set; }

    public List<Inscription> Inscriptions { get; private set; } = [];

    private Participant() { }

    public Participant(string prenom, string nom, DateOnly dateNaissance, DateOnly jour)
    {
        if (string.IsNullOrWhiteSpace(prenom))
        {
            throw new DonneesInvalidesException("prénom vide");
        }

        if (string.IsNullOrWhiteSpace(nom))
        {
            throw new DonneesInvalidesException("nom vide");
        }

        if (dateNaissance > jour)
        {
            throw new DonneesInvalidesException("date de naissance future");
        }

        Prenom = prenom;
        Nom = nom;
        DateNaissance = dateNaissance;
    }

    public int CalculerAge(DateOnly date)
    {
        int age = date.Year - DateNaissance.Year;

        if (date.Month < DateNaissance.Month)
        {
            age--;
        }
        else if (date.Month == DateNaissance.Month && date.Day < DateNaissance.Day)
        {
            age--;
        }

        return age;
    }

    public void VerifierPasDejaInscrit(Experience experience)
    {
        foreach (Inscription inscription in Inscriptions)
        {
            if (
                (inscription.Statut != StatutInscription.Annulee)
                && (inscription.Creneau.Experience == experience)
            )
            {
                throw new DejaInscritException();
            }
        }
    }

    public int NombreAbsences()
    {
        int absences = 0;

        foreach (Inscription inscription in Inscriptions)
        {
            if (inscription.Statut == StatutInscription.Absente)
            {
                absences += 1;
            }
        }
        return absences;
    }

    public bool EstSuspendu()
    {
        if (NombreAbsences() >= 2)
        {
            return true;
        }
        return false;
    }

    public int CalculerIndemnites()
    {
        int total = 0;
        foreach (var inscription in Inscriptions)
        {
            if (inscription.Statut == StatutInscription.Presente)
            {
                total = total + inscription.Creneau.Experience.Indemnite;
            }
        }
        return total;
    }
}
