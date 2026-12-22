using System;


class Program
{
    static void Main(string[] args)
    {
        bool continuer = true;

        while (continuer)
        {
            Affichage.AfficherMenu();
            string choix = Console.ReadLine() ?? "";

            switch (choix)
            {
                case "1":
                    LancerNouvellePartie();
                    break;
                case "2":
                    ReprendrePartie();
                    break;
                case "3":
                    AfficherScores();
                    break;
                case "4":
                    ModeTest.Lancer();
                    break;
                case "5":
                    continuer = false;
                    Console.WriteLine("Au revoir !");
                    break;
                default:
                    Affichage.AfficherMessage("Choix invalide.");
                    break;
            }
        }
    }


    static void LancerNouvellePartie()
    {
        Console.Write("Entrez votre nom : ");
        string nom = Console.ReadLine() ?? "Joueur";

        Vaisseau vaisseau = new Vaisseau();
        Etage etageDepart = vaisseau.GetEtage(0);
        Module moduleDepart = etageDepart.Modules[0];
        Joueur joueur = new Joueur(nom, moduleDepart, etageDepart);

        Chronometre chrono = new Chronometre(600);
        chrono.Demarrer();

        BoucleJeu(vaisseau, joueur, chrono);
    }


    static void ReprendrePartie()
    {
        SauvegardeManager sauvegarde = new SauvegardeManager();
        if (!sauvegarde.SauvegardeExiste())
        {
            Affichage.AfficherMessage("Aucune sauvegarde trouvée.");
            return;
        }

        SauvegardeDonnees? donnees = sauvegarde.Charger(); // affiche les slots automatiquement
        if (donnees == null)
        {
            Affichage.AfficherMessage("Erreur lors du chargement.");
            return;
        }

        Vaisseau vaisseau = new Vaisseau();
        Etage etage = vaisseau.Etages.FirstOrDefault(e => e.Nom == donnees.NomEtage) ?? vaisseau.GetEtage(0);
        Module module = etage.Modules.FirstOrDefault(m => m.Nom == donnees.NomModule) ?? etage.Modules[0];
        Joueur joueur = new Joueur(donnees.NomJoueur, module, etage);
        joueur.APrisLaCle = donnees.APrisLaCle;

        Chronometre chrono = new Chronometre(donnees.TempsRestant);
        chrono.Demarrer();
        BoucleJeu(vaisseau, joueur, chrono);
    }


    static void AfficherScores()
    {
        ScoreManager scores = new ScoreManager();
        scores.AfficherMeilleursScores();
        Console.ReadKey();
    }


    public static void BoucleJeu(Vaisseau vaisseau, Joueur joueur, Chronometre chrono)
    {
        while (true)
        {
            Affichage.AfficherJeu(vaisseau, joueur, chrono);
            Affichage.AfficherCommandes();


            if (chrono.EstExpire())
            {
                Affichage.AfficherDefaite();
                Console.ReadKey();
                return;
            }

            ConsoleKeyInfo touche = default;
            bool toucheDetectee = false;

            DateTime debut = DateTime.Now;
            while ((DateTime.Now - debut).TotalSeconds < 1.0)
            {
                if (Console.KeyAvailable)
                {
                    touche = Console.ReadKey(true);
                    toucheDetectee = true;
                    break;
                }
                System.Threading.Thread.Sleep(50);
            }

            if (!toucheDetectee) continue;

            if (touche.Key == ConsoleKey.UpArrow)
            {

                int indexActuel = vaisseau.Etages.IndexOf(joueur.EtageActuel);
                if (indexActuel < vaisseau.Etages.Count - 1)
                {
                    joueur.EtageActuel = vaisseau.Etages[indexActuel + 1];
                    joueur.ModuleActuel = joueur.EtageActuel.Modules[0];
                }
                else
                {
                    Affichage.AfficherMessage("Vous êtes déjà à l'étage le plus haut !");
                }
            }
            else if (touche.Key == ConsoleKey.DownArrow)
            {

                int indexActuel = vaisseau.Etages.IndexOf(joueur.EtageActuel);
                if (indexActuel > 0)
                {
                    joueur.EtageActuel = vaisseau.Etages[indexActuel - 1];
                    joueur.ModuleActuel = joueur.EtageActuel.Modules[0];
                }
                else
                {
                    Affichage.AfficherMessage("Vous êtes déjà à l'étage le plus bas !");
                }
            }
            else if (touche.Key == ConsoleKey.RightArrow)
            {

                int index = joueur.EtageActuel.Modules.IndexOf(joueur.ModuleActuel);
                if (index < joueur.EtageActuel.Modules.Count - 1)
                    joueur.ModuleActuel = joueur.EtageActuel.Modules[index + 1];
                else
                    Affichage.AfficherMessage("Pas de module suivant !");
            }
            else if (touche.Key == ConsoleKey.LeftArrow)
            {

                int index = joueur.EtageActuel.Modules.IndexOf(joueur.ModuleActuel);
                if (index > 0)
                    joueur.ModuleActuel = joueur.EtageActuel.Modules[index - 1];
                else
                    Affichage.AfficherMessage("Pas de module précédent !");
            }
            else if (touche.Key == ConsoleKey.Enter)
            {

                joueur.Interagir();
                Console.ReadKey(true);


                if (joueur.APrisLaCle
                    && joueur.EtageActuel is PostePilotage
                    && joueur.ModuleActuel is ModulePilotage mp
                    && mp.EstLeVrai)
                {
                    Affichage.AfficherVictoire(joueur, chrono);
                    ScoreManager scores = new ScoreManager();
                    scores.EnregistrerScore(joueur.Nom, chrono.TempsRestant());
                    Console.ReadKey();
                    return;
                }
            }
            else if (touche.Key == ConsoleKey.S)
            {

                SauvegardeManager sauvegarde = new SauvegardeManager();
                sauvegarde.Sauvegarder(joueur, chrono.TempsRestant());
                Affichage.AfficherMessage("Partie sauvegardée !");
            }
            else if (touche.Key == ConsoleKey.Escape)
            {
                return;
            }
        }
    }
}
