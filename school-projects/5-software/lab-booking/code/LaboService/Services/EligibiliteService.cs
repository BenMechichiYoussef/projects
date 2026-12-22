using LaboService.Dtos;
using LaboService.Exceptions;
using LaboService.Models;
using LaboService.Repositories;

namespace LaboService.Services;

public class EligibiliteService
{
    private readonly ILaboRepository _repository;

    public EligibiliteService(ILaboRepository repository)
    {
        _repository = repository;
    }

    public List<CreneauDto>? ListerCreneauxOuverts(int participantId, DateOnly dateJour)
    {
        var participant = _repository.TrouverParticipant(participantId);

        if (participant == null)
        {
            return null;
        }

        var creneauxOuverts = new List<CreneauDto>();

        var creneaux = _repository.ListerCreneaux().OrderBy(c => c.Date).ThenBy(c => c.Id);

        foreach (var creneau in creneaux)
        {
            try
            {
                Inscription.VerifierInscription(participant, creneau, dateJour);

                creneauxOuverts.Add(CreneauDto.Depuis(creneau));
            }
            catch (LaboException)
            {
                // Le participant ne peut pas s'inscrire à ce créneau.
            }
        }

        return creneauxOuverts;
    }
}
