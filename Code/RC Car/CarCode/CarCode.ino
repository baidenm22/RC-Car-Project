#include <RF24.h>
#include <RF24_config.h>
#include <nRF24L01.h>
#include <Servo.h>
#define CE_PIN 9
#define CSN_PIN 10
RF24 radio(CE_PIN, CSN_PIN);
const byte address[6][6] = {"00001","00002","00003","00004","00005","00006"};
uint8_t selectedAddress = 0;
const unsigned long RADIO_TIMEOUT_MS = 250;
unsigned long lastPacketMs = 0;
Servo turnServo;


uint8_t motor1R = 7;
uint8_t motor1L = 6;
uint8_t motor2R = 5;
uint8_t motor2L = 4;
uint8_t servoPin = 3;
uint8_t irSensor = 8;
uint8_t voltagePin = 7;
uint8_t currentPin = 6;

uint8_t range = 0;
uint8_t angle = 0;
uint8_t targetAngle = 90;
uint8_t speed = 125;


/*
PUESDO CODE:

Initial Communication:
  1. Connect with the controller
  2. Recieve Channel
  3. Switch Channel
  4. Confirm reconncetion





*/
struct packet {
  uint16_t joystickX; //2 bytes
  uint16_t joystickY; //2 bytes
  uint8_t joystickButton; //1 byte
  uint8_t button1; //1 byte
  uint8_t button2; //1 byte
  uint8_t button3; //1 byte
  uint8_t button4; // 1 byte
  //1 byte padding
  //total: 10 bytes, so 22 bytes avliable to send
} data;

struct stats {
  float voltage;
  float current;
} tele;

void setChannel(){
  bool selectedChannel = false;
  while(!selectedChannel){
    char buffer[50];
    sprintf(buffer,"Current Address: %d", selectedAddress);
    Serial.println(buffer);
    if(radio.available())
    {
      radio.read(&selectedAddress,sizeof(selectedAddress));
      sprintf(buffer,"Current Address: %d", selectedAddress);
      Serial.println(buffer);
      if(selectedAddress < 6)
      {
        radio.stopListening();
        radio.openReadingPipe(1, address[selectedAddress]);
        radio.startListening();
        selectedChannel = true;
      }
    }
  }

}

void stopMotors()
{
  digitalWrite(motor1R, LOW);
  digitalWrite(motor1L, LOW);
  digitalWrite(motor2R, LOW);
  digitalWrite(motor2L, LOW);
}


void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  Serial.print("Starting...");
  if (!radio.begin()){
    Serial.print("Radio not responding");
    while(true) {}
  }
  radio.openReadingPipe(1, address[selectedAddress]);
  radio.setPALevel(RF24_PA_MIN);
  radio.setAutoAck(true);
  radio.enableDynamicPayloads();
  radio.enableAckPayload();

  radio.startListening();
  setChannel();
  
  pinMode(motor1R,OUTPUT);
  pinMode(motor1L,OUTPUT);
  pinMode(motor2R,OUTPUT);
  pinMode(motor2L,OUTPUT);
  pinMode(irSensor, INPUT);
  turnServo.attach(servoPin);
}

void loop() {
  // put your main code here, to run repeatedly:
  if(radio.available())
  {
    //char text[32] = "";
    radio.read(&data, sizeof(data));
    lastPacketMs = millis();

    tele.voltage = (analogRead(voltagePin)/ 1023.0) * 5 * 2;
    tele.current = (analogRead(currentPin)/ 1023.0) * 5 / 10.0;
    radio.writeAckPayload(1,&tele,sizeof(tele));
    
    range = map(data.joystickX,0,4095,0,6);
    if(range <= 1)
    {
      targetAngle = map(data.joystickX,0,4095,0,165); 

    } else if(range >= 2 && range <= 4)
    {
      targetAngle = 90;
    } else
    {
      targetAngle = map(data.joystickX,0,4095,0,165); 
    }
    if (data.button2 == 1)
    {
      digitalWrite(motor1R,LOW);
      analogWrite(motor1L,speed);
      analogWrite(motor2R,speed);
      digitalWrite(motor2L,HIGH);

    } if (data.button1 == 1)
    {
      digitalWrite(motor1R,LOW);
      digitalWrite(motor1L,LOW);
    }
    if (data.button3 == 1)
    {
      digitalWrite(motor2R,LOW);
      digitalWrite(motor2L,LOW);
    }
    if (data.button4 == 1)
    {
      digitalWrite(motor1R,HIGH);
      digitalWrite(motor1L,LOW);
      digitalWrite(motor2R,HIGH);
      digitalWrite(motor2L,LOW);
    }
  }
  if(targetAngle > angle)
  {
    angle += 1;
  } else if(targetAngle < angle)
  {
    angle -= 1;
  }
  turnServo.write(angle);
  Serial.println(digitalRead(irSensor));
  if(millis() - lastPacketMs >= RADIO_TIMEOUT_MS)
    {
      stopMotors();
    }
}
