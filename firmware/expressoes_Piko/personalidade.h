#pragma once


constexpr int PINO_NTC = 34;
constexpr float BETA_NTC = 3950.f;  // Estimativa até identificar o sensor.
constexpr bool SOM_ATIVO = false;  // Requer circuito de acionamento externo.
constexpr int PINO_BUZZER = 25;
constexpr uint32_t SONOLENTO_MS = 120000;
constexpr uint32_t SONO_MS = 240000;

constexpr uint32_t INTERVALO_PEDIDO_MS = 900000;
constexpr uint32_t PEDIDO_MS = 8000;
constexpr uint32_t TOQUE_LONGO_MS = 2000;
constexpr uint32_t ABRIR_MS = 900;

constexpr uint64_t AUSENCIA_US = 30ULL * 60 * 1000000;
constexpr uint32_t FESTA_MS = 3000;

struct Reencontro {
  bool prontoAntes = false;
  bool aguardando = false;
  uint64_t saiuEm = 0;

  bool atualizar(bool pronto, uint64_t agoraUs) {
    if (pronto == prontoAntes) return false;
    prontoAntes = pronto;
    if (!pronto) {
      aguardando = true;
      saiuEm = agoraUs;
      return false;
    }
    bool comemorar = aguardando && agoraUs - saiuEm > AUSENCIA_US;
    aguardando = false;
    return comemorar;
  }
};

enum Clima { NORMAL, FRIO, CALOR };
struct Personalidade {
  Clima clima = NORMAL;
  float temperatura = NAN;
  uint32_t mudouClima = 0;
  uint32_t atividade = 0;
  uint32_t ultimoCarinho = 0;
  uint32_t esperaPedido = 0;
  uint32_t ultimoPedido = 0;
  uint32_t soltouEm = 0;
  bool pediuAntes = false;
  bool pedindo = false;
  bool tocando = false;
  bool aconchego = false;
  bool abrindo = false;
  bool recompensar = false;
  bool recebeuCarinho = false;
  bool acordando = false;
  bool animado = false;
  bool festejando = false;
  uint32_t inicioFesta = 0;
  bool alerta = false;
  uint32_t desconectou = 0;
  bool manual = false;
  size_t indice = 0;
} piko;

void medirTemperatura(uint32_t agora) {
  static uint32_t ultima = 0;
  if (agora - ultima < 1000) return;
  ultima = agora;
  uint32_t soma = 0;
  for (int i = 0; i < 16; i++) soma += analogReadMilliVolts(PINO_NTC);
  float mv = soma / 16.f;
  // 3V3 -- NTC -- ADC -- 1k -- GND. Descarte leituras nas bordas do ADC.
  if (mv < 105 || mv > 3000) {
    piko.temperatura = NAN;
    piko.clima = NORMAL;
    return;
  }
  float resistencia = 1000.f * (3300.f / mv - 1);
  float leitura = 1.f / (1.f / 298.15f + logf(resistencia / 10000.f) / BETA_NTC) - 273.15f;
  if (isnan(piko.temperatura)) piko.temperatura = leitura;
  else piko.temperatura += 0.25f * (leitura - piko.temperatura);

  Clima anterior = piko.clima;
  if (piko.temperatura < 18) piko.clima = FRIO;
  else if (piko.temperatura > 28) piko.clima = CALOR;
  else if (piko.temperatura >= 19 && piko.temperatura <= 27) piko.clima = NORMAL;
  if (anterior != piko.clima) piko.mudouClima = agora;
  Serial.printf("NTC %.0f mV | estimativa %.1f C\n", mv, piko.temperatura);
}

void programarPedido() {
  piko.esperaPedido = random(90000, 115001);
}

void interromperGesto() {
  piko.festejando = false;
  piko.pedindo = false;
  piko.tocando = false;
  piko.aconchego = false;
  piko.abrindo = false;
  piko.animado = false;
  piko.recebeuCarinho = false;
}

void comemorarVolta(uint32_t agora) {
  interromperGesto();
  piko.manual = false;
  piko.alerta = false;
  piko.festejando = true;
  piko.inicioFesta = agora;
  piko.atividade = agora;
  programarPedido();
}

void verificarPedido(uint32_t agora) {
  if (piko.pediuAntes && agora - piko.ultimoPedido >= INTERVALO_PEDIDO_MS)
    piko.pediuAntes = false;
  if (piko.pedindo && agora - piko.ultimoPedido >= PEDIDO_MS) piko.pedindo = false;
  uint32_t inativo = agora - piko.atividade;
  if (!piko.pediuAntes && !piko.tocando && !piko.alerta &&
      inativo >= piko.esperaPedido && inativo < SONO_MS - PEDIDO_MS) {
    piko.pedindo = true;
    piko.pediuAntes = true;
    piko.ultimoPedido = agora;
  }
}

void fazerCarinho(uint32_t agora) {
  piko.recompensar = piko.pedindo || (piko.recebeuCarinho && agora - piko.ultimoCarinho <= 10000);
  piko.acordando = agora - piko.atividade >= SONO_MS ||
      (piko.manual && agora - piko.atividade < 10000 && piko.indice == 1);
  interromperGesto();
  piko.tocando = true;
  piko.recebeuCarinho = true;
  piko.ultimoCarinho = agora;
  piko.atividade = agora;
  piko.manual = false;
  piko.alerta = false;
  programarPedido();
}

void acompanharToque(uint32_t agora, bool tocado) {
  if (piko.abrindo && agora - piko.soltouEm >= ABRIR_MS) piko.abrindo = false;
  if (!piko.tocando) return;
  piko.atividade = agora;
  if (agora - piko.ultimoCarinho >= TOQUE_LONGO_MS) {
    piko.aconchego = true;
    piko.recebeuCarinho = false;
  }
  if (tocado) return;
  piko.tocando = false;
  if (piko.aconchego) {
    piko.aconchego = false;
    piko.abrindo = true;
    piko.soltouEm = agora;
  } else if (piko.recompensar) {
    // Aguarde a soltura para distinguir a brincadeira do toque longo.
    piko.animado = true;
    piko.ultimoCarinho = agora;
  }
}

void pedirCarinho(uint32_t tempo) {
  oled.clearDisplay();
  float inclinacao = sinf(2 * PI * tempo / 4000.f);
  for (int x : {40, 88}) {
    int y = 20 + (x < 64 ? -5 : 5) * inclinacao;
    oled.fillRoundRect(x - 8, y - 10, 16, 21, 7, SSD1306_WHITE);
    oled.fillCircle(x, y - 5, 3, SSD1306_BLACK);
  }
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(40, 45);
  oled.print("Carinho?");
}

void aconchegar(uint32_t agora) {
  oled.clearDisplay();
  float abertura = piko.abrindo ? (agora - piko.soltouEm) / float(ABRIR_MS) : 0.f;
  int altura = 2 + 19 * abertura;
  int y = 25 + 2 * sinf(2 * PI * ((agora - piko.ultimoCarinho) % 4000) / 4000.f);
  for (int x : {40, 88}) {
    oled.fillRoundRect(x - 8, y - altura / 2, 16, altura, min(7, altura / 2), SSD1306_WHITE);
  }
  for (int x = -9; x <= 9; x++) oled.drawPixel(64 + x, y + 20 - x*x/16, SSD1306_WHITE);
}

void atualizarReacoes(uint32_t agora) {
  uint32_t tempo = agora - piko.ultimoCarinho;
  if (agora - piko.inicioFesta >= FESTA_MS) piko.festejando = false;
  if (tempo > 10000) piko.recebeuCarinho = false;
  if (piko.alerta && agora - piko.desconectou >= 3000) piko.alerta = false;
  if (SOM_ATIVO) {
    bool bipe = piko.animado && (tempo < 65 || (tempo >= 145 && tempo < 210));
    digitalWrite(PINO_BUZZER, bipe ? HIGH : LOW);
  }
}

void repousar(uint32_t tempo, bool calor, float abertura) {
  static uint32_t proximaPiscada = 3500;
  static uint32_t ultimoTempo = 0;
  if (tempo < ultimoTempo) proximaPiscada = 3500;
  ultimoTempo = tempo;
  float sono = min(1.f, tempo / float(SONO_MS));
  uint32_t duracao = 150 + 750 * sono;
  if (tempo >= proximaPiscada) {
    uint32_t passado = tempo - proximaPiscada;
    if (passado >= duracao) proximaPiscada = tempo + random(3000, 7000);
    else abertura *= 1 - sinf(PI * passado / duracao);
  }
  int olhar = 0;
  if (tempo % 14000 >= 11000) olhar = tempo % 14000 < 12500 ? -5 : 5;
  int altura = max(2, int((calor ? 7 : 21) * abertura));
  for (int x : {40, 88}) {
    oled.fillRoundRect(x + olhar - 8, 24 - altura / 2, 16, altura, min(7, altura / 2), SSD1306_WHITE);
  }
  if (calor) oled.drawCircle(64, 43, 4, SSD1306_WHITE);
  else {
    for (int x = -8; x <= 8; x++) oled.drawPixel(64 + x, 45 - x*x/16, SSD1306_WHITE);
  }
}

void mostrarTemperatura() {
  if (isnan(piko.temperatura)) return;
  char valor[10];
  snprintf(valor, sizeof(valor), "%ld", lroundf(piko.temperatura));
  int largura = strlen(valor) * 6 + 4;
  // Priorize o canto superior direito, evitando os sinais de sono e o rosto.
  for (int y : {1, 55}) {
    for (int x : {127 - largura, 1}) {
      if (x < 1) continue;
      bool livre = true;
      for (int linha = y - 1; linha <= y + 8 && livre; linha++) {
        for (int coluna = x - 1; coluna <= x + largura; coluna++) {
          if (oled.getPixel(coluna, linha)) {
            livre = false;
            break;
          }
        }
      }
      if (!livre) continue;
      oled.setTextSize(1);
      oled.setTextColor(SSD1306_WHITE);
      oled.setCursor(x, y);
      oled.print(valor);
      oled.drawCircle(x + largura - 2, y + 1, 1, SSD1306_WHITE);
      return;
    }
  }
}
