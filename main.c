# Lab.-1-Micros
//En este repositorio se encuentran almacenados los códigos con los respecticos comentarios de cada linea en C++ y en micro Python.
//codigo realizado en C++.

# Control de motor 28BYJ-48 con ESP32-S3, teclado 4x4, LCD I2C y sensor HOME

# ============================================================
# CONTROL DE MOTOR PASO A PASO 28BYJ-48
#
# PROGRAMACIÓN:
# MicroPython
#
# FUNCIONES DEL TECLADO:
#
# A = Ingresar posición angular
# B = Configurar velocidad
# D = Buscar HOME
# * = Borrar último número
# # = Confirmar
#
# ============================================================


# ============================================================
# 1. IMPORTAR LIBRERÍAS
# ============================================================

from machine import Pin, I2C
from time import sleep_us, sleep_ms


# ============================================================
# 2. CONFIGURACIÓN DEL TECLADO 4x4
# ============================================================

# El teclado tiene 4 filas y 4 columnas.

FILAS = 4
COLUMNAS = 4


# Distribución de las teclas

TECLAS = [
    ['1', '2', '3', 'A'],
    ['4', '5', '6', 'B'],
    ['7', '8', '9', 'C'],
    ['*', '0', '#', 'D']
]


# ------------------------------------------------------------
# PINES DE LAS FILAS
# ------------------------------------------------------------

PINES_FILAS = [14, 19, 18, 17]


# ------------------------------------------------------------
# PINES DE LAS COLUMNAS
# ------------------------------------------------------------

PINES_COLUMNAS = [16, 15, 11, 10]


# ------------------------------------------------------------
# Configuramos las filas como SALIDAS
# y las columnas como ENTRADAS con resistencia PULL-UP.
# ------------------------------------------------------------

filas = [
    Pin(pin, Pin.OUT)
    for pin in PINES_FILAS
]

columnas = [
    Pin(pin, Pin.IN, Pin.PULL_UP)
    for pin in PINES_COLUMNAS
]


# Inicialmente todas las filas estarán en HIGH.

for fila in filas:
    fila.value(1)


# ============================================================
# 3. FUNCIÓN PARA LEER EL TECLADO
# ============================================================

def leer_teclado():

    # Recorremos cada fila

    for numero_fila in range(FILAS):

        # Primero ponemos todas las filas en HIGH

        for fila in filas:
            fila.value(1)

        # La fila actual pasa a LOW

        filas[numero_fila].value(0)

        # Pequeña espera para estabilizar la señal

        sleep_us(100)

        # Revisamos cada columna

        for numero_columna in range(COLUMNAS):

            # Si la columna está LOW significa
            # que una tecla está presionada.

            if columnas[numero_columna].value() == 0:

                tecla = TECLAS[numero_fila][numero_columna]

                # Esperamos hasta que se suelte
                # para evitar múltiples lecturas.

                while columnas[numero_columna].value() == 0:
                    sleep_ms(10)

                # Antirrebote

                sleep_ms(30)

                # Restauramos las filas

                for fila in filas:
                    fila.value(1)

                return tecla

    return None


# ============================================================
# 4. CONFIGURACIÓN DEL LCD I2C
# ============================================================

# SDA = GPIO 5
# SCL = GPIO 6

i2c = I2C(
    0,
    scl=Pin(6),
    sda=Pin(5),
    freq=400000
)


# ============================================================
# 5. CONTROLADOR LCD I2C
# ============================================================

# Esta clase permite utilizar un LCD 16x2
# conectado mediante un adaptador I2C PCF8574.


class LCD_I2C:

    def __init__(self, i2c, direccion=0x27, filas=2, columnas=16):

        self.i2c = i2c
        self.direccion = direccion
        self.filas = filas
        self.columnas = columnas

        # Inicialización del LCD

        sleep_ms(50)

        self._write4bits(0x30)
        sleep_ms(5)

        self._write4bits(0x30)
        sleep_us(150)

        self._write4bits(0x30)

        # Modo de 4 bits

        self._write4bits(0x20)

        # Configuración:
        # 4 bits
        # 2 líneas
        # matriz 5x8

        self.command(0x28)

        # Display apagado

        self.command(0x08)

        # Limpiar pantalla

        self.clear()

        # Modo de entrada:
        # cursor avanza automáticamente

        self.command(0x06)

        # Encender display

        self.command(0x0C)


    def _write4bits(self, dato):

        # Activar Enable

        self.i2c.writeto(
            self.direccion,
            bytes([dato | 0x04])
        )

        sleep_us(1)

        # Desactivar Enable

        self.i2c.writeto(
            self.direccion,
            bytes([dato & ~0x04])
        )

        sleep_us(50)


    def _send(self, dato, modo):

        # modo:
        #
        # 0 = comando
        # 1 = dato


        # Bit RS

        if modo:
            dato |= 0x01
        else:
            dato &= ~0x01


        # Parte alta

        alto = dato & 0xF0

        # Parte baja

        bajo = (dato << 4) & 0xF0


        self._write4bits(alto | (dato & 0x01))
        self._write4bits(bajo | (dato & 0x01))


    def command(self, comando):

        self._send(comando, 0)


    def write_char(self, caracter):

        self._send(ord(caracter), 1)


    def print(self, texto):

        for caracter in str(texto):

            self.write_char(caracter)


    def clear(self):

        self.command(0x01)

        sleep_ms(2)


    def set_cursor(self, columna, fila):

        posiciones = [0x00, 0x40]

        direccion = 0x80 + posiciones[fila] + columna

        self.command(direccion)


# ============================================================
# 6. DETECTAR DIRECCIÓN DEL LCD
# ============================================================

print("Buscando LCD I2C...")

dispositivos = i2c.scan()

print("Dispositivos encontrados:", dispositivos)


# Normalmente la dirección es 0x27.


if 0x27 in dispositivos:

    DIRECCION_LCD = 0x27

elif 0x3F in dispositivos:

    DIRECCION_LCD = 0x3F

else:

    DIRECCION_LCD = 0x27

    print("ADVERTENCIA:")
    print("No se encontró LCD 0x27 ni 0x3F.")


# Crear objeto LCD

lcd = LCD_I2C(
    i2c,
    DIRECCION_LCD,
    2,
    16
)


# ============================================================
# 7. CONFIGURACIÓN DEL MOTOR
# ============================================================

# ULN2003:
#
# IN1 -> GPIO 1
# IN2 -> GPIO 2
# IN3 -> GPIO 3
# IN4 -> GPIO 4


MOTOR_PINES = [1, 2, 3, 4]


motor = [
    Pin(pin, Pin.OUT)
    for pin in MOTOR_PINES
]


# ============================================================
# 8. SENSOR HOME
# ============================================================

# Sensor activo en LOW.
#
# Cuando el sensor NO está activado:
#
# HOME = HIGH
#
# Cuando encuentra HOME:
#
# HOME = LOW


HOME_PIN = 12

home = Pin(
    HOME_PIN,
    Pin.IN,
    Pin.PULL_UP
)


# ============================================================
# 9. SECUENCIA DEL MOTOR
# ============================================================

# Wave Drive
#
# Una bobina activa a la vez.
#
# 1000
# 0100
# 0010
# 0001


SECUENCIA = [
    [1, 0, 0, 0],
    [0, 1, 0, 0],
    [0, 0, 1, 0],
    [0, 0, 0, 1]
]


# ============================================================
# 10. CONFIGURACIÓN DE PASOS
# ============================================================

# Aproximadamente 2048 pasos por revolución.

PASOS_POR_REV = 2048


# 360 grados equivalen a 2048 pasos.

PASOS_POR_GRADO = PASOS_POR_REV / 360


# Máximo número de pasos para buscar HOME.

MAX_PASOS_HOME = 5000


# ============================================================
# 11. VARIABLES DEL SISTEMA
# ============================================================


# Índice actual de la secuencia.

indice_secuencia = 0


# Posición actual expresada en pasos.

posicion_pasos = 0


# Velocidad inicial.

velocidad_actual = 5


# ============================================================
# 12. APLICAR PATRÓN AL MOTOR
# ============================================================

def aplicar_patron(indice):

    # Activamos cada bobina
    # según la secuencia seleccionada.

    for i in range(4):

        motor[i].value(
            SECUENCIA[indice][i]
        )


# ============================================================
# 13. LIBERAR BOBINAS
# ============================================================

def liberar_bobinas():

    # Apagamos las cuatro bobinas.

    for pin in motor:

        pin.value(0)


# ============================================================
# 14. REALIZAR UN PASO
# ============================================================

def paso_motor(sentido):

    global indice_secuencia
    global posicion_pasos


    # --------------------------------------------------------
    # Movimiento positivo
    # --------------------------------------------------------

    if sentido == 1:

        indice_secuencia += 1


    # --------------------------------------------------------
    # Movimiento negativo
    # --------------------------------------------------------

    elif sentido == -1:

        indice_secuencia -= 1


    # --------------------------------------------------------
    # Mantener índice entre 0 y 3
    # --------------------------------------------------------

    indice_secuencia %= 4


    # Aplicar patrón

    aplicar_patron(indice_secuencia)


    # Actualizar posición

    posicion_pasos += sentido


# ============================================================
# 15. CALCULAR RETARDO SEGÚN VELOCIDAD
# ============================================================

def retardo_desde_velocidad(nivel):

    # Limitar velocidad entre 1 y 10.

    if nivel < 1:
        nivel = 1

    if nivel > 10:
        nivel = 10


    # En Arduino:
    #
    # velocidad 1 = 15 ms
    # velocidad 10 = 3 ms
    #
    # Hacemos la misma relación,
    # pero calculando directamente.


    retardo_ms = 15 - ((nivel - 1) * 12 / 9)


    return int(retardo_ms * 1000)


# ============================================================
# 16. ACTUALIZAR LCD
# ============================================================

def actualizar_pantalla(grados_actual, velocidad):

    lcd.set_cursor(0, 0)

    # Construimos la primera línea.

    linea1 = "Pos:{:.1f} deg".format(
        grados_actual
    )

    # Aseguramos 16 caracteres.

    linea1 = linea1[:16].ljust(16)


    lcd.print(linea1)


    lcd.set_cursor(0, 1)

    linea2 = "Vel:{}/10".format(
        velocidad
    )

    linea2 = linea2[:16].ljust(16)

    lcd.print(linea2)


# ============================================================
# 17. CONVERTIR PASOS A GRADOS
# ============================================================

def pasos_a_grados(pasos):

    return pasos / PASOS_POR_GRADO


# ============================================================
# 18. MOVER A UNA POSICIÓN
# ============================================================

def mover_a_posicion(
    objetivo_pasos,
    retardo_us,
    velocidad
):

    global posicion_pasos


    # Diferencia entre posición deseada
    # y posición actual.

    diferencia = (
        objetivo_pasos -
        posicion_pasos
    )


    # Si ya estamos en la posición.

    if diferencia == 0:

        actualizar_pantalla(
            pasos_a_grados(posicion_pasos),
            velocidad
        )

        return


    # Determinar sentido.

    if diferencia > 0:

        sentido = 1

    else:

        sentido = -1


    # Número de pasos.

    total = abs(diferencia)


    # Mensaje de movimiento.

    lcd.clear()

    lcd.set_cursor(0, 0)

    lcd.print("Moviendo...")


    # --------------------------------------------------------
    # Ejecutar pasos
    # --------------------------------------------------------

    for i in range(total):

        paso_motor(sentido)


        # Esperar según velocidad.

        sleep_us(retardo_us)


        # Actualizar LCD cada 10 pasos.

        if i % 10 == 0:

            actualizar_pantalla(
                pasos_a_grados(posicion_pasos),
                velocidad
            )


    # Apagar bobinas.

    liberar_bobinas()


    # Mostrar posición final.

    actualizar_pantalla(
        pasos_a_grados(posicion_pasos),
        velocidad
    )


# ============================================================
# 19. BUSCAR HOME
# ============================================================

def buscar_home(retardo_ms=8):

    global posicion_pasos


    lcd.clear()

    lcd.set_cursor(0, 0)

    lcd.print("Buscando HOME")


    contador = 0


    # --------------------------------------------------------
    # Girar hasta encontrar el sensor
    # --------------------------------------------------------

    while (
        home.value() == 1
        and contador < MAX_PASOS_HOME
    ):

        paso_motor(-1)

        sleep_ms(retardo_ms)

        contador += 1


    # Liberar bobinas.

    liberar_bobinas()


    # --------------------------------------------------------
    # HOME NO encontrado
    # --------------------------------------------------------

    if contador >= MAX_PASOS_HOME:

        lcd.clear()

        lcd.set_cursor(0, 0)

        lcd.print("ERROR HOME")

        lcd.set_cursor(0, 1)

        lcd.print("Revise sensor")

        sleep_ms(2000)

        return False


    # --------------------------------------------------------
    # HOME encontrado
    # --------------------------------------------------------

    posicion_pasos = 0


    lcd.clear()

    lcd.set_cursor(0, 0)

    lcd.print("Home OK: 0 deg")


    sleep_ms(1000)


    return True


# ============================================================
# 20. MODOS DEL SISTEMA
# ============================================================

MODO_IDLE = 0

MODO_ANGULO = 1

MODO_VELOCIDAD = 2


# Modo inicial

modo_actual = MODO_IDLE


# Texto introducido mediante teclado

entrada = ""


# ============================================================
# 21. PROGRAMA PRINCIPAL
# ============================================================

def main():

    global modo_actual
    global entrada
    global velocidad_actual


    # --------------------------------------------------------
    # Mensaje inicial
    # --------------------------------------------------------

    lcd.clear()

    lcd.set_cursor(0, 0)

    lcd.print("Sistema ESP32")


    lcd.set_cursor(0, 1)

    lcd.print("Iniciando...")


    sleep_ms(1000)


    # --------------------------------------------------------
    # Buscar HOME automáticamente
    # --------------------------------------------------------

    home_encontrado = buscar_home()


    if home_encontrado:

        actualizar_pantalla(
            0,
            velocidad_actual
        )


    # ========================================================
    # LOOP PRINCIPAL
    # ========================================================

    while True:

        # Leer teclado

        tecla = leer_teclado()


        # Si no se presionó nada,
        # volvemos a revisar.

        if tecla is None:

            sleep_ms(10)

            continue


        print("Tecla:", tecla)


        # ====================================================
        # A = INGRESAR ÁNGULO
        # ====================================================

        if tecla == 'A':

            modo_actual = MODO_ANGULO

            entrada = ""


            lcd.clear()

            lcd.set_cursor(0, 0)

            lcd.print("Ingrese grados:")


        # ====================================================
        # B = CONFIGURAR VELOCIDAD
        # ====================================================

        elif tecla == 'B':

            modo_actual = MODO_VELOCIDAD

            entrada = ""


            lcd.clear()

            lcd.set_cursor(0, 0)

            lcd.print("Ingrese vel 1-10")


        # ====================================================
        # D = BUSCAR HOME
        # ====================================================

        elif tecla == 'D':

            buscar_home()


            modo_actual = MODO_IDLE


            actualizar_pantalla(
                pasos_a_grados(posicion_pasos),
                velocidad_actual
            )


        # ====================================================
        # * = BORRAR
        # ====================================================

        elif tecla == '*':

            if len(entrada) > 0:

                entrada = entrada[:-1]


            lcd.set_cursor(0, 1)

            lcd.print("                ")


            lcd.set_cursor(0, 1)

            lcd.print(entrada)


        # ====================================================
        # # = CONFIRMAR
        # ====================================================

        elif tecla == '#':


            # ------------------------------------------------
            # CONFIRMAR ÁNGULO
            # ------------------------------------------------

            if (
                modo_actual == MODO_ANGULO
                and len(entrada) > 0
            ):

                try:

                    grados = float(entrada)

                except:

                    grados = -1


                # Validar rango

                if grados < 0 or grados > 360:

                    lcd.clear()

                    lcd.set_cursor(0, 0)

                    lcd.print("Error: 0-360")

                    sleep_ms(1500)


                    actualizar_pantalla(
                        pasos_a_grados(posicion_pasos),
                        velocidad_actual
                    )


                else:

                    # ------------------------------------------------
                    # Convertir grados a pasos
                    # ------------------------------------------------

                    objetivo_pasos = round(
                        grados *
                        PASOS_POR_GRADO
                    )


                    print(
                        "Grados:",
                        grados
                    )

                    print(
                        "Objetivo:",
                        objetivo_pasos,
                        "pasos"
                    )


                    # Obtener retardo

                    retardo = retardo_desde_velocidad(
                        velocidad_actual
                    )


                    # Mover motor

                    mover_a_posicion(
                        objetivo_pasos,
                        retardo,
                        velocidad_actual
                    )


                modo_actual = MODO_IDLE

                entrada = ""


            # ------------------------------------------------
            # CONFIRMAR VELOCIDAD
            # ------------------------------------------------

            elif (
                modo_actual == MODO_VELOCIDAD
                and len(entrada) > 0
            ):

                try:

                    velocidad = int(entrada)

                except:

                    velocidad = 1


                # Limitar entre 1 y 10.

                if velocidad < 1:

                    velocidad = 1

                if velocidad > 10:

                    velocidad = 10


                velocidad_actual = velocidad


                print(
                    "Velocidad:",
                    velocidad_actual
                )


                modo_actual = MODO_IDLE

                entrada = ""


                actualizar_pantalla(
                    pasos_a_grados(posicion_pasos),
                    velocidad_actual
                )


        # ====================================================
        # INGRESO DE NÚMEROS
        # ====================================================

        else:

            # Verificar si es número.

            if tecla >= '0' and tecla <= '9':

                # Solo aceptar números si estamos
                # ingresando ángulo o velocidad.

                if (
                    modo_actual == MODO_ANGULO
                    or
                    modo_actual == MODO_VELOCIDAD
                ):

                    entrada += tecla


                    # Limpiar segunda línea.

                    lcd.set_cursor(0, 1)

                    lcd.print(
                        "                "
                    )


                    # Mostrar entrada.

                    lcd.set_cursor(0, 1)

                    lcd.print(entrada)


# ============================================================
# 22. EJECUTAR PROGRAMA
# ============================================================

try:

    main()


except KeyboardInterrupt:

    # Si detenemos el programa desde Thonny,
    # apagamos el motor.

    liberar_bobinas()

    lcd.clear()

    lcd.set_cursor(0, 0)

    lcd.print("Programa detenido")

    print("Programa detenido")


except Exception as error:

    # Si ocurre otro error,
    # también apagamos el motor.

    liberar_bobinas()

    print("ERROR:")

    print(error)
