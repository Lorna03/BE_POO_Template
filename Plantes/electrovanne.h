#pragma once
#include <Arduino.h>

class Electrovanne {
private:
    int broche;
    bool ouverte;
    bool niveauActif;     // HIGH = relais collé (la plupart des modules)
public:
    Electrovanne(int b, bool actifHaut = true)
        : broche(b), ouverte(false), niveauActif(actifHaut) {}

    void init() {
        pinMode(broche, OUTPUT);
        fermer();                         // sécurité : fermée au démarrage
    }
    void ouvrir() {
        digitalWrite(broche, niveauActif ? HIGH : LOW);
        ouverte = true;
    }
    void fermer() {
        digitalWrite(broche, niveauActif ? LOW : HIGH);
        ouverte = false;
    }
    bool estOuverte() const { return ouverte; }
};