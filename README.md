# Secadora de Filamento

Secadora de filamento para impressão 3D, com display OLED 0.96" para mostrar temperatura e umidade.

## Estrutura

| Pasta | Conteúdo |
|---|---|
| `modelos/` | Peças 3D (`.scad` editável + `.stl` pronto para fatiar) |
| `firmware/` | Código do microcontrolador |
| `eletronica/` | Esquema de ligação e pinagem |
| `fotos/` | Fotos da montagem |

## Funcionamento

| Modo | Temperatura | Tempo |
|---|---|---|
| PLA | 50 °C | 4 h |
| PETG | 60 °C | 6 h |

- A lâmpada liga 2 °C abaixo do alvo e desliga ao atingi-lo.
- **Botão:** um toque abre a tela de modo já no próximo modo; outro toque alterna.
  Depois de 3 s sem toque o modo é confirmado e a secagem recomeça.
- Ao fim do tempo a lâmpada desliga e aparece **PRONTO**.
- **Segurança:** a lâmpada desliga se o sensor falhar ou se passar de 75 °C.

### Telas

As telas 1, 2 e 3 se alternam a cada 5 segundos. O modo (PLA/PETG) aparece em letras grandes na faixa amarela.

![Telas do display](telas/telas_oled.png)

## Ligações

![Diagrama de ligações](eletronica/ligacoes.png)

Detalhes, lista de componentes e simulação em [`eletronica/`](eletronica/).

## Peças

### Caixa do painel (`modelos/suporte_painel`)
Caixa de parede que vai por fora da caixa de isopor, com o display e o botão
na tampa inclinada (virada para cima) e o Arduino Nano dentro.

- **Carcaça:** parafusada na parede do isopor pelo fundo (4 furos de 4,5 mm), com 2 passa-cabos,
  berço para o Nano e furo lateral para a USB. Imprimir com o fundo na mesa, sem suporte.
- **Tampa:** encaixe para o case do OLED (31,8 × 31,1 × 6 mm) e furo de 17 mm para o botão;
  travada por 4 parafusos M3 × 10 pelas laterais. Imprimir com a face de fora na mesa.
- Paredes de 1,35 mm (3 linhas de 0,45 mm), pensadas para PETG; cerca de 39 g no total.

O display vai dentro do [SSD1306 OLED Display Screen Case](https://makerworld.com/pt/models/733170-ssd1306-oled-display-screen-case), baixado do MakerWorld (não incluído neste repositório).

### Pés da caixa (`modelos/pe_caixa`)
Pé quadrado de cantos arredondados que levanta a caixa de isopor 70 mm. Imprima 4.

- Placa de 50 × 50 mm que cola no fundo da caixa; cerca de 39 × 39 mm no chão
- Furo de 4,5 mm no centro para parafusar, se preferir (M4 atravessando o fundo, com arruela larga por dentro)
- Imprimir em **modo vaso**, com a placa virada para a mesa, 1,2 mm de camadas sólidas no fundo
  e largura de linha de 0,6 a 0,8 mm (cerca de 12 a 16 g cada em PETG)
- Para colar no isopor, use cola de contato para isopor ou cola quente em temperatura baixa

### Gabarito do display OLED (`modelos/oled_teste`)
Placa de teste de 0,84 mm (3 camadas de 0,28 mm) para conferir o encaixe do display
OLED 0.96" I2C SSD1306 (128x64, azul/amarelo) antes de imprimir o suporte definitivo.

- Furos M2 espaçados 23,3 × 23,8 mm
- Janela da tela de 25 × 14 mm
- Seta indica o lado dos pinos

Os parâmetros ficam no topo do `.scad` e podem ser ajustados no OpenSCAD.

## Créditos e licença

Este projeto é baseado na **Dry Fila Box**, caixa para secar e armazenar filamentos
criada por **Marlon Nardi**
([vídeo original](https://www.youtube.com/watch?v=A8X7K6mw3y8) · [canal](https://www.youtube.com/@MarlonNardi)),
licenciada sob [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/).

**Modificações:**
- Firmware próprio, com telas no display OLED 0.96" I2C (SSD1306) e modos PLA/PETG
- Caixa do painel para display, botão e Arduino Nano
- Gabarito de teste do display
- Pés para a caixa de isopor

O case do display OLED usado na caixa do painel é o [SSD1306 OLED Display Screen Case](https://makerworld.com/pt/models/733170-ssd1306-oled-display-screen-case), baixado do MakerWorld, e pertence ao seu autor.

Esta versão modificada é distribuída sob [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
Veja o arquivo [LICENSE](LICENSE).
