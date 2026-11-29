#include <Arduino.h>
#include <WebServer.h> // this needs to come before TFT due to a name clash  
#include <TFT_eSPI.h> // for driving display
#include <WiFi.h>
#include "secrets.h"
#include <tuple>

WebServer server(80);     // 80 is the standard HTTP port


// TODO: as the webpage gets more advanced need to move this to its own file
const char* const PAGE = R"(
    <meta name="viewport" content="width=device-width">
    <form action="/set">
    <input name="msg" maxlength="21">
    <input type="color" name = "colour">
    <button>Send</button>
    </form>
    )";

String custom_text1; // variable for storing custom text from webpage 
String custom_text2; // variable for storing custom text from webpage 
uint16_t custom_colour;
bool show_custom = false; // corresponding flag 

TFT_eSPI tft; // represents the screen 
TFT_eSprite canvas = TFT_eSprite(&tft);

std::tuple<String,String> splitAtSpace(String s) {
    s.trim(); // get rid of whitespace
    int spaceIndex = s.indexOf(' '); 
    if (spaceIndex == -1) {
        return std::make_tuple(s.substring(0,10), ""); 
    }
    return std::make_tuple(s.substring(0, spaceIndex).substring(0,10), s.substring(spaceIndex + 1).substring(0,10));
}

void handleRoot() {
    server.send(200, "text/html", PAGE);
}

void handleMessage() {
    String msg = server.arg("msg"); // get user's message from the webpage
    Serial.println(msg); // print for diagnostics
    String colour = server.arg("colour"); // get colour from the webpage
    Serial.println(colour);
    long hex = strtol(colour.c_str() + 1, nullptr, 16); // get the pointer to the start of colour, +1 shifts to next char (skipping #), convert to long hex
    std::tie(custom_text1, custom_text2) = splitAtSpace(msg);
    custom_colour = tft.color24to16(hex); 
    show_custom = true;
    server.send(200, "text/html", PAGE);
}


constexpr int LCD_POWER_CONTROL = 15;
constexpr int LEFT_BUTTON_PIN = 0;
constexpr int RIGHT_BUTTON_PIN = 14; 
constexpr int BACKLIGHT_PIN = 38; 

constexpr uint8_t BRIGHTNESS[] = {255, 150, 60, 0};   // full, hi-dim, lo-dim, off
int brightness_index = 0; 

struct Button {
    const int PIN; 
    int prev_state;
};

Button mood_button = {LEFT_BUTTON_PIN, HIGH}; 
Button brightness_button = {RIGHT_BUTTON_PIN, LOW}; 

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
  const char* text1;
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
    pinMode(LEFT_BUTTON_PIN, INPUT_PULLUP); // read button state ()
    pinMode(RIGHT_BUTTON_PIN, INPUT_PULLUP); 

    Serial.begin(115200); 
    mood_button.prev_state = digitalRead(mood_button.PIN);
    brightness_button.prev_state = digitalRead(brightness_button.PIN);

    // WIFI setup
    WiFi.softAP(AP_SSID, AP_PASSWORD); // starts the network, returning true on success
    // WiFi.softAPIP(); // returns board's address on that network. 
    // WiFi.softAPgetStationNum(); // returns how many devices are connected.

    server.on("/", handleRoot);
    server.begin();
    server.on("/set", handleMessage);


    // Drawing and canvas init 
    tft.init();  // starts the display controller
    analogWrite(38, BRIGHTNESS[brightness_index]); 
    tft.setRotation(1);

    canvas.createSprite(tft.width(), tft.height());           // once, in setup() after init and rotation

    canvas.setTextSize(5);

    mood_index = 0; 
    text_x = 0;
    text_y = tft.height()/2; 
    canvas.setTextDatum(ML_DATUM);
}

bool button_pressed(Button& button) {
    int cur_button_state = digitalRead(button.PIN); 
    bool comp = cur_button_state == 0 && button.prev_state == 1;
    button.prev_state = cur_button_state;
    return comp;
}

// bool button_pressed () {
//     int cur_button_state = digitalRead(LEFT_BUTTON_PIN); 
//     bool comp = cur_button_state == 0 && prev_button_state == 1;
//     prev_button_state = cur_button_state;
//     return comp;
// }

void drawMood(const Mood& mood, int text_x, int text_y) {
    if (mood.text2[0] == '\0') {
        // If the second string is empty, draw the string in the centre 
        canvas.drawString(mood.text1,  text_x, text_y, PIXEL_FONT); // Only one line -> centre of canvas
    } else {
        // symmetrically centred 
        canvas.drawString(mood.text1,  text_x, text_y - canvas.fontHeight(PIXEL_FONT)/2, PIXEL_FONT); // draw display text1 to canvas
        canvas.drawString(mood.text2, text_x, text_y + canvas.fontHeight(PIXEL_FONT)/2, PIXEL_FONT); // draw display text1 to canvas
    }
}

void drawBanner (const Mood& mood) {
    canvas.fillSprite(mood.colour); // colour background purple
    canvas.setTextColor(TFT_WHITE, mood.colour); // white text1, same background as canvas background

    drawMood(mood, text_x, text_y); 

    // If text (either line) is rolling off canvas, draw a second version coming from the LHS
    if (text_x + canvas.textWidth(mood.text1, PIXEL_FONT) > tft.width() || 
        text_x + canvas.textWidth(mood.text2, PIXEL_FONT) > tft.width()) {
        drawMood(mood, text_x - tft.width(), text_y); 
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

    // If mood button pressed, change cycle mood
    if (button_pressed(mood_button)) {
        show_custom = false; 
        mood_index = (mood_index + 1)%(std::size(moods));
        Serial.println(mood_index);
    }

    // If brightness button pressed, cycle brightness
    if (button_pressed(brightness_button)) {
        brightness_index = (brightness_index + 1)%(std::size(BRIGHTNESS));
        analogWrite(38, BRIGHTNESS[brightness_index]);
    }

    uint32_t now = millis();
    if (now - last_frame >= FRAME_INTERVAL) {
        last_frame = now;
        advanceText();
        if (show_custom){
            // Create a custom mood
            Mood mood = {custom_colour, custom_text1.c_str(), custom_text2.c_str()};
            drawBanner(mood);     
        } else {
            // Use a preset mood
            drawBanner(moods[mood_index]);     
        }
    }

}

// `pio run -t upload` to push the code to the device
// `pio device monitor` to see monitor the device (and see print statements for example)