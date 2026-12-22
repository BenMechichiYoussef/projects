-- phpMyAdmin SQL Dump
-- version 5.2.1
-- https://www.phpmyadmin.net/
--
-- Hôte : 127.0.0.1
-- Généré le : mar. 12 mai 2026 à 17:57
-- Version du serveur : 10.4.32-MariaDB
-- Version de PHP : 8.2.12

SET SQL_MODE = "NO_AUTO_VALUE_ON_ZERO";
START TRANSACTION;
SET time_zone = "+00:00";


/*!40101 SET @OLD_CHARACTER_SET_CLIENT=@@CHARACTER_SET_CLIENT */;
/*!40101 SET @OLD_CHARACTER_SET_RESULTS=@@CHARACTER_SET_RESULTS */;
/*!40101 SET @OLD_COLLATION_CONNECTION=@@COLLATION_CONNECTION */;
/*!40101 SET NAMES utf8mb4 */;

--
-- Base de données : `tv`
--

-- --------------------------------------------------------

--
-- Structure de la table `admin`
--

CREATE TABLE `admin` (
  `id` int(11) NOT NULL,
  `utilisateurs` varchar(100) NOT NULL,
  `mot_de_passe` varchar(255) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- --------------------------------------------------------

--
-- Structure de la table `annonce`
--

CREATE TABLE `annonce` (
  `id` int(11) NOT NULL,
  `titre` varchar(255) NOT NULL,
  `contenue` text DEFAULT NULL,
  `Date_debut` datetime DEFAULT NULL,
  `Date_fin` datetime DEFAULT NULL,
  `actif` tinyint(4) DEFAULT 1,
  `ordre` tinyint(4) NOT NULL DEFAULT 0,
  `image_url` varchar(500) DEFAULT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

--
-- Déchargement des données de la table `annonce`
--

INSERT INTO `annonce` (`id`, `titre`, `contenue`, `Date_debut`, `Date_fin`, `actif`, `ordre`, `image_url`) VALUES
(5, 'Bienvenue a lENSC', 'Bonne journee a tous !', NULL, NULL, 1, 1, ''),
(6, 'Evenement sportif', 'Tournoi de foot vendredi 16h', NULL, NULL, 1, 2, ''),
(7, 'Reunion BDE', 'Salle A101 jeudi a 12h', NULL, NULL, 1, 3, ''),
(10, 'Eval', 'Electromagnétisme 18/05/26', NULL, NULL, 1, 0, '');

-- --------------------------------------------------------

--
-- Structure de la table `cours`
--

CREATE TABLE `cours` (
  `id` int(11) NOT NULL,
  `matiere` varchar(255) NOT NULL,
  `enseignant` varchar(255) NOT NULL,
  `salle` varchar(50) NOT NULL,
  `groupe` varchar(100) NOT NULL,
  `heure_debut` time NOT NULL,
  `heure_fin` time NOT NULL,
  `jour_semaine` tinyint(4) NOT NULL,
  `date_cours` date DEFAULT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

--
-- Déchargement des données de la table `cours`
--

INSERT INTO `cours` (`id`, `matiere`, `enseignant`, `salle`, `groupe`, `heure_debut`, `heure_fin`, `jour_semaine`, `date_cours`) VALUES
(1, 'Communication Web', 'M. Durand', 'S.112', '1', '08:00:00', '09:20:00', 2, '2026-05-12'),
(2, 'Algorithmique', 'M. Penser', 'Amphi A', '2', '08:00:00', '09:20:00', 2, '2026-05-12'),
(3, 'Sport', 'M. Tesla', 'Gym', '3', '09:30:00', '10:50:00', 2, '2026-05-12'),
(4, 'Réseaux', 'Mme. Lovelace', 'S.108', '4', '09:30:00', '10:50:00', 2, '2026-05-12'),
(5, 'Anglais', 'Mme. British', 'C.205', '1', '11:00:00', '12:20:00', 2, '2026-05-12'),
(6, 'Statistiques', 'M. Gauss', 'S.105', '3', '11:00:00', '12:20:00', 2, '2026-05-12'),
(7, 'Réseaux', 'M. Turing', 'S.108', '2', '14:00:00', '15:20:00', 2, '2026-05-12'),
(8, 'Communication Web', 'M. Durand', 'S.112', '4', '15:30:00', '16:50:00', 2, '2026-05-12'),
(9, 'Mathématiques', 'M. Cauchy', 'B.101', '1', '17:00:00', '18:20:00', 2, '2026-05-12'),
(10, 'Mathématiques', 'M. Cauchy', 'B.101', '1', '08:00:00', '09:20:00', 3, '2026-05-13'),
(11, 'Algorithmique', 'M. Penser', 'Amphi A', '2', '08:00:00', '09:20:00', 3, '2026-05-13'),
(12, 'Réseaux', 'Mme. Lovelace', 'S.108', '3', '09:30:00', '10:50:00', 3, '2026-05-13'),
(13, 'Sport', 'M. Tesla', 'Gym', '4', '09:30:00', '10:50:00', 3, '2026-05-13'),
(14, 'Communication Web', 'M. Durand', 'S.112', '2', '11:00:00', '12:20:00', 3, '2026-05-13'),
(15, 'Anglais', 'Mme. British', 'C.205', '4', '14:00:00', '15:20:00', 3, '2026-05-13'),
(16, 'Statistiques', 'M. Gauss', 'S.105', '1', '15:30:00', '16:50:00', 3, '2026-05-13'),
(17, 'Algorithmique', 'M. Penser', 'Amphi A', '3', '17:00:00', '18:20:00', 3, '2026-05-13'),
(18, 'Sport', 'M. Tesla', 'Gym', '1', '08:00:00', '09:20:00', 4, '2026-05-14'),
(19, 'Anglais', 'Mme. British', 'C.205', '2', '08:00:00', '09:20:00', 4, '2026-05-14'),
(20, 'Mathématiques', 'M. Cauchy', 'B.101', '3', '09:30:00', '10:50:00', 4, '2026-05-14'),
(21, 'Communication Web', 'M. Durand', 'S.112', '4', '09:30:00', '10:50:00', 4, '2026-05-14'),
(22, 'Réseaux', 'Mme. Lovelace', 'S.108', '1', '11:00:00', '12:20:00', 4, '2026-05-14'),
(23, 'Statistiques', 'M. Gauss', 'S.105', '2', '14:00:00', '15:20:00', 4, '2026-05-14'),
(24, 'Sport', 'M. Tesla', 'Gym', '4', '15:30:00', '16:50:00', 4, '2026-05-14'),
(25, 'Anglais', 'Mme. British', 'C.205', '3', '17:00:00', '18:20:00', 4, '2026-05-14'),
(26, 'Statistiques', 'M. Gauss', 'S.105', '1', '08:00:00', '09:20:00', 5, '2026-05-15'),
(27, 'Communication Web', 'M. Durand', 'S.112', '2', '08:00:00', '09:20:00', 5, '2026-05-15'),
(28, 'Algorithmique', 'M. Penser', 'Amphi A', '3', '09:30:00', '10:50:00', 5, '2026-05-15'),
(29, 'Mathématiques', 'M. Cauchy', 'B.101', '4', '09:30:00', '10:50:00', 5, '2026-05-15'),
(30, 'Sport', 'M. Tesla', 'Gym', '2', '11:00:00', '12:20:00', 5, '2026-05-15'),
(31, 'Réseaux', 'Mme. Lovelace', 'S.108', '1', '14:00:00', '15:20:00', 5, '2026-05-15'),
(32, 'Anglais', 'Mme. British', 'C.205', '4', '15:30:00', '16:50:00', 5, '2026-05-15'),
(33, 'Communication Web', 'M. Durand', 'S.112', '3', '17:00:00', '18:20:00', 5, '2026-05-15'),
(34, 'Anglais', 'Mme. British', 'C.205', '1', '08:00:00', '09:20:00', 1, '2026-05-18'),
(35, 'Réseaux', 'M. Turing', 'S.108', '2', '08:00:00', '09:20:00', 1, '2026-05-18'),
(36, 'Communication Web', 'M. Durand', 'S.112', '3', '09:30:00', '10:50:00', 1, '2026-05-18'),
(37, 'Algorithmique', 'M. Penser', 'Amphi A', '4', '09:30:00', '10:50:00', 1, '2026-05-18'),
(38, 'Mathématiques', 'M. Cauchy', 'B.101', '2', '11:00:00', '12:20:00', 1, '2026-05-18'),
(39, 'Sport', 'M. Tesla', 'Gym', '1', '14:00:00', '15:20:00', 1, '2026-05-18'),
(40, 'Statistiques', 'M. Gauss', 'S.105', '3', '15:30:00', '16:50:00', 1, '2026-05-18'),
(41, 'Réseaux', 'Mme. Lovelace', 'S.108', '4', '17:00:00', '18:20:00', 1, '2026-05-18'),
(42, 'Statistiques', 'M. Gauss', 'S.105', '2', '08:00:00', '09:20:00', 2, '2026-05-19'),
(43, 'Sport', 'M. Tesla', 'Gym', '1', '08:00:00', '09:20:00', 2, '2026-05-19'),
(44, 'Algorithmique', 'M. Penser', 'Amphi A', '3', '09:30:00', '10:50:00', 2, '2026-05-19'),
(45, 'Mathématiques', 'M. Cauchy', 'B.101', '4', '09:30:00', '10:50:00', 2, '2026-05-19'),
(46, 'Réseaux', 'Mme. Lovelace', 'S.108', '1', '11:00:00', '12:20:00', 2, '2026-05-19'),
(47, 'Communication Web', 'M. Durand', 'S.112', '3', '14:00:00', '15:20:00', 2, '2026-05-19'),
(48, 'Anglais', 'Mme. British', 'C.205', '2', '15:30:00', '16:50:00', 2, '2026-05-19'),
(49, 'Algorithmique', 'M. Penser', 'Amphi A', '4', '17:00:00', '18:20:00', 2, '2026-05-19'),
(50, 'Physique', 'Mme. Curie', 'S103', '4', '18:30:00', '19:20:00', 2, '2026-05-12');

--
-- Index pour les tables déchargées
--

--
-- Index pour la table `admin`
--
ALTER TABLE `admin`
  ADD PRIMARY KEY (`id`),
  ADD UNIQUE KEY `utilisateurs` (`utilisateurs`);

--
-- Index pour la table `annonce`
--
ALTER TABLE `annonce`
  ADD PRIMARY KEY (`id`);

--
-- Index pour la table `cours`
--
ALTER TABLE `cours`
  ADD PRIMARY KEY (`id`);

--
-- AUTO_INCREMENT pour les tables déchargées
--

--
-- AUTO_INCREMENT pour la table `admin`
--
ALTER TABLE `admin`
  MODIFY `id` int(11) NOT NULL AUTO_INCREMENT;

--
-- AUTO_INCREMENT pour la table `annonce`
--
ALTER TABLE `annonce`
  MODIFY `id` int(11) NOT NULL AUTO_INCREMENT, AUTO_INCREMENT=11;

--
-- AUTO_INCREMENT pour la table `cours`
--
ALTER TABLE `cours`
  MODIFY `id` int(11) NOT NULL AUTO_INCREMENT, AUTO_INCREMENT=51;
COMMIT;

/*!40101 SET CHARACTER_SET_CLIENT=@OLD_CHARACTER_SET_CLIENT */;
/*!40101 SET CHARACTER_SET_RESULTS=@OLD_CHARACTER_SET_RESULTS */;
/*!40101 SET COLLATION_CONNECTION=@OLD_COLLATION_CONNECTION */;
