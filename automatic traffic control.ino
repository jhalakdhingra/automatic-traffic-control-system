#include <SPI.h>
#include <MFRC522.h>
#include <NewPing.h>

// -------------------- Pin Definitions --------------------
#define R1 2
#define Y1 3
#define G1 4
#define R2 5
#define Y2 6
#define G2 7
#define R3 8
#define Y3 9
#define G3 10
#define R4 11
#define Y4 12
#define G4 13

#define TRIG1 A0
#define ECHO1 A1
#define TRIG2 A2
#define ECHO2 A3
#define TRIG3 A4
#define ECHO3 A5
#define TRIG4 A6
#define ECHO4 A7

#define MAX_DISTANCE 200 // Max distance in cm
#define SS_PIN 53        // For RFID (use 10 for Uno, 53 for Mega)
#define RST_PIN 49

// -------------------- Objects --------------------
MFRC522 mfrc522(SS_PIN, RST_PIN);
NewPing sonar1(TRIG1, ECHO1, MAX_DISTANCE);
NewPing sonar2(TRIG2, ECHO2, MAX_DISTANCE);
NewPing sonar3(TRIG3, ECHO3, MAX_DISTANCE);
NewPing sonar4(TRIG4, ECHO4, MAX_DISTANCE);

// -------------------- Variables --------------------
int distance1, distance2, distance3, distance4;
bool emergencyDetected = false;

// -------------------- Setup --------------------
void setup() {
  Serial.begin(9600);
  SPI.begin();
  mfrc522.PCD_Init();

  // LED pins as output
  for (int i = 2; i <= 13; i++) pinMode(i, OUTPUT);

  // Start with all red
  allRed();
  delay(2000);
}

// -------------------- Loop --------------------
void loop() {
  // Check for emergency vehicle
  emergencyDetected = checkRFID();

  if (emergencyDetected) {
    Serial.println("🚨 Emergency Vehicle Detected!");
    emergencyMode();
  } else {
    dynamicMode();
  }
}

// -------------------- Functions --------------------
void allRed() {
  for (int i = 2; i <= 13; i++) digitalWrite(i, LOW);
  digitalWrite(R1, HIGH);
  digitalWrite(R2, HIGH);
  digitalWrite(R3, HIGH);
  digitalWrite(R4, HIGH);
}

void greenLane(int r, int y, int g) {
  digitalWrite(r, LOW);
  digitalWrite(y, LOW);
  digitalWrite(g, HIGH);
}

void redLane(int r, int y, int g) {
  digitalWrite(r, HIGH);
  digitalWrite(y, LOW);
  digitalWrite(g, LOW);
}

// -------------------- RFID Emergency Detection --------------------
bool checkRFID() {
  if (!mfrc522.PICC_IsNewCardPresent() || !mfrc522.PICC_ReadCardSerial()) return false;

  // Print tag UID
  Serial.print("Card UID:");
  String content = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    content.concat(String(mfrc522.uid.uidByte[i] < 0x10 ? " 0" : " "));
    content.concat(String(mfrc522.uid.uidByte[i], HEX));
  }
  content.toUpperCase();
  Serial.println(content);

  // Replace this UID with your emergency RFID tag UID
  if (content.substring(1) == "E3 24 8B 11") {
    return true;
  } else {
    return false;
  }
}

// -------------------- Emergency Mode --------------------
void emergencyMode() {
  // Assume emergency comes from Lane 1
  Serial.println("Emergency Mode: Lane 1 Green");
  allRed();
  greenLane(R1, Y1, G1);
  delay(5000); // Hold until emergency passes
  allRed();
}

// -------------------- Dynamic Traffic Mode --------------------
void dynamicMode() {
  distance1 = sonar1.ping_cm();
  distance2 = sonar2.ping_cm();
  distance3 = sonar3.ping_cm();
  distance4 = sonar4.ping_cm();

  Serial.print("Distances: ");
  Serial.print(distance1); Serial.print(" ");
  Serial.print(distance2); Serial.print(" ");
  Serial.print(distance3); Serial.print(" ");
  Serial.println(distance4);

  // Determine which lane has the most vehicles (lowest distance)
  int minDist = min(min(distance1, distance2), min(distance3, distance4));

  if (minDist == 0 || minDist > 150) minDist = 150; // Prevent invalid readings

  if (minDist == distance1) switchLane(1);
  else if (minDist == distance2) switchLane(2);
  else if (minDist == distance3) switchLane(3);
  else switchLane(4);
}

// -------------------- Switch Lane Function --------------------
void switchLane(int lane) {
  allRed();
  Serial.print("Green for Lane: ");
  Serial.println(lane);

  switch (lane) {
    case 1: greenLane(R1, Y1, G1); break;
    case 2: greenLane(R2, Y2, G2); break;
    case 3: greenLane(R3, Y3, G3); break;
    case 4: greenLane(R4, Y4, G4); break;
  }

  delay(5000);
  allRed();
  delay(1000);
}
