# Lab.-1-Micros
//En este repositorio se encuentran almacenados los códigos con los respecticos comentarios de cada linea en C++ y en micro Python.
//codigo realizado en C++.

/*
  ============================================================
  DOMINIO DE PINES DIGITALES - UMNG
  ============================================================

  Sistema:
  - ESP32
  - Teclado matricial 4x4
  - LCD I2C 16x2
  - Motor paso a paso 28BYJ-48
  - Driver ULN2003
  - Sensor óptico para HOME

  FUNCIONES DEL TECLADO:

  A = Ingresar posición angular
  B = Configurar velocidad
  D = Buscar HOME manualmente
  * = Borrar último número
  # = Confirmar

  ============================================================
*/

#include <Keypad.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ============================================================
// 1. CONFIGURACIÓN DEL TECLADO 4x4
// ============================================================

const byte FILAS = 4;
const byte COLUMNAS = 4;

char TECLAS[FILAS][COLUMNAS] = {

  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}

};

byte PINES_FILAS[FILAS] = {

  14,
  19,
  18,
  17

};

byte PINES_COLUMNAS[COLUMNAS] = {

  16,
  15,
  11,
  10

};

Keypad teclado = Keypad(

  makeKeymap(TECLAS),
  PINES_FILAS,
  PINES_COLUMNAS,
  FILAS,
  COLUMNAS

);

// ============================================================
// 2. CONFIGURACIÓN LCD I2C
// ============================================================

// Dirección típica: 0x27

LiquidCrystal_I2C lcd(0x27, 16, 2);


// ============================================================
// 3. CONFIGURACIÓN DEL MOTOR 28BYJ-48 + ULN2003
// ============================================================

// Pines conectados a:
// IN1
// IN2
// IN3
// IN4

const int MOTOR_PINES[4] = {

  1,
  2,
  3,
  4

};


// ============================================================
// 4. SENSOR ÓPTICO HOME
// ============================================================

// Sensor activo en LOW

const int HOME_PIN = 12;


// ============================================================
// 5. SECUENCIA DEL MOTOR
// ============================================================

// Wave Drive

const int SECUENCIA[4][4] = {

  {1, 0, 0, 0},
  {0, 1, 0, 0},
  {0, 0, 1, 0},
  {0, 0, 0, 1}

};


// ============================================================
// 6. CONFIGURACIÓN DE PASOS
// ============================================================

// Aproximadamente 2048 pasos por revolución

const long PASOS_POR_REV = 2048;


// Pasos necesarios para avanzar un grado

const float PASOS_POR_GRADO =
  PASOS_POR_REV / 360.0;


// Máximo número de pasos permitidos
// durante la búsqueda del HOME

const long MAX_PASOS_HOME = 5000;


// ============================================================
// 7. VARIABLES GLOBALES
// ============================================================

// Índice actual de la secuencia

int indiceSecuencia = 0;


// Posición actual del motor

long posicionPasos = 0;


// Velocidad inicial

int velocidadActual = 5;


// ============================================================
// 8. APLICAR SECUENCIA AL MOTOR
// ============================================================

void aplicarPatron(int idx) {

  for (int i = 0; i < 4; i++) {

    digitalWrite(
      MOTOR_PINES[i],
      SECUENCIA[idx][i]
    );

  }

}


// ============================================================
// 9. LIBERAR BOBINAS
// ============================================================

void liberarBobinas() {

  for (int i = 0; i < 4; i++) {

    digitalWrite(
      MOTOR_PINES[i],
      LOW
    );

  }

}


// ============================================================
// 10. REALIZAR UN PASO DEL MOTOR
// ============================================================

void pasoMotor(int sentido) {

  // sentido = 1
  // movimiento positivo

  // sentido = -1
  // movimiento negativo

  indiceSecuencia =
    (indiceSecuencia + sentido + 4) % 4;


  aplicarPatron(indiceSecuencia);


  posicionPasos += sentido;

}


// ============================================================
// 11. CALCULAR RETARDO SEGÚN VELOCIDAD
// ============================================================

int retardoDesdeVelocidad(int nivel) {

  nivel = constrain(
    nivel,
    1,
    10
  );


  // Velocidad 1 = 15 ms
  // Velocidad 10 = 3 ms

  return map(

    nivel,

    1,
    10,

    15,
    3

  );

}


// ============================================================
// 12. ACTUALIZAR LCD
// ============================================================

void actualizarPantalla(
  float gradosActual,
  int velocidad
) {

  lcd.setCursor(0, 0);

  lcd.print("Pos:");
  lcd.print(gradosActual, 1);
  lcd.print(" deg     ");


  lcd.setCursor(0, 1);

  lcd.print("Vel:");
  lcd.print(velocidad);
  lcd.print("/10       ");

}


// ============================================================
// 13. MOVER EL MOTOR A UNA POSICIÓN
// ============================================================

void moverAPosicion(

  long objetivoPasos,
  int retardoMs,
  int velocidad

) {

  long diferencia =
    objetivoPasos - posicionPasos;


  // Si ya estamos en la posición

  if (diferencia == 0) {

    actualizarPantalla(

      posicionPasos / PASOS_POR_GRADO,
      velocidad

    );

    return;

  }


  // Determinar sentido

  int sentido;

  if (diferencia > 0) {

    sentido = 1;

  }

  else {

    sentido = -1;

  }


  // Número total de pasos

  long total = abs(diferencia);


  lcd.clear();

  lcd.setCursor(0, 0);

  lcd.print("Moviendo...");


  // Ejecutar movimiento

  for (

    long i = 0;

    i < total;

    i++

  ) {

    pasoMotor(sentido);


    delay(retardoMs);


    // Actualizar LCD cada 10 pasos

    if (i % 10 == 0) {

      actualizarPantalla(

        posicionPasos / PASOS_POR_GRADO,

        velocidad

      );

    }

  }


  // Apagar bobinas

  liberarBobinas();


  // Mostrar posición final

  actualizarPantalla(

    posicionPasos / PASOS_POR_GRADO,

    velocidad

  );

}


// ============================================================
// 14. BUSCAR POSICIÓN HOME
// ============================================================

bool buscarHome(int retardoMs = 8) {

  lcd.clear();


  lcd.setCursor(0, 0);

  lcd.print("Buscando HOME");


  long contador = 0;


  // Girar hasta encontrar el sensor

  while (

    digitalRead(HOME_PIN) == HIGH &&
    contador < MAX_PASOS_HOME

  ) {

    pasoMotor(-1);


    delay(retardoMs);


    contador++;

  }


  // Liberar motor

  liberarBobinas();


  // Si no encontró HOME

  if (contador >= MAX_PASOS_HOME) {

    lcd.clear();

    lcd.setCursor(0, 0);

    lcd.print("ERROR HOME");


    lcd.setCursor(0, 1);

    lcd.print("Revise sensor");


    delay(2000);


    return false;

  }


  // HOME encontrado

  posicionPasos = 0;


  lcd.clear();


  lcd.setCursor(0, 0);

  lcd.print("Home OK: 0 deg");


  delay(1000);


  return true;

}


// ============================================================
// 15. MODOS DEL SISTEMA
// ============================================================

// IMPORTANTE:
//
// No usamos IDLE porque la librería Keypad
// ya utiliza ese nombre.

enum Modo {

  MODO_IDLE,

  MODO_ANGULO,

  MODO_VELOCIDAD

};


// Modo inicial

Modo modoActual = MODO_IDLE;


// Variable para guardar los números
// ingresados desde el teclado

String entrada = "";


// ============================================================
// 16. SETUP
// ============================================================

void setup() {

  Serial.begin(115200);


  // Configurar pines del motor

  for (int i = 0; i < 4; i++) {

    pinMode(

      MOTOR_PINES[i],

      OUTPUT

    );

  }


  // Configurar sensor HOME

  pinMode(

    HOME_PIN,

    INPUT_PULLUP

  );


  // ========================================================
  // I2C
  // ========================================================
  //
  // SDA = GPIO 5
  // SCL = GPIO 6
  //
  // VERIFICAR ESTOS PINES SEGÚN TU ESP32
  // ========================================================

  Wire.begin(

    5,
    6

  );


  // Inicializar LCD

  lcd.init();


  lcd.backlight();


  // Buscar HOME automáticamente
  // al iniciar el sistema

  bool homeEncontrado =
    buscarHome();


  if (homeEncontrado) {

    actualizarPantalla(

      0,

      velocidadActual

    );

  }

}


// ============================================================
// 17. LOOP PRINCIPAL
// ============================================================

void loop() {

  char tecla =
    teclado.getKey();


  // Si no hay tecla

  if (tecla == NO_KEY) {

    return;

  }


  // ========================================================
  // PROCESAR TECLA
  // ========================================================

  switch (tecla) {


    // ======================================================
    // A = INGRESAR ÁNGULO
    // ======================================================

    case 'A':

      modoActual =
        MODO_ANGULO;


      entrada = "";


      lcd.clear();


      lcd.setCursor(0, 0);

      lcd.print("Ingrese grados:");


      break;



    // ======================================================
    // B = CONFIGURAR VELOCIDAD
    // ======================================================

    case 'B':

      modoActual =
        MODO_VELOCIDAD;


      entrada = "";


      lcd.clear();


      lcd.setCursor(0, 0);

      lcd.print("Ingrese vel 1-10");


      break;



    // ======================================================
    // D = RECALIBRAR HOME
    // ======================================================

    case 'D':

      buscarHome();


      modoActual =
        MODO_IDLE;


      actualizarPantalla(

        posicionPasos / PASOS_POR_GRADO,

        velocidadActual

      );


      break;



    // ======================================================
    // * = BORRAR ÚLTIMO NÚMERO
    // ======================================================

    case '*':

      if (entrada.length() > 0) {

        entrada.remove(

          entrada.length() - 1

        );

      }


      lcd.setCursor(0, 1);

      lcd.print(
        "                "
      );


      lcd.setCursor(0, 1);

      lcd.print(entrada);


      break;



    // ======================================================
    // # = CONFIRMAR
    // ======================================================

    case '#':


      // ====================================================
      // CONFIRMAR ÁNGULO
      // ====================================================

      if (

        modoActual == MODO_ANGULO &&
        entrada.length() > 0

      ) {

        float grados =
          entrada.toFloat();


        // Validar rango

        if (

          grados < 0 ||
          grados > 360

        ) {

          lcd.clear();


          lcd.setCursor(0, 0);

          lcd.print("Error: 0-360");


          delay(1500);


          actualizarPantalla(

            posicionPasos / PASOS_POR_GRADO,

            velocidadActual

          );

        }


        else {

          // Convertir grados a pasos

          long objetivoPasos =

            round(

              grados *

              PASOS_POR_GRADO

            );


          // Obtener velocidad

          int retardo =

            retardoDesdeVelocidad(

              velocidadActual

            );


          // Mover motor

          moverAPosicion(

            objetivoPasos,

            retardo,

            velocidadActual

          );

        }


        modoActual =
          MODO_IDLE;


        entrada = "";

      }



      // ====================================================
      // CONFIRMAR VELOCIDAD
      // ====================================================

      else if (

        modoActual == MODO_VELOCIDAD &&
        entrada.length() > 0

      ) {

        int v =
          entrada.toInt();


        // Limitar velocidad

        velocidadActual =

          constrain(

            v,

            1,

            10

          );


        modoActual =
          MODO_IDLE;


        entrada = "";


        actualizarPantalla(

          posicionPasos / PASOS_POR_GRADO,

          velocidadActual

        );

      }


      break;



    // ======================================================
    // INGRESO DE NÚMEROS
    // ======================================================

    default:


      if (

        tecla >= '0' &&
        tecla <= '9'

      ) {


        if (

          modoActual == MODO_ANGULO ||

          modoActual == MODO_VELOCIDAD

        ) {


          entrada += tecla;


          // Limpiar segunda línea

          lcd.setCursor(0, 1);

          lcd.print(
            "                "
          );


          // Mostrar entrada

          lcd.setCursor(0, 1);

          lcd.print(entrada);

        }

      }


      break;

  }

}
