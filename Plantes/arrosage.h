#pragma once
#include <Arduino.h>
#include "Electrovanne.h"

class Arrosage {
public:
    enum Etat { ATTENTE, ARROSAGE };

private:
    Electrovanne &vanne;
    Etat etat;
    unsigned long delaiMs;        // délai entre deux arrosages
    unsigned long dureeMs;        // durée d'ouverture (3 s)
    unsigned long debut;          // début de la phase en cours

public:
    Arrosage(Electrovanne &v, unsigned long delai, unsigned long duree = 3000)
        : vanne(v), etat(ATTENTE), delaiMs(delai), dureeMs(duree), debut(0) {}

    void demarrer() {                     // à appeler dans setup()
        etat = ATTENTE;
        debut = millis();
        vanne.fermer();
    }

    void setDelai(unsigned long ms) { delaiMs = ms; }
    unsigned long getDelai() const { return delaiMs; }

    //mise à jour du délai pour l'arrosage
    void mettreAJour() {
        unsigned long maintenant = millis();

        if (etat == ATTENTE) {
            if (maintenant - debut >= delaiMs) {      // délai terminé
                vanne.ouvrir();
                etat = ARROSAGE;
                debut = maintenant;
            }
        } else {                                      // ARROSAGE
            if (maintenant - debut >= dureeMs) {      // 3 s écoulées
                vanne.fermer();
                etat = ATTENTE;
                debut = maintenant;                   // RESET du délai
            }
        }
    }

    // arrosage manuel immédiat (bonus : tactile)
    void forcer() {
        vanne.ouvrir();
        etat = ARROSAGE;
        debut = millis();
    }

    Etat getEtat() const { return etat; }

    // secondes restantes avant le prochain arrosage (0 pendant l'arrosage)
    unsigned long secondesRestantes() const {
        if (etat == ARROSAGE) return 0;
        unsigned long ecoule = millis() - debut;
        return ecoule >= delaiMs ? 0 : (delaiMs - ecoule) / 1000;
    }
};