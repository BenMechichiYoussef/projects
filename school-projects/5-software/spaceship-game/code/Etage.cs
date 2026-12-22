public abstract class Etage
{


    public int Numero { get; protected set; }
    public string Nom { get; protected set; }

    public List<Module> Modules { get; protected set; }

    protected Etage(int numero, string nom)
    {

        Numero = numero;
        Nom = nom;
        Modules = new List<Module>();

    }

    public void AjouterModule(Module module)
    {
        Modules.Add(module);
    }

    public abstract void Afficher();
    public override string ToString()
    {
        return $"Étage {Numero} - {Nom}";
    }
}

