public class ModuleteleportationArrivee : Module
{
    public Etage? EtageParent { get; set; } // étage où se trouve ce module

    public ModuleteleportationArrivee(string nom) : base(nom)
    {
    }

    public override void Interagir(Joueur joueur)
    {
        MarquerVisite();
        Console.WriteLine($"Vous êtes arrivé dans la zone de téléportation : {Nom}");
    }

    public override string ToString()
    {
        string visite = AEteVisite ? " [visité]" : "";
        return $"Module : {Nom} (Arrivée Téléportation){visite}";
    }
}
