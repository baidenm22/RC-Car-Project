//This is the radio library
#include <RF24.h>
#include <RF24_config.h>
#include <nRF24L01.h>
#define CE_PIN 9
#define CSN_PIN 10
RF24 radio(CE_PIN, CSN_PIN);
const byte address[6][6] = {"00001","00002","00003","00004","00005","00006"};
const char id[16] = "Volt";
uint8_t selectedAddress = 0;

//This is the OLED library
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 32 // OLED display height, in pixels
#define OLED_RESET -1 // Reset pin # (or -1 if sharing Arduino reset pin)
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);


uint8_t button1 = 4;
uint8_t button2 = 5;
uint8_t button3 = 2;
uint8_t button4 = 3;
uint8_t joyStickButton = 6;
uint8_t joyStickX = 19;
uint8_t joyStickY = 18;
bool lostConnection = false;

char buffer[32];

/*
PUESDO CODE:

Initial Communication:
  1. Connect with the car
  2. Select Channel (Show Channel and All)
  3. Send Channel
  4. Switch Channel
  5. Confirm reconnection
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




void setPins() {
  pinMode(button1, INPUT_PULLDOWN);
  pinMode(button2, INPUT_PULLDOWN);
  pinMode(button3, INPUT_PULLDOWN);
  pinMode(button4, INPUT_PULLDOWN);
  pinMode(joyStickButton, INPUT_PULLDOWN);
}

void channelDisplay() {
  display.clearDisplay();
  display.setCursor(16,0);
  display.print("Current Channel:");
  display.setCursor(64,12);
  display.setTextSize(2);
  display.print(selectedAddress);
  display.setTextSize(1);
  display.display();
}

void setChannel() {
  bool selectedChannel = false;
  channelDisplay();
  while(!selectedChannel){
    if(digitalRead(button2)) {
      delay(500);
      selectedAddress = (selectedAddress + 1) % 6;
      channelDisplay();
    }
    if(digitalRead(button4)) {
      delay(500);
      selectedAddress = (selectedAddress + 5) % 6;
      sprintf(buffer, "Current Channel: %d", selectedAddress);
      channelDisplay();
    }
    if(digitalRead(button3)) {
      delay(500);
      if(radio.write(&selectedAddress, sizeof(selectedAddress))){
        radio.openWritingPipe(address[selectedAddress]);
        radio.openReadingPipe(1,address[selectedAddress]);
        selectedChannel = true;
      } else {
        display.setCursor(62,8);
        display.setTextSize(3);
        display.print("X");
        display.setTextSize(1);
        display.display();
      }
    }
    if(digitalRead(button1))
    {
      selectedChannel = true;
    }
  }
}


void setup() {
  //Set the Pins
  setPins();
  display.begin(SSD1306_SWITCHCAPVCC, 0x3c);
  delay(1000);
  display.setTextColor(WHITE);
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0,0);

  if(!radio.begin())
  {
    display.print("Failed to start Radio");
  }
  delay(1000);
  radio.setAutoAck(true);
  radio.enableDynamicPayloads();
  radio.enableAckPayload();
  radio.openWritingPipe(address[selectedAddress]);
  radio.setPALevel(RF24_PA_MIN);
  radio.stopListening();
  setChannel();

}

void controlsDisplay() {
  //Print Screen
  display.print(id);
  display.setCursor(40,0);
  display.print(tele.voltage);
  display.setCursor(72,0);
  display.print(tele.current);
  display.setCursor(SCREEN_WIDTH-8,0);
  display.print(selectedAddress);

  //Buttons
  display.setCursor(SCREEN_WIDTH-32,8);
  display.print(data.button2);
  display.setCursor(SCREEN_WIDTH-32,24);
  display.print(data.button4);
  display.setCursor(SCREEN_WIDTH-44,16);
  display.print(data.button1);
  display.setCursor(SCREEN_WIDTH-20,16);
  display.print(data.button3);

  //Joystick
  display.setCursor(12,24);
  display.print(map(data.joystickX,0,4095,0,6));
  display.setCursor(20,16);
  display.print(data.joystickButton);
  display.setCursor(28,24);
  display.print(map(data.joystickY,0,4095,0,6));

  //broken connection
  if(lostConnection)
  {
    display.setCursor(48,0);
    display.print("Failed");
  }


  display.display();
  delay(250);
}

struct object {
    uint8_t x;
    uint8_t y;
    uint8_t speed;
};

void flappybird()
{
  uint8_t x = 0;
  uint8_t y = 0;
  uint8_t jump = 2;
  bool gameOver = false;
  
  struct object astroids[3] = {{120,0,1},{120,0,2},{120,0,3}};

  while(!gameOver)
  {
    display.clearDisplay();
    writeData();
    display.setCursor(x*jump, y*jump);
    if(data.button4 == 1)
    {
        y = (y+1) % (32/jump);

    } else if (data.button2 == 1)
    {
        y = (y+(23/jump)) % (24/jump);
    }
    if(data.button1 == 1)
    {
      x = (x+(127/jump)) % (128/jump);
    } else if (data.button3 == 1)
    {
      x = (x+1) % (128/jump);
    }
    display.print(">");

    for(uint8_t i = 0; i < 3; i++)
    {
      if(abs(astroids[i].x - (x*jump)) < 4 && abs(astroids[i].y - (y*jump)) < 4)
      {
        gameOver = true;
        delay(1000);
      }
      astroids[i].x = (astroids[i].x-(1*astroids[i].speed));
      if(astroids[i].x <= 0)
      {
        astroids[i].y = random(0,24);
        astroids[i].x = 128;
      }
      display.setCursor(astroids[i].x,astroids[i].y);
      display.print("*");
    }

    display.display();

    delay(50);
  }


}

void writeData()
{
  data.joystickX = analogRead(joyStickX);
  data.joystickY = analogRead(joyStickY);
  data.joystickButton = digitalRead(joyStickButton);
  data.button1 = digitalRead(button1);
  data.button2 = digitalRead(button2);
  data.button3 = digitalRead(button3);
  data.button4 = digitalRead(button4);
}

void loop() {
  // put your main code here, to run repeatedly:
  display.clearDisplay();
  display.setCursor(0,0);
  //Collect Data
  writeData();
  
  controlsDisplay();


  if(data.button1 && data.joystickButton)
  {
    flappybird();
  }
  
  bool success = radio.writeFast(&data, sizeof(data));
  if(success)
  {
    if(radio.available())
    {
      radio.read(&tele,sizeof(tele));
    }
  } else {
    lostConnection = true;
  }
  if(lostConnection = true && data.button1 == 1)
  {
    setChannel();
  }
}
