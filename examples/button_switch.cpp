#include <Arduino.h> 

constexpr int BACKLIGHT_PIN = 38; // `#define BACKLIGHT_PIN 38` does same
constexpr int BUTTON_PIN = 0; 
int cur_button_state; 
int prev_button_state; 
int backlight_state; 


void setup () {
    // runs once at power-on or at reset
    pinMode(BACKLIGHT_PIN, OUTPUT); 
    pinMode(BUTTON_PIN, INPUT_PULLUP); // read button state ()
    Serial.begin(115200); // 
    cur_button_state = digitalRead(BUTTON_PIN);
    prev_button_state = cur_button_state;
    backlight_state = HIGH; 
}

void loop () {
    cur_button_state = digitalRead(BUTTON_PIN); 

    if (cur_button_state == 0 && prev_button_state == 1) {
        if (backlight_state == LOW) {
            backlight_state = HIGH; 
        } else {
            backlight_state = LOW; 
        }
        Serial.println(backlight_state);
    }

    digitalWrite(BACKLIGHT_PIN, backlight_state); // read the state of button 0 and change backlight.

    prev_button_state = cur_button_state; 

    // int button_state = digitalRead(0);  
    // int backlight_state = HIGH; 

    // // runs over and over, forever. 
    // digitalWrite(BACKLIGHT_PIN, HIGH); 
    // Serial.println("BACKLIGHT ON");
    // delay(500); //ms 
    // digitalWrite(BACKLIGHT_PIN, LOW);
    // Serial.println("BACKLIGHT OFF");
    // delay(500); //ms 
}

// `pio run -t upload` to push the code to the device
// `pio device monitor` to see monitor the device (and see print statements for example)