public class ModuleMoteur : Module
{
    public override bool ContientLaCle { get; protected set; }
    private List<string> PiecesMoteur;

    public ModuleMoteur(string nom, bool contientLaCle) : base(nom)
    {
        ContientLaCle = contientLaCle;
        PiecesMoteur = new List<string>();
    }

    public void AjouterPiece(string piece)
    {
        PiecesMoteur.Add(piece);
    }

    public override void Interagir(Joueur joueur)
    {
        MarquerVisite();

        if (ContientLaCle && !joueur.APrisLaCle)
        {
            Console.WriteLine("Vous trouvez la clé parmi les pièces moteur ! Vous la ramassez !");
            joueur.APrisLaCle = true;
            ContientLaCle = false;
        }
        else
        {
            Console.WriteLine("Vous inspectez le moteur.");
            if (PiecesMoteur.Count > 0)
            {
                Console.WriteLine("Pièces présentes :");
                foreach (var piece in PiecesMoteur)
                    Console.WriteLine($" - {piece}");
            }
            else
            {
                Console.WriteLine("Aucune pièce ici.");
            }
        }
    }

    public override string ToString()
    {
        string visite = AEteVisite ? " [visité]" : "";
        return $"Module : {Nom} (Moteur){visite}";
    }
}
