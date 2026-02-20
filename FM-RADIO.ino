/*
   Test and validation of SI4703 on ESP32 board.
    
   ATTENTION:  
   Please, avoid using the computer connected to the mains during testing. Used just the battery of your computer. 
   This sketch was tested on ATmega328 based board. If you are not using a ATmega328, please check the pins of your board. 

  | Si470X    | Function              |ESP LOLIN32 WEMOS (GPIO) |
  |-----------| ----------------------|-------------------------|
  | RST/RESET |   RESET               |   25 (GPIO25)           |  
  | SDA/SDIO  |   SDIO                |   21 (SDA / GPIO21)     |
  | CLK/CLOCK |   SCLK                |   22 (SCL / GPIO22)     |


   By Ricardo Lima Caratti, 2020.
*/

#include <SI470X.h>
#include <Wire.h>
#include <LCD-I2C.h>
#include <EEPROM.h> 

//I2C pins 
#define RESET_PIN 3    
#define SDA_PIN   A4       
#define SDA A4
#define SCL A5

//Radio stuff 
#define MAX_DELAY_RDS 40   // 40ms - polling method

//buttons / rotary encoder pins and data

#define SEEK_UP_B 4 //b stands for button
#define SEEK_DOWN_B 5 
#define VOL_UP_B 6 
#define VOL_DOWN_B 7 
#define SAVE_FRQ_B 8 
#define PLAY_STATION_1B 9 
#define PLAY_STATION_2B 10 
#define PLAY_STATION_3B 11

int pinA = A0; // Connected to CLK on KY-040
int pinB = A1; // Connected to DT on KY-040
int pinALast;
int aVal;
bool bCW;
bool savingFreq = false; 

//EEPROM ADDRESSES 
#define ADDR_1 0 
#define ADDR_2 (ADDR_1+sizeof(int))
#define ADDR_3 (ADDR_2+sizeof(int))




#define TOGGLE_LCD_B 12 

long rds_elapsed = millis();



SI470X rx;

LCD_I2C lcd(0x27, 16, 2); // Default address of most PCF8574 modules, change according



//Radio functions 
void startRadio(){ 
  rx.setup(RESET_PIN, SDA);
  delay(500);
  rx.setVolume(6);

  // Select a station with RDS service in your place
  Serial.print("\nstation is  94MHz");
  rx.setFrequency(9400); // It is the frequency you want to select in MHz multiplied by 100.

  // Enables SDR
  rx.setRds(true);
  rx.setRdsMode(0); 
  rx.setSeekThreshold(30); // Sets RSSI Seek Threshold (0 to 127)

  showHelp();
  showStatus();
}

void showHelp(){
  Serial.println("Type U to increase and D to decrease the frequency");
  Serial.println("Type S or s to seek station Up or Down");
  Serial.println("Type + or - to volume Up or Down");
  Serial.println("Type 0 to show current status");
  Serial.println("Type ? to this help.");
  Serial.println("==================================================");
  delay(1000);
}

void showStatus(){
  char aux[80];
  sprintf(aux,"\nYou are tuned on %u MHz | RSSI: %3.3u dbUv | Vol: %2.2u | %s ",rx.getFrequency(), rx.getRssi(), rx.getVolume(), (rx.isStereo()) ? "Yes" : "No" );
  Serial.print(aux);
}


//Button/LCD  functions 
void startButtons(){ 
  pinMode(SEEK_UP_B,INPUT); 
  pinMode(SEEK_DOWN_B,INPUT); 
  pinMode(VOL_UP_B,INPUT); 
  pinMode(VOL_DOWN_B,INPUT); 
  pinMode(SAVE_FRQ_B,INPUT); 
  pinMode(PLAY_STATION_1B,INPUT); 
  pinMode(PLAY_STATION_2B,INPUT); 
  pinMode(PLAY_STATION_3B,INPUT);}

void startRotary(){ 
  pinMode(pinA, INPUT);
  pinMode(pinB, INPUT);
  pinALast = digitalRead(pinA);
}

void saveFreq(){ 
  int temp = rx.getFrequency(); 
  if (digitalRead(PLAY_STATION_1B) == HIGH){ 
    EEPROM.put(ADDR_1,temp); 
    savingFreq = false; 
  }else if (digitalRead(PLAY_STATION_2B) == HIGH){
    EEPROM.put(ADDR_2,temp);
    savingFreq = false; 
  }else if (digitalRead(PLAY_STATION_3B) == HIGH){ 
    EEPROM.put(ADDR_3,temp); 
    savingFreq = false; 
  }
}

void playSavedFreq(){ 
  float temp; 
  if (digitalRead(PLAY_STATION_1B) == HIGH){ 
    EEPROM.get(ADDR_1,temp); 

    rx.setFrequency(temp);
  }else if (digitalRead(PLAY_STATION_2B) == HIGH){ 
    EEPROM.get(ADDR_2,temp); 
 
    rx.setFrequency(temp);
  }else if (digitalRead(PLAY_STATION_3B) == HIGH){ 
    EEPROM.get(ADDR_3,temp); 
   
    rx.setFrequency(temp);
  } 
}

void checkButtons(){ 
  if (digitalRead(SEEK_UP_B) == HIGH){ 
    rx.seek(SI470X_SEEK_WRAP, SI470X_SEEK_UP);
  
  }else if (digitalRead(SEEK_DOWN_B) == HIGH){ 
    rx.seek(SI470X_SEEK_WRAP, SI470X_SEEK_DOWN);
    
  }else if (digitalRead(VOL_UP_B) == HIGH){ 
    rx.setVolumeUp();
    
  }else if (digitalRead(VOL_DOWN_B) == HIGH){ 
    rx.setVolumeDown();
    
  }else if (digitalRead(SAVE_FRQ_B) == HIGH){ 
    savingFreq = true; 
  }else if(savingFreq){ 
    saveFreq();

  }else{ 
    playSavedFreq();
  }
}



void checkRotary(){ 
  aVal = digitalRead(pinA);
  if (aVal != pinALast){ // Means the knob is rotating
    // if the knob is rotating, we need to determine direction
    // We do that by reading pin B.
    if (digitalRead(pinB) != aVal){ // Means pin A Changed first - We're Rotating Clockwise.
      rx.setFrequencyUp();
      bCW = true;
    }else{// Otherwise B changed first and we're moving CCW
      bCW = false;
      rx.setFrequencyDown();
    }
  
  }
  pinALast = aVal;
}


void startLCD(){ 
   Wire.begin();
   lcd.begin(&Wire);
   lcd.display();
   lcd.backlight();
   lcd.print(rx.getFrequency());
}

void setup(){
     

    Serial.begin(115200);
    while (!Serial);
    
    
    startRadio();
    startButtons();  
    startRotary(); 
    startLCD();
}



void loop(){

  checkButtons(); 
  checkRotary(); 


  if (Serial.available() > 0){

    char key = Serial.read();
    switch (key){
    case '+':
      rx.setVolumeUp();
      break;
    case '-':
      rx.setVolumeDown();
      break;
    case 'U':
    case 'u':
      rx.setFrequencyUp();
      break;
    case 'D':
    case 'd':
      rx.setFrequencyDown();
      break;
    case 'S':
      rx.seek(SI470X_SEEK_WRAP, SI470X_SEEK_UP);
      break;
    case 's':
      rx.seek(SI470X_SEEK_WRAP, SI470X_SEEK_DOWN);
      break;
    case '0':
      showStatus();
      break;
    case '?':
      showHelp();
      break;
    default:
      break;
    }
    delay(200);
    showStatus();
  } 
  delay(5);
}
