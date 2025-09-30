/*  ULTIMA VERSIÓN ACTUALIZADA Y FUNCIONAL.
 *   
 *   GUARDA 3 PRESETS REPROGRAMABLES
 *   
 *   TIENE FUNCION BASS Y FUNCION FX/POLY
 *   
 *   SALIDA POTENCIADA MONO.
 *   
 *   
 *   BUGS: A VECES AL BOOTEAR NO CONECTA.
 *   MEJORAR LA RUEDA DE VOLUMEN Y EL CASE.
 */

#include <EEPROM.h>
#include <MIDI.h>

/* QUE ONDA ESTO VA O NO ?? */
MIDI_CREATE_DEFAULT_INSTANCE();

//DISPLAY
#include <Wire.h>  // Enable this line if using Arduino Uno, Mega, etc.
#include "Adafruit_LEDBackpack.h"
#include <SPI.h>
Adafruit_7segment matrix = Adafruit_7segment();
int eeAddress = 0;

struct Preset {
  int field1;
  int field2;
  int field3;
  int field4;
};

int grounded[] = { 8, 23, 25, 27, 29, 31 };

int piezo[] = {
  53, 52, 51, 50, 49, 48, 47, 46, 45, 44, 43, 42, 41
};
int note[] = {
  48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60
};

int leds[] = {
  32, 33, 34, 35, 36, 37, 38, 39, 40
};

#define InputCount 13
#define groundedSize 6
#define pinsSize 13
#define notasSize 13
#define ledsSize 9

#define pinBass 22
#define pinDrums 26
#define pinPoly A5  //RESERVED
#define pinDeveloper 30
#define pinOctave 28
#define pinRecord 24

boolean activado[pinsSize];

int developerMode;
int octaveMode;
int recordMode;
int mode = 1;
int drums;
int bass;
int velocityReading;

int octave = 0;
int octave2 = 0;
int developerState = 0;
int octaveState = 0;
int recordState = 0;

int posicionMode2;
int posicionMode1;

int programingTime = 250;
int pinCounter = 1;
int pinCounter2 = 1;
int pinCounter3 = 1;

//display
int numeroDig1;
int numeroDig2;
int num;

void setup() {
  matrix.begin(0x70);
  matrix.blinkRate(0);
  matrix.setBrightness(1);

  for (int i = 0; i < pinsSize; i++) {
    pinMode(piezo[i], INPUT_PULLUP);
  }

  for (int i = 0; i < groundedSize; i++) {
    pinMode(grounded[i], OUTPUT);
    digitalWrite(grounded[i], LOW);
  }
  for (int i = 0; i < ledsSize; i++) {
    pinMode(leds[i], OUTPUT);
    digitalWrite(leds[i], LOW);
  }

  pinMode(pinBass, INPUT_PULLUP);
  pinMode(pinDrums, INPUT_PULLUP);
  pinMode(pinPoly, INPUT_PULLUP);
  pinMode(pinDeveloper, INPUT_PULLUP);
  pinMode(pinOctave, INPUT_PULLUP);
  pinMode(pinRecord, INPUT_PULLUP);
  //lo usamos como 5v para el pote
  pinMode(10, OUTPUT);
  digitalWrite(10, HIGH);

  cleanLeds();

  MIDI.begin();
  Serial.begin(115200);
}

void loop() {

  display7seg();
  modeSelect();
  checkMode();
  //checkPresets();  //porque va comentado?
  notePlaying();
}

void cleanLeds() {
  digitalWrite(40, HIGH);
  digitalWrite(39, HIGH);
  digitalWrite(38, HIGH);
  digitalWrite(37, HIGH);
  digitalWrite(36, HIGH);
  digitalWrite(35, HIGH);
  digitalWrite(34, HIGH);
}

void testKeys() {
  for (int i = 0; i < InputCount; i++) {
    Serial.println("PIN");
    Serial.println(piezo[i]);
    Serial.println("STATUS");
    Serial.println(digitalRead(piezo[i]));
    delay(1000);
  }
}

void display7seg() {
  if (octaveState == 0) {
    if (mode == 1) {
      numeroDig1 = posicionMode1 / 10;
      num = posicionMode1 - (numeroDig1 * 10);
      numeroDig2 = num / 1;

      matrix.writeDigitNum(0, numeroDig1, 1);
      matrix.writeDigitNum(1, numeroDig2, 0);
    } else if (mode == 2) {
      numeroDig1 = posicionMode2 / 10;
      num = posicionMode2 - (numeroDig1 * 10);
      numeroDig2 = num / 1;

      matrix.writeDigitNum(0, numeroDig1, 0);
      matrix.writeDigitNum(1, numeroDig2, 1);
    }
    matrix.writeDisplay();
  } else {
    return;
  }
}
void octaveSelect() {
  //Serial.println("Octave Programming mode" + 54  - 58 );
  digitalWrite(38, LOW);
  digitalWrite(40, LOW);

  int presetPlus = digitalRead(43);
  int presetMinus = digitalRead(47);

  MIDI.sendControlChange(7, 127, mode);
  delay(programingTime);

  if (mode == 1) {
    if (octave == -1) {
      matrix.print(12345, DEC);
      matrix.writeDigitNum(1, 1);
    } else {
      matrix.writeDigitNum(0, 128);
      matrix.writeDigitNum(1, octave);
    }
  } else if (mode == 2) {
    if (octave2 == -1) {
      matrix.print(12345, DEC);
      matrix.writeDigitNum(1, 1);
    } else {
      matrix.writeDigitNum(0, 128);
      matrix.writeDigitNum(1, octave2);
    }
  }

  matrix.writeDisplay();


  if (presetPlus == LOW && mode == 1) {
    octave++;
    if (octave >= 1) {
      octave = 1;
    }
  }
  if (presetMinus == LOW && mode == 1) {
    octave--;
    if (octave <= (-1)) {
      octave = -1;
    }
  }
  if (presetPlus == LOW && mode == 2) {
    octave2++;
    if (octave2 >= 1) {
      octave2 = 1;
    }
  }
  if (presetMinus == LOW && mode == 2) {
    octave2--;
    if (octave2 <= (-1)) {
      octave2 = -1;
    }
  }
}
void modeSelect() {
  if (digitalRead(pinBass) == LOW) {
    mode = 1;
    cleanLeds();
  } else if (digitalRead(pinDrums) == LOW) {
    mode = 2;
    cleanLeds();
  }
  if (mode == 1) {
    digitalWrite(37, LOW);
  } else if (mode == 2) {
    digitalWrite(36, LOW);
  }
}
void notePlaying() {
  velocityReading = analogRead(A0);
  velocityReading = constrain(velocityReading, 0, 1023);
  velocityReading = map(velocityReading, 0, 1023, 0, 127);

  if (developerState == 0 && octaveState == 0) {

    for (int i = 0; i < InputCount; i++) {

      //Serial.println(note[i]);
      if (digitalRead(piezo[i]) == 0 && !activado[i]) {

        if (mode == 1) {

          if (octave == 0) {
            MIDI.sendNoteOn(note[i], velocityReading, mode);
          } else if (octave == 1) {
            MIDI.sendNoteOn(note[i] + 12, velocityReading, mode);
          } else if (octave == -1) {
            MIDI.sendNoteOn(note[i] - 12, velocityReading, mode);
          }
        }

        if (mode == 2) {

          if (octave2 == 0) {
            MIDI.sendNoteOn(note[i], velocityReading, mode);
          } else if (octave2 == 1) {
            MIDI.sendNoteOn(note[i] + 12, velocityReading, mode);
          } else if (octave2 == -1) {
            MIDI.sendNoteOn(note[i] - 12, velocityReading, mode);
          }
        }

        activado[i] = true;
      }

      if (digitalRead(piezo[i]) == 1 && activado[i]) {

        if (mode == 1) {
          if (octave == 0) {
            MIDI.sendNoteOff(note[i], 0, mode);
          } else if (octave == 1) {
            MIDI.sendNoteOff(note[i] + 12, 0, mode);
          } else if (octave == -1) {
            MIDI.sendNoteOff(note[i] - 12, 0, mode);
          }
        }
        if (mode == 2) {
          if (octave2 == 0) {
            MIDI.sendNoteOff(note[i], 0, mode);
          } else if (octave2 == 1) {
            MIDI.sendNoteOff(note[i] + 12, 0, mode);
          } else if (octave2 == -1) {
            MIDI.sendNoteOff(note[i] - 12, 0, mode);
          }
        }
        activado[i] = false;
      }
    }
  }
}


void checkMode() {
  developerMode = digitalRead(pinDeveloper);

  if (developerState == 1) {
    programSelect();
  }
  if (developerMode == 0) {
    pinCounter++;
  }
  if (developerMode == 0 && developerState == 0 && pinCounter >= 150) {
    pinCounter = 0;
    developerState = 1;
    matrix.blinkRate(1);
    matrix.setBrightness(15);
  }

  if (developerMode == 0 && developerState == 1 && pinCounter >= 3) {
    pinCounter = 0;
    developerState = 0;
    matrix.setBrightness(1);
    matrix.blinkRate(0);
    cleanLeds();
  }

  octaveMode = digitalRead(pinOctave);

  if (octaveState == 1) {
    octaveSelect();
  }
  if (octaveMode == 0) {
    pinCounter2++;
  }
  if (octaveMode == 0 && octaveState == 0 && pinCounter2 >= 150) {
    pinCounter2 = 0;
    octaveState = 1;
    matrix.blinkRate(1);
    matrix.setBrightness(15);
  }
  if (octaveMode == 0 && octaveState == 1 && pinCounter2 >= 3) {
    pinCounter2 = 0;
    octaveState = 0;
    matrix.setBrightness(1);
    matrix.blinkRate(0);
    cleanLeds();
  }

  recordMode = digitalRead(pinRecord);

  if (recordState == 1) {
    recordPresets();
  }
  if (recordMode == 0) {
    pinCounter3++;
  }
  if (recordMode == 0 && recordState == 0 && pinCounter3 >= 150) {
    pinCounter3 = 0;
    recordState = 1;
    matrix.blinkRate(1);
    matrix.setBrightness(15);
  }

  if (recordMode == 0 && recordState == 1 && pinCounter3 >= 3) {
    pinCounter3 = 0;
    recordState = 0;
    matrix.setBrightness(1);
    matrix.blinkRate(0);
    cleanLeds();
  }
}

void snake() {
  int i, snake[] = { 3, 6, 12, 24, 48, 33, 0 };
  char Str[4];
  for (int i = 0; i < 6; i++) {
    matrix.writeDigitRaw(0, snake[i]);
    matrix.writeDigitRaw(1, snake[i]);
    matrix.writeDigitRaw(3, snake[i]);
    matrix.writeDigitRaw(4, snake[i]);
    matrix.writeDisplay();
    delay(100);
  }
}

void programSelect() {
  delay(programingTime);

  cleanLeds();
  checkPresets();

  digitalWrite(40, LOW);
  digitalWrite(39, LOW);
  digitalWrite(38, LOW);

  int presetPlus = digitalRead(41);
  int presetMinus = digitalRead(42);

  if (presetPlus == LOW && mode == 1) {
    posicionMode1++;
    if (posicionMode1 >= 26) {
      posicionMode1 = 26;
    }
  }
  if (presetPlus == LOW && mode == 2) {
    posicionMode2++;
    if (posicionMode2 >= 26) {
      posicionMode2 = 26;
    }
  }
  if (presetMinus == LOW && mode == 1) {
    posicionMode1--;
    if (posicionMode1 <= 0) {
      posicionMode1 = 0;
    }
  }
  if (presetMinus == LOW && mode == 2) {
    posicionMode2--;
    if (posicionMode2 <= 0) {
      posicionMode2 = 0;
    }
  }

  if (mode == 2) {
    switch (posicionMode2) {
      case 0:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 1:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 2:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 3:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 4:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 5:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 6:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 7:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 8:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 9:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 10:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 11:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 12:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 13:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 14:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 15:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 16:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 17:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 18:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 19:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 20:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 21:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 22:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 23:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 24:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 25:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
      case 26:
        MIDI.sendProgramChange(posicionMode2, mode);
        break;
    }
  }
  if (mode == 1) {
    switch (posicionMode1) {
      case 0:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 1:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 2:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 3:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 4:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 5:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 6:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 7:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 8:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 9:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 10:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 11:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 12:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 13:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 14:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 15:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 16:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 17:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 18:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 19:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 20:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 21:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 22:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 23:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 24:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 25:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
      case 26:
        MIDI.sendProgramChange(posicionMode1, mode);
        break;
    }
  }
}
void checkPresets() {

  int presetUno = digitalRead(47);
  int presetDos = digitalRead(45);
  int presetTres = digitalRead(43);

  Preset uno;
  Preset dos;
  Preset tres;

  if (presetUno == LOW) {
    cleanLeds();
    digitalWrite(40, LOW);

    eeAddress = 0;
    EEPROM.get(eeAddress, uno);
    mode = 1;
    MIDI.sendProgramChange(uno.field1, mode);
    posicionMode1 = uno.field1;
    octave = uno.field3;
    delay(500);
    mode = 2;
    MIDI.sendProgramChange(uno.field2, mode);
    posicionMode2 = uno.field2;
    octave2 = uno.field4;

    snake();
    delay(1000);
    mode = 1;
    cleanLeds();
    outOfProgram();
  }
  if (presetDos == LOW) {
    cleanLeds();
    digitalWrite(39, LOW);

    eeAddress = sizeof(uno);

    EEPROM.get(eeAddress, dos);
    mode = 1;
    MIDI.sendProgramChange(dos.field1, mode);
    posicionMode1 = dos.field1;
    octave = dos.field3;
    delay(500);
    mode = 2;
    MIDI.sendProgramChange(dos.field2, mode);
    posicionMode2 = dos.field2;
    octave2 = dos.field4;

    snake();
    delay(1000);
    mode = 1;
    cleanLeds();
    outOfProgram();
  }
  if (presetTres == LOW) {
    cleanLeds();
    digitalWrite(38, LOW);

    eeAddress = sizeof(uno) + sizeof(dos);

    EEPROM.get(eeAddress, tres);
    mode = 1;
    MIDI.sendProgramChange(tres.field1, mode);
    posicionMode1 = tres.field1;
    octave = tres.field3;
    delay(500);
    mode = 2;
    MIDI.sendProgramChange(tres.field2, mode);
    posicionMode2 = tres.field2;
    octave2 = tres.field4;

    snake();
    delay(1000);
    mode = 1;
    cleanLeds();
    outOfProgram();
  }
}

void recordPresets() {
  //snake();

  int presetUno = digitalRead(47);
  int presetDos = digitalRead(45);
  int presetTres = digitalRead(43);

  MIDI.sendControlChange(7, 127, mode);
  delay(programingTime);

  Preset uno = {
    posicionMode1,
    posicionMode2,
    octave,
    octave2
  };

  Preset dos = {
    posicionMode1,
    posicionMode2,
    octave,
    octave2
  };

  Preset tres = {
    posicionMode1,
    posicionMode2,
    octave,
    octave2
  };

  if (presetUno == LOW) {
    cleanLeds();
    digitalWrite(40, LOW);
    eeAddress = 0;
    EEPROM.put(eeAddress, uno);
    snake();
    digitalWrite(40, LOW);
    delay(1000);
    cleanLeds();
    outOfProgram();
  }
  if (presetDos == LOW) {
    cleanLeds();
    digitalWrite(39, LOW);
    eeAddress = sizeof(uno);
    EEPROM.put(eeAddress, dos);
    snake();
    digitalWrite(39, LOW);
    delay(1000);
    cleanLeds();
    outOfProgram();
  }
  if (presetTres == LOW) {
    cleanLeds();
    digitalWrite(38, LOW);
    eeAddress = sizeof(uno) + sizeof(dos);
    EEPROM.put(eeAddress, tres);
    snake();
    digitalWrite(38, LOW);
    delay(1000);
    cleanLeds();
    outOfProgram();
  }
}

void outOfProgram() {
  developerState = 0;
  recordState = 0;
  octaveState = 0;
  pinCounter = 0;
  pinCounter2 = 0;
  pinCounter3 = 0;
  recordState = 0;
  matrix.setBrightness(1);
  matrix.blinkRate(0);
  mode = 1;
}
