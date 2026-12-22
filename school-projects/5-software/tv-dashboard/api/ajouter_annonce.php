<?php

header('Access-Control-Allow-Origin: *');//On autorise react a voir acces a cette api
header('Content-Type: application/json');//dit au naviagteur que la réponse sera du JSON et evite le blocage de communication par le navigateur
require 'config.php';//Import le fichier qui établit la connexion a la base de données tv.sql


//Ici on récupére les données envoyée par k'utilisateur qui remplit le formulaire react pour ajouter une annonce avec la methode POST
//On range ensuite ces valeurs dans des variables pour les insérer dasn la base de données tv.sql

$titre=$_POST['titre'];
$contenue=$_POST['contenue'];
$image_url =$_POST['image_url'];
$date_debut = !empty($_POST['date_debut']) ? $_POST['date_debut'] : null;
$date_fin   = !empty($_POST['date_fin'])   ? $_POST['date_fin']   : null;
$actif = $_POST['actif'];



//requete prépare permettant d 'injecter dans la base de donnée les valeurs rentrées par l'utilisateur
$requete ="INSERT INTO annonce(titre,contenue,image_url,date_debut,date_fin, actif)
            VALUES (:titre,:contenue,:image_url, :date_debut, :date_fin, :actif)";//les :titre, :contennue, :image_url pas des variables php mais aprametre de la requete préparée qui seront remplacé plus tard apr les vraies valeurs avec execute()

// Cela evite les erreurs si le texte contient des apostrophes et protege mieux la requete SQL des injections malveillantes.

$resultat =$bdd ->prepare($requete); // prépare la requete sql avant de lui donner des valeurs dans myssql

//execute la requete avec des vraie valeurs en associant le parametre sql avec sa variable php
//A gauche, le nom du parametre SQL( sans les :pk?)
//A droite, le nom de la variable php qui contient la valeurs a insérer dans la requete

$resultat->execute(array(
    'titre'      => $titre,
    'contenue'   => $contenue,
    'image_url'  => $image_url,
    'date_debut' => $date_debut,
    'date_fin'   => $date_fin,
    'actif'      => $actif
));

//reponse pour indiquer a l api que les donner en été inserer dans la bdd avec succes
$reponse =array(
    'message' => 'Annonce ajoutee avec succes'
);


echo json_encode($reponse, JSON_UNESCAPED_UNICODE);//transforme le tableau associatif php en format json pour le navigateur

//test avec date ok?>