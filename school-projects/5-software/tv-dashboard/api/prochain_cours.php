<?php 
//prochain_cours.php
header('Access-Control-Allow-Origin: *'); // On autorise React a recuperer les donnees de l API
header('Content-Type: application/json'); // On indique que la reponse sera du JSON
require 'config.php'; // Importe le fichier config.php qui permet la connexion a la base de donnees

date_default_timezone_set('Europe/Paris'); // On se regle sur le fuseau horaire sur la france

$jour = date("N"); // On récupe re le numéro de la semaine

$heure = date("H:i:s"); // Recupere l heure actuelle au format SQL

$date = date('Y-m-d'); 
//Requete sql qui permet de selectionner le prochain cours de la journéee
//
//J'améliore cette requete pour afficher le prochain cours pour chaucn des 4 groupes
//Pour chaque groupe on cherche l'heure du prochain cours, cela nous permet d'obtenir un tableau avec juste groupe|prochiane_heure

$sousRequete = "SELECT groupe, MIN(heure_debut) AS prochaine_heure
                FROM cours
                WHERE jour_semaine = $jour
                 AND (date_cours IS NULL OR date_cours ='$date')
                AND heure_debut > '$heure'
                GROUP BY groupe";

//ICI on va relier le tableau fournit par la sous requete avec la vraie table cours pour avoir des info ccomplete c est a dire la matiere,l'enseignant et la salle
//On utilise un inner Join par ce que on veut deulement afficher ce qui existe vraiment dans la bdd,SI un groupe n'a plus de cours
//la tv n affiche rien pour lui plutot que d'afficher une erreur sinon react peut recevoir un groupe avec des donnees vide (avec un JOIN Classique)
$jointure =  "INNER JOIN ($sousRequete) AS prochains
            ON c.groupe = prochains.groupe
            AND c.heure_debut = prochains.prochaine_heure
            AND c.jour_semaine = $jour";



//Requete principale qui inclus la sous-reuete et la jointure et dont le but est de sélectionenr le prochain cours pour chacun des 4 groupes
//L'alias AS c est obligatoire ici  car la table cours apparait 2 fois dans la requete.1 fois dans la sous requete et 1 fois dan sla requete principale
//Sans l alias MySQL ne saurait pas de quel "cours" on parle  dans le ON au niveau de la jointure ce qui nous donnerai un bug
//On ordi=onne par c.groupe ASC, on trie par groupe 1,2,3,4 pour que react recoive les donnees dans le bon ordre
$requeteProchainCours = "SELECT c.*
                        FROM cours AS c
                        $jointure
                        ORDER BY c.groupe ASC";



$resultatProchainCours =$bdd->query($requeteProchainCours);//on envoie la requete sql a MySQL

$prochainCours = $resultatProchainCours->fetchAll(PDO::FETCH_ASSOC);// On récupère les resultats de la requete 

if (empty($prochainCours)) {
    echo json_encode(['message' => 'Aucun cours à venir aujourd\'hui']);
    exit;
}

echo json_encode($prochainCours, JSON_UNESCAPED_UNICODE);//Transforme le résultat php en tableau json




//Test avec quelque cours : OK
//Test avec des "données Test": ?

?>