# Roteiro do protótipo

O primeiro marco de integração é apertar um botão físico no Piko e ver o **próximo compromisso real** no OLED. Um evento de exemplo serve como verificação intermediária da comunicação com o telefone.

| Etapa | Entrega | Como verificar |
| --- | --- | --- |
| 1. Interface embarcada | Montar ESP32, OLED e botões. Desenhar estados de repouso, processamento, confirmação e erro. Experimentar uma vibração curta para sucesso e duas para indicar atenção. | Operar os estados com os botões e distinguir os sinais de vibração. |
| 2. Consulta pelo telefone | Enviar uma consulta por Bluetooth ao aplicativo. Começar com um evento de exemplo e depois consultar a agenda real com permissão. | Apertar o botão e conferir título e hora no OLED com o calendário do telefone. |
| 3. Lembretes e notas | Testar pedidos por texto no aplicativo. Mostrar o resumo no visor e usar os botões para confirmar ou cancelar quando aplicável. | Conferir a gravação após confirmação e testar cancelamento, datas ambíguas e perda de conexão. |
| 4. Voz local | Começar com o microfone do telefone e o app aberto. Depois, experimentar o microfone do Piko acionado por botão. | Testar os mesmos pedidos por voz e comparar latência, clareza e consumo. |
| 5. Uso cotidiano | Usar o protótipo por alguns dias para orientar ajustes de carcaça, botões e animação. | Registrar quais ações são mais convenientes que no celular, legibilidade do visor e autonomia observada. |

Registre os resultados no [diário do projeto](diario.md) conforme avançar.
