public class SalleMachine : Etage
{

    public SalleMachine(int numero) : base(numero, "Salle Machine")
    {
    }

    public override void Afficher()
    {
        Console.WriteLine(ToString());
        foreach (var m in Modules)
        {
            Console.WriteLine("-" + m.ToString());
        }
    }
}