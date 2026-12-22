using LaboService.Exceptions;
using LaboService.Models;
using LaboService.Repositories;

namespace LaboService.Services;

public class InscriptionService
{
    private readonly ILaboRepository _repo;

    public InscriptionService(ILaboRepository repo)
    {
        _repo = repo;
    }

    public Inscription Inscrire(int creneauId, int participantId)
    {
        Creneau? creneau = _repo.TrouverCreneau(creneauId);

        if (creneau == null)
        {
            throw new NotFoundException($"creneau {creneauId} introuvable");
        }

        Participant? participant = _repo.TrouverParticipant(participantId);

        if (participant == null)
        {
            throw new NotFoundException($"participant {participantId} introuvable");
        }

        DateOnly aujourdhui = DateOnly.FromDateTime(DateTime.Today);
        Inscription inscription = new Inscription(participant, creneau, aujourdhui);

        _repo.AjouterInscription(inscription);
        _repo.Enregistrer();

        return inscription;
    }

    public Inscription Annuler(int inscriptionId)
    {
        Inscription? inscription = _repo.TrouverInscription(inscriptionId);

        if (inscription == null)
        {
            throw new NotFoundException($"inscription {inscriptionId} introuvable");
        }

        DateOnly auj = DateOnly.FromDateTime(DateTime.Today);
        inscription.Annuler(auj);

        _repo.Enregistrer();

        return inscription;
    }

    public Inscription Pointer(int inscriptionId, bool present)
    {
        Inscription? inscription = _repo.TrouverInscription(inscriptionId);

        if (inscription == null)
        {
            throw new NotFoundException($"inscription {inscriptionId} introuvable");
        }

        DateOnly auj = DateOnly.FromDateTime(DateTime.Today);
        inscription.Pointer(present, auj);

        _repo.Enregistrer();

        return inscription;
    }
}
