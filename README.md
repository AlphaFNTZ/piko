# Piko

O Piko é um assistente de bolso com a personalidade de um tamagotchi. A ideia é consultar o próximo compromisso, criar um lembrete ou guardar uma nota sem tirar o celular do bolso. O dispositivo recebe comandos pelos botões e, em uma etapa posterior, por voz. O celular interpreta os pedidos e executa as ações. O Piko responde pelo visor OLED e pela vibração.

O projeto está em fase de **design e prototipagem**. O repositório reúne a documentação, a Home em modo claro e escuro no FigCraft e um sketch de teste para o OLED. O aplicativo móvel, o firmware integrado e o agente local ainda estão previstos no roteiro.

## O que o Piko vai fazer

| Ação | Experiência prevista |
| --- | --- |
| **Ver o próximo compromisso** | Pressionar um botão para exibir no OLED o horário e o título do próximo evento do calendário do celular. |
| **Criar um lembrete** | Fazer um pedido como “me lembra de levar o carregador amanhã às oito”, conferir o texto e o horário no visor e confirmar antes de salvar. |
| **Criar uma nota** | Fazer um pedido como “anota comprar pilhas” e guardar o texto no aplicativo do Piko. |

## Como funciona

- **Dispositivo.** O protótipo prevê um ESP32, um OLED monocromático de 0,96 polegada, botões, um microfone omnidirecional e um motor de vibração com intensidade ajustável por PWM. O ESP32 cuida da interface do dispositivo e troca mensagens com o celular. Bluetooth é a conexão prevista para o protótipo.
- **Aplicativo móvel.** Consulta o calendário com permissão, guarda notas e lembretes e devolve respostas curtas ao OLED. Quando um dado é gravado no calendário do celular, a sincronização segue a conta configurada e depende da conectividade.
- **Agente local.** Roda no celular e transforma o pedido em uma ação com os dados necessários. O aplicativo valida os dados, pede o que faltar e solicita confirmação quando necessário. O primeiro protótipo pode usar comandos simples enquanto o modelo local e o reconhecimento de voz são definidos.

## Design

O aplicativo usa tons neutros quentes e foi desenhado para acompanhar o modo claro ou escuro do sistema. A Home mostra o estado de conexão do Piko, o próximo compromisso, o próximo lembrete e os atalhos para criar notas e lembretes. Os dois temas usam componentes reutilizáveis e variáveis locais de cor, medidas, texto e estado.

O personagem tem uma silhueta orgânica e olhos geométricos em forma de pílula. No OLED, as expressões usam preto e branco puros em uma grade de 16 × 16 pixels. Veja o [projeto no FigCraft](design/PIKO.figcraft) e o [guia de design](design/README.md).

## Roteiro

O primeiro marco de integração é **pressionar um botão físico e ver o próximo compromisso real do telefone no OLED**. A consulta começa com um evento de exemplo para validar a comunicação e depois passa a usar o calendário do celular.

1. Prototipar o visor, os botões e os sinais de vibração.
2. Integrar o dispositivo e o celular para consultar o próximo compromisso.
3. Adicionar notas e lembretes com pedidos por texto e confirmação no dispositivo.
4. Testar a voz com o microfone do celular e, depois, com o microfone do Piko.
5. Usar o protótipo no dia a dia para avaliar a legibilidade, a autonomia e a ergonomia.

Consulte a [visão do projeto](docs/visao.md), o [roteiro detalhado](docs/roteiro.md) e o [diário de desenvolvimento](docs/diario.md).

## Estrutura do repositório

| Diretório | Conteúdo |
| --- | --- |
| [`app/`](app/) | Espaço para o aplicativo móvel e o agente local. |
| [`firmware/`](firmware/) | Software embarcado do ESP32 e [sketch de teste do OLED](firmware/teste_OLED/teste_OLED.ino). |
| [`design/`](design/) | Arquivo do FigCraft, identidade visual, personagem, componentes e telas. |
| [`docs/`](docs/) | Planejamento, decisões e registro de marcos. |
