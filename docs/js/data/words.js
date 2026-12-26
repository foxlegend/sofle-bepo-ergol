// SPDX-License-Identifier: GPL-2.0-or-later
// The words of the exercises and games, in the three languages of a developer's day.

/** Splits a text into words. */
const words = (text) => text.trim().split(/\s+/);

/** Words by language: French, English, and the vocabulary of code. */
export const WORDS = {
  fr: words(`
    le la les un une de des du et est en que qui dans pour pas sur se ce il elle on ne plus par avec tout
    faire son sa ses mais comme ou si leur bien être deux même aussi autre très peu sans sous entre vers chez
    donc car ni après avant encore toujours jamais rien trop moins assez ici là quand où dont chaque nuit rue
    sel terre rester statue insister entrer sentir tenir reine santé train triste nature entrant restant
    ustensile tartine sieste assiette intense sirène arrêt rituel usine reste rares trente titre tisser
    serrure assurer attentes entretien rire sis tas nette raisin satin sauter tireur ordre colère sortie école
    olive lundi solide couleur soleil cloison dossier dentelle local sucre recette route doute coude docile
    détour colline salon cours corde lecture culture ailleurs adulte code outil court accord secret décider
    réduire matin gomme programme mémoire important page groupe champ rapide place image chose huit homme
    pomme chemin prochain gauche magie plage pluie parapluie moment empreinte méthode réponse équipe problème
    question réunion compte élève été idée début père mère frère près forêt fenêtre tête bête âme gâteau
    château déjà voilà façon leçon garçon reçu français hôtel côté bientôt île maître naître goût août cœur
    sœur œuvre fleur affaire féminin famille effort café officier typique système style rythme stylo voyage
    payer yeux wagon web vivre avoir savoir vraiment avril neuve livre venir bleu bonjour bouton objet nombre
    bébé tableau bureau jour jeune jardin projet quatre quinze kilo kiosque ski exemple taxi texte examen zéro
    douze gazon horizon seize rejoindre fixer
  `),
  en: words(`
    the and that have for not with you this but his from they say her she will one all would there their what
    out about who get which when make can like time just him know take into your some could them see other
    than then now look only come its over think also back after use two how our work first well way even new
    want because any these give day most rest iris test nurse assert issue taste insert interest instant
    easier artist return tree street arise near train entire sister nest stain older cloud local tool detail
    record double include control color close list load detailed source order solid called decide people group
    program right light might phone graph change page image great though through enough much more simple map
    push help human family every very why where while view value five buffer before below above between never
    brown window few follow offer yellow different away keep key quick question quite object join project
    example next text zero size maybe job queue fix index block really should world number another against
    during without however something thing always often still write review wrong wait week whole power flow
    show low known grow
  `),
  dev: words(`
    true return insert trait set iterator test assert state instance strait unset cursor loader model decoder
    record node console reducer closure collection cluster constructor socket route graph prompt promise map
    push program debug merge commit component compiler parameter argument import page heap hash function
    buffer overflow query variable value review workflow browser verify deploy key binary boolean type byte
    array body view driver object json index proxy regex mock async await jest kernel makefile queue request
    exit exception max size lazy zip class const export default string number switch while throw catch
    interface public private static void null undefined yield lambda module package release branch rebase
    checkout schema server client endpoint token cache thread worker docker backend frontend refactor
  `),
};
