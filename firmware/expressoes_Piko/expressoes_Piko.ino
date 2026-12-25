#include <esp_timer.h>

#include <BLEDevice.h>
#include <BLE2902.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "rostos.h"

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
#include "personalidade.h"

struct Movimento {
  float x = 0, y = 0, escalaX = 1, escalaY = 1;
  float centroX = 64, centroY = 32;
};

struct Expressao;

// Os índices seguem a ordem dos contornos em rostos.h.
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
void desenhar(const Expressao &rosto, float fase, float salto) {
  oled.clearDisplay();
  for (size_t i = 0; i < rosto.quantidade; i++) {
    const Curva &c = rosto.curvas[i];
    Movimento m = rosto.movimento(i, fase);
    m.y -= salto;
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
}

constexpr int PINO_BOTAO = 27;
constexpr uint32_t DEBOUNCE_MS = 30;
constexpr uint32_t CICLO_MS = 3000;

constexpr int PINO_TOQUE = 32;
constexpr int SENSIBILIDADE_PERCENTUAL = 70;
constexpr uint32_t CARINHO_MS = 2000;
int limiarToque;
int limiarSoltar;

BLEServer *servidor;
BLECharacteristic *agenda;
BLE2902 *assinatura;
QueueHandle_t respostas;
struct Evento {
  char texto[21];
  char data[22];
};

class Receber : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *c) override {
    auto valor = c->getValue();
    if (valor.length() == 0 || valor.length() > 20) return;
    Evento evento = {};
    // Pacote de agenda com data ou mensagem ASCII do protocolo anterior.
    if (valor[0] == 1) {
      if (valor.length() <= 6) return;
      const uint8_t *dados = (const uint8_t *)valor.c_str();
      if (dados[1] > 2 || dados[2] < 1 || dados[2] > 31 ||
          dados[3] < 1 || dados[3] > 12 || dados[4] > 23 || dados[5] > 59) return;
      const char *dia = dados[1] == 0 ? "Hoje" : (dados[1] == 1 ? "Amanha" : "Proximo");
      snprintf(evento.data, sizeof(evento.data), "%s - %02u/%02u", dia, dados[2], dados[3]);
      snprintf(evento.texto, sizeof(evento.texto), "%02u:%02u ", dados[4], dados[5]);
      memcpy(evento.texto + 6, dados + 6, valor.length() - 6);
    } else {
      memcpy(evento.texto, valor.c_str(), valor.length());
    }
    xQueueOverwrite(respostas, &evento);
  }
};

void mostrarTexto(const char *texto, bool evento, const char *data);

void iniciarBluetooth() {
  respostas = xQueueCreate(1, sizeof(Evento));
  BLEDevice::init("Piko");
  servidor = BLEDevice::createServer();
  BLEService *servico = servidor->createService("fabe0001-8432-4210-9100-abcdef012345");
  agenda = servico->createCharacteristic("fabe0002-8432-4210-9100-abcdef012345",
      BLECharacteristic::PROPERTY_NOTIFY | BLECharacteristic::PROPERTY_WRITE);
  assinatura = new BLE2902();
  agenda->addDescriptor(assinatura);
  agenda->setCallbacks(new Receber());
  servico->start();
  BLEAdvertising *anuncio = BLEDevice::getAdvertising();
  anuncio->addServiceUUID(servico->getUUID());
  anuncio->setScanResponse(true);
  Serial.printf("Piko BLE | MAC %s | servico %s\n",
      BLEDevice::getAddress().toString().c_str(), servico->getUUID().toString().c_str());
  anuncio->start();
  mostrarTexto("BLE: busca no celular", false, nullptr);
  delay(1500);
}

enum Tela { ROSTO, ESPERA, AVISO, EVENTO };

void mostrarTexto(const char *texto, bool evento, const char *data) {
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(0, 4);
  oled.println(data && data[0] ? data : (evento ? "Proximo compromisso" : "Piko"));
  oled.setCursor(0, 22);
  if (evento) {
    oled.setTextSize(2);
    oled.write((const uint8_t *)texto, 5);
    oled.setTextSize(1);
    oled.setCursor(0, 48);
    texto += 6;
  }
  oled.print(texto);
  oled.display();
}

void setup() {
  analogSetPinAttenuation(PINO_NTC, ADC_11db);
  if (SOM_ATIVO) {
    pinMode(PINO_BUZZER, OUTPUT);
    digitalWrite(PINO_BUZZER, LOW);
  }
  pinMode(PINO_BOTAO, INPUT_PULLUP);
  Serial.begin(115200);
  Serial.println("Calibrando: deixe o sensor livre.");
  uint32_t soma = 0;
  for (int i = 0; i < 50; i++) {
    soma += touchRead(PINO_TOQUE);
    delay(20);
  }
  int repouso = soma / 50;
  limiarToque = repouso * SENSIBILIDADE_PERCENTUAL / 100;
  limiarSoltar = (repouso + limiarToque) / 2;
  Wire.begin(21, 22);
  delay(250);
  for (uint8_t endereco : {0x3C, 0x3D}) {
    Wire.beginTransmission(endereco);
    if (Wire.endTransmission() == 0 &&
        oled.begin(SSD1306_SWITCHCAPVCC, endereco, false, false)) {
      Serial.printf("OLED em 0x%02X\n", endereco);
      iniciarBluetooth();
      piko.atividade = millis();
      programarPedido();
      return;
    }
  }
  while (true) {
    Serial.println("Falha ao iniciar OLED. Confira SDA 21 e SCL 22.");
    delay(2000);
  }
}

constexpr uint32_t SORRISO_MS = 520;

float suavizar(float t) {
  t = constrain(t, 0.f, 1.f);
  return t * t * (3 - 2 * t);
}

// Use os contornos originais de Feliz. Os olhos mudam de desenho
// durante a piscada, quando as duas pálpebras são linhas finas.
Movimento abrirSorriso(size_t i, float t) {
  Movimento m;
  if (i < 16) {
    float abrir = suavizar((t - 0.30f) / 0.55f);
    m.centroX = i < 8 ? 40 : 88;
    m.centroY = 16;
    m.escalaX = 0.66f + 0.34f * abrir;
    m.escalaY = 0.19f + 0.81f * abrir;
    m.y = 5 * (1 - abrir);
  } else {
    float sorriso = suavizar((t - 0.38f) / 0.62f);
    m.centroY = 45;
    m.escalaX = 0.44f + 0.56f * sorriso;
    m.escalaY = 0.22f + 0.78f * sorriso;
    m.y = -1 * (1 - sorriso);
  }
  return m;
}

void transicaoSorriso(uint32_t tempo, bool entrando) {
  static const Expressao felizSuave = {"Feliz", feliz, sizeof(feliz) / sizeof(Curva), abrirSorriso};
  float t = tempo / float(SORRISO_MS);
  if (!entrando) t = 1.f - t;
  desenhar(felizSuave, t, 0);
  if (t < 0.30f) {
    oled.fillRect(0, 0, 128, 36, SSD1306_BLACK);
    float fechar = suavizar(t / 0.30f);
    int altura = lroundf((piko.clima == CALOR ? 7 : 21) * (1 - fechar) + 2 * fechar);
    int y = 24 - lroundf(3 * fechar);
    for (int x : {40, 88}) {
      oled.fillRoundRect(x - 8, y - altura / 2, 16, altura, min(7, altura / 2), SSD1306_WHITE);
    }
  }
  // Feche a boca de calor antes de erguer os cantos do sorriso.
  if (t < 0.38f) {
    oled.fillRect(43, 36, 42, 20, SSD1306_BLACK);
    if (piko.clima == CALOR && t < 0.26f) {
      int raio = lroundf(4 * (1 - suavizar(t / 0.26f)));
      oled.drawCircle(64, 43, raio, SSD1306_WHITE);
    } else {
      float curva = piko.clima == CALOR ? suavizar((t - 0.26f) / 0.12f) : 1.f;
      int largura = lroundf(8 * curva);
      for (int x = -largura; x <= largura; x++)
        oled.drawPixel(64 + x, 45 - x*x/16, SSD1306_WHITE);
    }
  }
}

// Oculte a troca dos desenhos no instante em que as pálpebras se encontram.
// Guarde somente o rosto, antes de acrescentar o indicador de temperatura.
void piscarEntreRostos(int pose, uint32_t agora, bool direto) {
  static uint8_t anterior[128 * 64 / 8];
  // Os IDs de 0 a 5 seguem sequencia; valores negativos indicam texto.
  static int ultimaPose = -1;
  static uint32_t inicio = 0;
  static uint32_t fechar = 0;
  static uint32_t abrir = 0;
  uint8_t *pixels = oled.getBuffer();
  if (pose != ultimaPose || direto) {
    inicio = agora;
    direto = direto || ultimaPose < 0 || (ultimaPose == 1 && pose == 7);
    fechar = direto ? 0 : (ultimaPose == 1 ? 200 : 120);
    abrir = direto ? 0 : (pose == 1 ? 480 : (pose == 4 || pose == 5 ? 160 : 240));
    ultimaPose = pose;
  }
  uint32_t tempo = agora - inicio;
  if (tempo < fechar + abrir) {
    bool saindo = tempo < fechar;
    if (saindo) memcpy(pixels, anterior, sizeof(anterior));
    float t = saindo ? 1 - tempo / float(fechar) : (tempo - fechar) / float(abrir);
    float abertura = suavizar(t);
    // As pálpebras cobrem o desenho sem esticar os contornos.
    // A boca se recolhe em direção ao centro.
    int margem = lroundf(21 * (1 - abertura));
    oled.fillRect(0, 0, 128, margem, SSD1306_BLACK);
    int inferior = lroundf(15 * (1 - abertura));
    oled.fillRect(0, 39 - inferior, 128, inferior, SSD1306_BLACK);
    if (abertura < 0.5f) {
      int raio = lroundf(8 * (1 - 2 * abertura));
      for (int x : {40, 88})
        oled.drawFastHLine(x - raio, 22, 2 * raio + 1, SSD1306_WHITE);
    }
    int borda = lroundf(64 * suavizar((1 - t) / 0.95f));
    oled.fillRect(0, 39, borda, 25, SSD1306_BLACK);
    oled.fillRect(128 - borda, 39, borda, 25, SSD1306_BLACK);
    if (borda >= 60) oled.drawFastHLine(60, 45, 9, SSD1306_WHITE);
  }
  if (tempo >= fechar) memcpy(anterior, pixels, sizeof(anterior));
}

void loop() {

  static int leituraAnterior = HIGH;
  static int estadoEstavel = HIGH;
  static uint32_t ultimaMudanca = 0;
  static uint32_t inicio = millis();
  static uint32_t quadro = inicio - 40;

  uint32_t agora = millis();
  static Tela tela = ROSTO;
  static Evento resposta = {};
  static bool conectadoAntes = false;
  bool conectado = servidor->getConnectedCount() > 0;
  if (conectado != conectadoAntes) {
    Serial.println(conectado ? "BLE conectado" : "BLE desconectado, retomando anuncio");
  }
  if (conectadoAntes && !conectado) {
    interromperGesto();
    piko.alerta = true;
    piko.desconectou = agora;
    if (tela == ESPERA) tela = ROSTO;
    assinatura->setNotifications(false);
    BLEDevice::startAdvertising();
  }
  conectadoAntes = conectado;
  // Aguarde a assinatura da agenda para ignorar conexões BLE incompletas.
  static Reencontro reencontro;
  static bool festaPendente = false;
  bool pronto = conectado && assinatura->getNotifications();
  if (!pronto) festaPendente = false;
  if (reencontro.atualizar(pronto, esp_timer_get_time())) festaPendente = true;
  if (festaPendente && tela == ROSTO && !piko.tocando && !piko.abrindo) {
    comemorarVolta(agora);
    festaPendente = false;
  }
  medirTemperatura(agora);
  static bool tocado = false;
  if (tela == ROSTO && digitalRead(PINO_BOTAO) == HIGH) verificarPedido(agora);
  static uint32_t ultimaAmostra = agora - 20;
  static uint32_t ultimoLog = 0;
  if (agora - ultimaAmostra >= 20) {
    ultimaAmostra = agora;
    int valor = touchRead(PINO_TOQUE);
    if (valor >= limiarSoltar) tocado = false;
    bool novoToque = !tocado && valor < limiarToque;
    if (novoToque) tocado = true;
    if (novoToque && tela == ROSTO) {
      fazerCarinho(agora);
    }
    acompanharToque(agora, tocado);
    if (agora - ultimoLog >= 200) {
      ultimoLog = agora;
      Serial.printf("Toque=%d ativar<%d soltar>=%d\n", valor, limiarToque, limiarSoltar);
    }
  }
  atualizarReacoes(agora);

  static uint32_t pressionadoEm = 0;
  static bool longo = false;
  int leitura = digitalRead(PINO_BOTAO);
  if (leitura != leituraAnterior) {
    leituraAnterior = leitura;
    ultimaMudanca = agora;
  }
  if (leitura != estadoEstavel && agora - ultimaMudanca >= DEBOUNCE_MS) {
    estadoEstavel = leitura;
    if (estadoEstavel == LOW) {
      pressionadoEm = agora;
      longo = false;
    } else if (!longo) {
      piko.manual = true;
      piko.atividade = agora;
      piko.alerta = false;
      interromperGesto();
      programarPedido();
      tela = ROSTO;
      piko.indice = (piko.indice + 1) % (sizeof(sequencia) / sizeof(sequencia[0]));
      inicio = agora;
      Serial.println(sequencia[piko.indice].nome);
    }
  }
  if (estadoEstavel == LOW && !longo && agora - pressionadoEm >= 1000) {
    longo = true;
    interromperGesto();
    inicio = agora;
    if (conectado && assinatura->getNotifications()) {
      xQueueReset(respostas);
      tela = ESPERA;
      agenda->setValue("NEXT2");
      agenda->notify();
    } else {
      tela = AVISO;
      mostrarTexto("Conecte o celular", false, nullptr);
    }
  }

  if (tela == ESPERA) {
    if (xQueueReceive(respostas, &resposta, 0) && strlen(resposta.texto) > 6 &&
        resposta.texto[2] == ':' && resposta.texto[5] == ' ') {
      tela = EVENTO;
      mostrarTexto(resposta.texto, true, resposta.data);
      inicio = agora;
    } else if (!conectado || agora - inicio >= 5000) {
      tela = AVISO;
      mostrarTexto(conectado ? "Sem resposta" : "Desconectado", false, nullptr);
      inicio = agora;
    }
  }
  if ((tela == EVENTO || tela == AVISO) && agora - inicio >= 5000) {
    tela = ROSTO;
    inicio = agora;
  }
  static bool anteriorTexto = true;
  if (tela == EVENTO || tela == AVISO) anteriorTexto = true;
  if ((tela == ROSTO || tela == ESPERA) && agora - quadro >= 40) {
    quadro = agora;
    float fase = ((agora - inicio) % CICLO_MS) / float(CICLO_MS);
    uint32_t inativo = agora - piko.atividade;
    uint32_t afeto = agora - piko.ultimoCarinho;
    enum Postura { OUTRA, REPOUSO, SORRISO };
    static Postura anterior = OUTRA;
    Postura atual = OUTRA;
    static uint32_t transicao = 0;
    static bool misturando = false;
    enum { NEUTRO = 6, DESPERTAR, CARINHO, PEDIDO, QUENTE };
    int pose = 0;
    if (tela == ESPERA) {
      pose = 3;
      desenhar(sequencia[3], ((agora - inicio) % 1000) / 1000.f, 0);
    } else if (piko.alerta) {
      pose = 4;
      desenhar(sequencia[4], fase, 0);
    } else if (piko.festejando && agora - piko.inicioFesta < FESTA_MS) {
      uint32_t tempo = agora - piko.inicioFesta;
      if (tempo < 650) {
        desenhar(sequencia[0], tempo / 1600.f, 0);
      } else {
        float salto = 8 * sinf(PI * ((tempo - 650) % 780) / 780.f);
        pose = 5;
        desenhar(sequencia[5], (tempo - 650) / float(FESTA_MS - 650), salto);
      }
    } else if (piko.aconchego || piko.abrindo) {
      pose = CARINHO;
      aconchegar(agora);
    } else if (piko.pedindo) {
      pose = PEDIDO;
      pedirCarinho(agora - piko.ultimoPedido);
    } else if (piko.recebeuCarinho && afeto < CARINHO_MS) {
      if (piko.acordando && afeto < 800) {
        oled.clearDisplay();
        pose = DESPERTAR;
        repousar(0, false, afeto / 800.f);
      } else if (piko.animado && piko.recompensar && afeto < 400) {
        desenhar(sequencia[0], afeto / 1600.f, 0);
      } else if (piko.animado) {
        float salto = 8 * sinf(PI * min(1.f, (afeto - 400) / 500.f));
        pose = 5;
        desenhar(sequencia[5], afeto / float(CARINHO_MS), salto);
      } else {
        atual = SORRISO;
        if (anterior == REPOUSO && afeto < 150) {
          transicao = agora;
          misturando = true;
        }
        if (misturando && agora - transicao < SORRISO_MS) {
          transicaoSorriso(agora - transicao, true);
        } else {
          float t = misturando ? (agora - transicao - SORRISO_MS) / 1400.f :
              (afeto - (piko.acordando ? 800 : 0)) / 1600.f;
          desenhar(sequencia[0], t, 0);
        }
      }
    } else if (piko.manual && inativo < 10000) {
      pose = piko.indice;
      desenhar(sequencia[piko.indice], fase, 0);
    } else if (inativo >= SONO_MS) {
      pose = 1;
      desenhar(sequencia[1], fase, 0);
    } else if (piko.clima == FRIO && agora - piko.mudouClima < 3000) {
      pose = 4;
      desenhar(sequencia[4], (agora - piko.mudouClima) / 3000.f, 0);
    } else {
      oled.clearDisplay();
      float abertura = inativo < SONOLENTO_MS ? 1.f :
          1.f - 0.85f * (inativo - SONOLENTO_MS) / (SONO_MS - SONOLENTO_MS);
      pose = piko.clima == CALOR ? QUENTE : NEUTRO;
      atual = REPOUSO;
      if (anterior == SORRISO && afeto < CARINHO_MS + 150) {
        transicao = agora;
        misturando = true;
      }
      if (misturando && agora - transicao < SORRISO_MS)
        transicaoSorriso(agora - transicao, false);
      else repousar(inativo, piko.clima == CALOR, abertura);
    }
    bool suave = misturando && atual != OUTRA && agora - transicao < SORRISO_MS;
    piscarEntreRostos(pose, agora, suave || anteriorTexto);
    anteriorTexto = false;
    if (atual == OUTRA) misturando = false;
    anterior = atual;
    if (tela == ROSTO) mostrarTemperatura();
    oled.display();
  }
  delay(1);
}
