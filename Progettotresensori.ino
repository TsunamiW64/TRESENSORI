// Progetto 3 sensori ITS - Arduino R4 WIFI

const int pinOttico = 6;
const int pinInduttivo = 4;
const int pinPulsante = 2;
const int pinNTC = A0;
const int ledVerde = 13;
const int ledRosso = 12;

// Parametri NTC (valori tipici per NTC 10k)
const float R1 = 10000.0;   // resistenza fissa del partitore
const float R25 = 10000.0;  // R a 25°C
const float B = 3965.0;     // coeff. B
const float T2 = 298.15;    // 25°C in Kelvin
const float T0 = 273.15;

const unsigned long readInterval = 200; // ms
unsigned long lastRead = 0;

// per media NTC
const int NTC_SAMPLES = 6;

void setup() {
  Serial.begin(9600);
  pinMode(pinOttico, INPUT);
  pinMode(pinInduttivo, INPUT);
  pinMode(pinPulsante, INPUT_PULLUP);
  pinMode(ledVerde, OUTPUT);
  pinMode(ledRosso, OUTPUT);
  digitalWrite(ledVerde, LOW);
  digitalWrite(ledRosso, LOW);

  Serial.println("Avvio progetto sensori - stile ITS");
  Serial.println("Lettura continua: ottico D6, induttivo D4, NTC A0");
}

void loop() {
  unsigned long now = millis();

  // lettura forzata se si preme il pulsante (utile per test)
  if (digitalRead(pinPulsante) == LOW) {
    eseguiLettura();
    delay(200); // debounce semplice
    return;
  }

  if (now - lastRead >= readInterval) {
    lastRead = now;
    eseguiLettura();
  }
}

void eseguiLettura() {
  int valOttico = digitalRead(pinOttico);     // LOW = oggetto presente
  int valInduttivo = digitalRead(pinInduttivo); // HIGH = metallo presente

  // leggo NTC con media per ridurre rumore
  long sum = 0;
  for (int i = 0; i < NTC_SAMPLES; i++) {
    int a = analogRead(pinNTC);
    sum += a;
    delay(5);
  }
  int adc = sum / NTC_SAMPLES;
  adc = constrain(adc, 1, 1022); // protezione per evitare divisione per zero

  float Vout = adc * (5.0 / 1023.0);
  float Rt = (5.0 / Vout - 1.0) * R1;
  float tempK = 1.0 / (log(Rt / R25) / B + (1.0 / T2));
  float tempC = tempK - T0;

  // gestione LED
  digitalWrite(ledVerde, LOW);
  digitalWrite(ledRosso, LOW);
  if (valOttico == LOW && valInduttivo == LOW) {
    digitalWrite(ledVerde, HIGH); // oggetto non metallico
  } else if (valOttico == LOW && valInduttivo == HIGH) {
    digitalWrite(ledRosso, HIGH); // oggetto metallico
  }

  // output su seriale in formato leggibile e JSON compatto
  Serial.print("Ottico:"); Serial.print(valOttico);
  Serial.print(" Induttivo:"); Serial.print(valInduttivo);
  Serial.print(" Temp:"); Serial.print(tempC, 2); Serial.println(" C");

  Serial.print("JSON:{\"optical\":"); Serial.print(valOttico);
  Serial.print(",\"inductive\":"); Serial.print(valInduttivo);
  Serial.print(",\"ntc_temp\":"); Serial.print(tempC, 2); Serial.println("}");

  // piccolo ritardo per visibilità LED
  delay(120);
}