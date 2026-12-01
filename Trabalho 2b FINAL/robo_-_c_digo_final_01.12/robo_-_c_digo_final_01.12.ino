#include <Wire.h>
#include <Servo.h>
#include <LiquidCrystal_I2C.h>
#include <HCSR04.h>

#define ENA   6
#define IN1   7
#define IN2   8
#define ENB   11
#define IN3   9
#define IN4   10
#define PINO_SERVO 3
#define TRIG  4
#define ECHO  5

#define LCD_ENDERECO     0x27

#define VELOCIDADE       60
#define VELOCIDADE_CURVA 60

#define FATOR_DIST       0.85
#define DIST_OBSTACULO   (20.0 * FATOR_DIST)
#define DIST_LIVRE       (30.0 * FATOR_DIST)

#define TEMPO_RE         350
#define TEMPO_RE_5CM     250
#define TEMPO_CURVA      650
#define TEMPO_CURVA_180  1100

#define SERVO_CENTRO     90
#define SERVO_ESQ_1      130
#define SERVO_ESQ_2      160
#define SERVO_DIR_1      50
#define SERVO_DIR_2      20

LiquidCrystal_I2C lcd(LCD_ENDERECO, 16, 2);
UltraSonicDistanceSensor sensor(TRIG, ECHO);
Servo servo;

unsigned long ultimaAtualizacaoLcd = 0;

void motorEsquerdo(int vel) {
  digitalWrite(IN1, vel > 0 ? HIGH : LOW);
  digitalWrite(IN2, vel < 0 ? HIGH : LOW);
  analogWrite(ENA, abs(vel));
}

void motorDireito(int vel) {
  digitalWrite(IN3, vel > 0 ? HIGH : LOW);
  digitalWrite(IN4, vel < 0 ? HIGH : LOW);
  analogWrite(ENB, abs(vel));
}

void frente()   { motorEsquerdo(VELOCIDADE);        motorDireito(VELOCIDADE); }
void re()       { motorEsquerdo(-VELOCIDADE);       motorDireito(-VELOCIDADE); }
void esquerda() { motorEsquerdo(-VELOCIDADE_CURVA); motorDireito(VELOCIDADE_CURVA); }
void direita()  { motorEsquerdo(VELOCIDADE_CURVA);  motorDireito(-VELOCIDADE_CURVA); }
void parar()    { motorEsquerdo(0);                 motorDireito(0); }

float medirDistancia() {
  float d = sensor.measureDistanceCm();
  Serial.println(d);
  if (d <= 0) return 400.0;
  return d;
}

float medirEm(int angulo) {
  servo.write(angulo);
  delay(450);
  float soma = 0;
  for (int i = 0; i < 3; i++) {
    soma += medirDistancia();
    delay(60);
  }
  return soma / 3.0;
}

void mostrar(const char* estado, float distancia) {
  lcd.setCursor(0, 0);
  lcd.print(estado);
  lcd.print("          ");
  lcd.setCursor(0, 1);
  lcd.print("Dist: ");
  if (distancia >= 400) {
    lcd.print("sem eco  ");
  } else {
    lcd.print(distancia, 1);
    lcd.print(" cm   ");
  }
}

void desviar() {
  parar();
  mostrar("Obstaculo!", medirDistancia());
  delay(200);

  re();
  delay(TEMPO_RE);
  parar();

  mostrar("Olhando...", 0);
  float distDir = max(medirEm(SERVO_DIR_2), medirEm(SERVO_DIR_1));
  float distEsq = max(medirEm(SERVO_ESQ_1), medirEm(SERVO_ESQ_2));
  servo.write(SERVO_CENTRO);

  if (distEsq < DIST_LIVRE && distDir < DIST_LIVRE) {
    mostrar("Sem saida!", max(distEsq, distDir));
    re();
    delay(TEMPO_RE_5CM);
    parar();
    delay(150);

    mostrar("Girando 180", 0);
    direita();
    delay(TEMPO_CURVA_180);
    parar();
  } else if (distEsq >= distDir) {
    mostrar("Virando esq", distEsq);
    esquerda();
    delay(TEMPO_CURVA);
    parar();
  } else {
    mostrar("Virando dir", distDir);
    direita();
    delay(TEMPO_CURVA);
    parar();
  }

  servo.write(SERVO_CENTRO);
  delay(300);
}

void setup() {
  Serial.begin(9600);

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  parar();

  servo.attach(PINO_SERVO);
  servo.write(SERVO_CENTRO);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Robo pronto");
  delay(1500);
}

void loop() {
  float distancia = medirDistancia();

  if (distancia < DIST_OBSTACULO) {
    desviar();
  } else {
    frente();
    if (millis() - ultimaAtualizacaoLcd >= 200) {
      mostrar("Andando", distancia);
      ultimaAtualizacaoLcd = millis();
    }
  }
  delay(40);
}
