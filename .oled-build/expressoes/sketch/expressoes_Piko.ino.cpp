#include <Arduino.h>
#line 1 "C:\\Projetos\\piko\\firmware\\expressoes_Piko\\expressoes_Piko.ino"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "rostos.h"

Adafruit_SSD1306 oled(128, 64, &Wire, -1);

struct Movimento {
  float x = 0, y = 0, escalaX = 1, escalaY = 1;
  float centroX = 64, centroY = 32;
};

struct Expressao;

// Os índices seguem a ordem dos contornos em rostos.h.
#line 16 "C:\\Projetos\\piko\\firmware\\expressoes_Piko\\expressoes_Piko.ino"
Movimento sorrir(size_t i, float t);
#line 28 "C:\\Projetos\\piko\\firmware\\expressoes_Piko\\expressoes_Piko.ino"
Movimento dormir(size_t i, float t);
#line 45 "C:\\Projetos\\piko\\firmware\\expressoes_Piko\\expressoes_Piko.ino"
Movimento ouvir(size_t i, float t);
#line 57 "C:\\Projetos\\piko\\firmware\\expressoes_Piko\\expressoes_Piko.ino"
Movimento pensar(size_t i, float t);
#line 69 "C:\\Projetos\\piko\\firmware\\expressoes_Piko\\expressoes_Piko.ino"
Movimento preocupar(size_t i, float t);
#line 77 "C:\\Projetos\\piko\\firmware\\expressoes_Piko\\expressoes_Piko.ino"
Movimento animar(size_t i, float t);
#line 107 "C:\\Projetos\\piko\\firmware\\expressoes_Piko\\expressoes_Piko.ino"
float bezier(float a, float b, float c, float d, float t);
#line 113 "C:\\Projetos\\piko\\firmware\\expressoes_Piko\\expressoes_Piko.ino"
void desenhar(const Expressao &rosto, float fase);
#line 139 "C:\\Projetos\\piko\\firmware\\expressoes_Piko\\expressoes_Piko.ino"
void setup();
#line 157 "C:\\Projetos\\piko\\firmware\\expressoes_Piko\\expressoes_Piko.ino"
void loop();
#line 16 "C:\\Projetos\\piko\\firmware\\expressoes_Piko\\expressoes_Piko.ino"
Movimento sorrir(size_t i, float t) {
  Movimento m;
  float salto = powf(max(0.f, sinf(2 * PI * t)), 2);
  m.y = -6 * salto;
  if (i >= 16) {
    m.escalaX += 0.18f * salto;
    m.escalaY += 0.25f * salto;
    m.centroY = 38;
  }
  return m;
}

Movimento dormir(size_t i, float t) {
  Movimento m;
  float folego = sinf(2 * PI * t);
  m.y = 2 * folego;
  if (i >= 24) {
    m.x = 9 * t;
    m.y = 8 * (1 - t);
    m.centroX = 95;
    m.centroY = 9;
    m.escalaX = m.escalaY = sinf(PI * t);
  } else if (i >= 16) {
    m.centroY = 46;
    m.escalaX = m.escalaY = 1 + 0.24f * folego;
  }
  return m;
}

Movimento ouvir(size_t i, float t) {
  Movimento m;
  if (i >= 8) {
    int barra = (i - 8) / 6;
    m.centroY = 50;
    m.escalaY = 1 + 0.65f * sinf(6 * PI * t - barra * 1.2f);
  } else {
    m.x = 3 * sinf(2 * PI * t);
  }
  return m;
}

Movimento pensar(size_t i, float t) {
  Movimento m;
  if (i < 16) {
    m.x = 5 * sinf(2 * PI * t);
    m.y = -2;
  } else {
    int ponto = (i - 16) / 4;
    m.y = -7 * max(0.f, sinf(4 * PI * t - ponto * 1.2f));
  }
  return m;
}

Movimento preocupar(size_t i, float t) {
  Movimento m;
  m.x = 2 * sinf(16 * PI * t) * max(0.f, sinf(2 * PI * t));
  if (i < 12) m.y = 2 * sinf(4 * PI * t);
  if (i >= 28) m.escalaX = 1 + 0.15f * sinf(4 * PI * t);
  return m;
}

Movimento animar(size_t i, float t) {
  Movimento m;
  m.y = 3 + 3 * sinf(4 * PI * t);
  if (i < 16) {
    m.centroX = i < 8 ? 40 : 88;
    m.centroY = 20;
    m.escalaX = m.escalaY = 1 + 0.25f * sinf(8 * PI * t);
  } else {
    m.centroY = 38;
    m.escalaY = 1 + 0.16f * cosf(4 * PI * t);
  }
  return m;
}

struct Expressao {
  const char *nome;
  const Curva *curvas;
  size_t quantidade;
  Movimento (*movimento)(size_t, float);
};

const Expressao sequencia[] = {
  {"Feliz", feliz, sizeof(feliz) / sizeof(Curva), sorrir},
  {"Dormindo", dormindo, sizeof(dormindo) / sizeof(Curva), dormir},
  {"Ouvindo", ouvindo, sizeof(ouvindo) / sizeof(Curva), ouvir},
  {"Pensando", pensando, sizeof(pensando) / sizeof(Curva), pensar},
  {"Preocupado", preocupado, sizeof(preocupado) / sizeof(Curva), preocupar},
  {"Animado", animado, sizeof(animado) / sizeof(Curva), animar}
};

float bezier(float a, float b, float c, float d, float t) {
  float u = 1 - t;
  return u*u*u*a + 3*u*u*t*b + 3*u*t*t*c + t*t*t*d;
}

// Inverta os pixels à esquerda de cada cruzamento para preencher os contornos.
void desenhar(const Expressao &rosto, float fase) {
  oled.clearDisplay();
  for (size_t i = 0; i < rosto.quantidade; i++) {
    const Curva &c = rosto.curvas[i];
    Movimento m = rosto.movimento(i, fase);
    float dx = m.x + m.centroX * (1 - m.escalaX);
    float dy = m.y + m.centroY * (1 - m.escalaY);
    float x = dx + c.x0 * m.escalaX / 16.0f;
    float y = dy + c.y0 * m.escalaY / 16.0f;
    for (int passo = 1; passo <= 16; passo++) {
      float t = passo / 16.0f;
      float nx = dx + bezier(c.x0, c.x1, c.x2, c.x3, t) * m.escalaX / 16.0f;
      float ny = dy + bezier(c.y0, c.y1, c.y2, c.y3, t) * m.escalaY / 16.0f;
      int fim = ceilf(max(y, ny) - 0.5f);
      for (int linha = ceilf(min(y, ny) - 0.5f); linha < fim; linha++) {
        float limite = x + (linha + 0.5f - y) * (nx - x) / (ny - y);
        int largura = ceilf(limite - 0.5f);
        if (largura > 0) oled.drawFastHLine(0, linha, largura, SSD1306_INVERSE);
      }
      x = nx;
      y = ny;
    }
  }
  oled.display();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  delay(250);
  for (uint8_t endereco : {0x3C, 0x3D}) {
    Wire.beginTransmission(endereco);
    if (Wire.endTransmission() == 0 &&
        oled.begin(SSD1306_SWITCHCAPVCC, endereco, false, false)) {
      Serial.printf("OLED em 0x%02X\n", endereco);
      return;
    }
  }
  while (true) {
    Serial.println("Falha ao iniciar OLED. Confira SDA 21 e SCL 22.");
    delay(2000);
  }
}

void loop() {
  for (const auto &rosto : sequencia) {
    Serial.println(rosto.nome);
    uint32_t inicio = millis();
    while (millis() - inicio < 3000) {
      uint32_t quadro = millis();
      desenhar(rosto, (quadro - inicio) / 3000.0f);
      uint32_t gasto = millis() - quadro;
      if (gasto < 40) delay(40 - gasto);
    }
  }
}

