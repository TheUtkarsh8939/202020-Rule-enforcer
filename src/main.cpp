#include <Arduino.h>

// GPIO26 for speaker
#define SPEAKER_PIN 26
#define TOUCH_PIN 13
#define TOUCH_THRESHOLD 30
#define LED_PIN 25
// Timer handle for precise timing
hw_timer_t* timer = NULL;
volatile boolean squareState = false;
volatile boolean isPlaying = false;

// State machine for alarm cycle
enum AlarmState { WAITING, ALARMING, LED_ON };
AlarmState alarmState = WAITING;
unsigned long stateStartTime = 0;
// Timer interrupt routine - toggles square wave
// Toggles twice per cycle, so interrupt frequency = 2 * desired frequency
void IRAM_ATTR timerISR() {
  if (isPlaying) {
    squareState = !squareState;
    digitalWrite(SPEAKER_PIN, squareState);
  }
}

// Stop playing the tone
void stopTone() {
  if (!timer) {
    return;
  }
  
  isPlaying = false;
  timerAlarmDisable(timer);
  digitalWrite(SPEAKER_PIN, LOW);
  squareState = false;
  
  Serial.println("Tone stopped");
}
// Play a square wave at the specified frequency
void playTone(uint16_t frequency) {
  if (!timer) {
    Serial.println("ERROR: Timer not initialized!");
    return;
  }
  
  if (isPlaying) {
    stopTone();  // Stop any existing tone first
    delay(10);
  }
  
  isPlaying = true;
  squareState = false;
  digitalWrite(SPEAKER_PIN, LOW);
  
  // Set alarm to toggle at 2 * frequency
  // Each interrupt toggles, so 2 interrupts per cycle
  timerAlarmWrite(timer, 1000000 / (2 * frequency), true);
  timerAlarmEnable(timer);
  
  Serial.print("Playing ");
  Serial.print(frequency);
  Serial.println("Hz square wave on GPIO26");
}


void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("Speaker tone generator initialized");
  Serial.println("Commands: playTone(frequency), stopTone()");

  // Configure speaker pin as output
  pinMode(SPEAKER_PIN, OUTPUT);
  digitalWrite(SPEAKER_PIN, LOW);
  pinMode(LED_PIN, OUTPUT); 
  digitalWrite(LED_PIN, LOW);
  pinMode(TOUCH_PIN, INPUT); // Configure touch pin as input
  // Set up timer for tone generation
  // Timer 0, divider 80 (80MHz / 80 = 1MHz counter)
  timer = timerBegin(0, 80, true);
  
  // Attach the ISR
  timerAttachInterrupt(timer, &timerISR, true);
  
  Serial.println("Ready to play tones");
}

// void loop() {
//   int touchValue = touchRead(13); 
//   Serial.print("Touch value on GPIO13: ");
//   Serial.println(touchValue);
//   if (touchValue<30) {
//       digitalWrite(25, HIGH); // Turn on LED when touch is detected
//     Serial.println("Touch detected! Playing tone...");
//     playTone(2000); // Play A4 note (2000 Hz)
//     delay(1000);   // Play for 1 second
//     stopTone();
//     delay(1000);   // Wait before next touch
//   }else{
//       digitalWrite(25, LOW); // Turn off LED when no touch is detected
//   }
// }

//Waits for 8 seconds, then starts playing the tone(alarm) until the pin is touched. 
//Once the pin is touched, the tone will stop and the program will wait for 8 seconds with light on, 
//then the light will turn off and the program will wait for 8 seconds before it starts playing the tone again. 
//This loop will continue indefinitely.
void loop(){
  unsigned long currentTime = millis();
  unsigned long elapsedTime = currentTime - stateStartTime;
  
  switch(alarmState) {
    case WAITING:
      // Wait 8 seconds before starting alarm
      digitalWrite(LED_PIN, LOW);
      if (elapsedTime >= 8000) {
        alarmState = ALARMING;
        stateStartTime = millis();
        playTone(2000);
      }
      break;
      
    case ALARMING:
      {
        // Play alarm until touch is detected
        int touchValue = touchRead(TOUCH_PIN);
        if (touchValue < TOUCH_THRESHOLD) {
          Serial.println("Touch detected!");
          stopTone();
          digitalWrite(LED_PIN, HIGH);  // Turn on LED
          alarmState = LED_ON;
          stateStartTime = millis();
        }
      }
      break;
      
    case LED_ON:
      // LED on for 8 seconds, then turn off and wait
      if (elapsedTime >= 8000) {
        digitalWrite(LED_PIN, LOW);   // Turn off LED
        alarmState = WAITING;
        stateStartTime = millis();
      }
      break;
  }
  
  delay(50);  // Small delay to prevent CPU overload
}