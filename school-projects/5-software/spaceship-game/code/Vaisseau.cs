using System;

public class Vaisseau
{
    public List<Etage> Etages { get; private set; }
    private Random Aleatoire;


    public Vaisseau() : this(10) { }


    public Vaisseau(int nbEtages)
    {
        Etages = new List<Etage>();
        Aleatoire = new Random();
        Generer(nbEtages);
    }


    public Etage GetEtage(int index)
    {
        if (index >= 0 && index < Etages.Count)
            return Etages[index];
        return Etages[0];
    }


    private void Generer(int nbEtages)
    {

        PostePilotage pilotage = new PostePilotage(0);
        pilotage.AjouterModule(new ModulePilotage(true));   // Le vrai module pilotage
        pilotage.AjouterModule(new ModulePilotage(false));  // Un faux
        Etages.Add(pilotage);


        for (int i = 1; i < nbEtages; i++)
        {
            Etage etage = CreerEtageAleatoire(i);
            AjouterModulesAleatoires(etage);
            Etages.Add(etage);
        }


        PlacerCle();


        RelierTeleportations();
    }


    private Etage CreerEtageAleatoire(int numero)
    {
        int type = Aleatoire.Next(3);
        if (type == 0) return new SalleMachine(numero);
        if (type == 1) return new LieuDeVie(numero);
        return new SalleMachine(numero);
    }


    private void AjouterModulesAleatoires(Etage etage)
    {

        etage.AjouterModule(new ModuleCouchette($"Couchette-{etage.Numero}", false, Aleatoire.Next(2) == 0));
        etage.AjouterModule(new ModuleCoffre($"Coffre-{etage.Numero}"));
        etage.AjouterModule(new ModuleMoteur($"Moteur-{etage.Numero}", false));

        // Ajout aléatoire d'un module téléportation départ
        if (Aleatoire.Next(2) == 0)
            etage.AjouterModule(new ModuleteleportationDepart($"Teleport-Dep-{etage.Numero}"));
    }


    private void PlacerCle()
    {
        List<Module> candidats = new List<Module>();

        for (int i = 1; i < Etages.Count; i++)
        {
            foreach (Module m in Etages[i].Modules)
            {
                if (m is ModuleCouchette || m is ModuleMoteur)
                    candidats.Add(m);
            }
        }

        if (candidats.Count == 0) return;

        int index = Aleatoire.Next(candidats.Count);
        Module choisi = candidats[index];


        Etage? etageParent = TrouverEtage(choisi);
        if (etageParent == null) return;

        int pos = etageParent.Modules.IndexOf(choisi);

        if (choisi is ModuleCouchette c)
        {
            etageParent.Modules[pos] = new ModuleCouchette(c.Nom, true, false);
        }
        else if (choisi is ModuleMoteur mo)
        {
            etageParent.Modules[pos] = new ModuleMoteur(mo.Nom, true);
        }
    }


    private Etage? TrouverEtage(Module module)
    {
        foreach (Etage e in Etages)
            foreach (Module m in e.Modules)
                if (m == module) return e;
        return null;
    }


    private void RelierTeleportations()
    {
        List<ModuleteleportationArrivee> arrivees = new List<ModuleteleportationArrivee>();

        // Parcourir une copie pour éviter la modification pendant l'énumération
        foreach (Etage e in Etages)
        {
            foreach (Module m in e.Modules.ToList())
            {
                if (m is ModuleteleportationDepart)
                {
                    ModuleteleportationArrivee arrivee = new ModuleteleportationArrivee($"Teleport-Arr-{e.Numero}");
                    arrivee.EtageParent = e; // on mémorise l'étage
                    e.AjouterModule(arrivee);
                    arrivees.Add(arrivee);
                }
            }
        }

        foreach (Etage e in Etages)
        {
            foreach (Module m in e.Modules)
            {
                if (m is ModuleteleportationDepart dep && arrivees.Count > 0)
                {
                    int nb = Math.Min(Aleatoire.Next(1, 4), arrivees.Count);
                    List<ModuleteleportationArrivee> disponibles = new List<ModuleteleportationArrivee>(arrivees);
                    for (int i = 0; i < nb; i++)
                    {
                        int idx = Aleatoire.Next(disponibles.Count);
                        dep.AjouterArrivee(disponibles[idx]);
                        disponibles.RemoveAt(idx);
                    }
                }
            }
        }
    }
}
