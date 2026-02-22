#include <Arduino_GFX_Library.h>
#include <Wire.h>

// ===== PINS =====
#define PIN_BACKLIGHT 45
#define I2C_SDA       48
#define I2C_SCL       47
#define TOUCH_ADDR    0x5D  // GT911

// ===== COULEURS =====
#define BLACK   0x0000
#define WHITE   0xFFFF
#define RED     0xF800
#define GREEN   0x07E0
#define BLUE    0x001F
#define YELLOW  0xFFE0
#define CYAN    0x07FF

// ===== DISPLAY =====
Arduino_ESP32RGBPanel *rgbpanel = new Arduino_ESP32RGBPanel(
  39, 38, 5, 9,
  17, 16, 15, 7, 6,
  21, 0, 46, 3, 8, 18,
  10, 11, 12, 13, 14,
  0, 40, 48, 40,
  0, 13, 3, 32
);

Arduino_RGB_Display *gfx = new Arduino_RGB_Display(800, 480, rgbpanel, 0, true);

// ===== TOUCH =====
bool touchAvailable = false;

void initTouch() {
  Wire.begin(I2C_SDA, I2C_SCL);
  
  Wire.beginTransmission(TOUCH_ADDR);
  if (Wire.endTransmission() == 0) {
    touchAvailable = true;
    Serial.println("Touch GT911: OK");
  } else {
    // Essayer adresse alternative
    Wire.beginTransmission(0x14);
    if (Wire.endTransmission() == 0) {
      touchAvailable = true;
      Serial.println("Touch GT911: OK (0x14)");
    } else {
      Serial.println("Touch GT911: Non trouvé");
    }
  }
}

bool readTouch(uint16_t *x, uint16_t *y) {
  if (!touchAvailable) return false;
  
  Wire.beginTransmission(TOUCH_ADDR);
  Wire.write(0x81);  // Register status
  Wire.write(0x4E);
  Wire.endTransmission();
  
  Wire.requestFrom(TOUCH_ADDR, (uint8_t)1);
  if (Wire.available()) {
    uint8_t status = Wire.read();
    if (status & 0x80) {  // Touch detected
      // Lire coordonnées
      Wire.beginTransmission(TOUCH_ADDR);
      Wire.write(0x81);
      Wire.write(0x50);
      Wire.endTransmission();
      
      Wire.requestFrom(TOUCH_ADDR, (uint8_t)4);
      if (Wire.available() >= 4) {
        *x = Wire.read() | (Wire.read() << 8);
        *y = Wire.read() | (Wire.read() << 8);
        
        // Clear status
        Wire.beginTransmission(TOUCH_ADDR);
        Wire.write(0x81);
        Wire.write(0x4E);
        Wire.write(0x00);
        Wire.endTransmission();
        
        return true;
      }
    }
  }
  return false;
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  
  Serial.println("\n=== PANLEE COMPLET ===\n");
  
  // Backlight
  pinMode(PIN_BACKLIGHT, OUTPUT);
  digitalWrite(PIN_BACKLIGHT, HIGH);
  
  // Display
  gfx->begin();
  gfx->fillScreen(BLACK);
  
  // Touch
  initTouch();
  
  // Interface
  gfx->setTextSize(3);
  gfx->setTextColor(WHITE);
  gfx->setCursor(250, 50);
  gfx->println("PANLEE OK!");
  
  gfx->setTextSize(2);
  gfx->setTextColor(CYAN);
  gfx->setCursor(200, 100);
  gfx->println("Touche l'ecran pour dessiner");
  
  gfx->drawRect(10, 150, 780, 320, WHITE);
  
  Serial.println("=== PRET ===");
}

void loop() {
  uint16_t x, y;
  if (readTouch(&x, &y)) {
    Serial.printf("Touch: %d, %d\n", x, y);
    
    // Dessiner si dans la zone
    if (y > 150 && y < 470) {
      gfx->fillCircle(x, y, 8, YELLOW);
    }
  }
  delay(10);
}
