using System;
using System.IO;

public class SauvegardeManager
{
    private const int NB_SLOTS = 3;

    private string CheminSlot(int slot) => $"sauvegarde_{slot}.txt";

    public void Sauvegarder(Joueur joueur, int tempsRestant)
    {
        Console.WriteLine("\nChoisissez un slot de sauvegarde (1, 2, 3) :");
        AfficherSlots();

        Console.Write("Slot : ");
        string input = Console.ReadLine() ?? "";
        if (!int.TryParse(input, out int slot) || slot < 1 || slot > NB_SLOTS)
        {
            Console.WriteLine("Slot invalide, sauvegarde annulée.");
            return;
        }

        try
        {
            using StreamWriter writer = new StreamWriter(CheminSlot(slot), append: false);
            writer.WriteLine($"{joueur.Nom};{joueur.EtageActuel.Nom};{joueur.ModuleActuel.Nom};{tempsRestant};{joueur.APrisLaCle}");
            Console.WriteLine($"Partie sauvegardée dans le slot {slot} !");
        }
        catch (IOException ex)
        {
            Console.WriteLine($"Erreur lors de la sauvegarde : {ex.Message}");
        }
    }

    public SauvegardeDonnees? Charger()
    {
        Console.WriteLine("\nChoisissez un slot à charger :");
        AfficherSlots();

        Console.Write("Slot : ");
        string input = Console.ReadLine() ?? "";
        if (!int.TryParse(input, out int slot) || slot < 1 || slot > NB_SLOTS)
        {
            Console.WriteLine("Slot invalide.");
            return null;
        }

        return ChargerSlot(slot);
    }

    private SauvegardeDonnees? ChargerSlot(int slot)
    {
        string chemin = CheminSlot(slot);
        if (!File.Exists(chemin))
        {
            Console.WriteLine("Ce slot est vide.");
            return null;
        }

        try
        {
            using StreamReader reader = new StreamReader(chemin);
            string? ligne = reader.ReadLine();
            if (ligne == null) return null;

            string[] parties = ligne.Split(';');
            if (parties.Length != 5) return null;

            return new SauvegardeDonnees(
                parties[0],
                parties[1],
                parties[2],
                int.Parse(parties[3]),
                bool.Parse(parties[4])
            );
        }
        catch (Exception ex)
        {
            Console.WriteLine($"Erreur : {ex.Message}");
            return null;
        }
    }

    public void AfficherSlots()
    {
        for (int i = 1; i <= NB_SLOTS; i++)
        {
            string chemin = CheminSlot(i);
            if (!File.Exists(chemin))
            {
                Console.WriteLine($"  [{i}] Vide");
            }
            else
            {
                try
                {
                    using StreamReader reader = new StreamReader(chemin);
                    string? ligne = reader.ReadLine();
                    if (ligne == null) { Console.WriteLine($"  [{i}] Vide"); continue; }

                    string[] p = ligne.Split(';');
                    if (p.Length == 5)
                    {
                        int t = int.Parse(p[3]);
                        Console.WriteLine($"  [{i}] {p[0]} | Étage : {p[1]} | Temps : {t / 60:D2}:{t % 60:D2} | Clé : {p[4]}");
                    }
                }
                catch
                {
                    Console.WriteLine($"  [{i}] Données corrompues");
                }
            }
        }
    }

    public bool SauvegardeExiste()
    {
        for (int i = 1; i <= NB_SLOTS; i++)
            if (File.Exists(CheminSlot(i))) return true;
        return false;
    }
}