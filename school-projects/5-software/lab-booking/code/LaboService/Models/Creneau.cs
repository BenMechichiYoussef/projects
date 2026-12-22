using LaboService.Exceptions;

namespace LaboService.Models;

public class Creneau
{
    public int Id { get; private set; }
    public DateOnly Date { get; private set; }

    public Experience Experience { get; private set; } = null!;

    public int Capacite { get; private set; }

    public List<Inscription> Inscriptions { get; private set; } = [];

    public Creneau(Experience experience, DateOnly date, int capacite)
    {
        Experience = experience;
        Date = date;
        Capacite = capacite;

        if (capacite < 1)
        {
            throw new DonneesInvalidesException("capacité insuffisante");
        }
    }

    private Creneau() { }

    public int PlacesRestantes()
    {
        int placesOccupees = 0;

        foreach (var inscription in Inscriptions)
        {
            if (inscription.Statut != StatutInscription.Annulee)
            {
                placesOccupees = placesOccupees + 1;
            }
        }
        return Capacite - placesOccupees;
    }

    public void VerifierDisponibilite()
    {
        if (PlacesRestantes() <= 0)
        {
            throw new CreneauCompletException();
        }
    }
}
