// Pe para a caixa de isopor da secadora
// Imprimir em MODO VASO (espiral), com a placa de colar virada para a mesa.
// A placa de baixo (camadas solidas) cola no fundo da caixa; o lado aberto fica no chao.
// Furo central para parafuso opcional (M4 atravessando o fundo da caixa).

altura   = 70;    // quanto levanta a caixa
lado     = 50;    // largura da placa que cola na caixa
raio     = 6;     // arredondamento dos cantos
escala   = 0.78;  // largura no chao = lado * escala (~39 mm)
furo     = 4.5;   // furo do parafuso
fundo    = 1.2;   // = espessura das camadas solidas de baixo no fatiador

difference() {
  linear_extrude(height = altura, scale = escala)
    offset(r = raio, $fn = 48) square(lado - 2*raio, center = true);
  translate([0, 0, -1]) cylinder(d = furo, h = fundo + 1, $fn = 40);
}
