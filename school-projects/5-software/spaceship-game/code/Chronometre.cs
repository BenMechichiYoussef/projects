public class Chronometre
{
    private DateTime HeureDemarrage;
    private int DureeSecondes;

    public Chronometre(int secondes = 600)
    {
        DureeSecondes = secondes;
    }

    public void Demarrer()
    {
        HeureDemarrage = DateTime.Now;
    }

    public int TempsRestant()
    {
        int ecoule = (int)(DateTime.Now - HeureDemarrage).TotalSeconds;
        int restant = DureeSecondes - ecoule;
        return restant < 0 ? 0 : restant;
    }

    public bool EstExpire() => TempsRestant() == 0;

    public string AfficherTemps()
    {
        int t = TempsRestant();
        return $"{t / 60:D2}:{t % 60:D2}";
    }
}