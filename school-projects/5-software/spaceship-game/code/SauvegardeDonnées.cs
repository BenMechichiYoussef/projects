public class SauvegardeDonnees
{
    public string NomJoueur    { get; private set; }
    public string NomEtage     { get; private set; }
    public string NomModule    { get; private set; }
    public int TempsRestant    { get; private set; }
    public bool APrisLaCle     { get; private set; }

    public SauvegardeDonnees(string nomJoueur, string nomEtage, string nomModule, int tempsRestant, bool aPrisLaCle)
    {
        NomJoueur   = nomJoueur;
        NomEtage    = nomEtage;
        NomModule   = nomModule;
        TempsRestant = tempsRestant;
        APrisLaCle  = aPrisLaCle;
    }
}
