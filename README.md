# 📡 Transceptor LoRa Ponto-a-Ponto (TX/RX) com PIC18F4550 e OLED SSD1306

[![Microcontroller](https://img.shields.io/badge/MCU-PIC18F4550-blue.svg)](https://www.microchip.com/)
[![Compiler](https://img.shields.io/badge/Compiler-MPLAB%20XC8-orange.svg)](https://www.microchip.com/en-us/tools-resources/develop/mplab-xc-compilers)
[![LoRa](https://img.shields.io/badge/LoRa-EBYTE%20E32--433T30D%20(1W)-green.svg)](https://www.ebyte.com/)
[![Display](https://img.shields.io/badge/Display-OLED%200.96%22%20SSD1306%20I2C-lightgrey.svg)]()

Firmware embarcado desenvolvido em linguagem C (MPLAB X / XC8) para comunicação sem fio de longo alcance (até 8 km em visada direta) utilizando o microcontrolador **PIC18F4550**, o módulo transceptor **EBYTE E32-433T30D (433 MHz / 1W)** e um display **OLED 0.96" I2C (SSD1306)** com interface gráfica animada.

---

## 📋 Índice

- [Visão Geral](#-visão-geral)
- [Hardware e Pinagem (Pinout)](#-hardware-e-pinagem-pinout)
- [Arquitetura do Firmware](#-arquitetura-do-firmware)
- [Fluxo de Operação e Interface Gráfica](#-fluxo-de-operação-e-interface-gráfica)
- [Como Compilar e Gravar](#-como-compilar-e-gravar)
- [Autor](#-autor)

---

## 🚀 Visão Geral

O sistema opera como um nó transceptor bidirecional (TX/RX) em modo transparente:
- **Transmissão (TX):** Ao pressionar o botão físico conectado ao pino `RD2` (com *debounce* por software), o sistema verifica a disponibilidade do rádio através do pino `AUX`, envia um pacote ASCII formatado (`"OLA LORA X
"`) via UART a 9600 bps e exibe uma animação de ondas de rádio saindo da antena no display OLED.
- **Recepção (RX):** A recepção ocorre de forma assíncrona por interrupção de hardware (`RCIF`). Ao detectar o terminador de linha (`` ou `
`), a mensagem armazenada no buffer é exibida no display OLED acompanhada de uma animação de ondas convergindo para a antena.

---

## 🔌 Hardware e Pinagem (Pinout)

### Componentes Principais
* **Microcontrolador:** Microchip PIC18F4550 (Oscilador Interno configurado em **8 MHz**).
* **Módulo LoRa:** EBYTE E32-433T30D (433 MHz, 30 dBm / 1W, alcance nominal de até 8 km).
* **Display:** OLED Gráfico 0.96" 128x64 pixels, controlador SSD1306, barramento I2C (Endereço `0x3C` / `0x78` em 8 bits).
* **Interface de Entrada:** Botão táctil (Push-Button) com resistor de *pull-up* externo de `10 kΩ`.

### Mapeamento de Pinos (PIC18F4550 - Encapsulamento DIP-40)

| Pino PIC | Porta | Periférico / Função | Conexão Externa | Observações Técnicas |
| :--- | :--- | :--- | :--- | :--- |
| **1** | `MCLR` | Reset | Circuito de Reset | Habilitado via `#pragma config MCLRE = ON` |
| **19** | `RD0` | Saída Digital (`LORA_M0`) | Pino `M0` do E32 | Via divisor resistivo `1 kΩ / 2,2 kΩ` (5V → 3,3V) |
| **20** | `RD1` | Saída Digital (`LORA_M1`) | Pino `M1` do E32 | Via divisor resistivo `1 kΩ / 2,2 kΩ` (5V → 3,3V) |
| **21** | `RD2` | Entrada Digital (`BTN_TX`) | Botão TX | Ativo em nível baixo (`0`), com *pull-up* de `10 kΩ` |
| **25** | `RC6` | EUSART TX | Pino `RXD` do E32 | 9600 bps (adequar nível lógico 5V → 3,3V) |
| **26** | `RC7` | EUSART RX | Pino `TXD` do E32 | 9600 bps (recepção via interrupção `RCIE`) |
| **33** | `RB0` | MSSP SDA | Pino `SDA` do OLED | Barramento I2C Hardware a 100 kHz |
| **34** | `RB1` | MSSP SCL | Pino `SCL` do OLED | Barramento I2C Hardware a 100 kHz |
| **35** | `RB2` | Entrada Digital (`LORA_AUX`) | Pino `AUX` do E32 | Conexão direta; `1` indica módulo livre/pronto |

> ⚠️ **Atenção aos Níveis Lógicos:** O PIC18F4550 alimentado em `5V` exige divisores resistivos (ex.: `1 kΩ` e `2,2 kΩ`) nos pinos de saída conectados às entradas do módulo E32 (`M0`, `M1` e `RXD`), pois o transceptor opera com lógica de `3,3V`.

---

## ⚙️ Arquitetura do Firmware

O código foi estruturado de forma modular, sem dependência de bibliotecas externas pesadas, otimizando o uso de memória Flash e RAM do PIC18F4550:

1. **Configuração de Clock e Fuses:**
   - Oscilador interno ajustado via registrador `OSCCON = 0b01110010` para **8 MHz** (`_XTAL_FREQ 8000000`).
   - Portas analógicas desativadas (`ADCON1 = 0x0F` e `PBADEN = OFF`) para operação digital imediata.
2. **Driver I2C por Hardware (MSSP):**
   - Utiliza o módulo MSSP nativo em modo *Master* (`SSPCON1 = 0b00101000`) com clock configurado em **100 kHz** (`SSPADD = 19`).
3. **Driver Gráfico OLED SSD1306:**
   - Opera em *Page Addressing Mode* (8 páginas × 128 colunas).
   - Inclui tabela de caracteres **ASCII 5x7** em memória de programa (`const uint8_t FONT5x7[][5]`) com conversão automática de minúsculas para maiúsculas e bitmap customizado de antena (`16x16` pixels).
4. **Driver EUSART e Interrupção (ISR):**
   - Configurado para **9600 bps** com `BRGH = 1` e `SPBRG = 51` (erro de baud rate de apenas `0,16%`).
   - Rotina de interrupção `ISR()` captura caracteres recebidos em `rx_buffer[24]` e trata automaticamente eventuais erros de *overrun* (`OERR`).
5. **Controle do E32-433T30D:**
   - Configurado no **Modo 0 (Normal / Transparente)** com `M0 = 0` e `M1 = 0`.
   - Monitora o pino `AUX` (`while (!LORA_AUX);`) antes de iniciar qualquer transmissão UART, evitando perda de pacotes ou sobrecarga no buffer interno do rádio.

---

## 🖥️ Fluxo de Operação e Interface Gráfica

1. **Telas de Inicialização (`Tela_Abertura`):**
   - Exibe o modelo do transceptor (`LORA E32 / 433T30D - 1W`) por 2 segundos.
   - Exibe os créditos do projeto (`DESENVOLVIDO POR: ROBISON JUNIOR / PIC18F4550`) por 2 segundos.
2. **Modo de Espera (`Tela_Principal`):**
   - Renderiza o ícone da torre/antena no centro da tela e exibe o status `AGUARDANDO... [BOTAO RD2 = TX]`.
3. **Evento de Transmissão (`Animacao_TX`):**
   - Ao pressionar `RD2`, incrementa um contador cíclico (`1` a `9`), envia `"OLA LORA X"` e anima 3 ciclos de ondas se propagando para fora da antena antes de retornar à tela principal.
4. **Evento de Recepção (`Animacao_RX`):**
   - Quando uma string terminada em `` ou `
` é recebida pelo rádio, o display exibe `<<< RECEBENDO <<<`, mostra o texto recebido, anima 3 ciclos de ondas convergindo para a antena e mantém a mensagem visível por `1,5 s`.

---

## 🛠️ Como Compilar e Gravar

1. **Clone este repositório:**
   ```bash
   git clone https://github.com/robisonjunior/LORA-E32-PIC-8KM.git
   ```
2. **Abra no MPLAB X IDE:**
   - Acesse **File > Open Project** e selecione a pasta `LORA_E32.X`.
3. **Verifique o Compilador:**
   - Certifique-se de que o compilador **Microchip XC8** está selecionado nas propriedades do projeto (*Project Properties > Conf > Compiler Toolchain*).
4. **Compile o Projeto:**
   - Pressione `F11` (*Build Main Project*) para gerar o arquivo `.hex`.
5. **Gravação ou Simulação:**
   - Grave o arquivo `.hex` no **PIC18F4550** utilizando um gravador compatível (ex.: PICkit 3 / PICkit 4) ou carregue-o diretamente no esquemático do **Proteus ISIS**.

---

## 👤 Autor

**Robison Junior**  
- GitHub: [@robisonjunior](https://github.com/robisonjunior)
