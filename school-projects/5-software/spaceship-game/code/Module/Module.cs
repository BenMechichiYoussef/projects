public abstract class Module
{
    public string Nom { get; protected set; }
    public virtual bool ContientLaCle { get; protected set; }
    public bool AEteVisite { get; protected set; }

    // Constructeur avec 3 arguments (nom, contientLaCle, aEteVisite)
    public Module(string nom)
    {
        Nom = nom;
        ContientLaCle = false;
        AEteVisite = false;
    }

    public abstract void Interagir(Joueur joueur);

    public void MarquerVisite()
    {
        AEteVisite = true;
    }

    public override string ToString()
    {
        string visite = AEteVisite ? " [visité]" : "";
        return $"Module : {Nom}{visite}";
    }
}
