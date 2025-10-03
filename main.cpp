#include <Arduino.h>
#include <LiquidCrystal.h>

// RS=7, E=6, D4=5, D5=4, D6=3, D7=2
LiquidCrystal lcd(7, 6, 5, 4, 3, 2);

// --- Nave flecha → ---
byte nave[8] = {
  B00100,
  B00110,
  B11111,
  B11111,
  B00110,
  B00100,
  B00000,
  B00000
};

// --- Edificio ---
byte edificio[8] = {
  B11111,
  B10101,
  B11111,
  B10101,
  B11111,
  B10101,
  B11111,
  B11111
};

// --- Fantasma ---
byte fantasma[8] = {
  B01110,
  B11111,
  B10101,
  B11111,
  B11111,
  B10101,
  B10101,
  B00000
};

byte bolita[8] = {
  B00000,
  B00100,
  B01110,
  B01110,
  B00100,
  B00000,
  B00000,
  B00000
};

// --- Escudo power-up ---
byte escudoIcon[8] = {
  B00000,
  B00000,
  B00100,
  B01110,
  B00100,
  B00000,
  B00000,
  B00000
};

// Botones
const int btnUp = 12;
const int btnDown = 13;
const int btnShoot = 11;

// Variables globales
int naveY, naveX;
int obsX, obsY, obsX2, obsY2;
int ghostX, ghostY;
int bulletX, bulletY;
int shieldX, shieldY;

// power-up
bool shieldActive = false;
unsigned long shieldStart = 0;
unsigned long lastMoveObs = 0;
unsigned long lastMoveBullet = 0;
unsigned long gameStart;

int speedObs = 300; // velocidad de obstáculos (ms)
int speedBullet = 100; // velocidad de bala (ms)
int puntos = 0;
int nivel = 1;

// --- Función para reiniciar el juego ---
void resetGame() {
  lcd.clear();
  naveY = 0;
  naveX = 0;
  obsX = 15;
  obsY = 0;
  obsX2 = 12;
  obsY2 = 1;
  ghostX = 10;
  ghostY = 0;
  bulletX = -1;
  bulletY = 0;
  shieldX = 8;
  shieldY = random(0, 2);
  puntos = 0;
  nivel = 1;
  speedObs = 300;
  shieldActive = false;
  gameStart = millis();
  lcd.setCursor(naveX, naveY);
  lcd.write(byte(0));
}

void setup() {
  lcd.begin(16, 2);
  lcd.createChar(0, nave);
  lcd.createChar(1, edificio);
  lcd.createChar(2, fantasma);
  lcd.createChar(3, bolita);
  lcd.createChar(4, escudoIcon);

  pinMode(btnUp, INPUT_PULLUP);
  pinMode(btnDown, INPUT_PULLUP);
  pinMode(btnShoot, INPUT_PULLUP);

  resetGame();
}

void loop() {
  // --- Movimiento de la nave ---
  if (digitalRead(btnUp) == LOW) {
    if (naveY > 0) {
      lcd.setCursor(naveX, naveY);
      lcd.print(" ");
      naveY--;
      lcd.setCursor(naveX, naveY);
      lcd.write(byte(0));
      delay(120);
    }
  }

  if (digitalRead(btnDown) == LOW) {
    if (naveY < 1) {
      lcd.setCursor(naveX, naveY);
      lcd.print(" ");
      naveY++;
      lcd.setCursor(naveX, naveY);
      lcd.write(byte(0));
      delay(120);
    }
  }

  // --- Disparo ---
  if (digitalRead(btnShoot) == LOW && bulletX == -1) {
    bulletX = naveX + 1;
    bulletY = naveY;
  }

  // --- Movimiento de obstáculos (obs + fantasma + escudo) ---
  if (millis() - lastMoveObs > speedObs) {
    lastMoveObs = millis();

    // Borrar
    lcd.setCursor(obsX, obsY); lcd.print(" ");
    lcd.setCursor(obsX2, obsY2); lcd.print(" ");
    lcd.setCursor(ghostX, ghostY); lcd.print(" ");
    lcd.setCursor(shieldX, shieldY); lcd.print(" ");

    // Mover
    obsX--;
    obsX2--;
    ghostX--;
    shieldX--;

    // Evitar cierre total del paso
    if (obsX < 0) {
      obsX = 15;
      obsY = random(0, 2);
      if (obsY == obsY2) obsY = (obsY == 0) ? 1 : 0;
    }
    if (obsX2 < 0) {
      obsX2 = 15;
      obsY2 = random(0, 2);
      if (obsY2 == obsY) obsY2 = (obsY2 == 0) ? 1 : 0;
    }

    // Fantasma reaparece sin pegarse a edificios
    if (ghostX < 0) {
      ghostX = 15;
      ghostY = random(0, 2);
      if ((ghostY == obsY && abs(ghostX - obsX) < 2) || (ghostY == obsY2 && abs(ghostX - obsX2) < 2)) {
        ghostY = (ghostY == 0) ? 1 : 0;
      }
    }

    // Reaparecer escudo
    if (shieldX < 0) {
      if (random(0, 5) == 0) { // 20% de probabilidad
        shieldX = 15;
        shieldY = random(0, 2);
      }
    }

    // Dibujar
    lcd.setCursor(obsX, obsY); lcd.write(byte(1));
    lcd.setCursor(obsX2, obsY2); lcd.write(byte(1));
    lcd.setCursor(ghostX, ghostY); lcd.write(byte(2));
    if (shieldX >= 0) {
      lcd.setCursor(shieldX, shieldY); lcd.write(byte(4));
    }
  }

  // --- Movimiento de bala ---
  if (bulletX != -1 && millis() - lastMoveBullet > speedBullet) {
    lastMoveBullet = millis();

    if (bulletX >= 0 && bulletX <= 15) {
      lcd.setCursor(bulletX, bulletY);
      lcd.print(" ");
    }

    bulletX++;

    if (bulletX > 15) {
      bulletX = -1;
    } else {
      if (bulletY == ghostY && bulletX >= ghostX) {
 
        lcd.setCursor(ghostX, ghostY); lcd.print(" ");
        lcd.setCursor(bulletX, bulletY); lcd.print(" ");
        bulletX = -1;
        ghostX = 15;
        ghostY = random(0, 2);
        puntos++;

        // Subir nivel (interno, pero ya no se muestra en pantalla)
        if (puntos >= 5 && nivel == 1) {
          nivel = 2;
          speedObs = 200;
        }
        if (puntos >= 10 && nivel == 2) {
          nivel = 3;
          speedObs = 170;
        }

        lcd.setCursor(ghostX, ghostY);
        lcd.write(byte(2));
      } else {
        lcd.setCursor(bulletX, bulletY);
        lcd.write(byte(3));
      }
    }
  }

  // Dibujar nave siempre
  lcd.setCursor(naveX, naveY);
  lcd.write(byte(0));

  // --- Colisión con escudo ---
  if (naveX == shieldX && naveY == shieldY) {
    shieldActive = true;
    shieldStart = millis();
    shieldX = -1;
  }

  // Apagar escudo tras 5s
  if (shieldActive && millis() - shieldStart > 5000) {
    shieldActive = false;
  }

  // --- Colisiones ---
  if (!shieldActive && (
      (obsX == naveX && obsY == naveY) ||
      (obsX2 == naveX && obsY2 == naveY) ||
      (ghostX == naveX && ghostY == naveY))) {
    lcd.clear();
    lcd.setCursor(3, 0);
    lcd.print("GAME OVER!");
    delay(2000);
    resetGame();
  }

  int texto_length = String("P:").length() + String(puntos).length(); // longitud total
  lcd.setCursor(16 - texto_length, 0);  // ajusta la posición a la derecha
  lcd.print("P:");
  lcd.print(puntos);
}
