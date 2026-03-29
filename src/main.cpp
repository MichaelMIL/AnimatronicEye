// Simple WiFi network scanner application
// Released to the public domain in 2022 by Earle F. Philhower, III
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ESP32Servo.h>
#include "single_eye.h"

// WiFi network name and password
#define WIFI_SSID  "Morties"
#define WIFI_PASS  "ml123456"
#define MQTT_SERVER  "192.168.50.177"
#define MQTT_PORT  1883
//Servo Connection Pins, LeftRightServo - 3, UpDownServo - 5, OpenCloseServo - 6
Eye eye(4,5,6);

const unsigned long IDLE_TIME = 5 * 60 * 1000; // 5 minutes

WiFiClient espClient;
PubSubClient client(espClient);
long lastMsg = 0;
long lastBlink = 0;
char msg[50];
int value = 0;
// Set web server port number to 80
// WiFiServer server(80);

bool allowRandomEyeMovement = true;  //set to false to disable random eye movement




void setup_wifi() {
  delay(10);
  // We start by connecting to a WiFi network
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(WIFI_SSID);

  WiFi.begin(WIFI_SSID, WIFI_PASS);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi connected");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());

    // ENTER YOUR VALUES FOR UPPER/LOWER/CENTRE HERE, USE CALIBRATION.INO To Find the Values
  // My values below, for reference only
  eye.setLeftRightLowerUpperCentre(65,140,97);
  eye.setUpDownLowerUpperCentre(20,115,85);
  eye.setEyeLidOpenClose(60,120);
  
  // eye.setLeftRightLowerUpperCentre(x,y,z);
  // eye.setUpDownLowerUpperCentre(a,b,c);
  // eye.setEyeLidOpenClose(i,j);

  eye.init(); //setup eye functions

  eye.home(); //Centre eye and blink
}

void callback(char* topic, byte* message, unsigned int length) {
  Serial.print("Message arrived on topic: ");
  Serial.print(topic);
  Serial.print(". Message: ");
  String messageTemp;
  // update lastMsg 
  lastMsg = millis();
  
  for (int i = 0; i < length; i++) {
    Serial.print((char)message[i]);
    messageTemp += (char)message[i];
  }
  Serial.println();
  // if message is "enableRandomEyeMovement" then set allowRandomEyeMovement to true
  if (String(topic) == "esp32/enableRandomEyeMovement") {
    if (messageTemp == "true") {
      allowRandomEyeMovement = true;
      Serial.println("Random eye movement enabled");
    } else if (messageTemp == "false") {
      allowRandomEyeMovement = false;
      Serial.println("Random eye movement disabled");
    }
  }
  // if message is "eyeMovement" then move eye to position sss xxx yyy
  if (String(topic) == "esp32/eyeMovement") {
    String messageStr = messageTemp;
    int firstSpace = messageStr.indexOf(' ');
    int secondSpace = messageStr.indexOf(' ', firstSpace + 1);

    if (firstSpace != -1 && secondSpace != -1) {
      int speed = messageStr.substring(0, firstSpace).toInt();
      int posLR = messageStr.substring(firstSpace + 1, secondSpace).toInt();
      int posUD = messageStr.substring(secondSpace + 1).toInt();

      Serial.print("Parsed speed: ");
      Serial.print(speed);
      Serial.print(", Parsed posLR: ");
      Serial.print(posLR);
      Serial.print(", Parsed posUD: ");
      Serial.println(posUD);

      // Move the eye to the specified position
      eye.moveEyeBall(speed, posLR, posUD);
    } else {
      Serial.println("Invalid eyeMovement message format. Expected: 'sss xxx yyy'");
    }
  }

  // Feel free to add more if statements to control more GPIOs with MQTT
}

void reconnect() {
  // Loop until we're reconnected
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    // Attempt to connect
    if (client.connect("ESP8266Client")) {
      Serial.println("connected");
      // Subscribe
      client.subscribe("esp32/enableRandomEyeMovement");
      client.subscribe("esp32/eyeMovement");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      // Wait 5 seconds before retrying
      delay(5000);
    }
  }
}
void setup() {
  // Initialize Serial port
  Serial.begin(115200);
  delay(1000);

  setup_wifi();
  client.setServer(MQTT_SERVER, MQTT_PORT);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  long now = millis();
  if (allowRandomEyeMovement == true) {
    eye.eyeMotion(); //keep this running repeatedly to move the
  }

  // Check if the idle time has passed
  if (allowRandomEyeMovement == false) {
    if (now - lastMsg > IDLE_TIME){
    // If idle, move the eye to a random position
    Serial.println("Idle for 5 minutes, moving eye to random position");
    allowRandomEyeMovement = true;  // Enable random eye movement
    }
    if (now - lastBlink > 1000) {
      eye.makeBlink();
      lastBlink = now;
    }

  }

}



// #include <Arduino.h>
// #include "ServoEasing.hpp"

// ServoEasing servo; 

// // IMPORTANT: Mechcnically Disconnect Servo From Eye Before Running The Script
// // Upload Code, Write Servo to 90, then connect

// // CHANGE THIS to select which servo you want to move manually
// int servoPin = 6;


// // Make a note of the servo min - max and centre positions here, or on some paper
// // You can delete my recordings below

// // Right RL Centre/Min/Max 55/90/118 (Pin 3)
// // Right UD Centre/Min/Max 45/90/120 (Pin 5)
// // Right Blink Close/Open 35/100 (Pin 6)

// // Left RL Centre/Min/Max 55/85/115 (Pin 9)
// // Left UD Centre/Min/Max 45/75/120 (Pin 10)
// // Left Blink Open/Close 80/145 (Pin 11)

// int targetPos;
// const int speed = 60;

// void setup() {
//   Serial.begin(9600);

//   servo.attach(servoPin);

//   Serial.println("Enter servo position...");

// }
 
// void loop() {

//   if (Serial.available() > 0) {  
//         String input = Serial.readStringUntil('\n');
//         input.trim();
        
//         targetPos = input.toInt();
//         targetPos = constrain((targetPos),0,180);
  
//         Serial.print("Moving To: ");
//         Serial.println(targetPos);
//         Serial.println(" ");
//         servo.startEaseTo(targetPos,speed);
//         Serial.println("Enter servo position: ");
//     }
// }