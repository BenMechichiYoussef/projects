public static class Affichage
{

    public static void AfficherJeu(Vaisseau vaisseau, Joueur joueur, Chronometre chrono)
    {
        Console.Clear();

        List<string> lignesGauche = new List<string>();
        List<string> lignesDroite = new List<string>();


        lignesGauche.Add("========================");
        lignesGauche.Add("|   PLAN DU VAISSEAU   |");
        lignesGauche.Add("========================");

        for (int i = vaisseau.Etages.Count - 1; i >= 0; i--)
        {
            Etage e = vaisseau.Etages[i];
            string fleche = (e == joueur.EtageActuel) ? "►" : " ";

            string type;
            if (e is PostePilotage)
                type = "PILOTE";
            else if (e is SalleMachine)
                type = "MACHIN";
            else
                type = "VIE   ";

            lignesGauche.Add($"|{fleche} Étage {i,2}  [{type}]  |");
        }

        lignesGauche.Add("========================");


        lignesDroite.Add($"Étage  : {joueur.EtageActuel.Numero} - {joueur.EtageActuel.Nom}");
        lignesDroite.Add("");
        lignesDroite.Add("Modules :");

        for (int i = 0; i < joueur.EtageActuel.Modules.Count; i++)
        {
            Module m = joueur.EtageActuel.Modules[i];


            string actif = (m == joueur.ModuleActuel) ? "►" : " ";


            string visite = m.AEteVisite ? "(visité)" : "        ";

            lignesDroite.Add($"  {actif}[{i}] {m.Nom} {visite}");
        }

        lignesDroite.Add("");
        lignesDroite.Add($"Clé    : {(joueur.APrisLaCle ? "possédée ✓" : "non trouvée")}");
        lignesDroite.Add($"Temps  : {chrono.AfficherTemps()}");
        lignesDroite.Add($"Module : {joueur.ModuleActuel.Nom}");


        int maxLignes = Math.Max(lignesGauche.Count, lignesDroite.Count);
        for (int i = 0; i < maxLignes; i++)
        {
            string gauche = i < lignesGauche.Count ? lignesGauche[i] : new string(' ', 24);
            string droite = i < lignesDroite.Count ? lignesDroite[i] : "";
            Console.WriteLine($"{gauche}   {droite}");
        }
    }


    public static void AfficherMenu()
    {
        Console.Clear();
        Console.WriteLine("-----------VAISSEAU DES ZINZINS----------");
        Console.WriteLine("[1] Nouvelle partie");
        Console.WriteLine("[2] Reprendre partie");
        Console.WriteLine("[3] Meilleurs joueurs");
        Console.WriteLine("[4] Mode Test");
        Console.WriteLine("[5] Quitter");
        Console.Write("Votre choix : ");
    }


    public static void AfficherVictoire(Joueur joueur, Chronometre chrono)
    {
        Console.Clear();
        Console.WriteLine("========================");
        Console.WriteLine("║       VICTOIRE !     ║");
        Console.WriteLine("========================");
        Console.WriteLine($"Joueur : {joueur.Nom}");
        Console.WriteLine($"Temps  : {chrono.AfficherTemps()}");
    }


    public static void AfficherDefaite()
    {
        Console.Clear();
        Console.WriteLine("========================");
        Console.WriteLine("║      GAME OVER !     ║");
        Console.WriteLine("========================");
        Console.WriteLine("Le temps est écoulé...");
        Console.WriteLine("Les Zinzins manquent d'oxygène !");
    }


    public static void AfficherMessage(string message)
    {
        Console.WriteLine(message);
        System.Threading.Thread.Sleep(1500);
    }


    public static void AfficherCommandes()
    {
        Console.WriteLine("↑ Monter | ↓ Descendre | → Module suivant | ← Module précédent");
        Console.WriteLine("Entrée : interagir | S : sauvegarder | Échap : quitter");
    }
}
