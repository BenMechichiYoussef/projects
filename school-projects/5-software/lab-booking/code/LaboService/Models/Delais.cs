namespace LaboService.Models;

public static class Delais
{
    public static bool InscriptionAutorisee(DateOnly dateJour, DateOnly dateCreneau) =>
        dateJour < dateCreneau;

    public static bool AnnulationAutorisee(DateOnly dateJour, DateOnly dateCreneau) =>
        dateJour < dateCreneau;

    public static bool PointageAutorise(DateOnly dateJour, DateOnly dateCreneau) =>
        dateJour >= dateCreneau;
}
