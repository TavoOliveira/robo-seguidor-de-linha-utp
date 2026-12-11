
/* MODELO MOTORES AUTOMATICO 4X4 - FRENTE */

const int ENA = 5;
const int IN1 = 7;
const int IN2 = 8;

const int ENB = 6;
const int IN3 = 9;
const int IN4 = 10;

const int velocidade = 255;

void setup() {
    pinMode(ENA, OUTPUT);
    pinMode(IN1, OUTPUT);
    pinMode(IN2, OUTPUT);

    pinMode(ENB, OUTPUT);
    pinMode(IN3, OUTPUT);
    pinMode(IN4, OUTPUT);

    // Motores esquerdos - Frente
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);

    // Motores direitos - Frente
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);

    // Velocidade maxima nos 4 motores
    analogWrite(ENA, velocidade);
    analogWrite(ENB, velocidade);
}

void loop() {
    // Movimento continuo para frente
}
