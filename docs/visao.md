# Visão do Piko

O Piko é um assistente de bolso com a personalidade de um tamagotchi. A proposta é realizar pequenas tarefas sem precisar tirar o celular do bolso. O dispositivo oferece botões, visor e vibração. O telefone entende os pedidos e executa as ações.

## Experiência de uso

O usuário aperta um botão e diz “me lembra de levar o carregador amanhã às oito”. O OLED mostra “Amanhã, 08h — Levar carregador”. O usuário confirma com um botão e recebe uma vibração curta após o aplicativo salvar. Outro botão pode abrir um resumo do próximo compromisso.

O personagem pode descansar quando o dispositivo está ocioso, ficar atento durante um pedido e reagir ao resultado. Na confirmação, o texto da ação tem prioridade e o personagem pode ocupar um canto do visor.

## Primeiras ações

| Ação | Comportamento previsto |
| --- | --- |
| Ver próximo compromisso | Consultar a agenda do telefone e mostrar horário e título no Piko. |
| Criar lembrete | Interpretar o pedido, mostrar texto e horário e aguardar confirmação ou cancelamento antes de salvar. |
| Criar nota | Salvar texto no aplicativo do Piko. “Anota comprar pilhas” é um exemplo de comando. |

Um compromisso ocupa um horário na agenda. Um lembrete tem um horário para avisar. Uma nota guarda texto. A criação de compromissos é uma evolução possível. Se faltar um dado essencial, como a hora de um lembrete, o aplicativo deve pedir que o usuário complete a informação antes de salvar.

## Arquitetura proposta

- **Dispositivo.** ESP32, display OLED monocromático de 0,96 polegada, microfone omnidirecional, botões e motor de vibração com intensidade ajustável por PWM. O firmware lê os botões, desenha a interface, controla a vibração e troca mensagens com o telefone. Bluetooth é a conexão candidata. Na etapa de voz embarcada, o firmware também captura áudio durante o acionamento do botão.
- **Aplicativo.** Acessa o calendário mediante permissão, executa ações, guarda notas e lembretes e devolve respostas curtas ao OLED. A lógica de interpretação roda no celular para poupar recursos do ESP32.
- **Agente local.** Converte pedidos em ações estruturadas, como criar um lembrete com título, data e hora. O aplicativo valida a ação e coleta confirmação quando necessária. Comandos simples podem cobrir os primeiros fluxos antes da escolha de um modelo.
- **Sincronização.** Se um evento for salvo no calendário do telefone, a propagação segue a conta configurada e depende da conectividade. “Salvo no celular” descreve o resultado local. Integração com aplicativos de notas externos pode ser avaliada depois de validar as notas no próprio Piko.

## Decisões em aberto

- Sistema operacional inicial do aplicativo, de preferência o do telefone disponível para testes.
- Modelo local, estratégia de reconhecimento de fala e requisitos de funcionamento offline.
- Formato das mensagens entre aplicativo e firmware e caminho para transmitir áudio do dispositivo.
- Serviço de calendário e destino dos lembretes que precisarem aparecer em outros dispositivos.
- Alimentação, carcaça e distribuição dos botões.

A identidade visual inicial está descrita no [diretório de design](../design/README.md).
