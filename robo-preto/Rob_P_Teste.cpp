
/* MODELO MOTORES MANUAL 4X4 */

const int ENA = 5;
const int IN1 = 7;
const int IN2 = 8;

const int ENB = 6;
const int IN3 = 9;
const int IN4 = 10;

const int velocidade = 255;
const int velocidadeGiro = 170;

bool ligado = false;

int velocidadeEsquerda = 0;
int velocidadeDireita = 0;

unsigned long ultimaMetrica = 0;
const unsigned long intervaloMetrica = 1000;

void motor(int en, int inA, int inB, int vel) {
    digitalWrite(inA, vel > 0 ? HIGH : LOW);
    digitalWrite(inB, vel < 0 ? HIGH : LOW);
    analogWrite(en, constrain(abs(vel), 0, 255));
}

void mover(int esquerda, int direita) {
    velocidadeEsquerda = constrain(esquerda, -255, 255);
    velocidadeDireita = constrain(direita, -255, 255);

    motor(ENA, IN1, IN2, velocidadeEsquerda);
    motor(ENB, IN3, IN4, velocidadeDireita);
}

void imprimirMotor(const char* nome, int vel) {
    int pwm = abs(vel);
    int percentual = (pwm * 100) / 255;

    Serial.print(nome);
    Serial.print(" | PWM: ");
    Serial.print(pwm);
    Serial.print("/255");

    Serial.print(" | Potencia: ");
    Serial.print(percentual);
    Serial.print("%");

    Serial.print(" | Direcao: ");

    if (vel > 0)
        Serial.println("FRENTE");
    else if (vel < 0)
        Serial.println("RE");
    else
        Serial.println("PARADO");
}

void imprimirMetricas() {
    Serial.println();
    Serial.println("========== METRICAS ==========");

    Serial.print("Status: ");
    Serial.println(ligado ? "LIGADO" : "DESLIGADO");

    imprimirMotor("M1 - ESQ FRENTE", velocidadeEsquerda);
    imprimirMotor("M2 - ESQ TRAS  ", velocidadeEsquerda);
    imprimirMotor("M3 - DIR FRENTE", velocidadeDireita);
    imprimirMotor("M4 - DIR TRAS  ", velocidadeDireita);

    Serial.println("==============================");
    Serial.println();
}

void setup() {
    Serial.begin(9600);

    pinMode(ENA, OUTPUT);
    pinMode(IN1, OUTPUT);
    pinMode(IN2, OUTPUT);

    pinMode(ENB, OUTPUT);
    pinMode(IN3, OUTPUT);
    pinMode(IN4, OUTPUT);

    mover(0, 0);

    Serial.println("Robo inicializado!");
    Serial.println("S = Start | O = Off");
    Serial.println("F = Front | B = Back");
    Serial.println("L = Left  | R = Right");

    imprimirMetricas();
}

void loop() {
    if (Serial.available()) {
        char comando = Serial.read();

        if (comando >= 'a' && comando <= 'z')
            comando -= 32;

        if (comando != '\n' && comando != '\r') {
            if (comando == 'S') {
                ligado = true;
                mover(velocidade, velocidade);
                Serial.println("START - Robo ligado");
            }
            else if (comando == 'O') {
                ligado = false;
                mover(0, 0);
                Serial.println("OFF - Motores desligados");
            }
            else if (!ligado) {
                Serial.println("Robo desligado. Envie S.");
            }
            else {
                switch (comando) {
                    case 'F':
                        mover(velocidade, velocidade);
                        Serial.println("FRONT - Avancando");
                        break;

                    case 'B':
                        mover(-velocidade, -velocidade);
                        Serial.println("BACK - Recuando");
                        break;

                    case 'L':
                        mover(-velocidadeGiro, velocidadeGiro);
                        Serial.println("LEFT - Girando esquerda");
                        break;

                    case 'R':
                        mover(velocidadeGiro, -velocidadeGiro);
                        Serial.println("RIGHT - Girando direita");
                        break;

                    default:
                        Serial.println("Comando invalido!");
                        break;
                }
            }

            imprimirMetricas();
            ultimaMetrica = millis();
        }
    }

    if (ligado && millis() - ultimaMetrica >= intervaloMetrica) {
        imprimirMetricas();
        ultimaMetrica = millis();
    }
}
