// Secadora de filamento - Arduino Nano
// Display OLED SSD1306 128x64 (I2C, faixa amarela no topo) + DHT22
// + botao de modo + rele da lampada
//
// Telas (ver telas/telas_oled_amarelo_azul.png):
//   1 Principal, 2 Umidade, 3 Progresso -> alternam a cada 5 s
//   4 Troca de modo -> aparece ao tocar no botao
//   5 Alerta        -> sensor sem leitura ou temperatura alta
//   6 Pronto        -> fim do tempo de secagem

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <EEPROM.h>

// ---------- Pinos ----------
const uint8_t PINO_DHT   = 2;
const uint8_t PINO_BOTAO = 3;   // botao entre D3 e GND (pull-up interno)
const uint8_t PINO_RELE  = 7;

// Muitos modulos rele ligam com sinal LOW. Se o seu ligar
// a lampada ao contrario, troque para true.
const bool RELE_ATIVO_BAIXO = false;

// ---------- Modos ----------
struct Modo {
  const char *nome;
  uint8_t alvo;       // temperatura alvo em C
  uint16_t minutos;   // tempo de secagem
};
const Modo MODOS[] = {
  {"PLA",  50, 240},   // 4 h
  {"PETG", 60, 360},   // 6 h
};
const uint8_t NUM_MODOS = sizeof(MODOS) / sizeof(MODOS[0]);

// ---------- Ajustes ----------
const float HISTERESE   = 2.0;    // liga abaixo de alvo-2, desliga no alvo
const float TEMP_MAXIMA = 75.0;   // corte de seguranca
const unsigned long LEITURA_MS     = 2000;   // DHT22: no maximo 1 leitura a cada 2 s
const unsigned long TROCA_TELA_MS  = 5000;   // tempo de cada tela 1-3
const unsigned long MENU_MS        = 3000;   // tela de modo some apos 3 s sem toque
const unsigned long REDESENHO_MS   = 500;
const uint8_t HIST_PONTOS = 72;              // grafico das ultimas 4 h
const unsigned long HIST_INTERVALO_MS = 4UL * 3600UL * 1000UL / HIST_PONTOS;  // 200 s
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

uint8_t hist[HIST_PONTOS];       // umidade relativa (%) a cada 200 s
uint8_t histQtd = 0, histPos = 0;
unsigned long ultimoHist = 0;

unsigned long ultimaLeitura = 0, ultimaTroca = 0, ultimoDesenho = 0;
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

// Umidade absoluta em g/m3 (formula de Magnus)
float umidadeAbs(float t, float ur) {
  return 6.112 * exp(17.67 * t / (t + 243.5)) * ur * 2.1674 / (273.15 + t);
}

void hhmm(char *buf, unsigned long seg) {
  snprintf_P(buf, 6, PSTR("%02u:%02u"), (unsigned)(seg / 3600UL), (unsigned)((seg / 60UL) % 60UL));
}

void iniciarSecagem() {
  inicioSecagem = millis();
  pronto = false;
  umidadeInicio = NAN;
  histQtd = 0;
  histPos = 0;
  telaAtual = 0;
  ultimaTroca = millis();
}

// ---------- Desenho ----------
void txt(int16_t x, int16_t y, uint8_t tam, const char *s) {
  tela.setTextSize(tam);
  tela.setCursor(x, y);
  tela.print(s);
}

void txt(int16_t x, int16_t y, uint8_t tam, const __FlashStringHelper *s) {
  tela.setTextSize(tam);
  tela.setCursor(x, y);
  tela.print(s);
}

void txtDireita(int16_t y, uint8_t tam, const char *s) {
  txt(128 - (int16_t)strlen(s) * 6 * tam, y, tam, s);
}

void txtDireita(int16_t y, uint8_t tam, const __FlashStringHelper *s) {
  txt(128 - (int16_t)strlen_P((const char *)s) * 6 * tam, y, tam, s);
}

void barra(int16_t y, float fracao) {
  if (fracao < 0) fracao = 0;
  if (fracao > 1) fracao = 1;
  tela.drawRect(0, y, 128, 7, SSD1306_WHITE);
  tela.fillRect(2, y + 2, (int16_t)(124 * fracao), 3, SSD1306_WHITE);
}

void telaPrincipal() {
  char b[24];
  snprintf_P(b, sizeof b, PSTR("%s>%uC"), MODOS[modo].nome, MODOS[modo].alvo);
  txt(0, 4, 1, b);
  if (lampada) txtDireita(4, 1, F("LAMPADA ON"));
  else txtDireita(4, 1, F("LAMPADA OFF"));

  dtostrf(temperatura, 4, 1, b);
  txt(0, 18, 3, b);
  txt(74, 18, 1, F("C"));
  snprintf_P(b, sizeof b, PSTR("%u%%"), (unsigned)(umidade + 0.5));
  txtDireita(22, 2, b);

  barra(45, (float)decorridoSeg() / duracaoSeg());

  char t1[6], t2[6];
  hhmm(t1, decorridoSeg());
  hhmm(t2, duracaoSeg());
  snprintf_P(b, sizeof b, PSTR("tempo %s/%s"), t1, t2);
  txt(0, 56, 1, b);
}

void telaUmidade() {
  char b[24];
  txt(0, 4, 1, F("UMIDADE"));
  snprintf_P(b, sizeof b, PSTR("abs %ug/m3"), (unsigned)(umidadeAbs(temperatura, umidade) + 0.5));
  txtDireita(4, 1, b);

  snprintf_P(b, sizeof b, PSTR("%u%%"), (unsigned)(umidade + 0.5));
  txt(0, 26, 2, b);

  // Grafico: eixo em x=48, base em y=50
  const int16_t gx = 48, gTopo = 18, gBase = 50;
  tela.drawFastVLine(gx, gTopo, gBase - gTopo + 1, SSD1306_WHITE);
  tela.drawFastHLine(gx, gBase, 128 - gx, SSD1306_WHITE);
  if (histQtd > 0) {
    uint8_t vMin = 100, vMax = 0;
    for (uint8_t i = 0; i < histQtd; i++) {
      uint8_t v = hist[(histPos + HIST_PONTOS - histQtd + i) % HIST_PONTOS];
      if (v < vMin) vMin = v;
      if (v > vMax) vMax = v;
    }
    if (vMax - vMin < 10) vMax = vMin + 10;   // escala minima de 10%
    int16_t xAnt = 0, yAnt = 0;
    for (uint8_t i = 0; i < histQtd; i++) {
      uint8_t v = hist[(histPos + HIST_PONTOS - histQtd + i) % HIST_PONTOS];
      int16_t x = gx + 2 + i;
      int16_t y = gBase - 3 - (int16_t)(v - vMin) * (gBase - gTopo - 6) / (vMax - vMin);
      if (i == 0) tela.drawPixel(x, y, SSD1306_WHITE);
      else tela.drawLine(xAnt, yAnt, x, y, SSD1306_WHITE);
      xAnt = x;
      yAnt = y;
    }
  }

  if (isnan(umidadeInicio)) snprintf_P(b, sizeof b, PSTR("ult. 4h  inicio --"));
  else snprintf_P(b, sizeof b, PSTR("ult. 4h  inicio %u%%"), (unsigned)(umidadeInicio + 0.5));
  txt(0, 56, 1, b);
}

void telaProgresso() {
  char b[24], t1[6], t2[6];
  txt(0, 4, 1, F("SECAGEM"));
  txtDireita(4, 1, MODOS[modo].nome);

  hhmm(t1, decorridoSeg());
  txt(0, 20, 3, t1);
  hhmm(t2, duracaoSeg());
  snprintf_P(b, sizeof b, PSTR("/%s"), t2);
  txt(92, 20, 1, b);

  barra(45, (float)decorridoSeg() / duracaoSeg());

  hhmm(t1, duracaoSeg() - decorridoSeg());
  snprintf_P(b, sizeof b, PSTR("UR %u>%u%%  -%s"),
           (unsigned)((isnan(umidadeInicio) ? umidade : umidadeInicio) + 0.5),
           (unsigned)(umidade + 0.5), t1);
  txt(0, 56, 1, b);
}

void telaModo() {
  char b[16];
  txt(0, 4, 1, F("MODO DE SECAGEM"));
  for (uint8_t i = 0; i < NUM_MODOS; i++) {
    int16_t y = 20 + i * 22;
    snprintf_P(b, sizeof b, PSTR("%s %uC"), MODOS[i].nome, MODOS[i].alvo);
    if (i == modoMenu) {
      tela.fillRect(0, y - 2, 128, 20, SSD1306_WHITE);
      tela.setTextColor(SSD1306_BLACK);
      txt(6, y, 2, b);
      tela.setTextColor(SSD1306_WHITE);
    } else {
      txt(6, y, 2, b);
    }
  }
}

void telaAlerta() {
  txt(0, 0, 2, F("! ALERTA"));
  if (alerta == ALERTA_SENSOR) {
    txt(0, 24, 1, F("Sensor DHT22"));
    txt(0, 34, 1, F("sem leitura"));
  } else {
    char b[24];
    txt(0, 24, 1, F("Temperatura alta"));
    snprintf_P(b, sizeof b, PSTR("acima de %uC"), (unsigned)TEMP_MAXIMA);
    txt(0, 34, 1, b);
  }
  txt(0, 56, 1, F("Lampada DESLIGADA"));
}

void telaPronto() {
  char b[16];
  txt(0, 0, 2, F("PRONTO"));
  txtDireita(4, 1, MODOS[modo].nome);
  snprintf_P(b, sizeof b, PSTR("UR %u%%"), (unsigned)(umidade + 0.5));
  txt(0, 22, 3, b);
  txt(0, 56, 1, F("retire o filamento"));
}

void desenhar() {
  tela.clearDisplay();
  tela.setTextColor(SSD1306_WHITE);
  if (menuAberto)                 telaModo();
  else if (alerta != SEM_ALERTA)  telaAlerta();
  else if (isnan(temperatura))    txt(0, 28, 1, F("Lendo sensor..."));
  else if (pronto)                telaPronto();
  else if (telaAtual == 0)        telaPrincipal();
  else if (telaAtual == 1)        telaUmidade();
  else                            telaProgresso();
  tela.display();
}

// ---------- Controle ----------
void lerSensorEControlar() {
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

  // Historico de umidade para o grafico
  if (histQtd == 0 || millis() - ultimoHist >= HIST_INTERVALO_MS) {
    ultimoHist = millis();
    hist[histPos] = (uint8_t)(h + 0.5);
    histPos = (histPos + 1) % HIST_PONTOS;
    if (histQtd < HIST_PONTOS) histQtd++;
  }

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

void setup() {
  pinMode(PINO_RELE, OUTPUT);
  setLampada(false);
  pinMode(PINO_BOTAO, INPUT_PULLUP);

  modo = EEPROM.read(EEPROM_END);
  if (modo >= NUM_MODOS) modo = 0;

  dht.begin();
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
  txt(0, 4, 1, F("SECADORA"));
  txt(0, 28, 1, F("de filamento"));
  tela.display();
  delay(1500);

  iniciarSecagem();
}

void loop() {
  verificarBotao();

  unsigned long agora = millis();
  if (agora - ultimaLeitura >= LEITURA_MS) {
    ultimaLeitura = agora;
    lerSensorEControlar();
  }
  if (!menuAberto && agora - ultimaTroca >= TROCA_TELA_MS) {
    ultimaTroca = agora;
    telaAtual = (telaAtual + 1) % 3;
  }
  if (agora - ultimoDesenho >= REDESENHO_MS) {
    ultimoDesenho = agora;
    desenhar();
  }
}
