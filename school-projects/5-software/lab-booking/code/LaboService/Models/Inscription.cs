using LaboService.Exceptions;

namespace LaboService.Models;

public class Inscription
{
    public int Id { get; private set; }
    public int ParticipantId { get; private set; }
    public Participant Participant { get; private set; } = null!;
    public int CreneauId { get; private set; }
    public Creneau Creneau { get; private set; } = null!;
    public StatutInscription Statut { get; private set; }

    private Inscription() { }

    public Inscription(Participant participant, Creneau creneau, DateOnly dateJour)
    {
        VerifierInscription(participant, creneau, dateJour);

        Participant = participant;
        Creneau = creneau;
        Statut = StatutInscription.Inscrite;

        participant.Inscriptions.Add(this);
        creneau.Inscriptions.Add(this);
    }

    public static void VerifierInscription(
        Participant participant,
        Creneau creneau,
        DateOnly dateJour
    )
    {
        ArgumentNullException.ThrowIfNull(participant);
        ArgumentNullException.ThrowIfNull(creneau);

        if (participant.EstSuspendu())
        {
            throw new ParticipantSuspenduException("participant suspendu");
        }

        if (!Delais.InscriptionAutorisee(dateJour, creneau.Date))
        {
            throw new DateLimiteDepasseeException("créneau passé");
        }

        creneau.VerifierDisponibilite();

        creneau.Experience.VerifierAge(participant, creneau.Date);

        participant.VerifierPasDejaInscrit(creneau.Experience);

        bool dejaUnCreneauCeJour = participant.Inscriptions.Any(i =>
            i.Statut != StatutInscription.Annulee && i.Creneau.Date == creneau.Date
        );

        if (dejaUnCreneauCeJour)
        {
            throw new InscriptionMemeJourException("déjà un créneau ce jour-là");
        }
    }

    public void Annuler(DateOnly dateJour)
    {
        ExigerStatutInscrite();

        if (!Delais.AnnulationAutorisee(dateJour, Creneau.Date))
        {
            throw new DateLimiteDepasseeException("trop tard pour annuler");
        }

        Statut = StatutInscription.Annulee;
    }

    public void Pointer(bool present, DateOnly dateJour)
    {
        ExigerStatutInscrite();

        if (!Delais.PointageAutorise(dateJour, Creneau.Date))
        {
            throw new DateLimiteDepasseeException("trop tôt pour pointer");
        }

        Statut = present ? StatutInscription.Presente : StatutInscription.Absente;
    }

    private void ExigerStatutInscrite()
    {
        if (Statut != StatutInscription.Inscrite)
        {
            throw new TransitionStatutInvalideException("statut définitif");
        }
    }
}
