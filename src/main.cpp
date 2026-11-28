#include <Arduino.h> 
#include <TFT_eSPI.h> // for driving display
#include <iterator>

constexpr int BACKLIGHT_PIN = 38; // `#define BACKLIGHT_PIN 38` does same
constexpr int LCD_POWER_CONTROL = 15;

constexpr int BUTTON_PIN = 0; 
int cur_button_state; 
int prev_button_state; 

TFT_eSPI tft; // represents the screen 
TFT_eSprite canvas = TFT_eSprite(&tft);

int text_x; 
int text_y; 
int text_width;
constexpr int PIXEL_FONT = 1;
const uint16_t magenta = tft.color565(255, 0, 255);
const uint16_t teal    = tft.color565(0, 200, 200);
const uint16_t orange  = tft.color565(249, 146, 69);

struct Mood{             
  uint16_t colour;         
  const char* text;   
};

const Mood moods[] = {{magenta, "hangry:("}, {teal, "fed:)"}, {orange, "skill issue"}};
int mood_index; 

// notes: 
// tft.color565(r,g,b) for turning classic RGB into display compatible rgb 

// - tft.setTextColor(foreground, background): both are RGB565 values.
// - tft.setTextSize(n): scales the text up by a whole number.
// - tft.drawString("some text", x, y, font): draws at a position. font is a number, and 2 and 4 are good ones to try.
// - tft.print(...) and tft.println(...): work like the Serial versions, after tft.setCursor(x, y).

void setup () {
    // Screen initialisation
    pinMode(LCD_POWER_CONTROL, OUTPUT);
    digitalWrite(LCD_POWER_CONTROL, HIGH); // power the display 
    
    // Button setup
    pinMode(BUTTON_PIN, INPUT_PULLUP); // read button state ()
    Serial.begin(115200); // 
    cur_button_state = digitalRead(BUTTON_PIN);
    prev_button_state = cur_button_state;


    // Drawing and canvas init 
    tft.init();  // starts the display controller
    tft.setRotation(1);

    canvas.createSprite(tft.width(), tft.height());           // once, in setup() after init and rotation

    canvas.setTextSize(5); 
    // tft.setTextDatum(MC_DATUM); // text gets drawn from middle
    // background_colour = magenta;

    mood_index = 0; 
    text_x = 0;
    text_y = tft.height()/2; 
    canvas.setTextColor(TFT_WHITE, moods[mood_index].colour); // white text, same background as canvas background
    canvas.setTextDatum(ML_DATUM);
    // text = "hangry:(";
    // text_width = canvas.textWidth(text, PIXEL_FONT);
}

bool button_pressed () {
    cur_button_state = digitalRead(BUTTON_PIN); 
    if (cur_button_state == 0 && prev_button_state == 1) {
        prev_button_state = cur_button_state; 
        return true;
    } else {
        prev_button_state = cur_button_state; 
        return false;
    }
}

void drawBanner (const Mood& mood) {
    canvas.fillSprite(mood.colour); // colour background purple
    canvas.setTextColor(TFT_WHITE, mood.colour); // white text, same background as canvas background
    canvas.drawString(mood.text, text_x, text_y, PIXEL_FONT); // draw display text to canvas

    // If right of text is moving off canvas  
    if (text_x + canvas.textWidth(mood.text, PIXEL_FONT) > tft.width()) {
        canvas.drawString(mood.text, text_x - tft.width(), text_y, PIXEL_FONT); // Draw a second copy (to create illusion of wrapping)

        // If text is completely out of view, let second copy's position be the main (and only) position
        if (text_x > tft.width()) {
            text_x = text_x - tft.width(); 
        }
    }
    
    canvas.pushSprite(0, 0); // push all drawing to canvas
}

void loop () {
    text_x = text_x + 5; // shift text along

    if (button_pressed()) {
        mood_index = (mood_index + 1)%(std::size(moods));
        Serial.println(mood_index);
    }
    
    drawBanner(moods[mood_index]); 
    delay(50); 
}

// `pio run -t upload` to push the code to the device
// `pio device monitor` to see monitor the device (and see print statements for example)