# Secadora de Filamento

Secadora de filamento para impressão 3D, com display OLED 0.96" para mostrar temperatura e umidade.

## Estrutura

| Pasta | Conteúdo |
|---|---|
| `modelos/` | Peças 3D (`.scad` editável + `.stl` pronto para fatiar) |
| `firmware/` | Código do microcontrolador |
| `eletronica/` | Esquema de ligação e pinagem |
| `fotos/` | Fotos da montagem |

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
