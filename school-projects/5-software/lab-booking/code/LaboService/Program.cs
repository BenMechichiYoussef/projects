using LaboService;
using LaboService.Data;
using LaboService.Repositories;
using LaboService.Services;
using Scalar.AspNetCore;

if (args.Contains("--test-scenario"))
{
    var aujourdhui = DateOnly.FromDateTime(DateTime.Today);
    using var db = new LaboContext();
    Scenario.Executer(db, aujourdhui);
    return;
}

var builder = WebApplication.CreateBuilder(args);

builder.Services.AddControllers();
builder.Services.AddOpenApi();
builder.Services.AddDbContext<LaboContext>();

builder.Services.AddScoped<ILaboRepository, LaboRepository>();

builder.Services.AddScoped<ExperienceService>();
builder.Services.AddScoped<ParticipantService>();
builder.Services.AddScoped<InscriptionService>();
builder.Services.AddScoped<EligibiliteService>();

var app = builder.Build();

using (var scope = app.Services.CreateScope())
{
    var context = scope.ServiceProvider.GetRequiredService<LaboContext>();
    SeedData.Initialiser(context, DateOnly.FromDateTime(DateTime.Today));
}

app.MapOpenApi();
app.MapScalarApiReference();
app.MapControllers();
app.Run("http://localhost:5000");
