#include <Arduino.h>
#include <Wire.h>
#include <rgb_lcd.h>
#include <Adafruit_SHT31.h>
#include <string>
#include <vector>
#include "Plante.h"
#include "Electrovanne.h"
#include "Arrosage.h"

const int PIN_VANNE = D6;           // adapte au port utilisé

Electrovanne vanne(PIN_VANNE);      // relais actif à état haut
Arrosage arrosage(vanne, 20000);    // démo : délai de 20 s (ex. 86400000 = 24 h)

// ---------- Broches ----------
const int PIN_BOUTON = D5;          // adapte au port Grove utilisé

// ---------- Objets ----------
rgb_lcd lcd;                        // écran d'affichage LCD
Adafruit_SHT31 sht31;               // capteur température et humidité

std::vector<Plante*> plantes;
size_t courante = 0;                //variable permettant d'incrémenter le changement de type de plante

// ---------- Mesures ----------
float temperature = 0, humidite = 0, lumiere = 0;
unsigned long dernierMesure = 0;

// Lumière : brut (0..1023) = tension du capteur transformée en lux (0..3300) par interpolation.
// (doigt sur le capteur = 0 lux, lumière de la pièce = 3300 lux).
float lireLux() {
    long somme = 0;
    for (int i = 0; i < 10; i++) {
        somme += analogRead(A0);
        delay(2);
    }
    float brut = somme / 10.0f;

    const float TABLE[][2] = {
    {   0,    0 },
    { 180,  100 },    // ombre (doigt sur le capteur)
    { 300,  500 },
    { 600, 1500 },
    { 900, 2800 },
    {1000, 3300 }     // lumière ambiante (saturation à ~1024)
    };
    const int N = sizeof(TABLE) / sizeof(TABLE[0]);

    if (brut <= TABLE[0][0])   return TABLE[0][1];
    if (brut >= TABLE[N-1][0]) return TABLE[N-1][1];

    for (int i = 0; i < N - 1; i++) {
        if (brut <= TABLE[i+1][0]) {
            float f = (brut - TABLE[i][0]) / (TABLE[i+1][0] - TABLE[i][0]);
            return TABLE[i][1] + f * (TABLE[i+1][1] - TABLE[i][1]);
        }
    }
    return TABLE[N-1][1];
}

//Lecture des capteurs de température, humidité et lumière
void lireCapteurs() {
    float t = sht31.readTemperature();
    float h = sht31.readHumidity();
    if (!isnan(t)) temperature = t;      // on ignore une lecture ratée (lecture qui n'est pas un nombre)
    if (!isnan(h)) humidite = h;
    lumiere = lireLux();

    //affichage des données de paramètres
    Serial.print("T=");      Serial.print(temperature); 
    Serial.print(" H=");     Serial.print(humidite);
    Serial.print(" L=");     Serial.print(lumiere);
    Serial.print(" brut=");  Serial.println(analogRead(A0));   // pour calibrer
}

// Détecte un appui (front montant) avec anti-rebond
bool boutonAppuye() {
    static bool ancien = false;
    static unsigned long dernierChgt = 0;

    bool actuel = digitalRead(PIN_BOUTON) == HIGH;
    bool appui = false;

    if (actuel && !ancien && millis() - dernierChgt > 200) {
        appui = true;
        dernierChgt = millis();
    }
    ancien = actuel;
    return appui;
}

//Affichage sur écran LCD de tous les paramètres avec changement d'écran dynamique
void afficher(const std::vector<std::string> &pb) {
    static size_t indexPb = 0;
    static unsigned long dernierPb = 0;

    // ligne 1 : nom de la plante + température
    lcd.setCursor(0, 0);
    lcd.print(plantes[courante]->getNom().c_str());
    lcd.print(" ");
    lcd.print(temperature, 1);
    lcd.print("C    ");

    // ligne 2 : diagnostic (alterne si plusieurs problèmes)
    lcd.setCursor(0, 1);
    if (pb.empty()) {
        lcd.setRGB(0, 255, 0);
        lcd.print("Tout va bien    ");
        indexPb = 0;
    } else {
        lcd.setRGB(255, 80, 0);
        if (millis() - dernierPb > 2000) {
            dernierPb = millis();
            indexPb = (indexPb + 1) % pb.size();
        }
        if (indexPb >= pb.size()) indexPb = 0;
        lcd.print("                ");
        lcd.setCursor(0, 1);
        lcd.print(pb[indexPb].c_str());
    }
    lcd.setCursor(0, 0);
    if (arrosage.getEtat() == Arrosage::ARROSAGE) {
    lcd.print("ARROSAGE...     ");
    } else {
    lcd.print(plantes[courante]->getNom().c_str());
    lcd.print(" ");
    lcd.print(arrosage.secondesRestantes());
    lcd.print("s    ");
}
}

void setup() {
    Serial.begin(74880);
    pinMode(PIN_BOUTON, INPUT);

    lcd.begin(16, 2);

    if (!sht31.begin(0x44)) {            // essaie 0x45 (adresse de base donnée pour le SHT31) si "SHT31 absent"
        lcd.print("SHT31 absent");
        while (true) delay(1000);
    }
    

    plantes.push_back(new Cactus());
    plantes.push_back(new Fougere());
    plantes.push_back(new Orchidee());
    plantes.push_back(new Basilic());

    vanne.init();
    arrosage.setDelai(plantes[courante]->getDelaiArrosage());
    arrosage.demarrer();

    lireCapteurs();
}

void loop() {
    if (boutonAppuye()) {
        courante = (courante + 1) % plantes.size();
        arrosage.setDelai(plantes[courante]->getDelaiArrosage());
        arrosage.demarrer();
        lcd.clear();
    }

    if (millis() - dernierMesure > 1000) {
        dernierMesure = millis();
        lireCapteurs();
    }

    arrosage.mettreAJour();
    afficher(plantes[courante]->verifier(temperature, humidite, lumiere));
    delay(50);
}