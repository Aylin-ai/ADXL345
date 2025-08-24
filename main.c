#include <avr/io.h>
#include <util/delay.h>
#include <stdlib.h>   // для itoa()

#define F_CPU 16000000UL
#define F_SCL 100000UL // 100kHz
#define TWBR_val ((((F_CPU / F_SCL) / 1) - 16 ) / 2)

// Адрес ADXL345
#define ADXL345_ADDR 0x53

// === Функции I2C (TWI) ===
void i2c_init() {
    TWBR = (uint8_t)TWBR_val;
}

void i2c_start() {
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
    while (!(TWCR & (1 << TWINT)));
}

void i2c_stop() {
    TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
}

void i2c_write(uint8_t data) {
    TWDR = data;
    TWCR = (1 << TWINT) | (1 << TWEN);
    while (!(TWCR & (1 << TWINT)));
}

uint8_t i2c_read_ack(void) {
    TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWEA);
    while (!(TWCR & (1 << TWINT)));
    return TWDR;
}

uint8_t i2c_read_nack() {
    TWCR = (1 << TWINT) | (1 << TWEN);
    while (!(TWCR & (1 << TWINT)));
    return TWDR;
}

// === UART (9600 бод) ===
void uart_init(uint16_t ubrr) {
    UBRR0H = (uint8_t)(ubrr >> 8);
    UBRR0L = (uint8_t)ubrr;
    UCSR0B = (1 << TXEN0);                        // включаем только передачу
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);       // 8 бит данных, 1 стоп-бит
}

void uart_transmit(char data) {
    while (!(UCSR0A & (1 << UDRE0))); // ждём готовности буфера
    UDR0 = data;
}

void uart_print(const char *s) {
    while (*s) {
        uart_transmit(*s);
        s++;
    }
}

void uart_println(const char *s) {
    uart_print(s);
    uart_print("\r\n");
}

void uart_print_int(int16_t val) {
    char buf[8];
    itoa(val, buf, 10);
    uart_print(buf);
}

// === Работа с ADXL345 ===
void adxl_write(uint8_t reg, uint8_t value) {
    i2c_start();
    i2c_write(ADXL345_ADDR << 1); // адрес + запись
    i2c_write(reg);
    i2c_write(value);
    i2c_stop();
}

uint8_t adxl_read(uint8_t reg) {
    uint8_t data;
    i2c_start();
    i2c_write(ADXL345_ADDR << 1); // адрес + запись
    i2c_write(reg);
    i2c_start();
    i2c_write((ADXL345_ADDR << 1) | 1); // адрес + чтение
    data = i2c_read_nack();
    i2c_stop();
    return data;
}

void adxl_init(void) {
    adxl_write(0x2D, 0x08); // POWER_CTL: измерение
    adxl_write(0x31, 0x08); // DATA_FORMAT: full res, ±2g
    adxl_write(0x2C, 0x0A); // BW_RATE: 100Hz
}

// === Чтение X,Y,Z ===
void adxl_read_xyz(int16_t *x, int16_t *y, int16_t *z) {
    uint8_t x0, x1, y0, y1, z0, z1;

    i2c_start();
    i2c_write(ADXL345_ADDR << 1);
    i2c_write(0x32); // адрес регистра X0
    i2c_start();
    i2c_write((ADXL345_ADDR << 1) | 1);

    x0 = i2c_read_ack();
    x1 = i2c_read_ack();
    y0 = i2c_read_ack();
    y1 = i2c_read_ack();
    z0 = i2c_read_ack();
    z1 = i2c_read_nack();

    i2c_stop();

    *x = ((int16_t)x1 << 8) | x0;
    *y = ((int16_t)y1 << 8) | y0;
    *z = ((int16_t)z1 << 8) | z0;
}

int main(void) {
    i2c_init();
    uart_init(103);  // 9600 бод при F_CPU = 16 МГц
    adxl_init();

    int16_t x, y, z;

    while(1) {
        adxl_read_xyz(&x, &y, &z);

        uart_print("X=");
        uart_print_int(x);
        uart_print("  Y=");
        uart_print_int(y);
        uart_print("  Z=");
        uart_print_int(z);
        uart_println("");

        _delay_ms(200);
    }
}
