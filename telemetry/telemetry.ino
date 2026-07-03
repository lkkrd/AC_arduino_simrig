#include <Servo.h>

// CONFIG
const int low_rpm_pin = 3;
const int high_rpm_pin = 5;
const int blue_pin = 6;

const int low_rpm = 10000;
const int mid_rpm = 16000;
const int high_rpm = 17550;

const float min_g_acc = -3.6;
const float max_g_acc = 2;
const float min_g_turn = -3.7;
const float max_g_turn = 3.7;

int blinker = 0;
int blinker_speed = 20;

// Struktura Telemetry - todo: dynamic
struct Telemetry {
  float rpm;
  float acc_brake_g_force;
  float left_right_g_force;
};


Telemetry t;
Servo servo_l;


void setup() {
  Serial.begin(9600);
  pinMode(low_rpm_pin, OUTPUT);
  pinMode(high_rpm_pin, OUTPUT);
  pinMode(blue_pin, OUTPUT);
  servo_l.attach(9);
  
}


void loop() {
  // reset diode for best practise
  analogWrite(blue_pin, 0);

  // serial to telemetry obj
  String msg = readSerial();
  if (msg.length() > 0) {
    t = parseTelemetry(msg);
  }

  float rpm = t.rpm;
  Serial.println(rpm);  // debug RPM

  // set rpm diode color
  if (rpm < low_rpm) {
    analogWrite(low_rpm_pin, 255);
    analogWrite(high_rpm_pin, 0);
  } 
  else if (rpm >= low_rpm && rpm < mid_rpm) {
    int val = map(rpm, low_rpm, mid_rpm, 0, 255);
    analogWrite(high_rpm_pin, val);
    analogWrite(low_rpm_pin, 255 - val);
  } 
  else if (rpm >= mid_rpm && rpm < high_rpm) {
    analogWrite(low_rpm_pin, 0);
    analogWrite(high_rpm_pin, 255);
  } 
  else {
    blink();
  }
 
  // l/r motors
  float g_acc = t.acc_brake_g_force;
  float g_turn = t.left_right_g_force;
  float pos = map(g_turn, min_g_acc, max_g_acc, 0, 180);
  servo_l.write(pos);


  // blink logic for shift indicator
  blinker++;
  if (blinker > blinker_speed) {
    blinker = 0;
  }

  delay(10); // serial stability delay
}

// DEF FUNCTIONS

// blink if rpm > shifting threshold
void blink() {
  if (blinker > blinker_speed / 2) {
    analogWrite(blue_pin, 150);
    analogWrite(high_rpm_pin, 150);
  } else {
    analogWrite(high_rpm_pin, 0);
    analogWrite(blue_pin, 0);
  }
}

String readSerial() {
  static String msg_local = "";
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\n') {
      String result = msg_local;
      msg_local = "";
      result.trim();  // usuwa \r, \n, spacje
      return result;
    } else {
      msg_local += c;
    }
  }
  return ""; // empty string must be returned
}

// parsing string -> telemetry, todo: dynamic
Telemetry parseTelemetry(String msg) {
  Telemetry t;
  float values[3];    
  int startIndex = 0;
  int endIndex;
  int i = 0;

  while (i < 3) {
    endIndex = msg.indexOf(';', startIndex);
    if (endIndex == -1) {   // ostatni element
      endIndex = msg.length();
    }
    
    String part = msg.substring(startIndex, endIndex);
    values[i] = part.toFloat();  // konwersja na float
    startIndex = endIndex + 1;
    i++;
  }

  t.rpm = values[0];
  t.acc_brake_g_force = values[1];
  t.left_right_g_force = values[2];

  return t;
}
