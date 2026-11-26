/*
 * Smart Occupancy Monitor (Arduino Uno / Tinkercad)
 *
 * Entry and exit buttons change the count of people inside.
 * The LCD shows the count and free spaces.
 * Green LED = space available, red LED = full.
 *
 * Wiring: see README.md
 */

#include <LiquidCrystal.h>
#include <stdlib.h>

/* Settings */
#define MAX_CAPACITY        5      /* max people inside */
#define ENTRY_BUTTON_PIN    7
#define EXIT_BUTTON_PIN     8
#define GREEN_LED_PIN       9
#define RED_LED_PIN         10
#define DEBOUNCE_MS         50UL   /* button debounce time */
#define LCD_REFRESH_MS      500UL  /* how often the LCD redraws */
#define STATS_INTERVAL_MS   10000UL /* how often stats are printed */

/* Occupancy data */
typedef struct {
  int maxCapacity;
  int currentCount;              /* people inside now */
  unsigned long totalEntries;
  unsigned long totalExits;
  unsigned long rejectedEntries; /* entry tried while full */
  unsigned long rejectedExits;   /* exit tried while empty */
} OccupancyRecord;

/* Debounce state for one button */
typedef struct {
  uint8_t pin;
  int stableState;
  int lastReading;
  unsigned long lastChangeTime;
} Button;

/* Result of an entry or exit */
typedef enum { OP_OK, OP_FULL, OP_EMPTY } OpResult;

/* Globals */
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);
OccupancyRecord *facility = NULL;      /* set in setup() */
Button entryButton = { ENTRY_BUTTON_PIN, LOW, LOW, 0 };
Button exitButton  = { EXIT_BUTTON_PIN,  LOW, LOW, 0 };
unsigned long lastLcdUpdate = 0;
unsigned long lastStatsPrint = 0;
bool lcdDirty = true;                  /* redraw LCD now */

/* Create the record with malloc(). Returns NULL on failure. */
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

/* Free the record. */
void destroyOccupancyRecord(OccupancyRecord **rec) {
  if (rec != NULL && *rec != NULL) {
    free(*rec);
    *rec = NULL;
  }
}

/* Free spaces left */
int remainingCapacity(const OccupancyRecord *rec) {
  return rec->maxCapacity - rec->currentCount;
}

bool isFull(const OccupancyRecord *rec) {
  return rec->currentCount >= rec->maxCapacity;
}

/* Add one person. Fails if full. */
OpResult registerEntry(OccupancyRecord *rec) {
  if (isFull(rec)) {
    rec->rejectedEntries++;
    return OP_FULL;
  }
  rec->currentCount++;
  rec->totalEntries++;
  return OP_OK;
}

/* Remove one person. Fails if empty. */
OpResult registerExit(OccupancyRecord *rec) {
  if (rec->currentCount <= 0) {
    rec->rejectedExits++;
    return OP_EMPTY;
  }
  rec->currentCount--;
  rec->totalExits++;
  return OP_OK;
}

/* Returns true once per press. Uses millis(), not delay(). */
bool buttonPressed(Button *btn, unsigned long now) {
  int reading = digitalRead(btn->pin);

  if (reading != btn->lastReading) {
    btn->lastChangeTime = now;       /* still bouncing */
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

/* Green if space, red if full */
void updateStatusLeds(const OccupancyRecord *rec) {
  bool full = isFull(rec);
  digitalWrite(GREEN_LED_PIN, full ? LOW : HIGH);
  digitalWrite(RED_LED_PIN,   full ? HIGH : LOW);
}

/* Show count and free spaces on the LCD */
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

/* Print current status */
void printStatus(const OccupancyRecord *rec) {
  Serial.print(F("  Occupancy: "));
  Serial.print(rec->currentCount);
  Serial.print(F("/"));
  Serial.print(rec->maxCapacity);
  Serial.print(F(" | Available: "));
  Serial.println(remainingCapacity(rec));
}

/* Print totals */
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

/* Handle the entry button */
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

/* Handle the exit button */
void handleExit(OccupancyRecord *rec) {
  if (registerExit(rec) == OP_OK) {
    Serial.println(F("[EXIT] Person left."));
  } else {
    Serial.println(F("[ERROR] Exit rejected: facility is already empty."));
  }
  printStatus(rec);
  lcdDirty = true;
}

/* Stop the program if malloc() fails */
void haltWithError(const __FlashStringHelper *msg) {
  Serial.println(msg);
  lcd.clear();
  lcd.print(F("MEMORY ERROR"));
  digitalWrite(GREEN_LED_PIN, LOW);
  digitalWrite(RED_LED_PIN, HIGH);
  while (true) { }
}

/* Arduino setup and loop */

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

  /* Refresh the LCD */
  if (lcdDirty || (now - lastLcdUpdate) >= LCD_REFRESH_MS) {
    updateLcd(facility);
    lastLcdUpdate = now;
    lcdDirty = false;
  }

  /* Print stats */
  if ((now - lastStatsPrint) >= STATS_INTERVAL_MS) {
    printStatistics(facility);
    lastStatsPrint = now;
  }
}

/* loop() never ends, so the record is never freed.
 * destroyOccupancyRecord() shows how it would be freed. */
