#include <Arduino.h>
void mode1_coin(int trials) {
    int heads = 0;
    int tails = 0;
    for (int i = 0; i < trials; i++) {
        int coin = random(0, 2);
        if (coin == 0) {
        heads++;
        }
        else {
        tails++;
        }
    }
    float probHeads = (heads * 100.0) / trials;
    float probTails = (tails * 100.0) / trials;
    Serial.print("Orel:");
    Serial.print(probHeads);
    Serial.println("%");
    Serial.print("Reshka:");
    Serial.print(probTails);
    Serial.println("%");
}
void mode2_dice(int trials) {
    int counts[7] = {0};
    for (int i = 0; i < trials; i++) {
      int dice = random(1, 7);
      counts[dice]++;
}   
    for (int i = 1; i <= 6; i++) {
      float probDice = (counts[i] * 100.0) / trials;
      Serial.print("side ");
      Serial.print(i);
      Serial.print(": ");
      Serial.print(probDice);
      Serial.println("%");
    }
}
void mode2_sumDice(int trials) {
    int sums[13] = {0};
    for (int i = 0; i < trials; i++) {
      int twoDice = (random(1, 7) + random(1, 7));
      sums[twoDice]++;
  }
    for (int s = 2; s <= 12; s++) {
        float probSumDice =  (sums[s] * 100.0) / trials;  
        Serial.print("sum ");
        Serial.print(s);
        Serial.print(": ");
        Serial.print(probSumDice);
        Serial.println("%");
    }
}
void setup() {
    Serial.begin(9600);
    randomSeed(analogRead(0));
    mode1_coin(100);
    mode2_dice(100);
    mode2_sumDice(500);
}

void loop() {
}
