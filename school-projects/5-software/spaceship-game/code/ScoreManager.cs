using System;
using System.Collections.Generic;
using System.IO;
using System.Text;


public class ScoreManager
{
    private const string CheminFichier = "scores.dat";
    private const byte CleXor = 42; // Clé de chiffrement XOR


    public void EnregistrerScore(string nom, int tempsRestant)
    {
        List<string> lignes = ChargerLignes();
        lignes.Add($"{nom};{tempsRestant}");
        SauvegarderLignes(lignes);
        Console.WriteLine($"Score enregistré pour {nom} : {tempsRestant} secondes restantes.");
    }

 
    public void AfficherMeilleursScores()
    {
        Console.Clear();
        Console.WriteLine("=== MEILLEURS JOUEURS ===");

        List<string> lignes = ChargerLignes();

        if (lignes.Count == 0)
        {
            Console.WriteLine("Aucun score enregistré.");
            return;
        }


        List<(string Nom, int Temps)> scores = new List<(string, int)>();
        foreach (string ligne in lignes)
        {
            string[] parts = ligne.Split(';');
            if (parts.Length == 2 && int.TryParse(parts[1], out int temps))
                scores.Add((parts[0], temps));
        }


        scores.Sort((a, b) => b.Temps.CompareTo(a.Temps));

        for (int i = 0; i < scores.Count; i++)
            Console.WriteLine($"{i + 1}. {scores[i].Nom} - {scores[i].Temps}s restantes");
    }


    private string ChiffrerXor(string texte)
    {
        StringBuilder sb = new StringBuilder();
        foreach (char c in texte)
            sb.Append((char)(c ^ CleXor));
        return sb.ToString();
    }


    private List<string> ChargerLignes()
    {
        List<string> lignes = new List<string>();
        if (!File.Exists(CheminFichier)) return lignes;

        try
        {
            string contenu = File.ReadAllText(CheminFichier);
            string dechiffre = ChiffrerXor(contenu); // XOR est symétrique
            foreach (string ligne in dechiffre.Split('\n'))
            {
                string l = ligne.Trim();
                if (!string.IsNullOrEmpty(l))
                    lignes.Add(l);
            }
        }
        catch (Exception)
        {

        }

        return lignes;
    }


    private void SauvegarderLignes(List<string> lignes)
    {
        string contenu = string.Join('\n', lignes);
        string chiffre = ChiffrerXor(contenu);
        File.WriteAllText(CheminFichier, chiffre);
    }
}
