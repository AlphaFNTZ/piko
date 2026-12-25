# Firmware do Piko

Diretório reservado para o software embarcado do ESP32. O firmware vai cuidar dos botões, do OLED, da vibração, da comunicação com o telefone e, em uma etapa posterior, da captura de áudio.

O [sketch de teste do OLED](./teste_OLED/teste_OLED.ino) está disponível no diretório em que foi criado. Consulte o [roteiro](../docs/roteiro.md) para a ordem de integração.

## Expressões com botão

Com a placa desligada, ligue um botão momentâneo normalmente aberto entre GPIO 27 e GND do ESP32 clássico. O sketch [expressoes_Piko](expressoes_Piko/expressoes_Piko.ino) usa o resistor interno de pull-up. O OLED SSD1306 128×64 usa SDA 21 e SCL 22.

Grave o sketch com as bibliotecas Adafruit GFX e Adafruit SSD1306 instaladas. Ao iniciar, confira a expressão Feliz. Pressione e segure para verificar que avança apenas para Dormindo. Solte e pressione novamente para passar a Ouvindo. Depois de Animado, o próximo clique retorna a Feliz.
