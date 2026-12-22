using LaboService.Data;
using LaboService.Models;
using Microsoft.EntityFrameworkCore;

namespace LaboService.Repositories;

public class LaboRepository : ILaboRepository
{
    private readonly LaboContext _context;

    public LaboRepository(LaboContext context)
    {
        _context = context;
    }

    private IQueryable<Experience> RequeteExperiences()
    {
        return _context.Experiences.Include(e => e.Creneaux).ThenInclude(c => c.Inscriptions);
    }

    private IQueryable<Participant> RequeteParticipants()
    {
        return _context
            .Participants.Include(p => p.Inscriptions)
                .ThenInclude(i => i.Creneau)
                    .ThenInclude(c => c.Experience);
    }

    private IQueryable<Creneau> RequeteCreneaux()
    {
        return _context.Creneaux.Include(c => c.Experience).Include(c => c.Inscriptions);
    }

    public List<Experience> ListerExperiences()
    {
        return RequeteExperiences().OrderBy(e => e.Id).ToList();
    }

    public Experience? TrouverExperience(int id)
    {
        return RequeteExperiences().FirstOrDefault(e => e.Id == id);
    }

    public List<Participant> ListerParticipants()
    {
        return RequeteParticipants().OrderBy(p => p.Id).ToList();
    }

    public Participant? TrouverParticipant(int id)
    {
        return RequeteParticipants().FirstOrDefault(p => p.Id == id);
    }

    public List<Creneau> ListerCreneaux()
    {
        return RequeteCreneaux().OrderBy(c => c.Date).ThenBy(c => c.Id).ToList();
    }

    public Creneau? TrouverCreneau(int id)
    {
        return RequeteCreneaux().FirstOrDefault(c => c.Id == id);
    }

    public Inscription? TrouverInscription(int id)
    {
        return _context
            .Inscriptions.Include(i => i.Participant)
            .Include(i => i.Creneau)
                .ThenInclude(c => c.Experience)
            .FirstOrDefault(i => i.Id == id);
    }

    public void AjouterExperience(Experience experience)
    {
        _context.Experiences.Add(experience);
    }

    public void AjouterParticipant(Participant participant)
    {
        _context.Participants.Add(participant);
    }

    public void AjouterCreneau(Creneau creneau)
    {
        _context.Creneaux.Add(creneau);
    }

    public void AjouterInscription(Inscription inscription)
    {
        _context.Inscriptions.Add(inscription);
    }

    public void Enregistrer()
    {
        _context.SaveChanges();
    }
}
