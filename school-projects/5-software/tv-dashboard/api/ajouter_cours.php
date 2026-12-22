<?php
//ajouter_cours.php
header('Access-Control-Allow-Origin: *'); //la on autorise le react a recupérer les données de l api 
header('Content-Type: application/json'); //dit au naviagteur que la réponse sera du JSON et evite le blocage de communication par le navigateur
require 'config.php'; // importe le fichier config.php qui permet la connexion a la bas de données



//On récupére les données envoyées par l'utilisateur
$matiere =$_POST['matiere'];
$enseignant = $_POST['enseignant'];
$salle = $_POST['salle'];
$groupe = $_POST['groupe'];
$heure_debut = $_POST['heure_debut'];
$heure_fin = $_POST['heure_fin'];
$jour_semaine = $_POST['jour_semaine'];
$date_cours   = $_POST['date_cours'];

//préparation de la requete préparé afin de l'insérer dasn la bdd

$requete ="INSERT INTO cours(matiere, enseignant, salle, groupe, heure_debut, heure_fin, jour_semaine, date_cours)
            VALUES (:matiere, :enseignant, :salle, :groupe, :heure_debut, :heure_fin, :jour_semaine, :date_cours)";



$resultat= $bdd ->prepare($requete);// // prépare la requete sql avant de lui donner des valeurs dans myssql


//execute la requete avec des vraie valeurs en associant le parametre sql avec sa variable php
//A gauche, le nom du parametre SQL( sans les :pk?)
//A droite, le nom de la variable php qui contient la valeurs a insérer dans la requete

$resultat ->execute(array(
    'matiere'     => $matiere,
    'enseignant'  => $enseignant,
    'salle'       => $salle,
    'groupe'      => $groupe,
    'heure_debut' => $heure_debut,
    'heure_fin'   => $heure_fin,
    'jour_semaine'=> $jour_semaine,
    'date_cours'   => $date_cours
));

// reponse pour l'utilisateur pour lui inddiquer que l insertion des nouveaux cours a été réalisé avec succes
$reponse =array(
    'message' => 'Cours ajoutee avec succes'
);


echo json_encode($reponse, JSON_UNESCAPED_UNICODE);//transforme le tableau associatif php en format json pour le navigateur

?>