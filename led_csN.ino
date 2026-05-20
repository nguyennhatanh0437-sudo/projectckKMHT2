#include <FastLED.h>

#define LED_PIN     4          
#define NUM_LEDS    7          
#define BRIGHTNESS  120        
#define LED_TYPE    WS2812B
#define COLOR_ORDER GRB        

#define LED_12V_PIN 5          

#define FIRE_SENSOR_PIN 14     
#define BUZZER_PIN      13     

#define GLOBAL_SPEED_FACTOR  2.0 

#define MOISTURE_SENSOR_PIN 35 
#define PUMP_RELAY_PIN      32 
#define MOISTURE_THRESHOLD  3000 

CRGB leds[NUM_LEDS];

bool serialFireTriggered = false; 
bool led12VState = true;          
bool led5VState = true;           
uint8_t selectedEffect = 0;          
CRGB customSolidColor = CRGB::Green; 

String pumpMode = "AUTO";            

void readSerialCommands();
void rainbowMeteorRain(byte meteorSize, byte meteorTrailingDecay, int SpeedDelay);
void rainbowCycle(int SpeedDelay);
void waterDropBounce(int SpeedDelay); 

void setup() {
    Serial.begin(115200); 
    delay(2000); 
    
    FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS).setCorrection(TypicalLEDStrip);
    FastLED.setBrightness(BRIGHTNESS);

    pinMode(LED_12V_PIN, OUTPUT);
    pinMode(BUZZER_PIN, OUTPUT);
    pinMode(FIRE_SENSOR_PIN, INPUT); 
    
    pinMode(PUMP_RELAY_PIN, OUTPUT);
    pinMode(MOISTURE_SENSOR_PIN, INPUT);
    
    digitalWrite(LED_12V_PIN, HIGH); 
    digitalWrite(BUZZER_PIN, LOW);
    
    digitalWrite(PUMP_RELAY_PIN, HIGH); 
}

void loop() {
    readSerialCommands(); 

    int hardwareFire = digitalRead(FIRE_SENSOR_PIN);
    bool isFireAlarm = (hardwareFire == LOW || serialFireTriggered == true);
    int moistureValue = analogRead(MOISTURE_SENSOR_PIN);

    static unsigned long lastReport = 0;
    if (millis() - lastReport > 200) {
        if (hardwareFire == LOW) Serial.print("HW_FIRE_DETECTED");
        else Serial.print("HW_SAFE");
        
        Serial.print(" | MOISTURE: ");
        Serial.println(moistureValue);
        
        lastReport = millis();
    }

    if (pumpMode == "ON") {
        digitalWrite(PUMP_RELAY_PIN, LOW);  
    } 
    else if (pumpMode == "OFF") {
        digitalWrite(PUMP_RELAY_PIN, HIGH); 
    } 
    else { 
        if (moistureValue > MOISTURE_THRESHOLD) {
            digitalWrite(PUMP_RELAY_PIN, LOW);  
        } else {
            digitalWrite(PUMP_RELAY_PIN, HIGH); 
        }
    }

    if (isFireAlarm) { 
        if ((millis() / 150) % 2 == 0) {
            digitalWrite(BUZZER_PIN, HIGH);              
            fill_solid(leds, NUM_LEDS, CRGB::Red);       
        } else {
            digitalWrite(BUZZER_PIN, LOW);               
            fill_solid(leds, NUM_LEDS, CRGB::Black);     
        }
        FastLED.show();
    } else {
        digitalWrite(BUZZER_PIN, LOW); 
        digitalWrite(LED_12V_PIN, led12VState ? HIGH : LOW); 

        if (!led5VState) {
            fill_solid(leds, NUM_LEDS, CRGB::Black); 
            FastLED.show();
        } else {
            switch (selectedEffect) {
                case 1: 
                    fill_solid(leds, NUM_LEDS, customSolidColor);
                    FastLED.show();
                    break;
                case 2: 
                    rainbowMeteorRain(2, 85, 30);
                    break;
                case 3: 
                    rainbowCycle(20);
                    break;
                case 4:
                    waterDropBounce(50); 
                    break;
                default: 
                    uint8_t effectDuration = (millis() / 15000) % 3; 
                    if (effectDuration == 0) rainbowMeteorRain(2, 85, 30); 
                    else if (effectDuration == 1) rainbowCycle(20); 
                    else waterDropBounce(50);
                    break;
            }
        }
    }
}

void readSerialCommands() {
    if (Serial.available() > 0) {
        String msg = Serial.readStringUntil('\n');
        msg.trim();

        if (msg == "PY_FIRE_ON")          serialFireTriggered = true;
        else if (msg == "PY_FIRE_OFF")    serialFireTriggered = false;
        else if (msg == "PY_12V_ON")      led12VState = true;
        else if (msg == "PY_12V_OFF")     led12VState = false;
        else if (msg == "PY_5V_ON")       led5VState = true;
        else if (msg == "PY_5V_OFF")      led5VState = false;
        
        else if (msg == "PY_PUMP_AUTO")   pumpMode = "AUTO"; 
        else if (msg == "PY_PUMP_ON")     pumpMode = "ON";   
        else if (msg == "PY_PUMP_OFF")    pumpMode = "OFF";  
        
        else if (msg == "EFF_AUTO")       selectedEffect = 0;
        else if (msg == "EFF_METEOR")     selectedEffect = 2;
        else if (msg == "EFF_CYCLE")      selectedEffect = 3;
        else if (msg == "EFF_DROP")       selectedEffect = 4; 
        else if (msg.startsWith("SET_RGB,")) {
            selectedEffect = 1; 
            int firstComma = msg.indexOf(',');
            int secondComma = msg.indexOf(',', firstComma + 1);
            int thirdComma = msg.indexOf(',', secondComma + 1);
            
            int r = msg.substring(firstComma + 1, secondComma).toInt();
            int g = msg.substring(secondComma + 1, thirdComma).toInt();
            int b = msg.substring(thirdComma + 1).toInt();
            
            customSolidColor = CRGB(r, g, b);
        }
    }
}

void waterDropBounce(int SpeedDelay) {
    fadeToBlackBy(leds, NUM_LEDS, 100); 
    static int currentPos = 0; 
    static int direction = 1;  
    static uint8_t dropHue = 140; 
    currentPos += direction;
    if (currentPos >= NUM_LEDS - 1) {
        currentPos = NUM_LEDS - 1;
        direction = -1; 
    } else if (currentPos <= 0) {
        currentPos = 0;
        direction = 1;  
    }
    leds[currentPos] = CHSV(dropHue, 255, 255);
    dropHue++; 
    if(dropHue < 130 || dropHue > 160) dropHue = 140; 
    FastLED.delay(SpeedDelay * GLOBAL_SPEED_FACTOR);
}

void rainbowMeteorRain(byte meteorSize, byte meteorTrailingDecay, int SpeedDelay) {
    fadeToBlackBy(leds, NUM_LEDS, meteorTrailingDecay);
    static int pos = 0;
    static uint8_t baseHue = 0; 
    pos++;
    if (pos >= NUM_LEDS * 2) pos = 0;
    for(int j = 0; j < meteorSize; j++) {
        if( (pos - j < NUM_LEDS) && (pos - j >= 0) ) {
            leds[pos - j] = CHSV(baseHue + ((pos - j) * 35), 255, 255);
        }
    }
    baseHue += 5; 
    FastLED.delay(SpeedDelay * GLOBAL_SPEED_FACTOR); 
}

void rainbowCycle(int SpeedDelay) {
    static uint8_t hue = 0;
    fill_rainbow(leds, NUM_LEDS, hue, 35); 
    hue++;
    FastLED.delay(SpeedDelay * GLOBAL_SPEED_FACTOR);
}