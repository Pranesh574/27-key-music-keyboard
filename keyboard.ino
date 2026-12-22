#include <avr/pgmspace.h>
#include <stdlib.h>
#include <string.h>

const uint8_t ROWS = 3;
const uint8_t COLS = 9;
const uint8_t TOTAL_KEYS = ROWS * COLS; // 27

const uint8_t ROW_PINS[ROWS] = {22, 23, 24};
const uint8_t COL_PINS[COLS] = {30, 31, 32, 33, 34, 35, 36, 37, 38};

const uint8_t PIN_PIEZO_A = 8;
const uint8_t PIN_PIEZO_B = 9;

const char* const NOTE_NAMES[TOTAL_KEYS] = {
  "C3",  "C#3", "D3",  "D#3", "E3",  "F3",  "F#3", "G3",  "G#3",
  "A3",  "A#3", "B3",  "C4",  "C#4", "D4",  "D#4", "E4",  "F4",
  "F#4", "G4",  "G#4", "A4",  "A#4", "B4",  "C5",  "C#5", "D5"
};

const uint16_t NOTE_HZ[TOTAL_KEYS] = {
  131, 139, 147, 156, 165, 175, 185, 196, 208,
  220, 233, 247, 262, 277, 294, 311, 330, 349,
  370, 392, 415, 440, 466, 494, 523, 554, 587
};

struct NoteEvent {
  uint8_t noteIdx; // 0..26, 255 = rest
  uint16_t durMs;
  uint16_t gapMs;
};

// C4=12, D4=14, D#4=15, E4=16, F4=17, G4=19, A4=21, B4=23, C5=24, D5=26
const NoteEvent SONG_TWINKLE[] PROGMEM = {
  {12, 260, 40}, {12, 260, 40}, {19, 260, 40}, {19, 260, 40},
  {21, 260, 40}, {21, 260, 40}, {19, 520, 80},
  {17, 260, 40}, {17, 260, 40}, {16, 260, 40}, {16, 260, 40},
  {14, 260, 40}, {14, 260, 40}, {12, 520, 80}
};

const NoteEvent SONG_AIRTEL_PHONK[] PROGMEM = {
  {12, 130, 30}, {19, 130, 30}, {15, 130, 30}, {19, 180, 50},
  {12, 130, 30}, {17, 130, 30}, {14, 130, 30}, {19, 220, 70},
  {12, 110, 25}, {12, 110, 25}, {24, 160, 40}, {19, 260, 80}
};

const NoteEvent SONG_XMAS[] PROGMEM = {
  {19, 240, 35}, {24, 240, 35}, {24, 120, 20}, {26, 120, 20},
  {24, 120, 20}, {23, 120, 20}, {21, 260, 40}, {21, 260, 40},
  {21, 260, 40}, {14, 260, 40}, {14, 120, 20}, {16, 120, 20},
  {14, 120, 20}, {12, 260, 40}, {19, 260, 40}
};

uint8_t lastKeyState[ROWS][COLS];
unsigned long lastScan = 0;
uint8_t harmonyMode = 0; // 0 = octave down, 1 = fifth, 2 = unison

const NoteEvent* activeSong = nullptr;
uint8_t activeSongLen = 0;
uint8_t songPos = 0;
unsigned long nextNoteAt = 0;
bool songPlaying = false;

void stopSong() {
  songPlaying = false;
  activeSong = nullptr;
  noTone(PIN_PIEZO_A);
  noTone(PIN_PIEZO_B);
  Serial.println("Song stopped.");
}

void startSong(char code) {
  if (code == 't') {
    activeSong = SONG_TWINKLE;
    activeSongLen = sizeof(SONG_TWINKLE) / sizeof(SONG_TWINKLE[0]);
    Serial.println("Playing: Twinkle, Twinkle, Little Star");
  } else if (code == 'a') {
    activeSong = SONG_AIRTEL_PHONK;
    activeSongLen = sizeof(SONG_AIRTEL_PHONK) / sizeof(SONG_AIRTEL_PHONK[0]);
    Serial.println("Playing: Airtel Phonk (synth riff)");
  } else if (code == 'i') {
    activeSong = SONG_XMAS;
    activeSongLen = sizeof(SONG_XMAS) / sizeof(SONG_XMAS[0]);
    Serial.println("Playing: We Wish You a Merry Christmas");
  } else {
    return;
  }

  songPos = 0;
  songPlaying = true;
  nextNoteAt = millis();
}

void playKey(uint8_t keyIdx) {
  if (keyIdx >= TOTAL_KEYS) return;
  uint16_t hz = NOTE_HZ[keyIdx];
  uint16_t subHz = (harmonyMode == 1) ? (uint16_t)(hz * 1.5f)
                 : (harmonyMode == 2) ? hz
                                      : (hz / 2);

  tone(PIN_PIEZO_A, hz, 160);
  tone(PIN_PIEZO_B, subHz, 160);

  Serial.print(NOTE_NAMES[keyIdx]);
  Serial.print(" | A=");
  Serial.print(hz);
  Serial.print("Hz B=");
  Serial.print(subHz);
  Serial.println("Hz");
}

void updateSong() {
  if (!songPlaying || !activeSong) return;
  unsigned long now = millis();
  if (now < nextNoteAt) return;

  if (songPos >= activeSongLen) {
    stopSong();
    return;
  }

  NoteEvent ev;
  memcpy_P(&ev, &activeSong[songPos], sizeof(NoteEvent));
  songPos++;

  if (ev.noteIdx < TOTAL_KEYS) {
    uint16_t hz = NOTE_HZ[ev.noteIdx];
    uint16_t subHz = (harmonyMode == 1) ? (uint16_t)(hz * 1.5f)
                   : (harmonyMode == 2) ? hz
                                        : (hz / 2);
    tone(PIN_PIEZO_A, hz, ev.durMs);
    tone(PIN_PIEZO_B, subHz, ev.durMs);
  }

  nextNoteAt = now + ev.durMs + ev.gapMs;
}

int findNoteIndex(const String& raw) {
  String s = raw;
  s.trim();
  s.toUpperCase();
  s.replace("BB", "A#");
  s.replace("DB", "C#");
  s.replace("EB", "D#");
  s.replace("GB", "F#");
  s.replace("AB", "G#");

  for (uint8_t i = 0; i < TOTAL_KEYS; i++) {
    if (s == NOTE_NAMES[i]) return i;
  }
  return -1;
}

void handleSerial() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;

  String lower = cmd;
  lower.toLowerCase();

  if (lower == "t" || lower == "a" || lower == "i") {
    startSong(lower.charAt(0));
    return;
  }
  if (lower == "s") {
    stopSong();
    return;
  }
  if (lower == "h") {
    harmonyMode = (harmonyMode + 1) % 3;
    Serial.print("Harmony mode -> ");
    Serial.println(harmonyMode);
    return;
  }

  int idx = findNoteIndex(cmd);
  if (idx >= 0) {
    stopSong();
    playKey((uint8_t)idx);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_PIEZO_A, OUTPUT);
  pinMode(PIN_PIEZO_B, OUTPUT);

  for (uint8_t r = 0; r < ROWS; r++) {
    pinMode(ROW_PINS[r], OUTPUT);
    digitalWrite(ROW_PINS[r], HIGH);
  }

  for (uint8_t c = 0; c < COLS; c++) {
    pinMode(COL_PINS[c], INPUT_PULLUP);
    for (uint8_t r = 0; r < ROWS; r++) {
      lastKeyState[r][c] = HIGH;
    }
  }

  Serial.println("27-key Mega synth ready (C3-D5). Commands: t, a, i, s, h, or note name.");
}

void loop() {
  handleSerial();
  updateSong();

  unsigned long now = millis();
  if (now - lastScan < 10) return;
  lastScan = now;

  for (uint8_t r = 0; r < ROWS; r++) {
    digitalWrite(ROW_PINS[r], LOW);
    for (uint8_t c = 0; c < COLS; c++) {
      uint8_t state = digitalRead(COL_PINS[c]);
      if (state == LOW && lastKeyState[r][c] == HIGH) {
        stopSong();
        playKey(r * COLS + c);
      }
      lastKeyState[r][c] = state;
    }
    digitalWrite(ROW_PINS[r], HIGH);
  }
}
