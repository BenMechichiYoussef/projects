public class ModuleCoffre : Module
{
    private List<string> Objets;
    
    public ModuleCoffre(string nom) : base(nom)
    {
        Objets=new List<string>();
    }

    public void AjouterObjet(string objet) => Objets.Add(objet);
    public override void Interagir(Joueur joueur)
    {
        MarquerVisite();
        Console.WriteLine("Vous ouvrez le coffre" + Nom);
        if (Objets.Count == 0)
        {
            Console.WriteLine("Le coffre est vide.");
        }
        else
        {
            Console.WriteLine("Contenu du coffre :");
            foreach (var objet in Objets)
            {
                Console.WriteLine($" -{objet}");
            }
        }
    
    
    }


}