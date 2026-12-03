/* Scene aquatique 45 s. G : decompte 10 s puis GO. X : arret.
 * Moniteur serie 9600 bauds. Mega, TB6600 1/8, WS2812B 150 LED.
 * Placer le stepper a son depart mecanique avant la mise sous tension.
 * Origine logicielle seulement. Aucun servo4, Monde C immobile.
 */
#include <Servo.h>
#include <FlexyStepper.h>
#include <FastLED.h>
#include <math.h>

const byte STEP_PIN = 12, DIR_PIN = 3, ENA_PIN = 4;
const byte LED_PIN = 11;
const int NUM_LEDS = 150;
Servo servos[6];
const byte pins[6] = {5, 6, 7, 9, 22, 24};
const int lowAngles[6] = {85, 80, 120, 90, 90, 80};
const int highAngles[6] = {105, 100, 145, 120, 150, 140};
const unsigned long periods[6] = {6000, 900, 1800, 7000, 3200, 4500};
FlexyStepper stepper;
CRGB leds[NUM_LEDS];

byte state = 0; // 0 attente, 1 decompte, 2 scene, 3 arret a reinitialiser
byte countdown = 10;
byte phase = 255;
bool motorMoving = false;
unsigned long countdownTime, sceneStart, servoTime = 0, ledTime = 0;

void light(CRGB color, byte brightness) {
    // Jamais d'envoi WS2812 pendant un trajet du stepper.
    fill_solid(leds, NUM_LEDS, color);
    FastLED.setBrightness(brightness);
    FastLED.show();
}

void stopScene() {
    state = 3;
    motorMoving = false;
    digitalWrite(ENA_PIN, HIGH);
    light(CRGB::Black, 0);
    Serial.println(F("STOP. Replacer au depart puis RESET avant de relancer."));
}

void enterPhase(byte next) {
    phase = next;
    if (phase == 0) Serial.println(F("[0s] Apparition bleue progressive"));
    if (phase == 1 || phase == 3) {
        // La couleur est envoyee AVANT de lancer les impulsions STEP.
        light(phase == 1 ? CRGB(0, 80, 200) : CRGB(255, 140, 20), 50);
        stepper.setTargetPositionInSteps(phase == 1 ? -12000L : 0L);
        motorMoving = true;
        Serial.println(phase == 1 ? F("[5s] Vagues : stepper vers -12000") : F("[23s] Union doree : retour vers 0"));
    }
    if (phase == 2) Serial.println(F("[20s] Pause violette et corail"));
    if (phase == 4) Serial.println(F("[38s] Apaisement collectif"));
    if (phase == 5) Serial.println(F("[42s] Pose tenue, extinction progressive"));
}

void animateServos(unsigned long t) {
    if (t >= 42000UL) return; // Garder exactement la derniere pose.
    if (millis() - servoTime < 20UL) return;
    servoTime = millis();
    float amplitude = t < 5000UL ? 0.25f + 0.75f * t / 5000.0f : 1.0f;
    if (t >= 38000UL) amplitude = 1.0f - 0.75f * (t - 38000UL) / 4000.0f;
    for (byte i = 0; i < 6; i++) {
        float center = (lowAngles[i] + highAngles[i]) * 0.5f;
        float halfRange = (highAngles[i] - lowAngles[i]) * 0.5f;
        float wave = sin(6.2831853f * (t % periods[i]) / periods[i]);
        int angle = (int)round(center + halfRange * amplitude * wave);
        servos[i].write(constrain(angle, lowAngles[i], highAngles[i]));
    }
}

void setup() {
    Serial.begin(9600);
    pinMode(ENA_PIN, OUTPUT);
    digitalWrite(ENA_PIN, HIGH);
    stepper.connectToPins(STEP_PIN, DIR_PIN);
    stepper.setStepsPerRevolution(1600);
    stepper.setSpeedInStepsPerSecond(1200);
    stepper.setAccelerationInStepsPerSecondPerSecond(400);
    FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, NUM_LEDS).setCorrection(TypicalLEDStrip);
    light(CRGB::Black, 0);
    for (byte i = 0; i < 6; i++) {
        servos[i].write((lowAngles[i] + highAngles[i]) / 2);
        servos[i].attach(pins[i]);
    }
    Serial.println(F("PRET : G pour scene 45s apres decompte 10s. X pour arret."));
}

void loop() {
    if (Serial.available()) {
        char c = Serial.read();
        if (c == 'x' || c == 'X') stopScene();
        else if ((c == 'g' || c == 'G') && state == 0) {
            state = 1; countdown = 10; countdownTime = millis();
            Serial.println(F("DECOMPTE 10"));
        }
    }
    unsigned long now = millis();
    if (state == 1 && now - countdownTime >= 1000UL) {
        countdownTime += 1000UL;
        if (--countdown) { Serial.print(F("DECOMPTE ")); Serial.println(countdown); }
        else {
            Serial.println(F("GO - demarrer la musique"));
            sceneStart = millis(); phase = 255;
            digitalWrite(ENA_PIN, LOW);
            state = 2;
        }
    }
    if (state != 2) return;
    unsigned long t = millis() - sceneStart;
    if (motorMoving) {
        stepper.processMovement();
        if (stepper.motionComplete()) {
            motorMoving = false;
            Serial.println(F("Stepper arrive (position commandee)."));
        }
    }
    byte next = t < 5000UL ? 0 : t < 20000UL ? 1 : t < 23000UL ? 2 :
                t < 38000UL ? 3 : t < 42000UL ? 4 : 5;
    if (next != phase) {
        // Si un trajet depasse son creneau, ne pas forcer la suite.
        if (motorMoving) {
            Serial.println(F("ERREUR : trajet trop long, arret."));
            stopScene(); return;
        }
        enterPhase(next);
    }
    animateServos(t);
    if (!motorMoving && millis() - ledTime >= 40UL) {
        ledTime = millis();
        if (phase == 0) light(CRGB(0, 60, 200), 1 + (49UL * t / 5000UL));
        else if (phase == 2) {
            for (int i = 0; i < NUM_LEDS; i++) leds[i] = i < NUM_LEDS / 2 ? CRGB(120, 20, 180) : CRGB(255, 60, 20);
            FastLED.setBrightness(50); FastLED.show();
        } else if (phase == 4) light(CRGB(255, 180, 40), 50);
        else if (phase == 5 && t < 45000UL) light(CRGB(255, 180, 40), 1 + (49UL * (45000UL - t) / 3000UL));
    }
    if (t >= 45000UL) {
        light(CRGB::Black, 0);
        // Maintien de la pose finale et du zero pour une prochaine execution.
        state = 0;
        Serial.println(F("FINAL 45s : LED eteintes, pose maintenue. G pour rejouer."));
    }
}
