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

As telas 1, 2 e 3 se alternam a cada 5 segundos.

![Telas do display](telas/telas_oled_amarelo_azul.png)

## Ligações

![Diagrama de ligações](eletronica/ligacoes.png)

Detalhes, lista de componentes e simulação em [`eletronica/`](eletronica/).

## Peças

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
- Suporte para display OLED 0.96" I2C (SSD1306)

Esta versão modificada é distribuída sob [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
Veja o arquivo [LICENSE](LICENSE).
