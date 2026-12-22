public class ModuleCouchette : Module
{
    public bool ContientCle{get; private set;}
    private bool ZinzinPresent;

    public ModuleCouchette(string nom, bool contientCle, bool zinzinPresent) : base(nom)
    {
        ContientCle = contientCle;
        ZinzinPresent = zinzinPresent;
    }

    public override void Interagir(Joueur joueur)
    {
        MarquerVisite();
        if (ContientCle && !joueur.APrisLaCle)
        {
            Console.WriteLine("Vous trouvez la clé! Vous la ramassez!");
            joueur.APrisLaCle = true;
            ContientCle = false;
        }
        else if (ZinzinPresent)
        {
            Console.WriteLine("Un Zinzin dort ici... ne le réveille pas!");
        }
        else
        {
            Console.WriteLine("La couchette est vide.");
        }
    }
}