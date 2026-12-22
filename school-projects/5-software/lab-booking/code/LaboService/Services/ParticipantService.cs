using LaboService.Exceptions;
using LaboService.Models;
using LaboService.Repositories;

namespace LaboService.Services;

public class ParticipantService
{
    private readonly ILaboRepository _repo;

    public ParticipantService(ILaboRepository repo)
    {
        _repo = repo;
    }

    public List<Participant> GetListeParticipant()
    {
        return _repo.ListerParticipants();
    }

    public Participant GetParticipantID(int id)
    {
        Participant? participant = _repo.TrouverParticipant(id);

        if (participant == null)
        {
            throw new NotFoundException($"participant {id} introuvable");
        }

        return participant;
    }

    public Participant CreerParticipant(string prenom, string nom, DateOnly dateNaissance)
    {
        DateOnly auj = DateOnly.FromDateTime(DateTime.Today);
        Participant p = new Participant(prenom, nom, dateNaissance, auj);

        _repo.AjouterParticipant(p);
        _repo.Enregistrer();

        return p;
    }
}
