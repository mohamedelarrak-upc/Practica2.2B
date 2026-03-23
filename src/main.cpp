#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

// ── CONFIG ──────────────────────────────────────────────────────────────────
#define SIGNAL_PIN  34
#define QUEUE_SIZE  16

const char* SSID = "Wi-Fi Free";
const char* PASS = "12345678";

// ── COLA CIRCULAR ────────────────────────────────────────────────────────────
volatile uint64_t queue[QUEUE_SIZE];
volatile uint8_t  head = 0, count = 0;

void IRAM_ATTR queue_push(uint64_t val) {
    queue[head] = val;
    head = (head + 1) % QUEUE_SIZE;
    if (count < QUEUE_SIZE) count++;
}

// ── ISR ──────────────────────────────────────────────────────────────────────
volatile uint64_t lastTime = 0;
volatile bool firstPulse = true;
hw_timer_t* timer = NULL;

void IRAM_ATTR onEdge() {
    uint64_t now = timerRead(timer);
    if (firstPulse) { firstPulse = false; lastTime = now; return; }
    uint64_t period = now - lastTime;
    lastTime = now;
    if (period > 0) queue_push(period);
}

// ── CALCULOS + WEB ───────────────────────────────────────────────────────────
float fMax = 0, fMed = 0, fMin = 0;
WebServer server(80);

void calcFreqs() {
    if (count < 2) return;
    uint64_t minP = UINT64_MAX, maxP = 0;
    double sum = 0;
    uint8_t n = count;
    for (uint8_t i = 0; i < n; i++) sum += queue[i];
    for (uint8_t i = 0; i < n; i++) {
        if (queue[i] < minP) minP = queue[i];
        if (queue[i] > maxP) maxP = queue[i];
    }
    fMax = 1e6f / minP;
    fMed = 1e6f / (sum / n);
    fMin = 1e6f / maxP;
}

void handleRoot() {
    String html = "<html><head><meta http-equiv='refresh' content='2'>"
        "<style>body{font-family:monospace;background:#0a0e1a;color:#00d4ff;"
        "display:flex;flex-direction:column;align-items:center;padding:2rem;}"
        "h1{font-size:2rem;margin-bottom:2rem;}"
        ".card{background:#0f1629;border:1px solid #1e3a5f;border-radius:6px;"
        "padding:1.5rem 2rem;margin:0.5rem;min-width:200px;text-align:center;}"
        ".val{font-size:2.5rem;font-weight:bold;} .lbl{font-size:0.8rem;opacity:0.6;}"
        ".max{color:#ff6b35;} .med{color:#00d4ff;} .min{color:#39ff14;}"
        "</style></head><body>"
        "<h1>&#9190; FREQ METER</h1>"
        "<div class='card'><div class='lbl'>F MAXIMA</div>"
        "<div class='val max'>" + String(fMax,2) + " Hz</div></div>"
        "<div class='card'><div class='lbl'>F MEDIA</div>"
        "<div class='val med'>" + String(fMed,2) + " Hz</div></div>"
        "<div class='card'><div class='lbl'>F MINIMA</div>"
        "<div class='val min'>" + String(fMin,2) + " Hz</div></div>"
        "</body></html>";
    server.send(200, "text/html", html);
}

// ── SETUP / LOOP ─────────────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    timer = timerBegin(0, 80, true);   // 1 tick = 1µs
    pinMode(SIGNAL_PIN, INPUT);
    attachInterrupt(digitalPinToInterrupt(SIGNAL_PIN), onEdge, RISING);
    WiFi.softAP(SSID, PASS);
    server.on("/", handleRoot);
    server.begin();
    Serial.println("IP: " + WiFi.softAPIP().toString());
}

void loop() {
    server.handleClient();
    calcFreqs();
    Serial.printf("Fmax=%.2f Fmed=%.2f Fmin=%.2f\n", fMax, fMed, fMin);
    delay(1000);
}