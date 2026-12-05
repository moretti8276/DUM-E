/* Pico/Pico H RP2040 + PCA9685. Home e movimentos ponto a ponto.
   SDA=GP0, SCL=GP1, VCC=3V3, GND comum, fonte dos servos no V+.
   Arduino-Pico de Earle Philhower + Adafruit PWM Servo Driver Library.
   Quatro servos independentes: servos 1..4 = canais 0..3.
   Montagem: MG996R na base/canal 0; DS3240MG 270 graus no canal 1.
   O painel usa angulos LOGICOS: 90 no canal 1 = centro fisico de 135 graus.
   O canal 2 agora e independente; nao ha segundo servo no ombro.
   Na partida, aplica HOME diretamente (a posicao fisica anterior e desconhecida).
   USB: ID STATE | ID SET indice angulo | ID MOVE a0 a1 a2 a3 ms
        ID HOME ms | ID STOP
   MOVE/HOME interpolam os angulos de todas as juntas ao longo do tempo,
   com fracao de grau (movimento lento mais suave). Protocolo USB inalterado.
   STOP conserva os ultimos pulsos. Sem contato USB por 1500 ms, para a rampa.
   Ventosa: GP2 motor, GP3 valvula. Motor NO / valvula NO; trigger LOW presumido, verificar sem cargas. Nao ha sensores de posicao nem deteccao de colisao.
*/
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

const int NUM_SERVOS = 4;
const int HOME[4] = {80, 90, 180, 37};
const int ANG_MIN[4] = {0, 0, 0, 0};
const int ANG_MAX[4] = {180, 180, 180, 180};
const int US_MIN = 500, US_MAX = 2500;
// Curso nominal correspondente a 500..2500 us. Confirmar na unidade real.
// Cada canal recebe sua conversao individual, sem espelhamento.
const int CURSO_SERVO[4] = {180, 270, 180, 180};
// Ajuste fino do centro somente com o mecanismo desacoplado e apoiado.
const int CENTRO_SERVO_US[4] = {1500, 1500, 1500, 1500};
const uint8_t EIXOS[4] = {0, 1, 2, 3};
const unsigned long TIMEOUT_USB = 1500;
Adafruit_PWMServoDriver pwm(0x40, Wire);
int angulos[NUM_SERVOS], destino[NUM_SERVOS];
// Posicao com fracao de grau, usada pela rampa. angulos[] e o valor inteiro do painel.
float posicao[NUM_SERVOS], inicio[NUM_SERVOS];
bool pronto = false, movendo = false;
const char* motivo = "";
unsigned long inicioMs = 0, duracaoMs = 0, ultimoPasso = 0, ultimoContato = 0;
char linha[100]; size_t usados = 0; bool descartar = false;

// Ajustar se a interface eletrica inverter o sinal. Nao deduzir pelo contato NC.
const uint8_t PIN_MOTOR=2, PIN_VALVULA=3;
const bool RELE_ATIVO_LOW=true;
const bool MOTOR_CONTATO_NC=false, VALVULA_CONTATO_NC=false;
const unsigned long PULSO_PADRAO=2000;
unsigned long pulsoSoltar=PULSO_PADRAO;
bool motor=false, valvula=false, aguardandoSoltar=false;
const unsigned long ESPERA_ANTES_SOLTAR=300;
unsigned long soltarInicio=0;
void carga(uint8_t pin, bool ligada) {
  const bool contatoNC=(pin==PIN_MOTOR) ? MOTOR_CONTATO_NC : VALVULA_CONTATO_NC;
  bool bobina=contatoNC ? !ligada : ligada;
  digitalWrite(pin, bobina ? (RELE_ATIVO_LOW?LOW:HIGH) : (RELE_ATIVO_LOW?HIGH:LOW));
}
void ventosa(int modo, unsigned long pulso=PULSO_PADRAO) {
  pulsoSoltar=pulso;
  aguardandoSoltar=false;
  carga(PIN_MOTOR,false);motor=false;
  carga(PIN_VALVULA,false);valvula=false;
  if(modo==1){motor=true;carga(PIN_MOTOR,true);}
  if(modo==2){aguardandoSoltar=true;soltarInicio=millis();}
}
void atualizarVentosa(){
  if(aguardandoSoltar && millis()-soltarInicio>=ESPERA_ANTES_SOLTAR){
    aguardandoSoltar=false;valvula=true;carga(PIN_VALVULA,true);soltarInicio=millis();
  }else if(valvula && millis()-soltarInicio>=pulsoSoltar){valvula=false;carga(PIN_VALVULA,false);}
}
// TCS34725: I2C1 separado: SDA GP6, SCL GP7, endereco 0x29, 100.8 ms / ganho 4x.
bool corOnline=false, corValida=false;
uint16_t canaisCor[4]={0,0,0,0};
unsigned long corTempo=0, corTentativa=0, corSeq=0;
// LED control input on a compatible TCS34725 module: LOW off, HIGH on.
const uint8_t PIN_LED_COR=8; // GP8, physical pin 11. Not the LED power supply.
bool ledCor=false,refApagadaOk=false,refAcesaOk=false;
uint8_t modoLuz=0,contagemLuz=0; // 0 off, 1 on (calibration), 2 automatic.
uint16_t refApagada[4],refAcesa[4];
unsigned long trocaLuzMs=0;
void acenderCor(bool on){
 if(ledCor==on)return;
 ledCor=on;digitalWrite(PIN_LED_COR,on?HIGH:LOW);
 trocaLuzMs=millis();corValida=false;contagemLuz=0;
}
float distanciaLuz(const uint16_t* a,const uint16_t* b){
 float sa=max(1UL,(unsigned long)a[1]+a[2]+a[3]),sb=max(1UL,(unsigned long)b[1]+b[2]+b[3]);
 float d=.22f*logf(((float)a[0]+1)/((float)b[0]+1));float soma=d*d;
 for(int k=1;k<4;k++){d=a[k]/sa-b[k]/sb;soma+=d*d;}return sqrtf(soma);
}
void atualizarLuz(){
 if(modoLuz!=2||!refApagadaOk||!refAcesaOk)return;
 for(int k=0;k<4;k++)if(canaisCor[k]>=42000){contagemLuz=0;return;}
 bool trocar=ledCor?distanciaLuz(canaisCor,refAcesa)<.08f:distanciaLuz(canaisCor,refApagada)>.12f;
 if(!trocar){contagemLuz=0;return;}
 if(++contagemLuz>=3)acenderCor(!ledCor);
}
bool corEscrever(uint8_t reg,uint8_t valor){Wire1.beginTransmission(0x29);Wire1.write(0x80|reg);Wire1.write(valor);return Wire1.endTransmission()==0;}
bool corLer(uint8_t reg,uint8_t* dados,uint8_t n){
 Wire1.beginTransmission(0x29);Wire1.write(0xA0|reg);if(Wire1.endTransmission(false)!=0)return false;
 if(Wire1.requestFrom((uint8_t)0x29,n)!=n)return false;
 for(uint8_t i=0;i<n;i++)dados[i]=Wire1.read();return true;
}
void iniciarCor(){uint8_t id=0;corOnline=false;corValida=false;
 if(!corLer(0x12,&id,1)||(id!=0x44&&id!=0x4D))return;
 if(!corEscrever(1,0xD6)||!corEscrever(0x0F,1)||!corEscrever(0,1))return;
 delay(3);corOnline=corEscrever(0,3);corTempo=millis();
}
void atualizarCor(){
 if(!corOnline){if(millis()-corTentativa>=2000){corTentativa=millis();iniciarCor();}return;}
 if(millis()-trocaLuzMs<300||millis()-corTempo<150)return;corTempo=millis();uint8_t status=0,d[8];
 if(!corLer(0x13,&status,1)||!corLer(0x14,d,8)){corOnline=false;corValida=false;acenderCor(false);return;}
 corValida=(status&1)!=0;if(!corValida)return;
 for(int i=0;i<4;i++)canaisCor[i]=(uint16_t)d[2*i]|((uint16_t)d[2*i+1]<<8);
 corSeq++;
 atualizarLuz();
}
int minimo(int i) {
  return ANG_MIN[i];
}
int maximo(int i) {
  return ANG_MAX[i];
}
int pulsoServo(int i, int a) {
  // Canal 1: janela nominal ~833..2167 us (180 graus de um curso de 270).
  // Demais canais: preserva exatamente o mapeamento anterior de 500..2500 us.
  const int meiaJanela = (int)lroundf((US_MAX - US_MIN) * 90.0f / CURSO_SERVO[i]);
  return map(a, 0, 180, CENTRO_SERVO_US[i] - meiaJanela, CENTRO_SERVO_US[i] + meiaJanela);
}
void escrever(int i, int a) {
  angulos[i] = a;
  posicao[i] = a;
  pwm.writeMicroseconds(i, pulsoServo(i, a));
}
// Mesma reta de pulsoServo(), mas aceita fracao de grau (rampa sem degraus de 1 grau).
void escreverFino(int i, float a) {
  posicao[i] = a;
  angulos[i] = (int)lroundf(a);
  const int p0 = pulsoServo(i, 0), p180 = pulsoServo(i, 180);
  pwm.writeMicroseconds(i, (uint16_t)lroundf(p0 + (p180 - p0) * a / 180.0f));
}
void mover(int i, int a) {
  a = constrain(a, minimo(i), maximo(i));
  escrever(i, a);
}
void parar(const char* causa) { movendo = false; motivo = causa; }
void atualizarMovimento() {
  if (!movendo) return;
  unsigned long agora = millis(), decorrido = agora - inicioMs;
  if (decorrido < duracaoMs && agora - ultimoPasso < 20) return;
  ultimoPasso = agora;
  float t = min(1.0f, (float)decorrido / duracaoMs);
  // Rampa suave: velocidade nula nas extremidades, mesma fracao em cada junta.
  float fracao = t * t * (3.0f - 2.0f * t);
  for (uint8_t i : EIXOS) {
    if (inicio[i] == destino[i]) continue; // Junta parada: nao reenvia pulso.
    if (t >= 1.0f) mover(i, destino[i]);   // Ponto final exato.
    else escreverFino(i, inicio[i] + (destino[i] - inicio[i]) * fracao);
  }
  if (t >= 1.0f) movendo = false;
}
void iniciarMovimento(const int* alvo, unsigned long duracao) {
  for (int i = 0; i < NUM_SERVOS; i++) { inicio[i] = posicao[i]; destino[i] = alvo[i]; }
  inicioMs = ultimoPasso = millis(); duracaoMs = duracao; motivo = "";
  movendo = false;
  for (uint8_t i : EIXOS) if (inicio[i] != destino[i]) movendo = true;
}
void vetor(const int* valores) {
  Serial.print('[');
  for (int i = 0; i < NUM_SERVOS; i++) { if (i) Serial.print(','); Serial.print(valores[i]); }
  Serial.print(']');
}
void responder(long id, const char* erro = nullptr) {
  Serial.print("{\"device\":\"DUM-E-PTP\",\"protocol\":1,\"id\":"); Serial.print(id);
  if (erro) {
    Serial.print(",\"ok\":false,\"error\":\""); Serial.print(erro); Serial.println("\"}"); return;
  }
  Serial.print(",\"ok\":true,\"pronto\":"); Serial.print(pronto ? "true" : "false");
  Serial.print(",\"moving\":"); Serial.print(movendo ? "true" : "false");
  Serial.print(",\"reason\":\""); Serial.print(motivo); Serial.print('"');
  Serial.print(",\"ang\":"); vetor(angulos);
  Serial.print(",\"home\":"); vetor(HOME);
  Serial.print(",\"servoCount\":"); Serial.print(NUM_SERVOS);
  Serial.print(",\"servoTravel\":"); vetor(CURSO_SERVO);
  int limites[NUM_SERVOS];
  for (int i = 0; i < NUM_SERVOS; i++) limites[i] = minimo(i);
  Serial.print(",\"min\":"); vetor(limites);
  for (int i = 0; i < NUM_SERVOS; i++) limites[i] = maximo(i);
  Serial.print(",\"max\":"); vetor(limites);
  Serial.print(",\"vacuum\":{\"motor\":");Serial.print(motor?"true":"false");
  Serial.print(",\"release\":");Serial.print((valvula||aguardandoSoltar)?"true":"false");
  Serial.print(",\"pulseMax\":5000,\"pulseMs\":");Serial.print(pulsoSoltar);Serial.print('}');
  Serial.print(",\"color\":{\"ok\":");Serial.print(corOnline&&corValida?"true":"false");
  Serial.print(",\"seq\":");Serial.print(corSeq);
  Serial.print(",\"led\":");Serial.print(ledCor?"true":"false");
  Serial.print(",\"ledMode\":");Serial.print(modoLuz);
  Serial.print(",\"ledReady\":");Serial.print(refApagadaOk&&refAcesaOk?"true":"false");
  Serial.print(",\"settling\":");Serial.print(corOnline&&millis()-trocaLuzMs<300?"true":"false");
  Serial.print(",\"raw\":[");for(int k=0;k<4;k++){if(k)Serial.print(',');Serial.print(canaisCor[k]);}Serial.print("]}");
  Serial.println('}');
}
bool numero(const char* s, long& n) {
  if (!s || !*s) return false;
  for (const char* p = s; *p; p++) if (*p < '0' || *p > '9') return false;
  errno = 0; char* fim; n = strtol(s, &fim, 10);
  return errno != ERANGE && *fim == 0;
}
void comando() {
  char* partes[8]; int qtd = 0; char* contexto;
  for (char* p = strtok_r(linha, " \t", &contexto); p; p = strtok_r(nullptr, " \t", &contexto)) {
    if (qtd == 8) { responder(0, "Comando invalido"); return; }
    partes[qtd++] = p;
  }
  long id, i, a, tempo;
  if (qtd == 0) return;
  if (qtd < 2 || !numero(partes[0], id) || id < 1) { responder(0, "ID invalido"); return; }
  if (qtd == 2 && strcmp(partes[1], "STATE") == 0) {
    ultimoContato = millis(); responder(id); return;
  }
  if (qtd == 2 && strcmp(partes[1], "STOP") == 0) {
    parar("manual"); ultimoContato = millis(); responder(id); return;
  }
  if(strcmp(partes[1],"LIGHT")==0){
    if(qtd==3 && numero(partes[2],a) && a<=2){
      if(a==2&&(!refApagadaOk||!refAcesaOk)){responder(id,"Calibre vazio com LED apagado e aceso");return;}
      modoLuz=(uint8_t)a;contagemLuz=0;
      acenderCor(a==1);ultimoContato=millis();responder(id);return;
    }
    if(qtd==7 && (!strcmp(partes[2],"OFFREF")||!strcmp(partes[2],"ONREF"))){
      uint16_t ref[4];for(int k=0;k<4;k++){if(!numero(partes[k+3],a)||a>=42000){responder(id,"Referencia de luz invalida");return;}ref[k]=(uint16_t)a;}
      if(ref[0]<10 || (unsigned long)ref[1]+ref[2]+ref[3]<30){responder(id,"Pouca luz para detectar presenca; aumente a luz ambiente");return;}
      bool off=!strcmp(partes[2],"OFFREF");
      memcpy(off?refApagada:refAcesa,ref,sizeof(ref));if(off)refApagadaOk=true;else refAcesaOk=true;
      ultimoContato=millis();responder(id);return;
    }
    responder(id,"Comando LIGHT invalido");return;
  }
  if((qtd==3 || qtd==4) && strcmp(partes[1],"VAC")==0 && numero(partes[2],a) && a<=2){
    tempo=PULSO_PADRAO;
    if(qtd==4 && (a!=2 || !numero(partes[3],tempo) || tempo<100 || tempo>5000)){
      responder(id,"Pulso deve estar entre 100 e 5000 ms");return;
    }
    if(movendo){responder(id,"Pare o movimento antes de acionar a ventosa");return;}
    ventosa(a,tempo);ultimoContato=millis();responder(id);return;
  }
  if (!pronto) { responder(id, "Confira PCA9685, ligacoes e limites; reinicie"); return; }
  if (movendo) { responder(id, "Movimento em andamento; use STOP"); return; }
  if (qtd == 4 && strcmp(partes[1], "SET") == 0 && numero(partes[2], i) &&
      numero(partes[3], a) && i < NUM_SERVOS && a <= 180) {
    motivo = ""; mover(i, a);
  } else if (qtd == 3 && strcmp(partes[1], "HOME") == 0 && numero(partes[2], tempo) && tempo >= 200 && tempo <= 60000) {
    iniciarMovimento(HOME, tempo);
  } else if (qtd == 7 && strcmp(partes[1], "MOVE") == 0 && numero(partes[6], tempo) && tempo >= 200 && tempo <= 60000) {
    int alvo[NUM_SERVOS];
    for (int k = 0; k < 4; k++) {
      int eixo = EIXOS[k];
      if (!numero(partes[k+2], a) || a < minimo(eixo) || a > maximo(eixo)) {
        responder(id, "Ponto fora dos limites"); return;
      }
      alvo[eixo] = a;
    }
    iniciarMovimento(alvo, tempo);
  } else { responder(id, "Comando invalido"); return; }
  ultimoContato = millis(); responder(id);
}
void setup() {
  digitalWrite(PIN_LED_COR,LOW);pinMode(PIN_LED_COR,OUTPUT);trocaLuzMs=millis();
  carga(PIN_MOTOR,false);carga(PIN_VALVULA,false);
  pinMode(PIN_MOTOR,OUTPUT);pinMode(PIN_VALVULA,OUTPUT);
  ventosa(0);
  Serial.begin(115200);
  for (int i = 0; i < NUM_SERVOS; i++) posicao[i] = angulos[i] = HOME[i];
  for (int i = 0; i < NUM_SERVOS; i++) {
    if (ANG_MIN[i] < 0 || ANG_MAX[i] > 180 || minimo(i) > maximo(i) ||
        HOME[i] < minimo(i) || HOME[i] > maximo(i)) return;
    if (CURSO_SERVO[i] < 180 || CURSO_SERVO[i] > 360 ||
        pulsoServo(i,0) < US_MIN || pulsoServo(i,180) > US_MAX) return;
  }
  if (US_MIN <= 0 || US_MIN >= US_MAX || US_MAX > 4000) return;
  Wire.setSDA(0); Wire.setSCL(1); Wire.begin(); Wire.setClock(100000);
  Wire1.setSDA(6);Wire1.setSCL(7);Wire1.begin();Wire1.setClock(100000);
  iniciarCor();
  if (!pwm.begin()) return;
  pwm.setOscillatorFrequency(27000000); pwm.setPWMFreq(50); delay(10);
  pwm.setPWM(4, 0, 4096); // Antigo quinto servo: desabilitar pulso que possa ter restado no PCA.
  pronto = true;
  for (uint8_t i : EIXOS) { mover(i, HOME[i]); delay(100); }
}
void loop() {
  if(!Serial||millis()-ultimoContato>TIMEOUT_USB){modoLuz=0;acenderCor(false);}
  atualizarCor();
  atualizarVentosa(); // Pulso termina mesmo sem USB. STOP/perda USB mantem motor para nao soltar uma carga.
  if (!Serial) {
    if (movendo) parar("usb");
    usados = 0; descartar = false; delay(1); return;
  }
  if (movendo && millis() - ultimoContato > TIMEOUT_USB) parar("timeout");
  atualizarMovimento();
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      if (descartar) responder(0, "Linha invalida");
      else { linha[usados] = 0; comando(); }
      usados = 0; descartar = false;
    } else if ((c < 32 && c != '\t') || c > 126 || usados >= sizeof(linha)-1) descartar = true;
    else if (!descartar) linha[usados++] = c;
  }
}
