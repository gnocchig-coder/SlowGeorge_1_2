/********************************************************
 * LINE FOLLOWER 8 SENSORI - v7 (profilo ruote Ø33)
 * Scheda: Arduino Nano R4 alimentata dal pin VIN (batteria 2S).
 * Motori direttamente dalla batteria (VM), 5 V dal pin 5V della R4.
 * Buzzer su D13.
 * Basata su v6M. Novita' v7:
 *  - MOTORI_INVERTITI: un solo flag per i motori nuovi (invece di invertire a mano)
 *  - profilo ruote (parametri di calibrazione) in un unico blocco
 *  - centerOnLine(): se la linea non e' visibile CERCA (prima usciva subito)
 ********************************************************/

// ===================== PROFILO RUOTE Ø33 =====================
const unsigned long CAL_T1 = 450;   // ms rotazione a destra
const unsigned long CAL_T2 = 900;   // ms rotazione a sinistra (= T1 + T3, torna al centro)
const unsigned long CAL_T3 = 450;   // ms rotazione a destra finale
const int   CAL_SPEED    = 80;      // PWM rotazione calibrazione
const int   CENTER_SPEED = 70;      // PWM rotazione di centratura / ricerca
const unsigned long SEARCH_MS = 900; // ms per direzione durante la ricerca della linea
// =====================================================================

// true = motori nuovi 6 V 3000 rpm (girano al contrario con il cablaggio attuale)
const bool MOTORI_INVERTITI = true;

// ---------------- MOTORI ----------------
#define STBY 4

#define AIN1 7
#define AIN2 8
#define PWMA 5

#define BIN1 9
#define BIN2 10
#define PWMB 6

#define BUZZER 13   // [MOD] buzzer attivo 5 V tramite transistor NPN

// ---------------- SENSORI ----------------
const int sensorPins[8] = {A0,A1,A2,A3,A4,A5,A6,A7};   // [MOD] const: i pin non cambiano

// ---------------- PARAMETRI ----------------
int baseSpeed = 255;     // velocità più alta nei rettilinei
int maxSpeed  = 255;

// PID ottimizzato
float Kp = 24;
float Ki = 0.0015;
float Kd = 22;

float lastError = 0;
float integral = 0;

// ---------------- PESI ----------------
// meno estremi → evita inversioni negli angoli acuti
float weights[8] = {-3.5, -2.5, -1.5, -0.5, 0.5, 1.5, 2.5, 3.5};

// >>> [MOD] nuovi parametri
const bool  CAL_SPIN     = true;   // true = durante la calibrazione il robot ruota sul posto
const float NOISE_CUT    = 0.15;   // sotto questo valore il canale è considerato "bianco"
const float MIN_SUM      = 0.25;   // somma minima dei canali per dire "linea presente" (era 0.02)
const unsigned long LOST_TIMEOUT = 1500;  // ms di linea persa dopo i quali il robot si ferma
unsigned long lostSince = 0;
// <<<

// >>> [MOD] motori alimentati direttamente dalla batteria
// I motori N20 sono da 6 V. Con la batteria nominale (7,4 V) la scala 6/7,4 = 0,81
// riproduce l'effetto dei 6 V stabilizzati usati per tarare il PID.
// A 8,4 V i motori ricevono in media circa 6,8 V; a 6,6 V circa 5,3 V.
// valore di default 0.81
const float PWM_SCALE = 1;

// >>> [RAMPA] accelerazione graduale alla partenza (evita che il davanti si sollevi)
const int RAMP_START = 140;               // [RAMPA] velocita' massima consentita all'istante 0
const unsigned long RAMP_MS = 700;        // [RAMPA] ms per arrivare a maxSpeed
unsigned long runStart = 0;               // [RAMPA] istante di partenza
// <<<
// <<<

// ---------------- CALIBRAZIONE ----------------
int minVal[8];
int maxVal[8];

// >>> [MOD] funzione per il buzzer (bloccante: usare solo a robot fermo)
void beep(int ms) {
  digitalWrite(BUZZER, HIGH);
  delay(ms);
  digitalWrite(BUZZER, LOW);
}
// <<<

// >>> [MOD] funzioni di supporto
// Imposta il verso dei due motori: +1 = avanti, -1 = indietro, 0 = fermo (ruota SX = A, DX = B)
void setDir(int left, int right) {
  if (MOTORI_INVERTITI) { left = -left; right = -right; }
  digitalWrite(AIN1, left  > 0 ? LOW : HIGH);  digitalWrite(AIN2, left  > 0 ? HIGH : LOW);
  digitalWrite(BIN1, right > 0 ? LOW : HIGH);  digitalWrite(BIN2, right > 0 ? HIGH : LOW);
}

void setForward() { setDir(1, 1); }

void spin(bool toRight, int pwm) {      // rotazione sul posto
  if (toRight) setDir(1, -1); else setDir(-1, 1);
  analogWrite(PWMA, pwm);
  analogWrite(PWMB, pwm);
}

void stopMotors() {
  analogWrite(PWMA, 0);
  analogWrite(PWMB, 0);
}

void updateCalibration() {
  for (int i = 0; i < 8; i++) {
    int val = analogRead(sensorPins[i]);
    if (val < minVal[i]) minVal[i] = val;
    if (val > maxVal[i]) maxVal[i] = val;
  }
}

void calibrate() {
  unsigned long start = millis();

  if (!CAL_SPIN) {
    // robot fermo, sensori spostati a mano su bianco e nero
    while (millis() - start < 3000) updateCalibration();
    return;
  }

  // rotazione sul posto: destra T1, sinistra T2, destra T3 (torna verso il centro)
  unsigned long total = CAL_T1 + CAL_T2 + CAL_T3;
  while (millis() - start < total) {
    unsigned long t = millis() - start;
    bool toRight = (t < CAL_T1) || (t >= CAL_T1 + CAL_T2);
    spin(toRight, CAL_SPEED);
    updateCalibration();
  }
  stopMotors();
  setForward();
}

// Posizione della linea da -3,5 a +3,5; ritorna false se la linea non e' visibile
bool readPosition(float &pos) {
  float p = 0, s = 0;
  for (int i = 0; i < 8; i++) {
    float n = (float)(analogRead(sensorPins[i]) - minVal[i]) /
              (float)(maxVal[i] - minVal[i] + 1);
    n = 1 - constrain(n, 0, 1);
    if (n < NOISE_CUT) n = 0;
    p += n * weights[i];
    s += n;
  }
  if (s <= MIN_SUM) return false;
  pos = p / s;
  return true;
}

// Dopo la calibrazione: porta la linea sotto il centro dei sensori.
// Se la linea non si vede, cerca: ruota prima verso sinistra (la calibrazione
// termina con una rotazione a destra), poi inverte ogni SEARCH_MS.
void centerOnLine() {
  unsigned long start = millis();
  unsigned long dirStart = start;
  bool searchRight = false;
  int okCount = 0;
  while (millis() - start < 4000) {
    float pos;
    if (readPosition(pos)) {
      if (fabs(pos) < 0.5) {                // centrato (2 letture consecutive)
        if (++okCount >= 2) break;
        stopMotors();
        delay(20);
        continue;
      }
      okCount = 0;
      spin(pos > 0, CENTER_SPEED);          // linea a destra: ruota a destra
    } else {
      okCount = 0;
      if (millis() - dirStart > SEARCH_MS) { searchRight = !searchRight; dirStart = millis(); }
      spin(searchRight, CENTER_SPEED);
    }
  }
  stopMotors();
  setForward();
}

// ---------------- SETUP ----------------
void setup() {

  // >>> [MOD] Nano R4: ADC a 10 bit come sull'AVR (valori 0-1023, soglie invariate)
#if defined(ARDUINO_ARCH_RENESAS) || defined(ARDUINO_ARCH_RENESAS_UNO)
  analogReadResolution(10);
#endif
  // <<<

  pinMode(STBY, OUTPUT);
  digitalWrite(STBY, HIGH);

  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);

  pinMode(PWMA, OUTPUT);
  pinMode(PWMB, OUTPUT);

  pinMode(BUZZER, OUTPUT);                              // [MOD]
  digitalWrite(BUZZER, LOW);                            // [MOD]

  // direzione forward
  setForward();                                         // [MOD] usa la funzione

  // inizializza min/max
  for(int i=0;i<8;i++){
    minVal[i] = 1023;
    maxVal[i] = 0;
  }

  // -------- CALIBRAZIONE AUTOMATICA --------
  beep(150);                                            // [MOD] un bip: sta per iniziare la calibrazione
  delay(500);                                           // [MOD] tempo per allontanare le mani

  calibrate();                                          // [MOD] rotazione sul posto
  if (CAL_SPIN) centerOnLine();                         // [NUOVO] riallinea sulla linea

  beep(100); delay(100); beep(100);                     // [MOD] due bip: calibrazione finita
  delay(1000);                                          // [MOD] pausa prima della partenza
  runStart = millis();                                  // [RAMPA] inizio rampa
}

// ---------------- LOOP ----------------
void loop() {

  float position = 0;
  float sum = 0;

  // -------- LETTURA + NORMALIZZAZIONE --------
  for(int i=0;i<8;i++){

    int raw = analogRead(sensorPins[i]);

    float norm = (float)(raw - minVal[i]) /
                 (float)(maxVal[i] - minVal[i] + 1);

    norm = constrain(norm, 0, 1);

    // inverti (nero = 1)
    norm = 1 - norm;

    if (norm < NOISE_CUT) norm = 0;                     // [MOD] azzera il rumore sul bianco

    position += norm * weights[i];
    sum += norm;
  }

  float error;

  if(sum > MIN_SUM){                                    // [MOD] soglia 0.25 invece di 0.02
    position /= sum;
    error = position;
    if (lostSince != 0) {                               // [MOD] linea ritrovata
      digitalWrite(BUZZER, LOW);                        // [MOD]
      lostSince = 0;                                    // [MOD]
    }
  } else {
    // linea persa → continua a girare nella direzione precedente
    error = (lastError > 0) ? 4 : -4;
    integral = 0;                                       // [MOD] anti-windup

    // >>> [MOD] arresto di sicurezza se la linea manca troppo a lungo
    if (lostSince == 0) lostSince = millis();
    if (millis() - lostSince > LOST_TIMEOUT) {
      analogWrite(PWMA, 0);
      analogWrite(PWMB, 0);
      digitalWrite(BUZZER, (millis() / 250) % 2);       // [MOD] bip intermittente
      return;
    }
    // <<<
  }

  // -------- PID --------
  if (error * lastError < 0) integral = 0;              // [MOD] azzera l'integrale se l'errore cambia segno
  integral += error;
  integral = constrain(integral, -40, 40);

  float derivative = error - lastError;

  float correction =
      Kp*error +
      Ki*integral +
      Kd*derivative;

  // correzione più contenuta → evita inversioni
  correction = constrain(correction, -130, 130);

  lastError = error;

  // -------- VELOCITÀ DINAMICA OTTIMIZZATA --------
  int dynamicBase = baseSpeed - abs(error)*30;

  // boost nei rettilinei
  if (abs(error) < 0.3) {
      dynamicBase += 10;
  }

  dynamicBase = constrain(dynamicBase, 140, baseSpeed);

  int leftSpeed  = dynamicBase + correction;
  int rightSpeed = dynamicBase - correction;

  // [RAMPA] limite crescente nel tempo
  unsigned long elapsed = millis() - runStart;                                  // [RAMPA]
  int rampLimit = maxSpeed;                                                     // [RAMPA]
  if (elapsed < RAMP_MS) rampLimit = RAMP_START + (long)(maxSpeed - RAMP_START) * elapsed / RAMP_MS;  // [RAMPA]

  leftSpeed  = constrain(leftSpeed, 0, rampLimit);                              // [RAMPA]
  rightSpeed = constrain(rightSpeed, 0, rampLimit);                             // [RAMPA]

  analogWrite(PWMA, (int)(leftSpeed  * PWM_SCALE));     // [MOD] scala per l'alimentazione diretta
  analogWrite(PWMB, (int)(rightSpeed * PWM_SCALE));     // [MOD]

  delay(1);
}
