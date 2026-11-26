/*
 * Smart Occupancy Monitoring and Access Control System
 * ----------------------------------------------------
 * Platform : Arduino Uno (Tinkercad simulation)
 *
 * Two push buttons simulate people entering and leaving a facility.
 * A 16x2 LCD shows current occupancy and remaining capacity, a green LED
 * means "space available" and a red LED means "facility full".
 *
 * Concepts demonstrated:
 *   - struct OccupancyRecord / struct Button  : structures
 *   - OccupancyRecord *facility               : pointer to a heap record
 *   - malloc() / free()                       : dynamic memory
 *   - millis()                                : non-blocking debounce + LCD refresh
 *   - Serial Monitor                          : events, statistics, errors
 *
 * Wiring (see README.md for the full table):
 *   LCD RS=12 E=11 D4=5 D5=4 D6=3 D7=2, RW->GND, V0->potentiometer wiper
 *   Entry button -> pin 7 (10k pull-down to GND, other leg to 5V)
 *   Exit  button -> pin 8 (10k pull-down to GND, other leg to 5V)
 *   Green LED    -> pin 9  via 220 ohm resistor
 *   Red LED      -> pin 10 via 220 ohm resistor
 */

#include <LiquidCrystal.h>
#include <stdlib.h>

/* ---------------- Configuration ---------------- */
#define MAX_CAPACITY        5      /* maximum people allowed inside        */
#define ENTRY_BUTTON_PIN    7
#define EXIT_BUTTON_PIN     8
#define GREEN_LED_PIN       9
#define RED_LED_PIN         10
#define DEBOUNCE_MS         50UL   /* stable time required for a press     */
#define LCD_REFRESH_MS      500UL  /* periodic LCD refresh interval        */
#define STATS_INTERVAL_MS   10000UL/* periodic Serial statistics interval  */

/* ---------------- Data structures ---------------- */

/* All occupancy information for the facility. */
typedef struct {
  int maxCapacity;               /* fixed upper limit                     */
  int currentCount;              /* people currently inside               */
  unsigned long totalEntries;    /* successful entries since start        */
  unsigned long totalExits;      /* successful exits since start          */
  unsigned long rejectedEntries; /* entry attempts while full             */
  unsigned long rejectedExits;   /* exit attempts while empty             */
} OccupancyRecord;

/* State needed to debounce one push button without delay(). */
typedef struct {
  uint8_t pin;
  int stableState;               /* last debounced state                  */
  int lastReading;               /* last raw reading                      */
  unsigned long lastChangeTime;  /* millis() when raw reading changed     */
} Button;

/* Result codes for entry/exit operations. */
typedef enum { OP_OK, OP_FULL, OP_EMPTY } OpResult;

/* ---------------- Globals ---------------- */
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);
OccupancyRecord *facility = NULL;      /* allocated in setup() */
Button entryButton = { ENTRY_BUTTON_PIN, LOW, LOW, 0 };
Button exitButton  = { EXIT_BUTTON_PIN,  LOW, LOW, 0 };
unsigned long lastLcdUpdate = 0;
unsigned long lastStatsPrint = 0;
bool lcdDirty = true;                  /* force a redraw when data changes */

/* ---------------- Occupancy record management ---------------- */

/* Allocate and initialise an occupancy record on the heap.
 * Returns NULL if the allocation fails. */
OccupancyRecord *createOccupancyRecord(int maxCapacity) {
  OccupancyRecord *rec = (OccupancyRecord *)malloc(sizeof(OccupancyRecord));
  if (rec == NULL) {
    return NULL;
  }
  rec->maxCapacity = maxCapacity;
  rec->currentCount = 0;
  rec->totalEntries = 0;
  rec->totalExits = 0;
  rec->rejectedEntries = 0;
  rec->rejectedExits = 0;
  return rec;
}

/* Release the record and clear the caller's pointer. */
void destroyOccupancyRecord(OccupancyRecord **rec) {
  if (rec != NULL && *rec != NULL) {
    free(*rec);
    *rec = NULL;
  }
}

/* Remaining places before the facility is full. */
int remainingCapacity(const OccupancyRecord *rec) {
  return rec->maxCapacity - rec->currentCount;
}

bool isFull(const OccupancyRecord *rec) {
  return rec->currentCount >= rec->maxCapacity;
}

/* Register one person entering. Rejected if the facility is full. */
OpResult registerEntry(OccupancyRecord *rec) {
  if (isFull(rec)) {
    rec->rejectedEntries++;
    return OP_FULL;
  }
  rec->currentCount++;
  rec->totalEntries++;
  return OP_OK;
}

/* Register one person leaving. Rejected if nobody is inside. */
OpResult registerExit(OccupancyRecord *rec) {
  if (rec->currentCount <= 0) {
    rec->rejectedExits++;
    return OP_EMPTY;
  }
  rec->currentCount--;
  rec->totalExits++;
  return OP_OK;
}

/* ---------------- Input handling ---------------- */

/* Non-blocking debounce. Returns true exactly once per stable press
 * (LOW -> HIGH transition with external pull-down resistors). */
bool buttonPressed(Button *btn, unsigned long now) {
  int reading = digitalRead(btn->pin);

  if (reading != btn->lastReading) {
    btn->lastChangeTime = now;       /* input is bouncing, restart timer */
    btn->lastReading = reading;
  }

  if ((now - btn->lastChangeTime) >= DEBOUNCE_MS && reading != btn->stableState) {
    btn->stableState = reading;
    if (btn->stableState == HIGH) {
      return true;
    }
  }
  return false;
}

/* ---------------- Output handling ---------------- */

/* Green when space is available, red when full. */
void updateStatusLeds(const OccupancyRecord *rec) {
  bool full = isFull(rec);
  digitalWrite(GREEN_LED_PIN, full ? LOW : HIGH);
  digitalWrite(RED_LED_PIN,   full ? HIGH : LOW);
}

/* Redraw the LCD with occupancy and remaining capacity. */
void updateLcd(const OccupancyRecord *rec) {
  char line[17];

  lcd.setCursor(0, 0);
  snprintf(line, sizeof(line), "Inside: %2d/%-2d  ", rec->currentCount, rec->maxCapacity);
  lcd.print(line);

  lcd.setCursor(0, 1);
  if (isFull(rec)) {
    snprintf(line, sizeof(line), "FULL - No entry ");
  } else {
    snprintf(line, sizeof(line), "Free:   %2d      ", remainingCapacity(rec));
  }
  lcd.print(line);
}

/* Print a one-line status after every event. */
void printStatus(const OccupancyRecord *rec) {
  Serial.print(F("  Occupancy: "));
  Serial.print(rec->currentCount);
  Serial.print(F("/"));
  Serial.print(rec->maxCapacity);
  Serial.print(F(" | Available: "));
  Serial.println(remainingCapacity(rec));
}

/* Print accumulated statistics. */
void printStatistics(const OccupancyRecord *rec) {
  Serial.println(F("------ OCCUPANCY STATISTICS ------"));
  Serial.print(F("Current occupancy : ")); Serial.println(rec->currentCount);
  Serial.print(F("Available capacity: ")); Serial.println(remainingCapacity(rec));
  Serial.print(F("Total entries     : ")); Serial.println(rec->totalEntries);
  Serial.print(F("Total exits       : ")); Serial.println(rec->totalExits);
  Serial.print(F("Rejected entries  : ")); Serial.println(rec->rejectedEntries);
  Serial.print(F("Rejected exits    : ")); Serial.println(rec->rejectedExits);
  Serial.println(F("----------------------------------"));
}

/* React to an entry press: update the record and report the outcome. */
void handleEntry(OccupancyRecord *rec) {
  if (registerEntry(rec) == OP_OK) {
    Serial.println(F("[ENTRY] Person entered."));
    if (isFull(rec)) {
      Serial.println(F("[INFO] Maximum capacity reached."));
    }
  } else {
    Serial.println(F("[ERROR] Entry rejected: facility is at maximum capacity."));
  }
  printStatus(rec);
  lcdDirty = true;
}

/* React to an exit press: update the record and report the outcome. */
void handleExit(OccupancyRecord *rec) {
  if (registerExit(rec) == OP_OK) {
    Serial.println(F("[EXIT] Person left."));
  } else {
    Serial.println(F("[ERROR] Exit rejected: facility is already empty."));
  }
  printStatus(rec);
  lcdDirty = true;
}

/* Show a fatal error and stop: used if malloc() fails. */
void haltWithError(const __FlashStringHelper *msg) {
  Serial.println(msg);
  lcd.clear();
  lcd.print(F("MEMORY ERROR"));
  digitalWrite(GREEN_LED_PIN, LOW);
  digitalWrite(RED_LED_PIN, HIGH);
  while (true) { /* nothing safe to do without the record */ }
}

/* ---------------- Arduino entry points ---------------- */

void setup() {
  Serial.begin(9600);
  pinMode(ENTRY_BUTTON_PIN, INPUT);
  pinMode(EXIT_BUTTON_PIN, INPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  lcd.begin(16, 2);

  facility = createOccupancyRecord(MAX_CAPACITY);
  if (facility == NULL) {
    haltWithError(F("[FATAL] Could not allocate occupancy record."));
  }

  Serial.println(F("=== Smart Occupancy Monitor started ==="));
  Serial.print(F("Maximum capacity: "));
  Serial.println(facility->maxCapacity);

  updateStatusLeds(facility);
  updateLcd(facility);
}

void loop() {
  unsigned long now = millis();

  if (buttonPressed(&entryButton, now)) {
    handleEntry(facility);
  }
  if (buttonPressed(&exitButton, now)) {
    handleExit(facility);
  }

  updateStatusLeds(facility);

  /* Periodic, non-blocking LCD refresh. */
  if (lcdDirty || (now - lastLcdUpdate) >= LCD_REFRESH_MS) {
    updateLcd(facility);
    lastLcdUpdate = now;
    lcdDirty = false;
  }

  /* Periodic statistics on the Serial Monitor. */
  if ((now - lastStatsPrint) >= STATS_INTERVAL_MS) {
    printStatistics(facility);
    lastStatsPrint = now;
  }
}

/* An Arduino sketch never returns from loop(), so the record lives for the
 * whole program. destroyOccupancyRecord() is provided to show the correct
 * release pattern and would be called on any shutdown/reset path. */
