# Parte elétrica

![Diagrama de ligações](ligacoes.png)

## Componentes

| Qtd | Componente | Observação |
|---|---|---|
| 1 | Arduino Nano | ATmega328P |
| 1 | Display OLED 0.96" I2C SSD1306 | 128x64, azul/amarelo, endereço 0x3C |
| 1 | Sensor DHT22 (AM2302) | temperatura e umidade |
| 1 | Capacitor cerâmico 100 nF | filtro da alimentação (opcional) |
| 1 | Botão (push button) | alterna PLA / PETG |
| 1 | Módulo relé 5 V (1 canal) | liga e desliga a lâmpada |
| 1 | Lâmpada incandescente ou halógena + bocal | fonte de calor (lâmpada LED não esquenta) |
| 1 | Fonte 5 V | alimenta Arduino, display, sensor e relé |

## Ligações

| De | Para |
|---|---|
| Fonte 5V **+** | Nano **5V**, OLED **VCC**, relé **VCC** |
| Fonte 5V **−** | Nano **GND**, OLED **GND**, DHT22 **GND**, relé **GND** |
| OLED **SDA** | Nano **A4** |
| OLED **SCL** | Nano **A5** |
| DHT22 **VCC** (pino 1) | Nano **D9** (o código liga o sensor só na hora de ler) |
| DHT22 **DATA** (pino 2) | Nano **D2** (sem resistor: usa o pull-up interno) |
| Capacitor 100 nF | entre **5V** e **GND** do Nano (opcional) |
| Botão | entre Nano **D4** e **GND** (usa o pull-up interno) |
| Relé **IN** | Nano **D7** |
| Relé **COM** e **NO** | em série com a lâmpada (ver abaixo) |

Pinagem do DHT22 sem placa, de frente para a grade: 1 = VCC, 2 = DATA, 3 = não usado, 4 = GND.

### Por que o DHT22 é ligado no D9

O DHT22 usado aqui mede certo logo depois de ligar, mas com o tempo a leitura sobe sozinha
(de ~30 °C até mais de 70 °C, com o sensor frio). Para contornar, o VCC do sensor vem do pino
**D9**: a cada 5 s o código liga o sensor, espera 1,5 s, faz uma leitura e desliga de novo.
Com um sensor bom (ou trocando por AHT20/SHT31), isso não é necessário.

## Simulação (Wokwi)

A pasta [`wokwi/`](wokwi/) tem o circuito para simular em [wokwi.com](https://wokwi.com):

1. Crie um projeto novo de **Arduino Nano**.
2. Cole o conteúdo de `wokwi/diagram.json` na aba `diagram.json`.
3. Cole o código de [`../firmware/secadora/secadora.ino`](../firmware/secadora/secadora.ino) na aba `sketch.ino`.
4. Crie a aba `libraries.txt` com o conteúdo de `wokwi/libraries.txt`.
5. Aperte **play**. Clique no DHT22 para mudar a temperatura e veja o relé ligar e desligar.

Na simulação a lâmpada é um LED e o capacitor não aparece (o Wokwi não tem esse componente).

## Segurança

Se a lâmpada for de 127/220 V, o relé chaveia **tensão da rede**:

- Passe a **fase** pelo COM/NO do relé; o neutro vai direto à lâmpada.
- Use um **fusível** na entrada da rede e isole bem os terminais do relé (eles ficam expostos na maioria dos módulos).
- Coloque um **fusível térmico** (70–80 °C) em série com a lâmpada: corta o calor se o Arduino travar.
- Mantenha a lâmpada longe das peças impressas em PLA, que amolecem por volta de 55–60 °C.
- Se não tiver experiência com rede elétrica, peça ajuda a alguém que tenha.

O firmware também desliga a lâmpada se o sensor falhar e se a temperatura passar de 75 °C.
