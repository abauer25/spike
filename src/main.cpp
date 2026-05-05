#include <Arduino.h>
#include <accelStepper.h>
#define LED 2 
#define In1 27
#define In2 26
#define In3 25
#define In4 33
#define adcPin 13
#define STEPS_PER_REV 200

// put function declarations here:
AccelStepper stepper(AccelStepper::FULL4WIRE, In1, In2, In3, In4);

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  stepper.setMaxSpeed(500.0);
  stepper.setAcceleration(4000.0);
  pinMode(LED, OUTPUT);
}

void loop() {
  int adcVal = analogRead(adcPin);
  Serial.println(adcVal);
  if (adcVal < 1000) {
    digitalWrite(LED, HIGH);
  } else if (adcVal > 3000) {
    digitalWrite(LED, LOW);
  }
}

// void loop() {
//   // put your main code here, to run repeatedly:
//   stepper.moveTo(2200);
//   int cnt = 0;
//   while (stepper.distanceToGo() != 0) {
//     stepper.run();
//     cnt++;
//     if (cnt % 2000 == 0) {
//       Serial.println(stepper.currentPosition());
//     }
//     digitalWrite(LED, HIGH);

//   } 
//   delay(5000);
//   stepper.moveTo(0);  
//   while (stepper.distanceToGo() != 0) {
//     stepper.run();
//     digitalWrite(LED, LOW);
//   }
  
//   delay(5000);
// }

// put function definitions here: