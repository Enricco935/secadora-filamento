// Secadora de filamento - Arduino Nano
// Display OLED SSD1306 128x64 (I2C, faixa amarela no topo) + DHT22
// + botao de modo + rele da lampada
//
// Telas (ver telas/telas_oled.png): cabecalho na faixa amarela, dados na azul
//   1 Temperatura, 2 Umidade, 3 Tempo -> alternam a cada 5 s
//   4 Troca de modo -> aparece ao tocar no botao
//   5 Erro          -> sensor sem leitura ou temperatura alta
//   6 Pronto        -> fim do tempo de secagem

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <EEPROM.h>
#include <avr/wdt.h>

// ---------- Pinos ----------
const uint8_t PINO_DHT   = 2;
const uint8_t PINO_DHT_ALIM = 9;  // VCC do DHT22: o sensor so fica ligado durante a leitura
const uint8_t PINO_BOTAO = 4;   // botao entre D4 e GND (pull-up interno)
const uint8_t PINO_RELE  = 7;

// Muitos modulos rele ligam com sinal LOW. Se o seu ligar
// a lampada ao contrario, troque para true.
const bool RELE_ATIVO_BAIXO = true;

// ---------- Modos ----------
struct Modo {
  const char *nome;
  uint8_t alvo;       // temperatura alvo em C
  uint16_t minutos;   // tempo de secagem
  uint8_t cab_sx;     // largura das letras no cabecalho amarelo
  uint8_t cab_x;      // posicao do cabecalho (centralizado)
};
const Modo MODOS[] = {
  {"PLA",  50, 240, 6, 13},   // 4 h
  {"PETG", 60, 360, 5, 6},    // 6 h
};
const uint8_t NUM_MODOS = sizeof(MODOS) / sizeof(MODOS[0]);

// ---------- Ajustes ----------
const float HISTERESE   = 2.0;    // liga abaixo de alvo-2, desliga no alvo
const float TEMP_MAXIMA = 75.0;   // corte de seguranca
const unsigned long LEITURA_MS     = 5000;   // intervalo entre leituras
const unsigned long DHT_ESPERA_MS  = 1500;   // tempo entre ligar o DHT22 e ler
const unsigned long TROCA_TELA_MS  = 5000;   // tempo de cada tela 1-3
const unsigned long MENU_MS        = 3000;   // tela de modo some apos 3 s sem toque
const unsigned long REDESENHO_MS   = 500;
const uint8_t EEPROM_END = 0;

// ---------- Estado ----------
enum Alerta { SEM_ALERTA, ALERTA_SENSOR, ALERTA_TEMP };

Adafruit_SSD1306 tela(128, 64, &Wire, -1);
DHT dht(PINO_DHT, DHT22);

uint8_t modo = 0;
bool lampada = false;
bool pronto = false;
Alerta alerta = SEM_ALERTA;
float temperatura = NAN;
float umidade = NAN;
float umidadeInicio = NAN;
unsigned long inicioSecagem = 0;

uint8_t telaAtual = 0;           // 0, 1 ou 2 (telas 1-3)
bool menuAberto = false;
uint8_t modoMenu = 0;
unsigned long menuDesde = 0;


unsigned long ultimaLeitura = 0, ultimaTroca = 0, ultimoDesenho = 0;
bool sensorLigado = false;
unsigned long sensorLigadoEm = 0;
bool botaoAnterior = HIGH;
unsigned long ultimoClique = 0;

// ---------- Utilidades ----------
void setLampada(bool ligar) {
  lampada = ligar;
  digitalWrite(PINO_RELE, (ligar != RELE_ATIVO_BAIXO) ? HIGH : LOW);
}

unsigned long duracaoSeg() {
  return MODOS[modo].minutos * 60UL;
}

unsigned long decorridoSeg() {
  unsigned long s = (millis() - inicioSecagem) / 1000UL;
  return s > duracaoSeg() ? duracaoSeg() : s;
}

void hhmm(char *buf, unsigned long seg) {
  snprintf_P(buf, 6, PSTR("%02u:%02u"), (unsigned)(seg / 3600UL), (unsigned)((seg / 60UL) % 60UL));
}

void iniciarSecagem() {
  inicioSecagem = millis();
  pronto = false;
  umidadeInicio = NAN;
  telaAtual = 0;
  ultimaTroca = millis();
}

// ---------- Desenho ----------
// Faixa amarela (0-15): cabecalho com letras esticadas (altura 2).
// Faixa azul (16-63): linha 1 em y=18 (tamanho 3), linha 2 em y=46 (tamanho 2).
void txt(int16_t x, int16_t y, uint8_t tam, const __FlashStringHelper *s) {
  tela.setTextSize(tam);
  tela.setCursor(x, y);
  tela.print(s);
}

void cabecalho(const char *s, uint8_t sx, int16_t x) {
  tela.setTextSize(sx, 2); tela.setCursor(x, 0); tela.print(s);
  tela.setTextSize(1);
}

void cabecalho(const __FlashStringHelper *s, uint8_t sx, int16_t x) {
  tela.setTextSize(sx, 2); tela.setCursor(x, 0); tela.print(s);
  tela.setTextSize(1);
}

void cabecalhoModo(uint8_t m) {
  cabecalho(MODOS[m].nome, MODOS[m].cab_sx, MODOS[m].cab_x);
}

void telaTemperatura() {
  cabecalhoModo(modo);
  tela.setTextSize(3); tela.setCursor(0, 18);
  tela.print(temperatura, 1); tela.print('C');
  if (lampada) tela.fillCircle(112, 30, 8, SSD1306_WHITE);   // bolinha cheia = lampada ligada
  else         tela.drawCircle(112, 30, 8, SSD1306_WHITE);
  tela.setTextSize(2); tela.setCursor(0, 46);
  tela.print(F("alvo ")); tela.print(MODOS[modo].alvo); tela.print('C');
}

void telaUmidade() {
  cabecalhoModo(modo);
  tela.setTextSize(3); tela.setCursor(0, 18);
  tela.print(F("UR ")); tela.print(umidade, 0); tela.print('%');
  tela.setTextSize(2); tela.setCursor(0, 46);
  tela.print(F("inicio "));
  if (isnan(umidadeInicio)) tela.print(F("--"));
  else tela.print(umidadeInicio, 0);
  tela.print('%');
}

void telaTempo() {
  char b[6];
  cabecalhoModo(modo);
  hhmm(b, decorridoSeg());
  tela.setTextSize(3); tela.setCursor(0, 18); tela.print(b);
  unsigned long r = duracaoSeg() - decorridoSeg();
  unsigned int mm = (r % 3600UL) / 60UL;
  tela.setTextSize(2); tela.setCursor(0, 46);
  tela.print(F("falta ")); tela.print(r / 3600UL); tela.print('h');
  if (mm < 10) tela.print('0');
  tela.print(mm);
}

// Mostra o modo que sera escolhido (modoMenu)
void telaModo() {
  cabecalhoModo(modoMenu);
  tela.setTextSize(3); tela.setCursor(0, 18);
  tela.print(MODOS[modoMenu].alvo); tela.print(F("C "));
  tela.print(MODOS[modoMenu].minutos / 60); tela.print('h');
  txt(0, 46, 2, F("PLA/PETG"));
}

void telaAlerta() {
  cabecalho(F("ERRO"), 5, 6);
  if (alerta == ALERTA_SENSOR) txt(0, 18, 3, F("SENSOR"));
  else                         txt(0, 18, 3, F("TEMP."));
  txt(0, 46, 2, F("lamp. OFF"));
}

void telaPronto() {
  cabecalhoModo(modo);
  txt(0, 18, 3, F("PRONTO"));
  tela.setTextSize(2); tela.setCursor(0, 46);
  tela.print(F("UR ")); tela.print(umidade, 0); tela.print('%');
}

void desenhar() {
  tela.clearDisplay();
  tela.setTextColor(SSD1306_WHITE);
  if (menuAberto)                 telaModo();
  else if (alerta != SEM_ALERTA)  telaAlerta();
  else if (isnan(temperatura))    txt(0, 30, 2, F("Lendo..."));
  else if (pronto)                telaPronto();
  else if (telaAtual == 0)        telaTemperatura();
  else if (telaAtual == 1)        telaUmidade();
  else                            telaTempo();
  tela.display();
}

// ---------- Controle ----------
// O DHT22 deste projeto mede certo logo apos ligar e depois a leitura
// sobe sozinha. Por isso ele e alimentado pelo PINO_DHT_ALIM e so fica
// ligado o tempo de uma leitura.
void ligarSensor() {
  digitalWrite(PINO_DHT_ALIM, HIGH);
  pinMode(PINO_DHT, INPUT_PULLUP);
}

void desligarSensor() {
  pinMode(PINO_DHT, INPUT);          // sem pull-up: nao alimenta o sensor pelo fio de dados
  digitalWrite(PINO_DHT, LOW);
  digitalWrite(PINO_DHT_ALIM, LOW);
}

void lerSensorEControlar() {
  dht.read(true);                    // uma leitura nova; as duas linhas abaixo usam ela
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (isnan(t) || isnan(h)) {
    alerta = ALERTA_SENSOR;
    setLampada(false);   // sem leitura, nunca aquece
    return;
  }
  temperatura = t;
  umidade = h;
  if (isnan(umidadeInicio)) umidadeInicio = h;

  if (t >= TEMP_MAXIMA) {
    alerta = ALERTA_TEMP;
  } else if (alerta == ALERTA_SENSOR || (alerta == ALERTA_TEMP && t < TEMP_MAXIMA - 5)) {
    alerta = SEM_ALERTA;
  }

  if (!pronto && decorridoSeg() >= duracaoSeg()) pronto = true;

  float alvo = MODOS[modo].alvo;
  if (alerta != SEM_ALERTA || pronto || t >= alvo) {
    setLampada(false);
  } else if (t <= alvo - HISTERESE) {
    setLampada(true);
  }
  // entre alvo-HISTERESE e alvo: mantem o estado atual
}

// Toque no botao: abre a tela de modo ja no proximo modo; cada toque
// seguinte passa para o outro. Apos 3 s sem toque, confirma.
void verificarBotao() {
  bool estado = digitalRead(PINO_BOTAO);
  if (botaoAnterior == HIGH && estado == LOW && millis() - ultimoClique > 250) {
    ultimoClique = millis();
    if (!menuAberto) {
      menuAberto = true;
      modoMenu = (modo + 1) % NUM_MODOS;
    } else {
      modoMenu = (modoMenu + 1) % NUM_MODOS;
    }
    menuDesde = millis();
    desenhar();
  }
  botaoAnterior = estado;

  if (menuAberto && millis() - menuDesde >= MENU_MS) {
    menuAberto = false;
    if (modoMenu != modo || pronto) {
      modo = modoMenu;
      EEPROM.update(EEPROM_END, modo);
      iniciarSecagem();
      if (!isnan(umidade)) umidadeInicio = umidade;
    }
    desenhar();
  }
}

// ---------- Protecao contra travamento ----------
// Se o programa ficar parado 4 s (ex.: interferencia do rele no display),
// o watchdog desliga a lampada e reinicia o programa.
// Usa o modo de interrupcao do watchdog porque o bootloader antigo de
// alguns Nano entra em loop depois de um reset normal do watchdog.
ISR(WDT_vect) {
  digitalWrite(PINO_RELE, RELE_ATIVO_BAIXO ? HIGH : LOW);   // lampada desligada
  asm volatile("jmp 0");                                     // reinicia o programa
}

void ligarWatchdog() {
  cli();
  wdt_reset();
  WDTCSR = (1 << WDCE) | (1 << WDE);
  WDTCSR = (1 << WDIE) | (1 << WDP3);   // so interrupcao, 4 s
  sei();
}

void setup() {
  wdt_disable();
  pinMode(PINO_RELE, OUTPUT);
  setLampada(false);
  pinMode(PINO_BOTAO, INPUT_PULLUP);

  modo = EEPROM.read(EEPROM_END);
  if (modo >= NUM_MODOS) modo = 0;

  pinMode(PINO_DHT_ALIM, OUTPUT);
  dht.begin();
  desligarSensor();
  if (!tela.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    // Sem display (fio solto ou falta de RAM): lampada desligada
    // e o LED da placa (D13) pisca rapido
    pinMode(LED_BUILTIN, OUTPUT);
    while (true) {
      digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
      delay(150);
    }
  }
  tela.clearDisplay();
  tela.setTextColor(SSD1306_WHITE);
  txt(0, 18, 2, F("SECADORA"));
  txt(0, 46, 1, F("de filamento"));
  tela.display();
  delay(1500);

  // Se o display nao responder em 25 ms, desiste em vez de travar
  Wire.setWireTimeout(25000, true);

  iniciarSecagem();
  ultimaLeitura = millis() - LEITURA_MS;   // primeira leitura logo no inicio
  ligarWatchdog();
}

void loop() {
  wdt_reset();
  verificarBotao();

  unsigned long agora = millis();
  // Ciclo do sensor: liga, espera DHT_ESPERA_MS, le e desliga
  if (!sensorLigado && agora - ultimaLeitura >= LEITURA_MS) {
    ligarSensor();
    sensorLigado = true;
    sensorLigadoEm = agora;
  }
  if (sensorLigado && agora - sensorLigadoEm >= DHT_ESPERA_MS) {
    lerSensorEControlar();
    desligarSensor();
    sensorLigado = false;
    ultimaLeitura = agora;
  }
  if (!menuAberto && agora - ultimaTroca >= TROCA_TELA_MS) {
    ultimaTroca = agora;
    telaAtual = (telaAtual + 1) % 3;
  }
  if (agora - ultimoDesenho >= REDESENHO_MS) {
    ultimoDesenho = agora;
    desenhar();
    // Comunicacao com o display falhou: reconfigura ele e segue
    if (Wire.getWireTimeoutFlag()) {
      Wire.clearWireTimeoutFlag();
      tela.begin(SSD1306_SWITCHCAPVCC, 0x3C, false, false);
    }
  }
}