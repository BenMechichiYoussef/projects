<?php
//annonce.php
header('Access-Control-Allow-Origin: *');
header('Content-Type: application/json');
require 'config.php';

date_default_timezone_set('Europe/Paris'); // on se met sur le fuseaux horaire parisien 

$date = date('Y-m-d H:i:s');

//Modif de la requete 
$requete = "SELECT *  
            FROM annonce
            WHERE actif = 1
            AND (Date_debut IS NULL OR Date_debut <= '$date')
            AND (Date_fin IS NULL OR Date_fin >= '$date')
            ORDER BY ordre";

$resultat = $bdd->query($requete);

$annonces = $resultat->fetchAll(PDO::FETCH_ASSOC);

echo json_encode($annonces, JSON_UNESCAPED_UNICODE);

?>
