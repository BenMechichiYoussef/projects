// Reads the swing angle from a potentiometer on A0 and prints it.
int pot;

void setup() {
  Serial.begin(9600);
}

void loop() {
  pot = analogRead(A0);
  Serial.println(pot);
  delay(200);
}
