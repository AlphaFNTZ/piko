# Design do Piko

Este diretório reúne a identidade visual, o personagem, as telas e os desenhos da carcaça conforme o projeto evoluir.

## Identidade visual

A página **Identidade visual** do [arquivo PIKO](PIKO.figcraft) tem duas pranchas lado a lado, com os mesmos componentes e exemplos de tela. O app deve acompanhar o tema claro ou escuro do sistema do celular. Os estilos de cor ficam em `Piko/Cor` (claro), `Piko/Escuro` e `Piko/OLED`. As duas pranchas compartilham os estilos de texto em `Piko/Texto`.

| Uso no aplicativo | Claro | Escuro |
| --- | --- | --- |
| Fundo | Papel `#F4F3EF` | Fundo `#191918` |
| Cartões e campos | Porcelana `#FBFAF7` | Superfície `#232321` |
| Superfícies suaves e seleção | Névoa `#EAE8E2` | Suave `#302F2C` |
| Divisores | Filete `#D6D3CA` | Divisor `#45433E` |
| Borda de campos e ações secundárias | Contorno `#807D74` | Contorno `#8E8B82` |
| Texto de apoio | Cinza `#60605A` | Apoio `#BFBCB3` |
| Ação pressionada | Carvão `#363632` | Pressionado `#D8D4CB` |
| Texto principal e ações preenchidas | Grafite `#191919` | Principal `#F4F1E9` |

- **Tipografia.** Inter para leitura e navegação. Courier New para horários, códigos e dados técnicos.
- **Layout.** Unidade de espaçamento de 4. Os exemplos usam margens de 20, botões e campos de uma linha com altura de 48 e cartões com raio de 16.
- **Formulários.** Mantenha o rótulo visível enquanto o usuário digita. Marque o foco com um contorno de 2 e associe erros a uma mensagem junto ao campo.
- **Personagem no app.** Dentro da silhueta orgânica, recorte o rosto com formas geométricas. Desenhe os olhos como duas pílulas idênticas e alinhadas, à mesma distância do eixo do rosto. Varie a altura dos dois olhos em conjunto e centralize a boca e os pontos de processamento.
- **Personagem no OLED.** Renderize a expressão na grade de 16 × 16 pixels, em branco `#FFFFFF` sobre preto `#000000`, com a mesma aparência nos dois temas do app. Espelhe os olhos na grade e centralize a boca. Amplie em múltiplos inteiros e deixe espaço para o texto da tarefa.

Consulte a [visão do projeto](../docs/visao.md) para os fluxos de interação.

## Variáveis locais no FigCraft

A Home na página **Telas** usa os componentes da página **Componentes**. Edite as variáveis em **Variáveis locais** para atualizar os componentes e suas instâncias.

| Coleção | O que controla |
| --- | --- |
| Piko · Cores | Preenchimentos e contornos por função, com os modos Claro e Escuro |
| Piko · Medidas | Dimensões, posições dos blocos, espaçamentos, raios, espessuras e a escala tipográfica |
| Piko · Textos | Rótulos, famílias e estilos de fonte, além dos dados fictícios no grupo `Exemplos/` |
| Piko · Estados | Visibilidade do selo de conexão e dos blocos de compromisso e lembrete no design |

Os estados e os dados de exemplo ajudam a revisar o design. No aplicativo, esses valores virão da conexão com o Piko, da agenda e dos lembretes do telefone.
