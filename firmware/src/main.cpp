#include <Arduino.h>
#include <USB.h>
#include <USBCDC.h>
#include <Wire.h>
#include <ArduinoJson.h>
#include <Adafruit_NeoPixel.h>
#include <Adafruit_SH110X.h>
#include <cstring>

namespace {
constexpr int LED_PIN = 12, LED_COUNT = 3, OLED_SDA = 33, OLED_SCL = 35;
constexpr uint8_t OLED_ADDRS[] = {0x3C, 0x3D};
constexpr uint8_t BRIGHTNESS = 32;
constexpr uint32_t HEARTBEAT_MS = 6000, PARTIAL_MS = 1000;
constexpr size_t MAX_LINE = 512;
USBCDC port;
Adafruit_NeoPixel pixels(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);
Adafruit_SH1106G oled(128, 64, &Wire, -1);
enum class Tri { Unknown, No, Yes };
enum class Presence { Unknown, Available, Busy, Away, DoNotDisturb, InACall, InAMeeting, Presenting, BeRightBack, Offline };
struct Snapshot {
    bool readerOk = false;
    Presence availability = Presence::Unknown;
    Tri meeting = Tri::Unknown;
    Tri muted = Tri::Unknown;
};
Snapshot current;
char line[MAX_LINE + 1];
size_t used = 0;
bool discarding = false, received = false, hasOLED = false;
uint32_t lastByte = 0, lastValid = 0, lastRender = 0, bootTime = 0;

const char* presenceText(Presence p) {
    switch (p) {
        case Presence::Available: return "Available";
        case Presence::Busy: return "Busy";
        case Presence::Away: return "Away";
        case Presence::DoNotDisturb: return "Do not disturb";
        case Presence::InACall: return "In a call";
        case Presence::InAMeeting: return "In a meeting";
        case Presence::Presenting: return "Presenting";
        case Presence::BeRightBack: return "Be right back";
        case Presence::Offline: return "Offline";
        default: return "Unknown";
    }
}
bool parsePresence(JsonVariantConst v, Presence& out) {
    if (v.isNull()) { out = Presence::Unknown; return true; }
    if (!v.is<const char*>()) return false;
    const char* s = v.as<const char*>();
    struct Mapping { const char* name; Presence value; };
    static const Mapping names[] = {
        {"Available", Presence::Available}, {"Busy", Presence::Busy}, {"Away", Presence::Away},
        {"DoNotDisturb", Presence::DoNotDisturb}, {"InACall", Presence::InACall},
        {"InAMeeting", Presence::InAMeeting}, {"Presenting", Presence::Presenting},
        {"BeRightBack", Presence::BeRightBack}, {"Offline", Presence::Offline}
    };
    for (const auto& m : names) {
        if (strcmp(s, m.name) == 0) { out = m.value; return true; }
    }
    return false;
}
bool parseTri(JsonVariantConst v, Tri& out) {
    if (v.isNull()) { out = Tri::Unknown; return true; }
    if (!v.is<bool>()) return false;
    out = v.as<bool>() ? Tri::Yes : Tri::No;
    return true;
}
bool parseSnapshot(const char* bytes, size_t count, Snapshot& out) {
    // Reject trailing non-whitespace, multiple roots and embedded NULs.
    // ArduinoJson otherwise permits trailing characters after a root object.
    bool quoted = false, escaped = false, ended = false;
    int depth = 0;
    if (!count || bytes[0] != '{') return false;
    for (size_t i = 0; i < count; ++i) {
        const char c = bytes[i];
        if (!c) return false;
        if (ended) { if (c != ' ' && c != '\t' && c != '\r') return false; continue; }
        if (quoted) {
            if (escaped) escaped = false;
            else if (c == '\\') escaped = true;
            else if (c == '"') quoted = false;
            continue;
        }
        if (c == '"') quoted = true;
        else if (c == '{' || c == '[') ++depth;
        else if (c == '}' || c == ']') { if (--depth == 0) ended = true; }
    }
    if (!ended || quoted || depth != 0) return false;
    StaticJsonDocument<768> doc;
    if (deserializeJson(doc, bytes, count, DeserializationOption::NestingLimit(2))) return false;
    if (!doc.is<JsonObject>()) return false;
    JsonObjectConst obj = doc.as<JsonObjectConst>();
    const char* keys[] = {"v", "seq", "readerOk", "availability", "inMeeting", "muted"};
    if (obj.size() != 6) return false;
    for (auto key : keys) if (!obj.containsKey(key)) return false;
    if (!obj["v"].is<int>() || obj["v"].as<int>() != 1 ||
        !obj["seq"].is<uint32_t>() || !obj["readerOk"].is<bool>()) return false;
    Snapshot next;
    next.readerOk = obj["readerOk"].as<bool>();
    if (!parsePresence(obj["availability"], next.availability) ||
        !parseTri(obj["inMeeting"], next.meeting) || !parseTri(obj["muted"], next.muted)) return false;
    if (!next.readerOk && (next.availability != Presence::Unknown ||
        next.meeting != Tri::Unknown || next.muted != Tri::Unknown)) return false;
    out = next;
    return true;
}
void readSerial() {
    const uint32_t now = millis();
    if (used && now - lastByte >= PARTIAL_MS) {
        used = 0;
        discarding = true;  // Drop the remainder of a timed-out frame.
    }
    // Bound work per loop even under sustained malformed traffic.
    for (int budget = 0; budget < 1024 && port.available(); ++budget) {
        const int raw = port.read();
        if (raw < 0) break;
        char c = static_cast<char>(raw);
        lastByte = millis();
        if (c == '\n') {
            if (!discarding && used) {
                Snapshot parsed;
                if (parseSnapshot(line, used, parsed)) {
                    current = parsed;
                    received = true;
                    lastValid = millis();
                }
            }
            used = 0;
            discarding = false;
        } else if (!discarding) {
            if (used == MAX_LINE || c == '\0') { used = 0; discarding = true; }
            else line[used++] = c;
        }
    }
}
uint32_t availabilityColor(Presence p) {
    switch (p) {
        case Presence::Available: return pixels.Color(0, 255, 0);
        case Presence::Away: case Presence::BeRightBack: return pixels.Color(255, 110, 0);
        case Presence::Busy: case Presence::DoNotDisturb: case Presence::InACall:
        case Presence::InAMeeting: case Presence::Presenting: return pixels.Color(255, 0, 0);
        case Presence::Offline: return 0;
        default: return pixels.Color(50, 50, 50);
    }
}
void render(uint32_t now) {
    const bool fresh = received && now - lastValid < HEARTBEAT_MS;
    const bool waiting = !received && now - bootTime < HEARTBEAT_MS;
    const bool known = fresh && current.readerOk;
    const uint32_t unknown = pixels.Color(50, 50, 50);
    if (!fresh && !waiting) {
        uint32_t blink = (now / 500 % 2) ? unknown : 0;
        for (int i = 0; i < LED_COUNT; ++i) pixels.setPixelColor(i, blink);
    } else {
        pixels.setPixelColor(0, known ? availabilityColor(current.availability) : unknown);
        pixels.setPixelColor(1, !known || current.meeting == Tri::Unknown ? unknown :
                             current.meeting == Tri::Yes ? pixels.Color(255, 0, 0) : 0);
        pixels.setPixelColor(2, !known || current.muted == Tri::Unknown ? unknown :
                             current.muted == Tri::Yes ? pixels.Color(255, 0, 0) : pixels.Color(0, 255, 0));
    }
    pixels.show();
    if (!hasOLED) return;
    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setTextColor(SH110X_WHITE);
    oled.setCursor(0, 0);
    oled.println("DeskSignal");
    oled.drawLine(0, 10, 127, 10, SH110X_WHITE);
    oled.setCursor(0, 15);
    oled.println(!fresh ? (waiting ? "Waiting for USB" : "Disconnected") :
                 !known ? "Reader unavailable" : presenceText(current.availability));
    oled.setCursor(0, 30);
    oled.println(!known || current.meeting == Tri::Unknown ? "Meeting: Unknown" :
                 current.meeting == Tri::Yes ? "Meeting detected" : "Meeting: No");
    oled.setCursor(0, 45);
    oled.println(!known || current.muted == Tri::Unknown ? "Teams mic: Unknown" :
                 current.muted == Tri::Yes ? "Teams mic: Muted" : "Teams mic: Unmuted");
    oled.display();
}
}
void setup() {
    bootTime = millis();
    pixels.begin();
    pixels.setBrightness(BRIGHTNESS);
    pixels.clear();
    pixels.show();
    port.begin(115200);
    USB.begin();
    Wire.begin(OLED_SDA, OLED_SCL);
    Wire.setClock(100000);
    Wire.setTimeOut(30);
    for (const uint8_t address : OLED_ADDRS) {
        Wire.beginTransmission(address);
        if (Wire.endTransmission() == 0) {
            hasOLED = oled.begin(address, false);
            break;
        }
    }
    render(millis());
}
void loop() {
    readSerial();
    const uint32_t now = millis();
    if (now - lastRender >= 100) {
        lastRender = now;
        render(now);
    }
    delay(1);
}
