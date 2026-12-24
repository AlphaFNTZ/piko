#include <Arduino.h>
#line 1 "C:\\Projetos\\piko\\firmware\\teste_OLED\\teste_OLED.ino"

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Configuracoes do display
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1

// Pinos I2C do ESP32
#define SDA_PIN 21
#define SCL_PIN 22

Adafruit_SSD1306 display(
    SCREEN_WIDTH,
    SCREEN_HEIGHT,
    &Wire,
    OLED_RESET
);

uint8_t oledAddress = 0;

// Verifica o endereco I2C do display
#line 25 "C:\\Projetos\\piko\\firmware\\teste_OLED\\teste_OLED.ino"
uint8_t detectarDisplay();
#line 42 "C:\\Projetos\\piko\\firmware\\teste_OLED\\teste_OLED.ino"
void testeTexto();
#line 63 "C:\\Projetos\\piko\\firmware\\teste_OLED\\teste_OLED.ino"
void testeFormas();
#line 84 "C:\\Projetos\\piko\\firmware\\teste_OLED\\teste_OLED.ino"
void testePixels();
#line 95 "C:\\Projetos\\piko\\firmware\\teste_OLED\\teste_OLED.ino"
void testeAnimacao();
#line 120 "C:\\Projetos\\piko\\firmware\\teste_OLED\\teste_OLED.ino"
void desenharRosto(bool piscando);
#line 151 "C:\\Projetos\\piko\\firmware\\teste_OLED\\teste_OLED.ino"
void testeRosto();
#line 164 "C:\\Projetos\\piko\\firmware\\teste_OLED\\teste_OLED.ino"
void setup();
#line 201 "C:\\Projetos\\piko\\firmware\\teste_OLED\\teste_OLED.ino"
void loop();
#line 25 "C:\\Projetos\\piko\\firmware\\teste_OLED\\teste_OLED.ino"
uint8_t detectarDisplay() {
    Wire.beginTransmission(0x3C);

    if (Wire.endTransmission() == 0) {
        return 0x3C;
    }

    Wire.beginTransmission(0x3D);

    if (Wire.endTransmission() == 0) {
        return 0x3D;
    }

    return 0;
}

// Teste 1: Exibicao de texto
void testeTexto() {
    display.clearDisplay();

    display.setTextColor(SSD1306_WHITE);

    display.setTextSize(2);
    display.setCursor(10, 8);
    display.println("Ola mundo!");

    display.setTextSize(1);
    display.setCursor(10, 35);
    display.println("ESP32 + OLED");

    display.setCursor(10, 50);
    display.println("Teste iniciado!");

    display.display();
    delay(3000);
}

// Teste 2: Formas geometricas
void testeFormas() {
    display.clearDisplay();

    display.drawRect(0, 0, 128, 64, SSD1306_WHITE);

    display.drawCircle(25, 32, 15, SSD1306_WHITE);

    display.fillRect(50, 17, 25, 30, SSD1306_WHITE);

    display.drawTriangle(
        85, 47,
        105, 12,
        120, 47,
        SSD1306_WHITE
    );

    display.display();
    delay(3000);
}

// Teste 3: Verificacao dos pixels
void testePixels() {
    display.fillScreen(SSD1306_WHITE);
    display.display();
    delay(1000);

    display.clearDisplay();
    display.display();
    delay(500);
}

// Teste 4: Animacao de movimento
void testeAnimacao() {
    for (int x = 8; x <= 119; x++) {
        display.clearDisplay();

        display.fillCircle(
            x, 32, 8, SSD1306_WHITE
        );

        display.display();
        delay(15);
    }

    for (int x = 119; x >= 8; x--) {
        display.clearDisplay();

        display.fillCircle(
            x, 32, 8, SSD1306_WHITE
        );

        display.display();
        delay(15);
    }
}

// Teste 5: Rosto estilo Tamagotchi
void desenharRosto(bool piscando) {
    display.clearDisplay();

    if (piscando) {
        // Olhos fechados
        display.fillRoundRect(
            25, 25, 25, 4, 2, SSD1306_WHITE
        );

        display.fillRoundRect(
            78, 25, 25, 4, 2, SSD1306_WHITE
        );
    } else {
        // Olhos abertos
        display.fillRoundRect(
            25, 12, 25, 30, 7, SSD1306_WHITE
        );

        display.fillRoundRect(
            78, 12, 25, 30, 7, SSD1306_WHITE
        );
    }

    // Boca sorrindo
    display.drawLine(54, 48, 59, 53, SSD1306_WHITE);
    display.drawLine(59, 53, 69, 53, SSD1306_WHITE);
    display.drawLine(69, 53, 74, 48, SSD1306_WHITE);

    display.display();
}

void testeRosto() {
    for (int i = 0; i < 3; i++) {
        desenharRosto(false);
        delay(1500);

        desenharRosto(true);
        delay(150);

        desenharRosto(false);
        delay(500);
    }
}

void setup() {
    Serial.begin(115200);

    // Inicializa a comunicacao I2C
    Wire.begin(SDA_PIN, SCL_PIN);

    // Detecta o endereco do display
    oledAddress = detectarDisplay();

    if (oledAddress == 0) {
        Serial.println("Display OLED nao encontrado!");

        while (true) {
            delay(1000);
        }
    }

    Serial.print("Display encontrado no endereco: 0x");
    Serial.println(oledAddress, HEX);

    // Inicializa o display
    if (!display.begin(
        SSD1306_SWITCHCAPVCC, oledAddress
    )) {
        Serial.println("Erro ao inicializar o OLED!");

        while (true) {
            delay(1000);
        }
    }

    display.clearDisplay();
    display.display();

    Serial.println("Display inicializado!");
}

void loop() {
    testeTexto();
    testeFormas();
    testePixels();
    testeAnimacao();
    testeRosto();
}

