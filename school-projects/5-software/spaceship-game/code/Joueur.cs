public class Joueur
{
    public string Nom {get;private set;}
    public bool APrisLaCle {get;set;}
    public Module ModuleActuel {get;set;}
    public Etage EtageActuel {get;set;}
    public Joueur (string nom,Module moduelDepart, Etage etageDepart)
    {
        Nom = nom;
        APrisLaCle = false;
        ModuleActuel = moduelDepart;
        EtageActuel = etageDepart;
    }
    public void Interagir()
    {
        ModuleActuel.Interagir(this);
    }
    public void AfficherPosition()
    {
        Console.WriteLine($"Joueur: {Nom}");
        Console.WriteLine($"Etage: {EtageActuel.Nom}");
        Console.WriteLine($"Module: {ModuleActuel.Nom}");
        Console.WriteLine($"Clé: {(APrisLaCle?"possédée":"non trouvé")}");
    }

}