public class PostePilotage:Etage
{
    
    public bool DestinationFinale {get;private set;}

    public PostePilotage(int numero) : base (numero,"Poste de pilotage")
    {
        
        DestinationFinale= true; // le poste de pilotage sera tjrs la destinations finale 
    } 

    
    public override void Afficher()
    {
        
        Console.WriteLine("DESTINATION FINALE /TROUVER LA CLE ET REVENER ICI");
        Console.WriteLine(ToString());
        foreach(var m in Modules)
        {
            Console.WriteLine("-" + m.ToString());
        }
    }
    
    }



