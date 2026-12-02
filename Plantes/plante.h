#pragma once
#include <string>
#include <vector>
#include "Intervalle.h"

class Plante {
protected:
    std::string nom;
    Intervalle temperature;   // °C
    Intervalle humidite;      // % (air)
    Intervalle lumiere;       // lux (échelle 0 à 3300)
    unsigned long delaiArrosageMs; //délais d'arrosage

public:
    Plante(const std::string &n, Intervalle t, Intervalle h, Intervalle l,
           unsigned long delaiMs)            
        : nom(n), temperature(t), humidite(h), lumiere(l), delaiArrosageMs(delaiMs) {}
    virtual ~Plante() {}

    const std::string &getNom() const { return nom; } //retourne le nom de la plante
    unsigned long getDelaiArrosage() const { return delaiArrosageMs; } //retourne le délais d'arrosage

    // renvoie la liste des problèmes (vide si tout va bien)
    std::vector<std::string> verifier(float t, float h, float l) const {
        std::vector<std::string> pb;

        int pt = temperature.position(t);
        if (pt < 0) pb.push_back("Trop froid");
        if (pt > 0) pb.push_back("Trop chaud");

        int ph = humidite.position(h);
        if (ph < 0) pb.push_back("Air trop sec");
        if (ph > 0) pb.push_back("Air trop humide");

        int pl = lumiere.position(l);
        if (pl < 0) pb.push_back("Manque lumiere");
        if (pl > 0) pb.push_back("Trop de lumiere");

        return pb;
    }
};

//                                      temperature         humidite            lumiere (lux)      arrosage
class Cactus : public Plante {
public:
    Cactus()   : Plante("Cactus",   Intervalle(25, 35), Intervalle(10, 40), Intervalle(2500, 3400), 40000) {}
};

class Fougere : public Plante {
public:
    Fougere()  : Plante("Fougere",  Intervalle(15, 25), Intervalle(60, 90), Intervalle(200, 2000),10000)  {}
};

class Orchidee : public Plante {
public:
    Orchidee() : Plante("Orchidee", Intervalle(18, 28), Intervalle(50, 80), Intervalle(500, 2500),20000)  {}
};

class Basilic : public Plante {
public:
    Basilic()  : Plante("Basilic",  Intervalle(18, 30), Intervalle(40, 60), Intervalle(1500, 3400),15000) {}
};