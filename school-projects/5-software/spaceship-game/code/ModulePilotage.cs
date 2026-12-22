public class ModulePilotage : Module
{
    public bool EstLeVrai { get; private set; }

    public ModulePilotage(bool estLeVrai) : base("Pilotage")
    {
        EstLeVrai = estLeVrai;
    }

    public override void Interagir(Joueur joueur)
    {
        MarquerVisite();

        if (joueur.APrisLaCle && EstLeVrai)
        {
            Console.WriteLine("Victoire ! Vous démarrez le vaisseau !");
        }
        else if (!joueur.APrisLaCle)
        {
            Console.WriteLine("Il manque la clé pour activer le module pilotage !");
        }
        else
        {
            Console.WriteLine("Ce n'est pas le bon module de pilotage.");
        }
    }

    public override string ToString()
    {
        string resultat = $"Module : {Nom} - Module de pilotage{(EstLeVrai ? " [LE VRAI]" : "")}";
        if (AEteVisite)
            resultat += " [visité]";
        return resultat;
    }
}
