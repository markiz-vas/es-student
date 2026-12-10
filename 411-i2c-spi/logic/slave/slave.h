// slave.h — задача ведомого устройства

//Защита от повторного включения (англ. include guard) 
#pragma once

// ради типа bool
#include <stdbool.h>
// // ради типа uintptr_t, uint32_t, uint16_t, uint8_t
// #include <stdint.h>

// аголовок задаёт карту регистров и адрес устройства.
enum {
    SLAVE_I2C_ADDRESS = 0x42,  // адрес по протоколу i2c 
    SLAVE_REG_CMD     = 0x00,  // Только запись: 'e' (0x65) включает светодиод, 'd' (0x64) - выключает
    SLAVE_REG_STATE   = 0x01   // Чтение и запись: 0 — выключен, 1 — включён
};

// Запускает задачи ведомог устройства
void slave_device_init(void);
// вызывается на каждой итерации суперцикла, не ждёт
void slave_device_handle(void);

// Сменить переменную _Atomic uint8_t led_state, отвечающую за второй светодиод
void slave_led_state_set(bool on);


