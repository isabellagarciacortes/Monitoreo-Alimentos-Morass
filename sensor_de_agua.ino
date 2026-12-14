const int PIN_SENSOR = 34;
const int PIN_BOMBA  = 26;
const int PIN_BUZZER = 27;                        // buzzer (por el segundo 2N2222)

const int UMBRAL_ON  = 200;
const int UMBRAL_OFF = 60;                        // más bajo para tolerar fluctuaciones
const int LECTURAS_CONFIRMACION = 5;
const unsigned long TIEMPO_MIN_ENCENDIDA = 5000;  // mínimo 5 s encendida
const unsigned long TIEMPO_SECO_PARA_APAGAR = 3000; // sensor seco 3 s seguidos
const unsigned long TIEMPO_MAX_BOMBA = 60000;

// Aviso del buzzer: 10 pitidos de 100 ms con pausas de 100 ms = unos 2 s en total
const int NUM_PITIDOS = 10;
const int MS_PITIDO   = 100;
const int MS_PAUSA    = 100;

bool bombaEncendida = false;
int contadorAgua = 0;
unsigned long inicioBomba = 0;
unsigned long inicioSeco = 0;
bool estabaSeco = false;

int leerPromedio() {
  long suma = 0;
  for (int i = 0; i < 20; i++) {
    suma += analogRead(PIN_SENSOR);
    delay(2);
  }
  return suma / 20;
}

void apagarBomba() {
  bombaEncendida = false;
  contadorAgua = 0;
  estabaSeco = false;
  digitalWrite(PIN_BOMBA, LOW);
}

// Varios pitidos cortos seguidos (la bomba ya está apagada cuando se llama)
void pitarAviso() {
  for (int i = 0; i < NUM_PITIDOS; i++) {
    digitalWrite(PIN_BUZZER, HIGH);
    delay(MS_PITIDO);
    digitalWrite(PIN_BUZZER, LOW);
    delay(MS_PAUSA);
  }
}

void setup() {
  pinMode(PIN_BOMBA, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BOMBA, LOW);
  digitalWrite(PIN_BUZZER, LOW);
  Serial.begin(115200);
  analogSetPinAttenuation(PIN_SENSOR, ADC_11db);
  delay(2000);
}

void loop() {
  int lectura = leerPromedio();
  unsigned long ahora = millis();

  if (!bombaEncendida) {
    if (lectura >= UMBRAL_ON) contadorAgua++;
    else contadorAgua = 0;

    if (contadorAgua >= LECTURAS_CONFIRMACION) {
      bombaEncendida = true;
      inicioBomba = ahora;
      estabaSeco = false;
      digitalWrite(PIN_BOMBA, HIGH);
    }
  } else {
    // Cuenta cuánto lleva el sensor seco sin interrupción
    if (lectura <= UMBRAL_OFF) {
      if (!estabaSeco) { estabaSeco = true; inicioSeco = ahora; }
    } else {
      estabaSeco = false;
    }

    bool minimoCumplido = (ahora - inicioBomba) >= TIEMPO_MIN_ENCENDIDA;
    bool secoSostenido  = estabaSeco && (ahora - inicioSeco) >= TIEMPO_SECO_PARA_APAGAR;

    if (minimoCumplido && secoSostenido) {
      apagarBomba();
      Serial.println("Sin agua: aviso");
      pitarAviso();                                 // pitidos al quedarse sin agua
    }

    if (ahora - inicioBomba > TIEMPO_MAX_BOMBA) {
      apagarBomba();
      Serial.println("Corte de seguridad");
      delay(10000);
    }
  }

  Serial.print("Lectura: ");
  Serial.print(lectura);
  Serial.print(" | Bomba: ");
  Serial.println(bombaEncendida ? "ON" : "OFF");
  delay(300);
}