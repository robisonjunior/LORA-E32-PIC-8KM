/*
 * Projeto: Transceptor LoRa Ponto-a-Ponto (TX/RX) com OLED SSD1306
 * Hardware: PIC18F4550 (Oscilador Interno 8MHz) + EBYTE E32-433T30D + OLED 0.96" I2C
 * Autor: Robison Junior
 */

#include <xc.h>
#include <stdint.h>
#include <string.h>

// ============================================================================
// CONFIGURATION BITS (Oscilador Interno 8 MHz)
// ============================================================================
#pragma config FOSC = INTOSCIO_EC   // Oscilador interno, RA6/RA7 como I/O
#pragma config WDT = OFF            // Watchdog Timer desligado
#pragma config PBADEN = OFF         // PORTB digital no reset
#pragma config LVP = OFF            // Single-Supply ICSP desligado
#pragma config MCLRE = ON           // Pino 1 (MCLR) habilitado
#pragma config VREGEN = OFF         // Regulador USB desligado
#pragma config BOR = ON             // Brown-out Reset habilitado

#define _XTAL_FREQ 8000000          // Clock: 8 MHz

// ============================================================================
// MAPEAMENTO DE HARDWARE (Conforme Esquemático do Proteus)
// ============================================================================
#define LORA_M0     LATDbits.LATD0  // Pino 19 -> M0 (via divisor R6/R8 1k/2k2)
#define LORA_M1     LATDbits.LATD1  // Pino 20 -> M1 (via divisor R7/R9 1k/2k2)
#define BTN_TX      PORTDbits.RD2   // Pino 21 -> Botão TX com Pull-up 10k
#define LORA_AUX    PORTBbits.RB2   // Pino 35 -> AUX (direto)

#define OLED_ADDR   0x78            // Endereço I2C padrão (0x3C << 1)
#define RX_BUF_SIZE 24

volatile char rx_buffer[RX_BUF_SIZE];
volatile uint8_t rx_index = 0;
volatile uint8_t msg_recebida = 0;

// ============================================================================
// FONTE ASCII 5x7 COMPACTA (Espaço ' ' até 'Z' + números e símbolos)
// ============================================================================
const uint8_t FONT5x7[][5] = {
    {0x00,0x00,0x00,0x00,0x00}, // ' ' (32)
    {0x00,0x00,0x5F,0x00,0x00}, // '!' (33)
    {0x00,0x07,0x00,0x07,0x00}, // '"' (34)
    {0x14,0x7F,0x14,0x7F,0x14}, // '#' (35)
    {0x24,0x2A,0x7F,0x2A,0x12}, // '$' (36)
    {0x23,0x13,0x08,0x64,0x62}, // '%' (37)
    {0x36,0x49,0x55,0x22,0x50}, // '&' (38)
    {0x00,0x05,0x03,0x00,0x00}, // ''' (39)
    {0x00,0x1C,0x22,0x41,0x00}, // '(' (40)
    {0x00,0x41,0x22,0x1C,0x00}, // ')' (41)
    {0x14,0x08,0x3E,0x08,0x14}, // '*' (42)
    {0x08,0x08,0x3E,0x08,0x08}, // '+' (43)
    {0x00,0x50,0x30,0x00,0x00}, // ',' (44)
    {0x08,0x08,0x08,0x08,0x08}, // '-' (45)
    {0x00,0x60,0x60,0x00,0x00}, // '.' (46)
    {0x20,0x10,0x08,0x04,0x02}, // '/' (47)
    {0x3E,0x51,0x49,0x45,0x3E}, // '0' (48)
    {0x00,0x42,0x7F,0x40,0x00}, // '1' (49)
    {0x42,0x61,0x51,0x49,0x46}, // '2' (50)
    {0x21,0x41,0x45,0x4B,0x31}, // '3' (51)
    {0x18,0x14,0x12,0x7F,0x10}, // '4' (52)
    {0x27,0x45,0x45,0x45,0x39}, // '5' (53)
    {0x3C,0x4A,0x49,0x49,0x30}, // '6' (54)
    {0x01,0x71,0x09,0x05,0x03}, // '7' (55)
    {0x36,0x49,0x49,0x49,0x36}, // '8' (56)
    {0x06,0x49,0x49,0x29,0x1E}, // '9' (57)
    {0x00,0x36,0x36,0x00,0x00}, // ':' (58)
    {0x00,0x56,0x36,0x00,0x00}, // ';' (59)
    {0x08,0x14,0x22,0x41,0x00}, // '<' (60)
    {0x14,0x14,0x14,0x14,0x14}, // '=' (61)
    {0x00,0x41,0x22,0x14,0x08}, // '>' (62)
    {0x02,0x01,0x51,0x09,0x06}, // '?' (63)
    {0x32,0x49,0x79,0x41,0x3E}, // '@' (64)
    {0x7E,0x11,0x11,0x11,0x7E}, // 'A' (65)
    {0x7F,0x49,0x49,0x49,0x36}, // 'B' (66)
    {0x3E,0x41,0x41,0x41,0x22}, // 'C' (67)
    {0x7F,0x41,0x41,0x22,0x1C}, // 'D' (68)
    {0x7F,0x49,0x49,0x49,0x41}, // 'E' (69)
    {0x7F,0x09,0x09,0x09,0x01}, // 'F' (70)
    {0x3E,0x41,0x49,0x49,0x7A}, // 'G' (71)
    {0x7F,0x08,0x08,0x08,0x7F}, // 'H' (72)
    {0x00,0x41,0x7F,0x41,0x00}, // 'I' (73)
    {0x20,0x40,0x41,0x3F,0x01}, // 'J' (74)
    {0x7F,0x08,0x14,0x22,0x41}, // 'K' (75)
    {0x7F,0x40,0x40,0x40,0x40}, // 'L' (76)
    {0x7F,0x02,0x0C,0x02,0x7F}, // 'M' (77)
    {0x7F,0x04,0x08,0x10,0x7F}, // 'N' (78)
    {0x3E,0x41,0x41,0x41,0x3E}, // 'O' (79)
    {0x7F,0x09,0x09,0x09,0x06}, // 'P' (80)
    {0x3E,0x41,0x51,0x21,0x5E}, // 'Q' (81)
    {0x7F,0x09,0x19,0x29,0x46}, // 'R' (82)
    {0x46,0x49,0x49,0x49,0x31}, // 'S' (83)
    {0x01,0x01,0x7F,0x01,0x01}, // 'T' (84)
    {0x3F,0x40,0x40,0x40,0x3F}, // 'U' (85)
    {0x1F,0x20,0x40,0x20,0x1F}, // 'V' (86)
    {0x3F,0x40,0x38,0x40,0x3F}, // 'W' (87)
    {0x63,0x14,0x08,0x14,0x63}, // 'X' (88)
    {0x07,0x08,0x70,0x08,0x07}, // 'Y' (89)
    {0x61,0x51,0x49,0x45,0x43}  // 'Z' (90)
};

// Ícone de Torre/Antena 16x16 pixels (2 páginas x 16 colunas)
const uint8_t ICON_ANTENA_TOP[16] = {
    0x00,0x00,0x00,0x04,0x0A,0x11,0x20,0xFF,0xFF,0x20,0x11,0x0A,0x04,0x00,0x00,0x00
};
const uint8_t ICON_ANTENA_BOT[16] = {
    0x00,0x00,0x00,0x00,0x40,0x30,0x0C,0xFF,0xFF,0x0C,0x30,0x40,0x00,0x00,0x00,0x00
};

// ============================================================================
// DRIVER I2C POR HARDWARE (MSSP - RB0=SDA, RB1=SCL)
// ============================================================================
void I2C_Init(void) {
    TRISBbits.TRISB0 = 1;       // SDA como entrada (controlado pelo MSSP)
    TRISBbits.TRISB1 = 1;       // SCL como entrada (controlado pelo MSSP)
    SSPCON1 = 0b00101000;       // Habilita MSSP em modo I2C Master
    SSPCON2 = 0x00;
    SSPSTAT = 0b10000000;       // Slew rate desabilitado (100 kHz padrão)
    SSPADD  = 19;               // Clock I2C = 8MHz / (4 * (19 + 1)) = 100 kHz
}

void I2C_Wait(void) {
    while ((SSPSTAT & 0x04) || (SSPCON2 & 0x1F));
}

void I2C_Start(void) {
    I2C_Wait();
    SSPCON2bits.SEN = 1;
}

void I2C_Stop(void) {
    I2C_Wait();
    SSPCON2bits.PEN = 1;
}

void I2C_Write(uint8_t data) {
    I2C_Wait();
    SSPBUF = data;
}

// ============================================================================
// DRIVER DISPLAY OLED SSD1306 (128x64 I2C)
// ============================================================================
void OLED_Command(uint8_t cmd) {
    I2C_Start();
    I2C_Write(OLED_ADDR);
    I2C_Write(0x00);            // Byte de controle: Comando
    I2C_Write(cmd);
    I2C_Stop();
}

void OLED_SetCursor(uint8_t page, uint8_t col) {
    OLED_Command(0xB0 | (page & 0x07));          // Página (0 a 7)
    OLED_Command(0x00 | (col & 0x0F));           // Nibble baixo da coluna
    OLED_Command(0x10 | ((col >> 4) & 0x0F));    // Nibble alto da coluna
}

void OLED_Clear(void) {
    for (uint8_t page = 0; page < 8; page++) {
        OLED_SetCursor(page, 0);
        I2C_Start();
        I2C_Write(OLED_ADDR);
        I2C_Write(0x40);        // Byte de controle: Dados GDDRAM
        for (uint8_t col = 0; col < 128; col++) {
            I2C_Write(0x00);
        }
        I2C_Stop();
    }
}

void OLED_Init(void) {
    __delay_ms(100);
    OLED_Command(0xAE); // Display OFF
    OLED_Command(0xD5); OLED_Command(0x80); // Clock divide
    OLED_Command(0xA8); OLED_Command(0x3F); // Multiplex 1/64
    OLED_Command(0xD3); OLED_Command(0x00); // Display offset 0
    OLED_Command(0x40); // Start line 0
    OLED_Command(0x8D); OLED_Command(0x14); // Habilita Charge Pump interno
    OLED_Command(0x20); OLED_Command(0x02); // Page Addressing Mode
    OLED_Command(0xA1); // Segment remap (espelhamento horizontal normal)
    OLED_Command(0xC8); // COM output scan direction (vertical normal)
    OLED_Command(0xDA); OLED_Command(0x12); // COM pins hardware config
    OLED_Command(0x81); OLED_Command(0xCF); // Contraste alto
    OLED_Command(0xD9); OLED_Command(0xF1); // Pre-charge period
    OLED_Command(0xDB); OLED_Command(0x40); // VCOMH deselect level
    OLED_Command(0xA4); // Entire display ON resume
    OLED_Command(0xA6); // Display normal (não invertido)
    OLED_Command(0xAF); // Display ON
    OLED_Clear();
}

void OLED_PutChar(char c) {
    if (c >= 'a' && c <= 'z') c -= 32; // Converte minúsculas para maiúsculas
    if (c < 32 || c > 90) c = ' ';
    uint8_t idx = (uint8_t)(c - 32);

    I2C_Start();
    I2C_Write(OLED_ADDR);
    I2C_Write(0x40);
    for (uint8_t i = 0; i < 5; i++) {
        I2C_Write(FONT5x7[idx][i]);
    }
    I2C_Write(0x00); // Espaço entre letras
    I2C_Stop();
}

void OLED_Print(uint8_t page, uint8_t col, const char *str) {
    OLED_SetCursor(page, col);
    while (*str) {
        OLED_PutChar(*str++);
    }
}

void OLED_DrawAntena(uint8_t page, uint8_t col) {
    OLED_SetCursor(page, col);
    I2C_Start();
    I2C_Write(OLED_ADDR);
    I2C_Write(0x40);
    for (uint8_t i = 0; i < 16; i++) I2C_Write(ICON_ANTENA_TOP[i]);
    I2C_Stop();

    OLED_SetCursor(page + 1, col);
    I2C_Start();
    I2C_Write(OLED_ADDR);
    I2C_Write(0x40);
    for (uint8_t i = 0; i < 16; i++) I2C_Write(ICON_ANTENA_BOT[i]);
    I2C_Stop();
}

// ============================================================================
// DRIVER UART & CONTROLE DO MÓDULO E32-433T30D
// ============================================================================
void UART_Init(void) {
    TRISCbits.TRISC6 = 0;       // TX (Pino 25) -> Saída
    TRISCbits.TRISC7 = 1;       // RX (Pino 26) -> Entrada

    // 9600 bps @ 8 MHz -> SPBRG = 51 com BRGH = 1 (Erro = 0.16%)
    TXSTAbits.BRGH = 1;
    BAUDCONbits.BRG16 = 0;
    SPBRG = 51;

    TXSTAbits.SYNC = 0;
    RCSTAbits.SPEN = 1;
    RCSTAbits.CREN = 1;
    TXSTAbits.TXEN = 1;

    // Habilita Interrupção de Recepção UART
    PIR1bits.RCIF = 0;
    PIE1bits.RCIE = 1;
    INTCONbits.PEIE = 1;
    INTCONbits.GIE = 1;
}

void __interrupt() ISR(void) {
    if (PIR1bits.RCIF) {
        char c = RCREG;

        if (RCSTAbits.OERR) {
            RCSTAbits.CREN = 0;
            RCSTAbits.CREN = 1;
        }

        if (!msg_recebida) {
            if (c == '\n' || c == '\r') {
                if (rx_index > 0) {
                    rx_buffer[rx_index] = '\0';
                    msg_recebida = 1;
                }
            } else if (rx_index < (RX_BUF_SIZE - 1)) {
                rx_buffer[rx_index++] = c;
            }
        }
    }
}

void E32_Init(void) {
    TRISDbits.TRISD0 = 0;       // M0 (Pino 19) -> Saída
    TRISDbits.TRISD1 = 0;       // M1 (Pino 20) -> Saída
    TRISBbits.TRISB2 = 1;       // AUX (Pino 35) -> Entrada

    // Modo 0: Normal / Transparente (M0=0, M1=0)
    LORA_M0 = 0;
    LORA_M1 = 0;
}

void LoRa_SendText(const char *texto) {
    while (!LORA_AUX);          // Aguarda módulo E32 estar livre (AUX == 1)
    while (*texto) {
        while (!PIR1bits.TXIF);
        TXREG = *texto++;
    }
    while (!PIR1bits.TXIF);
    TXREG = '\r';
    while (!PIR1bits.TXIF);
    TXREG = '\n';
}

// ============================================================================
// TELAS DE ABERTURA, TELA PRINCIPAL E ANIMAÇÕES DE TX / RX
// ============================================================================
void Tela_Abertura(void) {
    // Tela 1: Lora E32
    OLED_Clear();
    OLED_Print(1, 20, "===============");
    OLED_Print(3, 38, "LORA E32");
    OLED_Print(5, 28, "433T30D - 1W");
    OLED_Print(7, 20, "===============");
    __delay_ms(2000);

    // Tela 2: Seu Nome
    OLED_Clear();
    OLED_Print(1, 24, "DESENVOLVIDO");
    OLED_Print(2, 48, "POR:");
    OLED_Print(4, 22, "ROBISON JUNIOR");
    OLED_Print(6, 28, "PIC18F4550");
    __delay_ms(2000);
}

void Tela_Principal(void) {
    OLED_Clear();
    OLED_Print(0, 18, "LORA E32 TX/RX");
    OLED_Print(1, 0,  "---------------------");
    OLED_DrawAntena(3, 56);
    OLED_Print(6, 16, "AGUARDANDO...");
    OLED_Print(7, 8,  "[BOTAO RD2 = TX]");
}

void Animacao_TX(const char *palavra) {
    OLED_Clear();
    OLED_Print(0, 14, ">>> TRANSMITINDO >>>");
    OLED_Print(1, 0,  "---------------------");
    OLED_DrawAntena(3, 56);
    OLED_Print(6, 10, "MSG:");
    OLED_Print(6, 40, palavra);

    // Animação de ondas saindo da antena (3 quadros)
    for (uint8_t ciclo = 0; ciclo < 3; ciclo++) {
        OLED_Print(3, 44, " "); OLED_Print(3, 76, " ");
        OLED_Print(3, 32, " "); OLED_Print(3, 88, " ");
        __delay_ms(120);

        OLED_Print(3, 44, "("); OLED_Print(3, 76, ")");
        __delay_ms(120);

        OLED_Print(3, 32, "("); OLED_Print(3, 88, ")");
        __delay_ms(150);
    }
    Tela_Principal();
}

void Animacao_RX(const char *palavra) {
    OLED_Clear();
    OLED_Print(0, 14, "<<< RECEBENDO <<<");
    OLED_Print(1, 0,  "---------------------");
    OLED_DrawAntena(3, 56);
    OLED_Print(6, 10, "RX:");
    OLED_Print(6, 34, palavra);

    // Animação de ondas chegando na antena (de fora para dentro)
    for (uint8_t ciclo = 0; ciclo < 3; ciclo++) {
        OLED_Print(3, 32, ")"); OLED_Print(3, 88, "(");
        OLED_Print(3, 44, " "); OLED_Print(3, 76, " ");
        __delay_ms(120);

        OLED_Print(3, 44, ")"); OLED_Print(3, 76, "(");
        __delay_ms(150);

        OLED_Print(3, 32, " "); OLED_Print(3, 88, " ");
        OLED_Print(3, 44, " "); OLED_Print(3, 76, " ");
        __delay_ms(120);
    }

    // Mantém a palavra recebida visível por mais 1.5s antes de voltar ao idle
    __delay_ms(1500);
    Tela_Principal();
}

// ============================================================================
// PROGRAMA PRINCIPAL
// ============================================================================
void main(void) {
    // 1. Configura Oscilador Interno para 8 MHz
    OSCCON = 0b01110010;
    while (!OSCCONbits.IOFS);

    // 2. Desativa entradas analógicas e configura botão TX em RD2 (Pino 21)
    ADCON1 = 0x0F;
    TRISDbits.TRISD2 = 1;       // RD2 como entrada (Botão TX)

    // 3. Inicializa Periféricos
    I2C_Init();
    OLED_Init();
    E32_Init();
    UART_Init();

    // 4. Sequência de Telas de Abertura
    Tela_Abertura();
    Tela_Principal();

    uint8_t contador = 1;
    char msg_tx[20];

    while (1) {
        // --- VERIFICA SE CHEGOU PALAVRA VIA LORA (RX) ---
        if (msg_recebida) {
            Animacao_RX((const char*)rx_buffer);

            // Limpa buffer para a próxima mensagem
            rx_index = 0;
            msg_recebida = 0;
        }

        // --- VERIFICA SE O BOTÃO DE TX (RD2) FOI PRESSIONADO ---
        if (BTN_TX == 0) {
            __delay_ms(30); // Debounce
            if (BTN_TX == 0) {
                // Monta a palavra ASCII (Ex: "OLA LORA 1", "OLA LORA 2"...)
                strcpy(msg_tx, "OLA LORA ");
                msg_tx[9]  = (char)('0' + (contador % 10));
                msg_tx[10] = '\0';
                contador++;

                LoRa_SendText(msg_tx);
                Animacao_TX(msg_tx);

                while (BTN_TX == 0); // Aguarda soltar o botão
            }
        }
    }
}