// Gabarito de teste - OLED 0.96" SSD1306 (128x64) azul/amarelo
// 3 camadas de 0,28 mm = 0,84 mm
esp   = 0.84;
borda = 3;             // margem em volta da PCB
pcb   = [27.3, 27.8];  // largura x altura da PCB
furo_d = 2.4;          // M2 com folga
furo_borda = 2;        // centro do furo ate a borda da PCB
janela = [25, 14];      // largura x altura da janela da tela
janela_cy = 11.45;      // borda dos pinos ate o CENTRO da janela
janela_dx = 0;          // deslocamento lateral, se precisar
$fn = 48;

W = pcb[0] + 2*borda;
H = pcb[1] + 2*borda;
// Y medido a partir do topo da PCB (lado dos pinos)
function y(t) = borda + pcb[1] - t;

difference() {
  cube([W, H, esp]);
  // furos
  for (fx = [furo_borda, pcb[0]-furo_borda], fy = [furo_borda, pcb[1]-furo_borda])
    translate([borda+fx, y(fy), -1]) cylinder(d=furo_d, h=esp+2);
  // janela da tela
  translate([borda+(pcb[0]-janela[0])/2+janela_dx, y(janela_cy+janela[1]/2), -1])
    cube([janela[0], janela[1], esp+2]);
  // seta indicando o lado dos pinos
  translate([W/2, H-0.6, -1]) linear_extrude(esp+2)
    polygon([[-1.5,0],[1.5,0],[0,-1.8]]);
}
