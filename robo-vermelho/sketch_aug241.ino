/* ponte h */
#define PINO_ENB 10 /* velocidade motor direito (pwm) */
#define PINO_IN3 11 /* direcao motor direito */
#define PINO_IN4 12 /* direcao motor direito */

#define PINO_ENA 6 /* velocidade motor esquerdo (pwm) */
#define PINO_IN1 8	/* direcao motor esquerdo */
#define PINO_IN2 9	/* direcao motor esquerdo */

/* sensores de linha */
#define PINO_SENSOR_ESQ    2
#define PINO_SENSOR_CENTRO 4
#define PINO_SENSOR_DIR    7

#define LINHA_EM_HIGH 1 /* 1 = sensor manda HIGH quando ve a linha, 0 = manda LOW */

/* velocidades do seguidor de linha */
#define VEL_BASE    255
#define VEL_CURVA   255
#define VEL_INTERNA 255 /* dica: reduza este valor (ex: 0 a 100) para o carrinho conseguir fazer curvas */
#define VEL_BUSCA   255

#define INTERVALO_LOG 200 /* intervalo entre logs em milissegundos */

int vel_motd, vel_mote;
char sentido;

char modo = 'l';            /* 'l' = seguir linha, 'm' = manual (teclas). troque para 'm' se quiser comecar parado */
char ultima_direcao = 'c';  /* 'c' = centro, 'e' = esquerda, 'd' = direita */

int sensor_esq, sensor_centro, sensor_dir; /* 1 = esta vendo a linha, 0 = nao */
const char *acao = "PARADO";

unsigned long ultimo_log = 0;

/* ---------------- motores (modo manual) ---------------- */

void motor_frente()
{
	digitalWrite(PINO_IN1, HIGH);
	digitalWrite(PINO_IN2,  LOW);
	analogWrite(PINO_ENA,   255);
	vel_mote=255;

	digitalWrite(PINO_IN3, HIGH);
	digitalWrite(PINO_IN4,  LOW);
	analogWrite(PINO_ENB,   155);
	vel_motd=155;
	sentido='f';
}

void motor_tras()
{
	digitalWrite(PINO_IN1,  LOW);
	digitalWrite(PINO_IN2, HIGH);
	analogWrite(PINO_ENA,   255);
	vel_mote=255;

	digitalWrite(PINO_IN3,  LOW);
	digitalWrite(PINO_IN4, HIGH);
	analogWrite(PINO_ENB,   255);
	vel_motd=255;
	sentido='t';
}

void motor_parar()
{
	digitalWrite(PINO_IN1, LOW);
	digitalWrite(PINO_IN2, LOW);
	analogWrite(PINO_ENA,	 0);
	vel_mote=0;

	digitalWrite(PINO_IN3, LOW);
	digitalWrite(PINO_IN4, LOW);
	analogWrite(PINO_ENB,    0);
	vel_motd=0;
	sentido='p';
}

/* ---------------- motores (seguidor de linha) ---------------- */

/* anda pra frente com uma velocidade diferente em cada motor */
void mover(int vel_esq, int vel_dir)
{
	vel_esq = constrain(vel_esq, 0, 255);
	vel_dir = constrain(vel_dir, 0, 255);

	digitalWrite(PINO_IN1, HIGH);
	digitalWrite(PINO_IN2,  LOW);
	analogWrite(PINO_ENA, vel_esq);
	vel_mote=vel_esq;

	digitalWrite(PINO_IN3, HIGH);
	digitalWrite(PINO_IN4,  LOW);
	analogWrite(PINO_ENB, vel_dir);
	vel_motd=vel_dir;

	if (vel_esq == 0 && vel_dir == 0) sentido='p';
	else sentido='f';
}

void mover_frente(int vel)
{
	mover(vel, vel);
}

void virar_esquerda()
{
	mover(VEL_INTERNA, VEL_CURVA); /* motor esquerdo mais devagar */
}

void virar_direita()
{
	mover(VEL_CURVA, VEL_INTERNA); /* motor direito mais devagar */
}

/* ---------------- sensores ---------------- */

int ler_sensor(int pino)
{
	int leitura = digitalRead(pino);

	if (LINHA_EM_HIGH) {
		if (leitura == HIGH) return 1;
		return 0;
	}

	if (leitura == LOW) return 1;
	return 0;
}

void ler_sensores()
{
	sensor_esq    = ler_sensor(PINO_SENSOR_ESQ);
	sensor_centro = ler_sensor(PINO_SENSOR_CENTRO);
	sensor_dir    = ler_sensor(PINO_SENSOR_DIR);
}

/* ---------------- seguidor de linha ---------------- */

/* perdeu a linha: gira para o lado onde viu a linha pela ultima vez */
void buscar_linha()
{
	if (ultima_direcao == 'e') {
		mover(0, VEL_BUSCA);
	} else if (ultima_direcao == 'd') {
		mover(VEL_BUSCA, 0);
	} else {
		mover_frente(VEL_BUSCA / 2);
	}
}

void seguir_linha()
{
	int e = sensor_esq;
	int c = sensor_centro;
	int d = sensor_dir;

	if (e && c && d) {
		mover_frente(VEL_BASE);
		ultima_direcao = 'c';
		acao = "FRENTE (Cruzamento)";
	} else if (e && !d) {
		virar_esquerda();
		ultima_direcao = 'e';
		acao = "VIRAR ESQUERDA";
	} else if (d && !e) {
		virar_direita();
		ultima_direcao = 'd';
		acao = "VIRAR DIREITA";
	} else if (c) {
		mover_frente(VEL_BASE);
		ultima_direcao = 'c';
		acao = "FRENTE (Alinhado)";
	} else {
		buscar_linha();
		acao = "BUSCANDO LINHA";
	}
}

/* ---------------- teclado ---------------- */

void ler_teclas()
{
	if (!Serial.available()) return; // nada digitado sai

	char tecla = toupper(Serial.read());
	if (tecla == 'W') {
		modo = 'm';
		motor_frente();
		acao = "FRENTE (Manual)";
	}
	if (tecla == 'S') {
		modo = 'm';
		motor_tras();
		acao = "TRAS (Manual)";
	}
	if (tecla == 'Q') {
		modo = 'm';
		motor_parar();
		acao = "PARADO (Manual)";
	}
	if (tecla == 'L') {
		modo = 'l';
		ultima_direcao = 'c';
	}
}

/* ---------------- logs ---------------- */

/* imprime sem travar o programa (nao usa delay) */
void imprimir_logs()
{
	unsigned long agora = millis();
	if (agora - ultimo_log < INTERVALO_LOG) return; // ainda nao deu o tempo, sai
	ultimo_log = agora;

	Serial.print("Sensores [E: ");
	Serial.print(sensor_esq);
	Serial.print(" | C: ");
	Serial.print(sensor_centro);
	Serial.print(" | D: ");
	Serial.print(sensor_dir);
	Serial.print("] -> Acao: ");
	Serial.println(acao);

	Serial.print("velocidade motor esquerda: ");
	Serial.print(vel_mote);
	Serial.print(" | velocidade motor direita: ");
	Serial.print(vel_motd);

	Serial.print(" | sentido: ");
	if (sentido == 'f') Serial.print("frente");
	if (sentido == 't') Serial.print("tras"  );
	if (sentido == 'p') Serial.print("parado");

	Serial.print(" | modo: ");
	if (modo == 'l') Serial.println("linha");
	if (modo == 'm') Serial.println("manual");
	Serial.print("\n");
}

void setup()
{
	Serial.begin(9600);
	Serial.println("Iniciando leitura dos sensores...");
	Serial.println("Teclas: W = frente | S = tras | Q = parar | L = seguir linha");

	pinMode(PINO_ENA, OUTPUT);
	pinMode(PINO_IN1, OUTPUT);
	pinMode(PINO_IN2, OUTPUT);

	pinMode(PINO_ENB, OUTPUT);
	pinMode(PINO_IN3, OUTPUT);
	pinMode(PINO_IN4, OUTPUT);

	pinMode(PINO_SENSOR_ESQ,    INPUT);
	pinMode(PINO_SENSOR_CENTRO, INPUT);
	pinMode(PINO_SENSOR_DIR,    INPUT);

	motor_parar();
}

void loop()
{
	ler_teclas();
	ler_sensores();
	if (modo == 'l') seguir_linha();
	imprimir_logs();
}
