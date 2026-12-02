int heads = 0;
int tails = 0;
int counts[7] = {0};
void setup() {
    Serial.begin(9600);
    randomSeed(analogRead(0));
    for (int i = 0; i < 100; i++) {
        int coin = random(0, 2);
        if (coin == 0) {
        heads++;
        }
        else {
        tails++;
        }
    }
    for (int i = 0; i < 100; i++) {
      int dice = random(1, 7);
      counts[dice]++;
}
    Serial.print("Orel:");
    Serial.println(heads);
    Serial.print("Reshka:");
    Serial.println(tails);

    for (int i = 1; i <= 6; i++) {
      Serial.print("side ");
      Serial.print(i);
      Serial.print(": ");
      Serial.println(counts[i]);
    }
}
void loop() {
}
