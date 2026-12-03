/*
 * OPEN HAIKU / ORBIS - calibration des servos uniquement
 *
 * IMPORTANT : ce sketch ne configure ni ne commande le stepper.
 * Moniteur serie : 9600 bauds, "No line ending" ou "Newline".
 *
 * Commandes :
 *   1..6 : selectionner un servo
 *   + / - : bouger de 1 degre
 *   > / < : bouger de 5 degres
 *   c : aller au centre de la limite actuelle
 *   l : enregistrer la position actuelle comme limite MIN
 *   h : enregistrer la position actuelle comme limite MAX
 *   p : afficher les limites dans un format copiable dans le sketch
 *   a : remettre tous les servos au centre
 *   ? : afficher l'aide
 *
 * La calibration n'est pas ecrite en memoire : copie les deux tableaux
 * affiches par la commande p dans ORBIS_petite_scene.ino et dans le profil
 * materiel du site si necessaire.
 */

#include <Servo.h>

const byte SERVO_COUNT = 6;
const byte servoPins[SERVO_COUNT] = {5, 6, 7, 9, 22, 24};
const char *servoNames[SERVO_COUNT] = {
  "Servo1 / Objet 1",
  "Servo2 / Objet 2",
  "Servo3 / Objet 2",
  "Servo5 / Objet 3",
  "Servo6 / Objet 4",
  "Servo7 / Objet 5"
};

// Valeurs de depart du profil actuel.
int lowAngles[SERVO_COUNT]  = {75, 80, 120, 95, 110, 95};
int highAngles[SERVO_COUNT] = {95, 100, 145, 160, 160, 135};
int currentAngles[SERVO_COUNT];
Servo servos[SERVO_COUNT];
byte selected = 0;

void printSelected() {
  Serial.print(F("Servo "));
  Serial.print(selected + 1);
  Serial.print(F(" - "));
  Serial.print(servoNames[selected]);
  Serial.print(F(" | position="));
  Serial.print(currentAngles[selected]);
  Serial.print(F(" | min="));
  Serial.print(lowAngles[selected]);
  Serial.print(F(" | max="));
  Serial.println(highAngles[selected]);
}

void moveSelected(int amount) {
  currentAngles[selected] = constrain(currentAngles[selected] + amount, 0, 180);
  servos[selected].write(currentAngles[selected]);
  printSelected();
}

void centerAll() {
  for (byte i = 0; i < SERVO_COUNT; i++) {
    currentAngles[i] = (lowAngles[i] + highAngles[i]) / 2;
    servos[i].write(currentAngles[i]);
  }
  Serial.println(F("Tous les servos sont au centre de leurs limites actuelles."));
  printSelected();
}

void printCalibration() {
  Serial.println();
  Serial.println(F("--- CALIBRATION A COPIER ---"));
  Serial.print(F("const int lowAngles[6] = {"));
  for (byte i = 0; i < SERVO_COUNT; i++) {
    if (i) Serial.print(F(", "));
    Serial.print(lowAngles[i]);
  }
  Serial.println(F("};"));
  Serial.print(F("const int highAngles[6] = {"));
  for (byte i = 0; i < SERVO_COUNT; i++) {
    if (i) Serial.print(F(", "));
    Serial.print(highAngles[i]);
  }
  Serial.println(F("};"));
  Serial.println(F("--- positions actuelles ---"));
  for (byte i = 0; i < SERVO_COUNT; i++) {
    Serial.print(i + 1);
    Serial.print(F(" : "));
    Serial.print(currentAngles[i]);
    Serial.print(F(" deg | "));
    Serial.println(servoNames[i]);
  }
  Serial.println();
}

void printHelp() {
  Serial.println(F("=== CALIBRATION SERVOS ORBIS ==="));
  Serial.println(F("1..6 selectionner un servo"));
  Serial.println(F("+/- : 1 degre    </> : 5 degres"));
  Serial.println(F("c : centres    l : limite MIN    h : limite MAX"));
  Serial.println(F("p : afficher les tableaux a copier    a : centrer tout"));
  Serial.println(F("Le stepper n'est pas branche ni commande par ce sketch."));
  printSelected();
}

void setup() {
  Serial.begin(9600);
  for (byte i = 0; i < SERVO_COUNT; i++) {
    currentAngles[i] = (lowAngles[i] + highAngles[i]) / 2;
    servos[i].attach(servoPins[i]);
    servos[i].write(currentAngles[i]);
  }
  delay(300);
  printHelp();
}

void loop() {
  if (!Serial.available()) return;
  const char command = Serial.read();

  if (command >= '1' && command <= '6') {
    selected = command - '1';
    printSelected();
    return;
  }

  switch (command) {
    case '+': moveSelected(1); break;
    case '-': moveSelected(-1); break;
    case '>': moveSelected(5); break;
    case '<': moveSelected(-5); break;
    case 'c':
    case 'C':
      currentAngles[selected] = (lowAngles[selected] + highAngles[selected]) / 2;
      servos[selected].write(currentAngles[selected]);
      printSelected();
      break;
    case 'l':
    case 'L':
      if (currentAngles[selected] <= highAngles[selected]) {
        lowAngles[selected] = currentAngles[selected];
        Serial.println(F("Limite MIN enregistree."));
      } else Serial.println(F("MIN refusee : elle depasserait MAX."));
      printSelected();
      break;
    case 'h':
    case 'H':
      if (currentAngles[selected] >= lowAngles[selected]) {
        highAngles[selected] = currentAngles[selected];
        Serial.println(F("Limite MAX enregistree."));
      } else Serial.println(F("MAX refusee : elle serait sous MIN."));
      printSelected();
      break;
    case 'a':
    case 'A': centerAll(); break;
    case 'p':
    case 'P': printCalibration(); break;
    case '?': printHelp(); break;
    default: break;
  }
}
