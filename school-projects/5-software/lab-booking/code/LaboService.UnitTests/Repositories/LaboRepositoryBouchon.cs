using LaboService.Models;
using LaboService.Repositories;

namespace LaboService.UnitTests.Repositories;

public class LaboRepositoryBouchon : ILaboRepository
{
    private readonly List<Experience> _experiences = [];
    private readonly List<Participant> _participants = [];
    private readonly List<Creneau> _creneaux = [];
    private readonly List<Inscription> _inscriptions = [];

    public List<Experience> ListerExperiences()
    {
        return _experiences.OrderBy(e => e.Id).ToList();
    }

    public Experience? TrouverExperience(int id)
    {
        return _experiences.FirstOrDefault(e => e.Id == id);
    }

    public List<Participant> ListerParticipants()
    {
        return _participants.OrderBy(p => p.Id).ToList();
    }

    public Participant? TrouverParticipant(int id)
    {
        return _participants.FirstOrDefault(p => p.Id == id);
    }

    public List<Creneau> ListerCreneaux()
    {
        return _creneaux.OrderBy(c => c.Date).ThenBy(c => c.Id).ToList();
    }

    public Creneau? TrouverCreneau(int id)
    {
        return _creneaux.FirstOrDefault(c => c.Id == id);
    }

    public Inscription? TrouverInscription(int id)
    {
        return _inscriptions.FirstOrDefault(i => i.Id == id);
    }

    public void AjouterExperience(Experience experience)
    {
        AttribuerId(experience, _experiences.Count + 1);
        _experiences.Add(experience);
    }

    public void AjouterParticipant(Participant participant)
    {
        AttribuerId(participant, _participants.Count + 1);
        _participants.Add(participant);
    }

    public void AjouterCreneau(Creneau creneau)
    {
        AttribuerId(creneau, _creneaux.Count + 1);
        _creneaux.Add(creneau);
    }

    public void AjouterInscription(Inscription inscription)
    {
        AttribuerId(inscription, _inscriptions.Count + 1);
        _inscriptions.Add(inscription);
    }

    public void Enregistrer() { }

    private static void AttribuerId(object entite, int id)
    {
        entite.GetType().GetProperty("Id")!.SetValue(entite, id);
    }
}
