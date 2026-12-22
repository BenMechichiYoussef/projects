using LaboService.Models;

namespace LaboService.Repositories;

public interface ILaboRepository
{
    List<Experience> ListerExperiences();
    Experience? TrouverExperience(int id);

    List<Participant> ListerParticipants();
    Participant? TrouverParticipant(int id);

    List<Creneau> ListerCreneaux();
    Creneau? TrouverCreneau(int id);

    Inscription? TrouverInscription(int id);

    void AjouterExperience(Experience experience);
    void AjouterParticipant(Participant participant);
    void AjouterCreneau(Creneau creneau);
    void AjouterInscription(Inscription inscription);

    void Enregistrer();
}
