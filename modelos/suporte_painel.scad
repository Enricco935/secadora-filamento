// Caixa do painel da secadora de filamento (vai por fora da caixa de isopor)
// - Carcaca: parafusada na parede do isopor pelo fundo (parafusos por dentro),
//   fundo chanfrado, frente inclinada e aberta; Nano preso no fundo
// - Tampa: encaixa na frente; leva o display (case do MakerWorld) e o botao
//   lado a lado, virados para cima; travada por 4 parafusos pelas laterais
//
// peca = "carcaca" -> imprimir com o fundo (lado do isopor) na mesa, sem suporte
// peca = "tampa"   -> imprimir com a face de fora na mesa
// peca = "montado" -> so para visualizar
peca = "montado";

// ---------- Forma ----------
largura = 82;
inclinacao = 40;   // tampa deitada para tras (0 = vertical); display olha para cima
tampa_comp = 42;   // comprimento da parte plana da tampa
topo = 10;         // profundidade da parte de cima
raio = 5;          // arredondamento das quinas
parede = 1.35;     // 3 linhas de 0,45 mm: so perimetro, imprime rapido
fundo = 1.8;       // lado do isopor (use arruela nos parafusos)
tampa_esp = 1.8;

// ---------- Case do OLED (31,8 x 31,1 x 6 mm montado) ----------
case_larg  = 31.8;
case_alt   = 31.1;  // sentido da tampa; pinos do display para cima
folga_case = 0.3;   // por lado
encaixe_prof = 3;   // 3 mm entram na tampa, 3 ficam para fora
display_x = 26;
// Janela para os fios, relativa ao centro do case (v positivo = para baixo)
janela_u = 24;
janela_v = [-14, 11];

// ---------- Botao ----------
botao_d = 17;
botao_x = 63;

// ---------- Arduino Nano (deitado no fundo; USB sai pela lateral do lado do display) ----------
nano = [43.2, 18, 1.6];
nano_afast = 8;    // vao entre o fundo e a PCB
nano_x = 5;
nano_z = 31;       // altura do centro do Nano
usb_furo = [9, 12];   // (profundidade, altura)

// ---------- Fixacao ----------
furo_isopor = 4.5;          // parafusos para o isopor (com arruela)
furos_isopor = [[12, 52], [70, 52], [12, 71], [70, 71]];   // (x, z) no fundo
passa_cabo_d = 10;
passa_cabos = [[38, 60], [60, 22]];
furo_lateral = 3.4;   // parafuso M3 que trava a tampa (pela lateral)
furo_trilho = 2.5;

$fn = 48;

// ---------- Derivados ----------
s = sin(inclinacao);
c = cos(inclinacao);
altura = 2*raio + topo + tampa_comp * (c + s);
C3 = [raio, altura - raio];                       // cima, junto ao isopor
C2 = [raio + topo, altura - raio];                // cima, frente
C1 = [C2[0] + tampa_comp * s, C2[1] - tampa_comp * c];  // baixo, frente
C0 = [raio, raio];                                // baixo, junto ao isopor (chanfro 45)
prof = C1[0] + raio;
n = [c, s];                                       // normal da tampa (para fora)
meio = (C1 + C2) / 2;
// plano de corte entre carcaca e tampa
O = [meio[0] + (raio - tampa_esp) * n[0], meio[1] + (raio - tampa_esp) * n[1]];

// Coordenadas da tampa: u = x, v = descendo a tampa, w = para fora (w = 0 no corte)
module na_tampa() {
  multmatrix([
    [1, 0, 0, 0],
    [0, s,  c, O[0]],
    [0, -c, s, O[1]],
    [0, 0, 0, 1]
  ]) children();
}
module da_tampa() {   // inversa de na_tampa
  multmatrix([
    [1, 0, 0, 0],
    [0, s, -c, -(s*O[0] - c*O[1])],
    [0, c,  s, -(c*O[0] + s*O[1])],
    [0, 0, 0, 1]
  ]) children();
}

module forma(r) {
  hull() for (x = [raio, largura - raio], p = [C0, C1, C2, C3])
    translate([x, p[0], p[1]]) sphere(r);
}

module semi_espaco(frente) {
  na_tampa() translate([-1, -200, frente ? 0 : -200]) cube([largura + 2, 400, 200]);
}

function no_mundo(u, v, w) = [u, O[0] + v*s + w*c, O[1] - v*c + w*s];

trilho_v = [-tampa_comp/2 + 9, tampa_comp/2 - 9];
trilho_x = [3.6, largura - 3.6 - 3];   // afastados da parede (perto da borda ela engrossa)
trilho_w = 7;
parafusos_tampa = [for (x = [0, 1]) for (v = [-tampa_comp/4, tampa_comp/4]) [x, v]];

module carcaca() {
  difference() {
    union() {
      intersection() {
        difference() {
          forma(raio);
          intersection() { forma(raio - parede); translate([-1, fundo, -1]) cube([largura + 2, prof, altura + 2]); }
        }
        semi_espaco(false);
      }
      // berco do Nano no fundo: apoios nas pontas (sem pinos) + abas
      for (px = [nano_x, nano_x + nano[0] - 2.5]) {
        translate([px, 0, nano_z - nano[1]/2 - 1.3]) cube([2.5, fundo + nano_afast, nano[1] + 2.6]);
        for (sz = [nano_z - nano[1]/2 - 1.3, nano_z + nano[1]/2 + 0.3])
          translate([px, 0, sz]) cube([2.5, fundo + nano_afast + nano[2] + 1, 1]);
      }
      translate([nano_x + nano[0] + 0.3, 0, nano_z - 4]) cube([1.5, fundo + nano_afast + nano[2] + 1.5, 8]);
    }
    // furos para o isopor (parafuso de cabeca chata + arruela)
    for (f = furos_isopor) translate([f[0], 0, f[1]]) rotate([-90, 0, 0]) {
      translate([0, 0, -1]) cylinder(d = furo_isopor, h = fundo + 2);
    }
    // passa-cabos para dentro do isopor
    for (f = passa_cabos) translate([f[0], -1, f[1]]) rotate([-90, 0, 0]) cylinder(d = passa_cabo_d, h = fundo + 2);
    // USB do Nano na lateral esquerda
    usb_y = fundo + nano_afast + nano[2] + 2;
    translate([-1, usb_y - usb_furo[0]/2, nano_z - usb_furo[1]/2]) cube([parede + 2, usb_furo[0], usb_furo[1]]);
    // furos laterais para travar a tampa
    for (p = parafusos_tampa) {
      q = no_mundo(0, p[1], -trilho_w/2);
      translate([p[0] ? largura - parede - 1 : -1, q[1], q[2]]) rotate([0, 90, 0]) cylinder(d = furo_lateral, h = parede + 2);
    }
  }
}

module tampa() {
  difference() {
    union() {
      intersection() { forma(raio); semi_espaco(true); }
      na_tampa() {
        // reforco atras do display
        translate([display_x - case_larg/2 - 4, -case_alt/2 - 4, -(encaixe_prof - tampa_esp + 1.2)]) cube([case_larg + 8, case_alt + 8, encaixe_prof - tampa_esp + 1.21]);
        // trilhos que entram na carcaca (encostam nas laterais por dentro)
        for (x = trilho_x)
          translate([x, trilho_v[0], -trilho_w]) cube([3, trilho_v[1] - trilho_v[0], trilho_w + 0.01]);
      }
    }
    na_tampa() {
      // encaixe do case do OLED
      translate([display_x - case_larg/2 - folga_case, -case_alt/2 - folga_case, tampa_esp - encaixe_prof])
        cube([case_larg + 2*folga_case, case_alt + 2*folga_case, encaixe_prof + 1]);
      // janela para os fios
      translate([display_x - janela_u/2, janela_v[0], -10]) cube([janela_u, janela_v[1] - janela_v[0], 20]);
      // botao
      translate([botao_x, 0, -10]) cylinder(d = botao_d, h = 20);
      // furos-guia dos parafusos nos trilhos
      for (p = parafusos_tampa)
        translate([p[0] ? trilho_x[1] - 1 : trilho_x[0] - 2, p[1], -trilho_w/2]) rotate([0, 90, 0]) cylinder(d = furo_trilho, h = 6);
    }
  }
}

module fantasmas() {
  %translate([nano_x, fundo + nano_afast, nano_z - nano[1]/2]) cube([nano[0], nano[2], nano[1]]);
  %na_tampa() translate([display_x - case_larg/2, -case_alt/2, tampa_esp - encaixe_prof]) cube([case_larg, case_alt, 6]);
  %na_tampa() translate([botao_x, 0, -27]) cylinder(d = 20, h = 27);
}

// Espelhado: de frente, display a esquerda e botao a direita
mirror([1, 0, 0]) {
  if (peca == "carcaca") rotate([90, 0, 0]) carcaca();
  else if (peca == "tampa") translate([0, 0, tampa_esp]) rotate([180, 0, 0]) da_tampa() tampa();
  else { carcaca(); color("SteelBlue") tampa(); fantasmas(); }
}
