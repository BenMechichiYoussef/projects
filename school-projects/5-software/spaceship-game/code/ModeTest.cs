
public static class ModeTest
{
    public static void Lancer()
    {
        Console.Clear();
        Console.WriteLine("=== MODE TEST ===");
        Console.WriteLine("Vaisseau réduit : 3 étages | Chrono : 999 secondes\n");


        Vaisseau vaisseau = new Vaisseau(3);
        Etage etageDepart = vaisseau.GetEtage(0);
        Joueur joueur = new Joueur("Testeur", etageDepart.Modules[0], etageDepart);
        Chronometre chrono = new Chronometre(999);
        chrono.Demarrer();


        bool cleAffichee = false;
        foreach (Etage etage in vaisseau.Etages)
        {
            foreach (Module module in etage.Modules)
            {
                if (module.ContientLaCle)
                {
                    Console.WriteLine($"INDICE : La clé est à l'étage {etage.Numero} dans le module '{module.Nom}'");
                    cleAffichee = true;
                }
            }
        }

        if (!cleAffichee)
            Console.WriteLine("INDICE : La clé n'a pas pu être placée (vérifiez la génération du vaisseau).");

        Console.WriteLine("\nBonne chance ! Appuyez sur une touche pour commencer...");
        Console.ReadKey();


        Program.BoucleJeu(vaisseau, joueur, chrono);
    }
}
