<?php
//cours.php
header('Access-Control-Allow-Origin: *'); //la on autorise le react a recupérer les données de l api 
header('Content-Type: application/json'); //dit au naviagteur que la réponse sera du JSON et evite le blocage de communication par le navigateur
require 'config.php'; // importe le fichier config.php qui permet la connexion a la bas de données


date_default_timezone_set('Europe/Paris'); // régle le fuseau  horaire sur la France et permet a l API d avoir acces a l heure actuelle

$jour = date('N'); // on demande quel est le chiffre du jour de la semaine pour s en servir avec la table cours et la colonne jour_semaine

$heure = date('H:i:s'); // on récupère l heure de la semaine (meme format que dans la base sql: time)

$date  = date('Y-m-d');

//Requete SQL afin de sélectionenr les cours actuels que l'on ordonne par heure de début

//On améliore la requete pour afficher le cours actuels pour tous les groupes 
$requeteCoursActuels = "SELECT *
            FROM cours
            WHERE jour_semaine =$jour
            AND heure_debut <= '$heure'
            AND heure_fin >= '$heure'
            AND (date_cours IS NULL OR date_cours ='$date')
            ORDER BY heure_debut ASC, groupe ASC
            ";


$resultatCoursActuels =$bdd->query($requeteCoursActuels);// Ici le Php envoie la requete SQL a mySQL,On Stocke le résultat dans $resultat

$coursActuels =$resultatCoursActuels->fetchAll(PDO::FETCH_ASSOC);//On récupére tous les résulatt dans un tableau associatif  avec fetchAll() et PDO::FETCH_ASSOC et chaque colonne SQL devient une cle du tableau

// On envoie la réponse au navigateur(coté client).
//react recevra un tableau avec les 4 groupes et affichera chacun séparément
echo json_encode($coursActuels, JSON_UNESCAPED_UNICODE);// On transforme le tableau php en tableau json


//Test avec quelque données
//Test validé
//Amélioration de la requete pour prendre en compte le cours actuels  des 4 groupes actuels


?>