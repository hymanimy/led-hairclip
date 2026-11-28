#include <Arduino.h>
#include <WebServer.h> // this needs to come before TFT due to a name clash  
#include <TFT_eSPI.h> // for driving display
#include <WiFi.h>
#include "secrets.h"

WebServer server(80);     // 80 is the standard HTTP port

const char* const PAGE = R"(
    <meta name="viewport" content="width=device-width">
    <form action="/set">
    <input name="msg" maxlength="10">
    <button>Send</button>
    </form>
    )";

String custom_text;
bool show_custom = false; 

void handleRoot() {
    server.send(200, "text/html", PAGE);
}

void handleMessage() {
    String msg = server.arg("msg");
    Serial.println(msg);
    custom_text = msg.substring(0,10);
    show_custom = true;
    server.send(200, "text/html", PAGE);
}


constexpr int LCD_POWER_CONTROL = 15;

constexpr int BUTTON_PIN = 0;
int prev_button_state; 

TFT_eSPI tft; // represents the screen 
TFT_eSprite canvas = TFT_eSprite(&tft);

constexpr uint32_t FRAME_INTERVAL = 50;
uint32_t last_frame = 0;      // when we last toggled

int text_x; 
int text_y; 
constexpr int PIXEL_FONT = 1;
const uint16_t magenta = tft.color565(255, 0, 255);
const uint16_t teal    = tft.color565(0, 200, 200);
const uint16_t orange  = tft.color565(249, 146, 69);

struct Mood{             
  uint16_t colour;         
  const char* text;
  const char* text2;    
};

const Mood moods[] = {{magenta, "hangry", ":("}, {teal, "fed", ":)"}, {orange, "skill","issue"}};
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
    prev_button_state = digitalRead(BUTTON_PIN);

    // WIFI setup
    WiFi.softAP(AP_SSID, AP_PASSWORD); // starts the network, returning true on success
    // WiFi.softAPIP(); // returns board's address on that network. 
    // WiFi.softAPgetStationNum(); // returns how many devices are connected.

    server.on("/", handleRoot);
    server.begin();
    server.on("/set", handleMessage);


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
    canvas.setTextDatum(ML_DATUM);
    // text = "hangry:(";
    // text_width = canvas.textWidth(text, PIXEL_FONT);
}

bool button_pressed () {
    int cur_button_state = digitalRead(BUTTON_PIN); 
    bool comp = cur_button_state == 0 && prev_button_state == 1;
    prev_button_state = cur_button_state;
    return comp;
}

void drawBanner (const Mood& mood) {
    canvas.fillSprite(mood.colour); // colour background purple
    canvas.setTextColor(TFT_WHITE, mood.colour); // white text, same background as canvas background
    canvas.drawString(mood.text,  text_x, text_y - canvas.fontHeight(PIXEL_FONT)/2, PIXEL_FONT); // draw display text to canvas
    canvas.drawString(mood.text2, text_x, text_y + canvas.fontHeight(PIXEL_FONT)/2, PIXEL_FONT); // draw display text to canvas

    // If right of text is moving off canvas  
    if (text_x + canvas.textWidth(mood.text, PIXEL_FONT) > tft.width()) {
        canvas.drawString(mood.text,  text_x - tft.width(), text_y - canvas.fontHeight(PIXEL_FONT)/2, PIXEL_FONT); // Draw a second copy (to create illusion of wrapping)
        canvas.drawString(mood.text2, text_x - tft.width(), text_y + canvas.fontHeight(PIXEL_FONT)/2, PIXEL_FONT); // draw display text to canvas

    }
    
    canvas.pushSprite(0, 0); // push all drawing to canvas
}

void advanceText () {
    text_x = text_x + 5; // shift text along
    // If text is completely out of view, let second copy's position be the main (and only) position
    if (text_x > tft.width()) {
        text_x = text_x - tft.width(); 
    }
}

void loop () {

    server.handleClient();

    if (button_pressed()) {
        show_custom = false; 
        mood_index = (mood_index + 1)%(std::size(moods));
        Serial.println(mood_index);
    }

    uint32_t now = millis();
    if (now - last_frame >= FRAME_INTERVAL) {
        last_frame = now;
        advanceText();
        if (show_custom){
            Mood mood = {magenta, custom_text.c_str(), ""};
            drawBanner(mood);     
        } else {
            drawBanner(moods[mood_index]);     
        }
    }

}

// `pio run -t upload` to push the code to the device
// `pio device monitor` to see monitor the device (and see print statements for example)