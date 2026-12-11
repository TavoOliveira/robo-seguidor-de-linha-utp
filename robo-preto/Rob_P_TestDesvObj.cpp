// ROBO SEGUE-LINHA + CONTORNO LENTO DE OBSTACULO
// HW-096: E=D2, D=D3, C=D4 | L298N: ENA=5 IN1=7 IN2=8 ENB=6 IN3=9 IN4=10
// HC-SR04: TRIG=D11, ECHO=D12, VCC=5V, GND=GND

#define ENA 5
#define IN1 7
#define IN2 8
#define ENB 6
#define IN3 9
#define IN4 10
#define SENSOR_E 2
#define SENSOR_D 3
#define SENSOR_C 4
#define TRIG 11
#define ECHO 12

#define CANAL_A_ESQUERDO 1
#define INVERTER_A 0
#define INVERTER_B 0

// Segue-linha (mantidos os ajustes que estavam funcionando)
#define PWM_RETA 90
#define PWM_GIRO_FRENTE 170
#define PWM_GIRO_RE 110
#define PWM_RECURSO 75
#define TEMPO_TRAVA_CURVA 42
#define TEMPO_PERDEU 60

// Obstaculo: o robo reage ao chegar a 5 cm e faz tudo mais devagar.
#define DISTANCIA_OBSTACULO_CM 5
#define INTERVALO_ULTRASSOM_MS 45
#define PWM_CONTORNO 55
#define PWM_GIRO_CONTORNO_FRENTE 105
#define PWM_GIRO_CONTORNO_RE 75

// 1 = contorna pela direita; mude para 0 para contornar pela esquerda.
#define DESVIAR_PELA_DIREITA 1

// Ajustes do tamanho do contorno. Aumente somente se o obstaculo for maior.
#define T_OBS_PARAR 120
#define T_OBS_RE 160
#define T_OBS_GIRO 210
#define T_OBS_LADO 380
#define T_OBS_FRENTE 430
#define T_OBS_RETORNO_LINHA 900
#define T_OBS_SCAN 700

#define SEGUIR 0
#define PERDEU_RE 1
#define PERDEU_BUSCA 2
#define OBS_PARAR 3
#define OBS_RE 4
#define OBS_GIRO_1 5
#define OBS_LADO 6
#define OBS_GIRO_2 7
#define OBS_FRENTE 8
#define OBS_GIRO_3 9
#define OBS_RETORNAR 10
#define OBS_SCAN 11
#define AGUARDAR_LINHA 12

#define ESQUERDA 1
#define DIREITA 2

int nivelPreto;
int estado = SEGUIR;
int ultimoLado = DIREITA;
int ladoDesvio;
int ladoCurva = DIREITA;
unsigned long inicioEstado = 0;
unsigned long inicioPerda = 0;
unsigned long fimCurva = 0;
unsigned long ultimaLeitura = 0;

void motor(int en, int in1, int in2, int v) {
  v = constrain(v, -255, 255);
  if (v > 0) { digitalWrite(in1, LOW);  digitalWrite(in2, HIGH); }
  else if (v < 0) { digitalWrite(in1, HIGH); digitalWrite(in2, LOW); }
  else { digitalWrite(in1, LOW); digitalWrite(in2, LOW); }
  analogWrite(en, abs(v));
}

void mover(int esquerda, int direita) {
  int a = CANAL_A_ESQUERDO ? esquerda : direita;
  int b = CANAL_A_ESQUERDO ? direita : esquerda;
  if (INVERTER_A) a = -a;
  if (INVERTER_B) b = -b;
  motor(ENA, IN1, IN2, a);
  motor(ENB, IN3, IN4, b);
}

void parar() { mover(0, 0); }

void girar(int lado, int pwmFrente, int pwmRe) {
  if (lado == ESQUERDA) mover(-pwmRe, pwmFrente);
  else mover(pwmFrente, -pwmRe);
}

long distanciaCm() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(3);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  unsigned long pulso = pulseIn(ECHO, HIGH, 12000UL);
  if (pulso == 0) return 999;
  return pulso / 58;
}

void iniciarContorno(unsigned long agora) {
  ladoDesvio = DESVIAR_PELA_DIREITA ? DIREITA : ESQUERDA;
  parar();
  estado = OBS_PARAR;
  inicioEstado = agora;
  fimCurva = 0;
}

void controlarLinha(int e, int c, int d, unsigned long agora) {
  if (agora < fimCurva) {
    girar(ladoCurva, PWM_GIRO_FRENTE, PWM_GIRO_RE);
    return;
  }
  if (e && !d) {
    ultimoLado = ESQUERDA;
    ladoCurva = ESQUERDA;
    fimCurva = agora + TEMPO_TRAVA_CURVA;
    girar(ESQUERDA, PWM_GIRO_FRENTE, PWM_GIRO_RE);
  }
  else if (d && !e) {
    ultimoLado = DIREITA;
    ladoCurva = DIREITA;
    fimCurva = agora + TEMPO_TRAVA_CURVA;
    girar(DIREITA, PWM_GIRO_FRENTE, PWM_GIRO_RE);
  }
  else {
    mover(PWM_RETA, PWM_RETA);
  }
}

void setup() {
  pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(SENSOR_E, INPUT); pinMode(SENSOR_C, INPUT); pinMode(SENSOR_D, INPUT);
  pinMode(TRIG, OUTPUT); pinMode(ECHO, INPUT);
  digitalWrite(TRIG, LOW);
  parar();
  delay(3000); // Central no preto; laterais no branco.
  nivelPreto = digitalRead(SENSOR_C);
}

void loop() {
  unsigned long agora = millis();
  int e = digitalRead(SENSOR_E) == nivelPreto;
  int c = digitalRead(SENSOR_C) == nivelPreto;
  int d = digitalRead(SENSOR_D) == nivelPreto;
  int temLinha = e || c || d;

  // Sensor de distancia so interfere enquanto o robo realmente segue a faixa.
  if (estado == SEGUIR && agora - ultimaLeitura >= INTERVALO_ULTRASSOM_MS) {
    ultimaLeitura = agora;
    if (distanciaCm() <= DISTANCIA_OBSTACULO_CM) iniciarContorno(agora);
  }

  if (estado == SEGUIR) {
    if (temLinha) {
      inicioPerda = 0;
      controlarLinha(e, c, d, agora);
    } else {
      if (inicioPerda == 0) inicioPerda = agora;
      if (agora - inicioPerda >= TEMPO_PERDEU) {
        estado = PERDEU_RE;
        inicioEstado = agora;
      }
    }
  }
  else if (estado == PERDEU_RE) {
    mover(-PWM_RECURSO, -PWM_RECURSO);
    if (agora - inicioEstado >= 130) { estado = PERDEU_BUSCA; inicioEstado = agora; }
  }
  else if (estado == PERDEU_BUSCA) {
    if (temLinha) { estado = SEGUIR; controlarLinha(e, c, d, agora); }
    else if (agora - inicioEstado >= 600) { parar(); estado = AGUARDAR_LINHA; }
    else girar(ultimoLado, 100, 65);
  }
  // Contorno lento em U. Ele nunca entra em uma reta longa sem limite.
  else if (estado == OBS_PARAR) {
    parar();
    if (agora - inicioEstado >= T_OBS_PARAR) { estado = OBS_RE; inicioEstado = agora; }
  }
  else if (estado == OBS_RE) {
    mover(-PWM_CONTORNO, -PWM_CONTORNO);
    if (agora - inicioEstado >= T_OBS_RE) { estado = OBS_GIRO_1; inicioEstado = agora; }
  }
  else if (estado == OBS_GIRO_1) {
    girar(ladoDesvio, PWM_GIRO_CONTORNO_FRENTE, PWM_GIRO_CONTORNO_RE);
    if (agora - inicioEstado >= T_OBS_GIRO) { estado = OBS_LADO; inicioEstado = agora; }
  }
  else if (estado == OBS_LADO) {
    mover(PWM_CONTORNO, PWM_CONTORNO);
    if (agora - inicioEstado >= T_OBS_LADO) { estado = OBS_GIRO_2; inicioEstado = agora; }
  }
  else if (estado == OBS_GIRO_2) {
    girar(ladoDesvio == ESQUERDA ? DIREITA : ESQUERDA,
          PWM_GIRO_CONTORNO_FRENTE, PWM_GIRO_CONTORNO_RE);
    if (agora - inicioEstado >= T_OBS_GIRO) { estado = OBS_FRENTE; inicioEstado = agora; }
  }
  else if (estado == OBS_FRENTE) {
    mover(PWM_CONTORNO, PWM_CONTORNO);
    if (agora - inicioEstado >= T_OBS_FRENTE) { estado = OBS_GIRO_3; inicioEstado = agora; }
  }
  else if (estado == OBS_GIRO_3) {
    // Agora fica apontado para a faixa original, para atravessa-la lentamente.
    girar(ladoDesvio == ESQUERDA ? DIREITA : ESQUERDA,
          PWM_GIRO_CONTORNO_FRENTE, PWM_GIRO_CONTORNO_RE);
    if (agora - inicioEstado >= T_OBS_GIRO) { estado = OBS_RETORNAR; inicioEstado = agora; }
  }
  else if (estado == OBS_RETORNAR) {
    if (temLinha) { estado = SEGUIR; inicioPerda = 0; controlarLinha(e, c, d, agora); }
    else if (agora - inicioEstado >= T_OBS_RETORNO_LINHA) { estado = OBS_SCAN; inicioEstado = agora; }
    else mover(PWM_CONTORNO, PWM_CONTORNO);
  }
  else if (estado == OBS_SCAN) {
    if (temLinha) { estado = SEGUIR; inicioPerda = 0; controlarLinha(e, c, d, agora); }
    else if (agora - inicioEstado >= T_OBS_SCAN) { parar(); estado = AGUARDAR_LINHA; }
    else girar(ladoDesvio == ESQUERDA ? DIREITA : ESQUERDA, 70, 50);
  }
  else if (estado == AGUARDAR_LINHA) {
    // Segurança: se nao achou a faixa, fica parado; nao foge reto.
    parar();
    if (temLinha) { estado = SEGUIR; inicioPerda = 0; controlarLinha(e, c, d, agora); }
  }
}
