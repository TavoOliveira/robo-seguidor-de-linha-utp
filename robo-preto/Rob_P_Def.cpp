// ROBÔ SEGUE-LINHA - Arduino UNO + L298N + 3 sensores HW-096
//
// Sensores:
//   Esquerdo D3 | Centro D4 | Direito D2
//
// L298N:
//   ENA D5 | IN1 D7 | IN2 D8
//   ENB D6 | IN3 D9 | IN4 D10
//
// Monitor Serial: 115200 baud.

#define ENA 5
#define IN1 7
#define IN2 8

#define ENB 6
#define IN3 9
#define IN4 10

#define LEFT_SENSOR   3
#define CENTER_SENSOR 4
#define RIGHT_SENSOR  2

// Canal A está conectado à roda esquerda.
#define CHANNEL_A_IS_LEFT 1

// Altere para 1 somente se uma roda estiver invertida.
#define INVERT_MOTOR_A 0
#define INVERT_MOTOR_B 0

// Velocidade alta nas retas.
#define SPEED_STRAIGHT 150

// Velocidade da ré antes da curva.
#define SPEED_PRE_CURVE_REVERSE 65

// Torque máximo para giro parado.
#define SPEED_PIVOT_TURN 150

// Velocidades de recuperação.
#define SPEED_LOST_REVERSE 80
#define SPEED_SEARCH       90

// Tempo da ré forte antes de toda curva.
// Se quiser mais ré, aumente para 110 ou 130.
#define PRE_CURVE_REVERSE_TIME 70

// Tempo mínimo de giro parado.
// Se a curva ainda abrir demais, aumente para 180.
#define PIVOT_TURN_TIME 200

#define LINE_LOST_TIME       100
#define LOST_REVERSE_TIME    100
#define STOP_TIME             50
#define SEARCH_TIME          700
#define CENTER_STABLE_TIME   150
#define LOG_INTERVAL         100

#define STATE_FOLLOW_LINE       0
#define STATE_LOST_REVERSE      1
#define STATE_STOPPED           2
#define STATE_SEARCH_LINE       3
#define STATE_PRE_CURVE_REVERSE 4
#define STATE_PIVOT_TURN        5

#define SIDE_FORWARD 0
#define SIDE_LEFT    1
#define SIDE_RIGHT   2

#define ACTION_FORWARD                 0
#define ACTION_PRE_TURN_REVERSE_LEFT  1
#define ACTION_PRE_TURN_REVERSE_RIGHT 2
#define ACTION_TURN_LEFT               3
#define ACTION_TURN_RIGHT              4
#define ACTION_WIDE_LINE               5
#define ACTION_LINE_LOST               6
#define ACTION_LOST_REVERSE            7
#define ACTION_STOPPED                 8
#define ACTION_SEARCH_LEFT             9
#define ACTION_SEARCH_RIGHT           10
#define ACTION_SEARCH_FORWARD         11

int blackLevel;
int currentState = STATE_FOLLOW_LINE;
int currentAction = ACTION_STOPPED;

// Direção usada quando o robô perde a linha.
int searchSide = SIDE_FORWARD;

// Última curva identificada.
int lastCurveSide = SIDE_FORWARD;

// Curva que será feita após a ré.
int pendingCurveSide = SIDE_FORWARD;

// Impede que a ré seja repetida enquanto a mesma curva não terminar.
bool curvePrepared = false;

unsigned long centerSince = 0;
unsigned long lostSince = 0;
unsigned long stateSince = 0;
unsigned long lastLogTime = 0;

void driveMotor(int enablePin, int input1, int input2, int speed) {
  speed = constrain(speed, -255, 255);

  if (speed > 0) {
    digitalWrite(input1, LOW);
    digitalWrite(input2, HIGH);
  } else if (speed < 0) {
    digitalWrite(input1, HIGH);
    digitalWrite(input2, LOW);
  } else {
    digitalWrite(input1, LOW);
    digitalWrite(input2, LOW);
  }

  analogWrite(enablePin, abs(speed));
}

void drive(int leftSpeed, int rightSpeed) {
  int motorASpeed;
  int motorBSpeed;

  // Mapeia os lados conforme a ligação física.
  if (CHANNEL_A_IS_LEFT) {
    motorASpeed = leftSpeed;
    motorBSpeed = rightSpeed;
  } else {
    motorASpeed = rightSpeed;
    motorBSpeed = leftSpeed;
  }

  if (INVERT_MOTOR_A) {
    motorASpeed = -motorASpeed;
  }

  if (INVERT_MOTOR_B) {
    motorBSpeed = -motorBSpeed;
  }

  driveMotor(ENA, IN1, IN2, motorASpeed);
  driveMotor(ENB, IN3, IN4, motorBSpeed);
}

void stopMotors() {
  drive(0, 0);
}

void pivotTurn(int side) {
  // Giro no próprio eixo com as rodas dos lados opostos.
  if (side == SIDE_LEFT) {
    drive(-SPEED_PIVOT_TURN, SPEED_PIVOT_TURN);
  } else {
    drive(SPEED_PIVOT_TURN, -SPEED_PIVOT_TURN);
  }
}

void printSide(int side) {
  if (side == SIDE_LEFT) {
    Serial.print(F("ESQUERDA"));
  } else if (side == SIDE_RIGHT) {
    Serial.print(F("DIREITA"));
  } else {
    Serial.print(F("FRENTE"));
  }
}

void printAction() {
  if (currentAction == ACTION_FORWARD) {
    Serial.print(F("SEGUIR_EM_FRENTE"));
  } else if (currentAction == ACTION_PRE_TURN_REVERSE_LEFT) {
    Serial.print(F("RE_ANTES_CURVA_ESQUERDA"));
  } else if (currentAction == ACTION_PRE_TURN_REVERSE_RIGHT) {
    Serial.print(F("RE_ANTES_CURVA_DIREITA"));
  } else if (currentAction == ACTION_TURN_LEFT) {
    Serial.print(F("GIRAR_ESQUERDA"));
  } else if (currentAction == ACTION_TURN_RIGHT) {
    Serial.print(F("GIRAR_DIREITA"));
  } else if (currentAction == ACTION_WIDE_LINE) {
    Serial.print(F("LINHA_LARGA"));
  } else if (currentAction == ACTION_LINE_LOST) {
    Serial.print(F("LINHA_PERDIDA"));
  } else if (currentAction == ACTION_LOST_REVERSE) {
    Serial.print(F("RE_AO_PERDER_LINHA"));
  } else if (currentAction == ACTION_STOPPED) {
    Serial.print(F("PARADO"));
  } else if (currentAction == ACTION_SEARCH_LEFT) {
    Serial.print(F("PROCURAR_ESQUERDA"));
  } else if (currentAction == ACTION_SEARCH_RIGHT) {
    Serial.print(F("PROCURAR_DIREITA"));
  } else {
    Serial.print(F("PROCURAR_FRENTE"));
  }
}

void recordCurve(int side) {
  lastCurveSide = side;
  searchSide = side;
  centerSince = 0;
}

void startCurveSequence(int side, unsigned long now) {
  pendingCurveSide = side;
  curvePrepared = true;
  currentState = STATE_PRE_CURVE_REVERSE;
  stateSince = now;

  if (side == SIDE_LEFT) {
    currentAction = ACTION_PRE_TURN_REVERSE_LEFT;
  } else {
    currentAction = ACTION_PRE_TURN_REVERSE_RIGHT;
  }

  // Ré forte antes da curva.
  drive(-SPEED_PRE_CURVE_REVERSE, -SPEED_PRE_CURVE_REVERSE);
}

void followLine(int left, int center, int right) {
  unsigned long now = millis();

  // Qualquer leitura no sensor esquerdo, sem o direito,
  // é tratada como curva para esquerda.
  if (left && !right) {
    recordCurve(SIDE_LEFT);

    // A primeira leitura lateral inicia a ré.
    if (!curvePrepared) {
      startCurveSequence(SIDE_LEFT, now);
      return;
    }

    // Depois da ré, mantém giro forte para esquerda.
    currentAction = ACTION_TURN_LEFT;
    pivotTurn(SIDE_LEFT);
  }

  // Qualquer leitura no sensor direito, sem o esquerdo,
  // é tratada como curva para direita.
  else if (right && !left) {
    recordCurve(SIDE_RIGHT);

    // A primeira leitura lateral inicia a ré.
    if (!curvePrepared) {
      startCurveSequence(SIDE_RIGHT, now);
      return;
    }

    // Depois da ré, mantém giro forte para direita.
    currentAction = ACTION_TURN_RIGHT;
    pivotTurn(SIDE_RIGHT);
  }

  // Somente o centro detecta a linha: voltou a alinhar.
  else if (!left && center && !right) {
    curvePrepared = false;
    currentAction = ACTION_FORWARD;

    // Mantém a memória de passagem de uma curva.
    if (centerSince == 0) {
      centerSince = now;

      if (lastCurveSide == SIDE_LEFT) {
        searchSide = SIDE_RIGHT;
      } else if (lastCurveSide == SIDE_RIGHT) {
        searchSide = SIDE_LEFT;
      }
    }

    // Se continuar no centro, considera a curva finalizada.
    if (now - centerSince >= CENTER_STABLE_TIME) {
      searchSide = SIDE_FORWARD;
      lastCurveSide = SIDE_FORWARD;
    }

    drive(SPEED_STRAIGHT, SPEED_STRAIGHT);
  }

  // Todos os sensores no preto: cruzamento ou faixa larga.
  else if (left && center && right) {
    curvePrepared = false;
    centerSince = 0;
    currentAction = ACTION_WIDE_LINE;
    drive(SPEED_STRAIGHT, SPEED_STRAIGHT);
  }

  // Nenhum lateral reconhecido, segue em frente.
  else {
    currentAction = ACTION_FORWARD;
    drive(SPEED_STRAIGHT, SPEED_STRAIGHT);
  }
}

void searchLine() {
  if (searchSide == SIDE_LEFT) {
    currentAction = ACTION_SEARCH_LEFT;
    pivotTurn(SIDE_LEFT);
  } else if (searchSide == SIDE_RIGHT) {
    currentAction = ACTION_SEARCH_RIGHT;
    pivotTurn(SIDE_RIGHT);
  } else {
    currentAction = ACTION_SEARCH_FORWARD;
    drive(SPEED_SEARCH, SPEED_SEARCH);
  }
}

void logStatus(int left, int center, int right) {
  if (millis() - lastLogTime < LOG_INTERVAL) {
    return;
  }

  Serial.print(F("Sensores=["));
  Serial.print(left);
  Serial.print(center);
  Serial.print(right);

  Serial.print(F("] | acao="));
  printAction();

  Serial.print(F(" | ultima_curva="));
  printSide(lastCurveSide);

  Serial.print(F(" | busca_esperada="));
  printSide(searchSide);

  Serial.print(F(" | estado="));

  if (currentState == STATE_FOLLOW_LINE) {
    Serial.println(F("SEGUINDO_LINHA"));
  } else if (currentState == STATE_PRE_CURVE_REVERSE) {
    Serial.println(F("RE_ANTES_DA_CURVA"));
  } else if (currentState == STATE_PIVOT_TURN) {
    Serial.println(F("GIRO_FORTE"));
  } else if (currentState == STATE_LOST_REVERSE) {
    Serial.println(F("RE_POR_LINHA_PERDIDA"));
  } else if (currentState == STATE_STOPPED) {
    Serial.println(F("PARADO"));
  } else {
    Serial.println(F("PROCURANDO_LINHA"));
  }

  lastLogTime = millis();
}

void setup() {
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  pinMode(LEFT_SENSOR, INPUT);
  pinMode(CENTER_SENSOR, INPUT);
  pinMode(RIGHT_SENSOR, INPUT);

  Serial.begin(115200);
  stopMotors();

  Serial.println(F("Robo iniciado."));
  Serial.println(F("Posicione o sensor CENTRAL sobre a linha preta."));
  delay(3000);

  // O nível lido no sensor central será considerado preto.
  blackLevel = digitalRead(CENTER_SENSOR);

  Serial.print(F("Nivel do preto: "));
  Serial.println(blackLevel);
}

void loop() {
  unsigned long now = millis();

  int left = (digitalRead(LEFT_SENSOR) == blackLevel);
  int center = (digitalRead(CENTER_SENSOR) == blackLevel);
  int right = (digitalRead(RIGHT_SENSOR) == blackLevel);

  bool lineFound = left || center || right;

  if (currentState == STATE_FOLLOW_LINE) {
    if (lineFound) {
      lostSince = 0;
      followLine(left, center, right);
    } else {
      currentAction = ACTION_LINE_LOST;

      if (lostSince == 0) {
        lostSince = now;
      }

      if (now - lostSince >= LINE_LOST_TIME) {
        currentState = STATE_LOST_REVERSE;
        stateSince = now;
      }
    }
  }

  // Executa a boa ré antes de iniciar a curva.
  else if (currentState == STATE_PRE_CURVE_REVERSE) {
    drive(-SPEED_PRE_CURVE_REVERSE, -SPEED_PRE_CURVE_REVERSE);

    if (now - stateSince >= PRE_CURVE_REVERSE_TIME) {
      currentState = STATE_PIVOT_TURN;
      stateSince = now;

      if (pendingCurveSide == SIDE_LEFT) {
        currentAction = ACTION_TURN_LEFT;
      } else {
        currentAction = ACTION_TURN_RIGHT;
      }
    }
  }

  // Mantém giro forte mesmo quando os sensores perdem a linha na curva.
  else if (currentState == STATE_PIVOT_TURN) {
    pivotTurn(pendingCurveSide);

    if (now - stateSince >= PIVOT_TURN_TIME) {
      currentState = STATE_FOLLOW_LINE;
    }
  }

  // Ré ao perder totalmente a linha.
  else if (currentState == STATE_LOST_REVERSE) {
    currentAction = ACTION_LOST_REVERSE;
    drive(-SPEED_LOST_REVERSE, -SPEED_LOST_REVERSE);

    if (now - stateSince >= LOST_REVERSE_TIME) {
      currentState = STATE_STOPPED;
      stateSince = now;
    }
  }

  else if (currentState == STATE_STOPPED) {
    currentAction = ACTION_STOPPED;
    stopMotors();

    if (now - stateSince >= STOP_TIME) {
      currentState = STATE_SEARCH_LINE;
      stateSince = now;
    }
  }

  else if (currentState == STATE_SEARCH_LINE) {
    if (lineFound) {
      currentState = STATE_FOLLOW_LINE;
      lostSince = 0;
      followLine(left, center, right);
    } else if (now - stateSince >= SEARCH_TIME) {
      stopMotors();
      currentState = STATE_FOLLOW_LINE;
      lostSince = now;
    } else {
      searchLine();
    }
  }

  logStatus(left, center, right);
}