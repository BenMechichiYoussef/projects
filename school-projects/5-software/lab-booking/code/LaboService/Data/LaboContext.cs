using LaboService.Models;
using Microsoft.EntityFrameworkCore;

namespace LaboService.Data;

public class LaboContext : DbContext
{
    public DbSet<Experience> Experiences => Set<Experience>();
    public DbSet<Creneau> Creneaux => Set<Creneau>();
    public DbSet<Participant> Participants => Set<Participant>();
    public DbSet<Inscription> Inscriptions => Set<Inscription>();

    protected override void OnConfiguring(DbContextOptionsBuilder optionsBuilder)
    {
        optionsBuilder.UseSqlite("Data Source=data.sqlite");
    }
}
