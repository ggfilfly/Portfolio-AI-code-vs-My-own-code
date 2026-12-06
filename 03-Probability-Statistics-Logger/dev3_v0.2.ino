void mode3_500coin(int trials) {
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
int live_heads = 0;
int live_tails = 0;
int last_tilt_state = LOW;
int current_mode = 1;
int last_button_state = HIGH;
void setup() {
    Serial.begin(9600);
    randomSeed(analogRead(0));
    randomSeed(analogRead(A0));
    pinMode(3, INPUT_PULLUP);
    pinMode(2, INPUT);
}

void single_coinFlip() {
  int coin = random(0, 2);
  if (coin == 0) {
    live_heads++;
  }
  else {
    live_tails++;
  }
  int total = live_heads + live_tails;
  float probHeads = (live_heads * 100.0) / total;
  float probTails = (live_tails * 100.0) / total;
  Serial.print("Orel:");
  Serial.print(probHeads);
  Serial.println("%");
  Serial.print("Reshka:");
  Serial.print(probTails);
  Serial.println("%");
}
void loop() {
  int current_button_state = digitalRead(3);
  int current_tilt_state = digitalRead(2);
  if (last_button_state == HIGH && current_button_state == LOW) {
    current_mode++;
    delay(200);
    if (current_mode > 3) {
      current_mode = 1;
    }
  if (current_mode == 1) {
    live_heads = 0;
    live_tails = 0;
    Serial.println("Mode 1: Shake to flip coin!");
  }
  else if (current_mode == 2) {
    mode2_dice(100);
  }
  else if (current_mode == 3) {
    mode3_500coin(500);
  }
  }
  if (current_mode == 1 && last_tilt_state != current_tilt_state) {
    single_coinFlip();
    delay(250);
}
last_button_state = current_button_state;
last_tilt_state = current_tilt_state;
}
