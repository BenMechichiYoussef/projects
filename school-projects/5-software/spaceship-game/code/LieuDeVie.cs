public class LieuDeVie:Etage
{
    
    public LieuDeVie(int numero) : base (numero,"Lieu de vie")
    {
        
    }

    public override void Afficher()
    {
        
        Console.WriteLine(ToString());
        foreach(var m in Modules)
        {
            Console.WriteLine("-" + m.ToString());
        }
    }

}   