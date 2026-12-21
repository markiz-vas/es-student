add_subdirectory(device)                # подключение папки паспорта устройства
add_subdirectory(firmware)              # подключение папки паспорта прошивки
add_subdirectory(logging)               # подключение папки журнала
add_subdirectory(stdio-text-protocol)   # подключение папки тектового протокола
add_subdirectory(systime)               # подключение папки работы со временем
add_subdirectory(profiling)             # подключение папки профилирования
add_subdirectory(bme280-driver)         # подключение папки драйвера BME280
add_subdirectory(bme280-driver-pif)     # подключение папки драйвера BME280 с шиной и i2c интерфейсом
add_subdirectory(api)                   # подключение папки протокола api
add_subdirectory(interfaces)            # подключение папки протокола pif и mif
add_subdirectory(ili9341)               # подключение папки драйвера дисплея ili9341
add_subdirectory(display)               # подключение папки интерфейса дисплея