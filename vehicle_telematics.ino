/*
 * Intelligent Vehicle Telematics & Obstacle Avoidance System
 * Main controller code for Arduino / ESP8266
 * 
 * Features:
 * - Obstacle detection using HC-SR04 ultrasonic sensor.
 * - Autonomous steering & collision avoidance using L298N Motor Driver.
 * - Telemetry data transmission over Wi-Fi (ESP8266) to IoT server (HTTP/MQTT).
 */

#include <Servo.h>

// Pin Definitions
#define TRIG_PIN 9
#define ECHO_PIN 10
#define SERVO_PIN 11

// L298N Motor Driver Pins
#define ENA 5
#define ENB 6
#define IN1 2
#define IN2 3
#define IN3 4
#define IN4 7

// Thresholds
#define OBSTACLE_DISTANCE 30 // in cm
#define MOTOR_SPEED 180      // 0-255 PWM

Servo radarServo;
long duration;
int distance;
String vehicleState = "FORWARD";

void setup() {
  Serial.begin(115200); // For debugging & ESP8266 serial communication
  
  // Sensor Pins
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  
  // Motor Pins
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  
  radarServo.attach(SERVO_PIN);
  radarServo.write(90); // Center the radar servo
  
  delay(2000);
  Serial.println("System Initialized. Starting Telematics Node...");
}

void loop() {
  distance = readDistance();
  
  // Send Telemetry Frame to ESP8266 (Serial telemetry)
  sendTelemetry(distance, vehicleState);
  
  if (distance > 0 && distance < OBSTACLE_DISTANCE) {
    avoidObstacle();
  } else {
    moveForward();
  }
  
  delay(100);
}

// Read ultrasonic sensor distance
int readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  
  duration = pulseIn(ECHO_PIN, HIGH, 30000); // 30ms timeout
  if (duration == 0) return 999; // No obstacle detected within range
  
  return duration * 0.034 / 2;
}

// Send telemetry data over Serial to ESP8266
void sendTelemetry(int currentDist, String state) {
  // Format: $TELEMETRY,SPEED,DISTANCE,STATE*
  Serial.print("$TELEMETRY,");
  Serial.print(MOTOR_SPEED);
  Serial.print(",");
  Serial.print(currentDist);
  Serial.print(",");
  Serial.print(state);
  Serial.println("*");
}

// Drive control functions
void moveForward() {
  vehicleState = "FORWARD";
  analogWrite(ENA, MOTOR_SPEED);
  analogWrite(ENB, MOTOR_SPEED);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void stopVehicle() {
  vehicleState = "STOPPED";
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void moveBackward() {
  vehicleState = "REVERSE";
  analogWrite(ENA, MOTOR_SPEED - 30);
  analogWrite(ENB, MOTOR_SPEED - 30);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void turnLeft() {
  vehicleState = "TURNING_LEFT";
  analogWrite(ENA, MOTOR_SPEED);
  analogWrite(ENB, MOTOR_SPEED);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void turnRight() {
  vehicleState = "TURNING_RIGHT";
  analogWrite(ENA, MOTOR_SPEED);
  analogWrite(ENB, MOTOR_SPEED);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

// Obstacle Avoidance Algorithm
void avoidObstacle() {
  stopVehicle();
  delay(500);
  
  moveBackward();
  delay(600);
  stopVehicle();
  delay(300);
  
  // Scan Left
  radarServo.write(150);
  delay(500);
  int leftDist = readDistance();
  
  // Scan Right
  radarServo.write(30);
  delay(500);
  int rightDist = readDistance();
  
  // Return to center
  radarServo.write(90);
  delay(300);
  
  if (leftDist > rightDist) {
    turnLeft();
    delay(800);
  } else {
    turnRight();
    delay(800);
  }
  
  stopVehicle();
  delay(300);
}
