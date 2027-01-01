# Essai sur route à Azuria Bay

Cette fiche propose une recette en jeu. Les tests de simulation couvrent les règles de conduite et de poursuite. La qualité des raccordements, la lisibilité des feux et la fluidité demandent une vérification à l’écran.

## Promenade et centre-ville

1. Lance une balade depuis la carrière. Suis une voiture du boulevard Gambetta vers la rue de France. Elle doit suivre sa voie dans le virage, y compris si elle freine.
2. Observe les feux près du Negresco et du Palais de la Méditerranée. Vérifie que le premier véhicule s’arrête avant le passage piéton et que la file repart au vert.
3. Vérifie les deux axes pendant 28 secondes. Chaque axe reçoit dix secondes de vert, trois secondes d’orange puis une seconde de rouge commun avant le vert de l’autre axe.
4. De nuit sous la pluie, contrôle que les marquages suivent les reflets du bitume. En course sur tracé, les feux passent à l’orange clignotant.

## A8 et police

Rejoins l’A8 par le nord, puis roule vers le tunnel de Bayview. Vérifie les deux voies dans chaque sens, les écarts de vitesse et les apparitions à distance. Lorsqu’une voiture rapide rattrape un véhicule lent sur la voie de droite, elle allume son clignotant gauche avant de se déporter, dépasse puis se rabat à droite. Si tu arrives vite dans la voie de gauche pendant l’annonce, elle annule son dépassement et reste dans sa voie. Le mode libre du menu avec moto prêtée permet de regarder le trafic sans déclencher de poursuite.

Pour tester la police, utilise la balade en carrière. Maintiens environ 120 km/h en ville ou 175 km/h sur autoroute pendant au moins trois secondes. L’arrivée de la première patrouille demande un emplacement dégagé sur ton trajet récent. Pendant la poursuite, surveille l’indicateur sous le chronomètre.

| Niveau | Renfort possible | Distance à dépasser pour lancer l’évasion |
| --- | --- | --- |
| 1 | Première patrouille | 135 m |
| 2 | Après 14 s de poursuite | 150 m |
| 3 | Après 28 s de poursuite | 165 m |

Les renforts dépendent de la vitesse, du contact et de la place disponible. Garde tes distances avec la moto de police la plus proche pendant cinq secondes pour t’échapper, ou coupe la ligne de vue derrière un pâté d’immeubles ou dans un tunnel (l’indicateur passe à **HORS DE VUE**). Si une patrouille reprend le contact visuel, la jauge redescend. Après une chute, la distance affichée et l’interpellation se rapportent au pilote au sol plutôt qu’à la moto glissée plus loin. Une interpellation termine un Sprint ou un Circuit. En balade, elle met fin à la poursuite sans retirer d’argent.

## Rivaux

Compare le premier Sprint avec les épreuves du dernier chapitre. La préparation dépend de la mission et du gang. Pendant un Drag, observe Diesel lorsque la voie se libère. En balade, défie un motard sur une ligne droite pour vérifier son usage du NOS en duel.

## Fluidité

Sur le même Mac, compare les temps GPU et les images produits par `bash tools/graphics_check.sh` avant et après le changement. Ce parcours automatisé emprunte le tracé de course. Complète-le en balade réelle dans le centre, de nuit sous la pluie, avec une poursuite de niveau 3. Observe la cadence et la résolution interne ensemble.

## Essai des cinq motos de série

En balade, compare les motos sans préparation ni NOS sur la même ligne droite. Au garage, donne un coup de gaz. Les courbes relatives indiquent la forme du couple et de la puissance selon le régime, avant transmission et limite d’adhérence.

| Moto | À essayer |
| --- | --- |
| BACKTALK 900 | Dosage progressif à mi-régime en sortie de courbe |
| ICEPICK 1000 | Longue première et poussée à haut régime, puis rétrogradage pour relancer |
| HEARSE 1800 | Reprise en troisième à 80 km/h, frein moteur marqué et mise sur l’angle plus lente |
| SCAPEGOAT 700 | Mi-régime et reprise sur un accotement |
| NINETEEN 500 | Coup de gaz bref et changement d’angle rapide dans un enchaînement |

En boîte automatique, compare le passage de première en deuxième à faible ouverture puis à fond. En manuel, compare une reprise en troisième et en deuxième. En Drag, vérifie les fenêtres de passage au compteur et le décrochage du régime au changement de rapport.

## Azuria en mouvement

De nuit, longe les vitrines du centre puis arrête-toi face à la Grande Roue du jardin Albert 1er. Vérifie que le socle reste fixe et que les seize nacelles restent droites pendant un tour de 100 secondes. Au port, passe sous l’arche lumineuse et vérifie que les motos font face au rassemblement.

Sous la pluie, traverse la galerie Mathis dans les deux sens et tourne au croisement central. Compare la pluie, la visière, les vibrations et l’écho de chaque côté des entrées. Les rues parallèles doivent rester à découvert.

## Barrages en balade

En poursuite de niveau 3 depuis au moins 33 secondes au total, prends une longue ligne droite de l’A8 au-dessus de 108 km/h avec une patrouille à proximité. Un barrage de deux motos peut fermer la voie droite. L’alerte indique la distance et la file de gauche reste ouverte côté police. Surveille aussi le trafic civil. Un contact fait perdre de la vitesse une seule fois. Les motos du barrage ne peuvent pas déclencher une interpellation à elles seules.

## Sortie de virage et précision

En boîte automatique, stabilise la deuxième à mi-régime, coupe les gaz puis ouvre franchement. La moto doit reprendre sans passer brièvement en troisième. En manuel, vérifie que le choix du rapport reste le tien.

À 80 km/h, enchaîne deux virages opposés avec la Nineteen puis la Hearse. Compare la mise sur l’angle, le retour au centre et le changement de côté. À vitesse élevée sur l’A8, corrige ta ligne par petites touches du stick. En glisse au frein arrière, la caméra de poursuite doit garder la sortie du virage visible. Compare la fin du NOS en vue extérieure et au casque. Appuyer sur le NOS pendant un gros freinage avant doit conserver la bouteille.

## Frôlements en série

Sur une ligne droite dégagée, passe près d’une voiture à plus de 80 km/h avec au moins 65 km/h d’écart. Le compteur de série apparaît après avoir dépassé le pare-chocs, sans ralenti. Un second passage propre dans les trois secondes recharge le NOS à ×1,25. Chaque passage supplémentaire ajoute 0,25 jusqu’à ×2. Laisse la barre se vider puis recommence. Un contact avec une voiture ou une chute doit couper la série.

Vérifie le rappel de la touche de NOS près des bouteilles au clavier puis à la manette. Sur une manette compatible, compare une montée de rapport à pleine charge avec un rétrogradage. Les vibrations doivent disparaître quand leur intensité est réglée à zéro.

## Contre-braquage en drift

En troisième vers 100 km/h, entre dans une grande courbe avec un bref appui sur le frein arrière. À la manette, relâche le frein, garde environ deux tiers de gaz et ramène le stick d’un tiers du côté opposé. Au clavier, maintiens le frein arrière avec la flèche opposée pendant la correction. Le bonus **MAÎTRISE ×1,25** apparaît après 0,15 seconde de glisse contrôlée. Il augmente les points de la glisse pendant la correction.

Relâche le stick et les gaz pour redresser la moto ou pousse franchement le stick de l’autre côté pour changer de direction. La barre au-dessus du compteur indique le délai de 1,65 seconde disponible pour enchaîner avant validation des points. Une chute ou une remise en piste annule les points en attente.

## Pneus et freinage (sec et pluie)

Prends le même grand virage et la même zone de freinage à 100 km/h sur la Nineteen 500 puis l’Icepick 1000, en passant les pneus de série aux niveaux 2 puis 3 sans changer les freins. Le rayon de courbe doit se resserrer à chaque niveau et la distance d’arrêt diminuer légèrement sans égaler un kit freins niveau 3.

Passe ensuite en **Nuit Néon Pluvieuse** ou laisse tourner le **cycle 24h accéléré** pour observer une averse progressive (montée de pluie, brume, reflets et séchage lent de la chaussée après la fin des gouttes). Hors tunnel, la moto prend moins d’angle, élargit sa trajectoire et freine plus long ; les pneus 2 et 3 restent clairement perceptibles sous la pluie, et la galerie Mathis retrouve une visière dégagée et un freinage sec. En mode Drift, les pneus niveau 3 gardent une glisse contrôlable sans offrir de points gratuits par rapport à l’origine.

## Équilibre sur une roue

En jeu, compare la Nineteen et la Hearse sur une ligne droite. En deuxième, garde les gaz, tire brièvement l’embrayage puis relâche-le. Dose les gaz et utilise le frein arrière pour ramener la roue avant vers le sol. Recommence avec un bras oscillant allongé pour vérifier que la moto lève moins.

Pour lever la roue arrière, freine de l’avant à vitesse élevée sur une route sèche, puis relâche légèrement la gâchette. Observe le curseur au-dessus du compteur. Un angle stable dans la zone verte pendant 0,2 seconde multiplie la recharge NOS et les points de style de la figure par 1,5. Si le curseur passe au rouge, le bonus s’interrompt. Le frein arrière aide à rattraper une roue avant trop haute. Si la roue arrière monte trop, réduis le frein avant.
