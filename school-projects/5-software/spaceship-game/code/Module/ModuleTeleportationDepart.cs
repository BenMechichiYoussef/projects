public class ModuleteleportationDepart : Module
{
    private List<ModuleteleportationArrivee> ArriveesPossibles;
    private Random Aleatoire;
    public ModuleteleportationDepart(string nom) : base(nom)
    {
        ArriveesPossibles = new List<ModuleteleportationArrivee>();
        Aleatoire = new Random();
    }
    public void AjouterArrivee(ModuleteleportationArrivee arrivee)
    {
        ArriveesPossibles.Add(arrivee);
    }
    public override void Interagir(Joueur joueur)
    {
        MarquerVisite();
        if (ArriveesPossibles.Count == 0)
        {
            Console.WriteLine("La téléportation est hors service !");
            return;
        }
        int index = Aleatoire.Next(ArriveesPossibles.Count);
        ModuleteleportationArrivee destination = ArriveesPossibles[index];
        Console.WriteLine("Téléportation en cours...");
        Console.WriteLine($"Vous arrivez dans {destination.Nom}");
        joueur.ModuleActuel = destination;
        if (destination.EtageParent != null)
            joueur.EtageActuel = destination.EtageParent; // on change aussi l'étage !
        destination.MarquerVisite();
    }
}