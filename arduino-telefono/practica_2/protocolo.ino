#define pin_boton A2
#define PIN_POT A0
#define PIN_LED1 6
#define PIN_LED2 8
#define PIN_LED3 10
#define PIN_LED4 11
#define PIN_AVISO 12
#define PIN_LLAMADA A3
#define PIN_LEDLLAMANDO 4
#define PIN_LEDENTRANTE 5
#define PIN_POT2 A1
#define PIN_MELLAMAN 7
#define PIN_LEDASCENDENTE 9
#define PIN_RELLAMADA 13
#define PIN_CS 2
#define PIN_CLK 3
#define PIN_TX A4
#define PIN_RX A5
#define NUM_TELEFONO "934013"

int Numero;
int listaValores[9];
int listaRellamada[9];
int indice = 0;
unsigned long umbral = 200;
unsigned long aviso = 1000;
unsigned long secuencia = 1000;
unsigned long tSecuencia = 0;
unsigned long tEncendido = 0;
unsigned long estadoAnterior = 0;
unsigned long llamando = 12000;
static unsigned long tLlamada = 0;
static int indiceSecuencia = 0;
static unsigned long tAnteriorInt = 0;
static int numeroActual = -1;
unsigned long llamada = 1000;
unsigned long tiempoCoste = 0;
unsigned long frecuenciaFija = 10;
unsigned long recarga_saldo = 0;
unsigned long Saldo = 100;
bool resetFrecuencia = false;
unsigned long tFinLlamada = 0;
unsigned long tMax = 3000;
bool costeMostrado = false;
bool llamadaSaliente = false;
bool actLlamadaAnterior = false;
bool reLlamada = 0;
int indiceRellamada = 0;
unsigned long anadirOborrar = 2000;
unsigned long estadoAnteriorp, estadoAnteriorp2;
bool Emisor = false;
bool Receptor = false;
bool protocoloActivo = false;

char Envio[20];
volatile int bytesAEnviar = 0;
volatile int byteActual = 0;
volatile int bitActual = 7;
volatile bool CLKestado = LOW;
volatile bool envioTerminado = true;

char Recepcion[20];
volatile int indiceRec = 0;
volatile int byteRec = 0;
volatile int bitRec = 7;
volatile bool byteCompleto = false;

enum estadoGeneral { REPOSO, LLAMANDO, ENTRANTE, FIN_LLAMADA, ME_LLAMAN, RECARGAR_SALDO, MOSTRAR_SALDO } estado = REPOSO;
enum estadosInt { INT_REPOSO, ACTIVADO, CAMBIO_REPOSO, CAMBIO_ACTIVO } estadoInt = INT_REPOSO;
enum estadosInt2 { INT_REPOSO2, ACTIVADO2, CAMBIO_REPOSO2, CAMBIO_ACTIVO2 } estadoInt2 = INT_REPOSO2;
enum EstadosBoton { PULSADO, SUELTO, PULS_CAMBIO, SUELTO_CAMBIO } estadoBoton = SUELTO;
enum EstadoProtocolo { PROTO_ESPERA, PROTO_ENVIANDO_NUM, PROTO_ESPERA_RESPUESTA, PROTO_COMUNICACION, PROTO_RECIBIENDO_NUM, PROTO_RESPONDIENDO } estadoProto = PROTO_ESPERA;

EstadosBoton gestionBoton(EstadosBoton estadoAnteriorPuls, bool lecturaActualPuls);
estadosInt gestionInt(estadosInt estadoanterior, bool lecturaActual);
estadosInt2 gestionInt2(estadosInt2 estadoanterior2, bool lecturaActual2);
float mapeoSimple(float valor2, float rangoEntrada, float rangoSalida);
bool actividad(int valor2, int centro, int histeresis, bool estadoAnteriorAct);

int valorPot2;
bool actLlamada;
int actividadAlta = 0;
unsigned long actBaja = 0;

void setup() {
  Serial.begin(115200);
  pinMode(pin_boton, INPUT_PULLUP);
  pinMode(PIN_LED1, OUTPUT);
  pinMode(PIN_LED2, OUTPUT);
  pinMode(PIN_LED3, OUTPUT);
  pinMode(PIN_LED4, OUTPUT);
  pinMode(PIN_AVISO, OUTPUT);
  pinMode(PIN_LLAMADA, INPUT_PULLUP);
  pinMode(PIN_LEDLLAMANDO, OUTPUT);
  pinMode(PIN_LEDENTRANTE, OUTPUT);
  pinMode(PIN_MELLAMAN, INPUT_PULLUP);
  pinMode(PIN_LEDASCENDENTE, OUTPUT);
  pinMode(PIN_RELLAMADA, INPUT_PULLUP);
  pinMode(PIN_CS, INPUT_PULLUP);
  pinMode(PIN_CLK, INPUT);
  pinMode(PIN_TX, OUTPUT);
  pinMode(PIN_RX, INPUT);

  digitalWrite(PIN_TX, LOW);

  //timer
  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1 = 0;
  OCR1A = 15999;
  TCCR1B |= (1 << WGM12);
  TCCR1B |= (1 << CS10);

 //interrupcion externa
  EICRA |= (1 << ISC10);   
  EIMSK |= (1 << INT1);    
  SREG |= (1 << 7);

//modo eco prueba
  Emisor = true;
  Receptor = true;
  protocoloActivo = true;
  estadoProto = PROTO_COMUNICACION;
  pinMode(PIN_CLK, OUTPUT);
  pinMode(PIN_CS, OUTPUT);
  digitalWrite(PIN_CS, LOW);
}

ISR(TIMER1_COMPA_vect){
  CLKestado = !CLKestado;
  digitalWrite(PIN_CLK, CLKestado);
}

ISR(INT1_vect){
  if(!Emisor && !Receptor) return;

  if(CLKestado == HIGH){
    if(byteActual < bytesAEnviar){
      int bit = (Envio[byteActual] >> bitActual) & 0x01; 
      digitalWrite(PIN_TX, bit);
      if(bitActual > 0){
        bitActual--;
      } else {
        bitActual = 7;
        byteActual++;
      }
    } else {

      digitalWrite(PIN_TX, LOW);
      envioTerminado = true;
      if(Emisor) detenerTimer();
      if(estadoProto == PROTO_ENVIANDO_NUM){
        estadoProto = PROTO_ESPERA_RESPUESTA;
      }
    }

  } else {
    int b1 = digitalRead(PIN_RX);
    int b2 = digitalRead(PIN_RX);
    int b3 = digitalRead(PIN_RX);
    int bit = (b1 + b2 + b3) >= 2 ? 1 : 0;

    if(bit == 1){
      byteRec |= (1 << bitRec);
    } else {
      byteRec &= ~(1 << bitRec);
    }


    if(bitRec > 0){
      bitRec--;
    } else {
      int byteGuardado = byteRec;
      if(indiceRec < 19){
        Recepcion[indiceRec] = (char)byteGuardado;
        indiceRec++;
      }
      if(byteGuardado == 10){
        Recepcion[indiceRec - 1] = '\0';
        byteCompleto = true;
        indiceRec = 0;
      }
      byteRec = 0;
      bitRec = 7;
    }
  }
}

void loop() {
  int valor_pot = analogRead(PIN_POT);
  int valor_real = (valor_pot * 10) / 1023;
  int Numero = valor_real;

  estadoInt = gestionInt(estadoInt, digitalRead(PIN_LLAMADA));
  estadoInt2 = gestionInt2(estadoInt2, digitalRead(PIN_MELLAMAN));
  estadoBoton = gestionBoton(estadoBoton, digitalRead(pin_boton));

  valorPot2 = mapeoSimple(analogRead(A1), 1023, 100);
  actLlamada = !actividad(valorPot2, 50, 10, actLlamada);
  int costeEstLlamada = 2;
  int duracion = (millis() - tLlamada) / 1000;
  int costeTotal = costeEstLlamada + duracion;

  if(Serial.available() > 0 && envioTerminado){
    char comando = Serial.read();
    if(comando != '\n' && comando != '\r'){
      byteRec = 0;
      bitRec = 7;
      indiceRec = 0;
      byteCompleto = false;
      for(int i = 0; i < 20; i++) Recepcion[i] = 0;
      char msg[2];
      msg[0] = comando;
      msg[1] = '\0';
      iniciarEnvio(msg);
    }
  }

  if(!Emisor && !Receptor){
    if(digitalRead(PIN_CS) == LOW){
      Receptor = true;
      protocoloActivo = true;
      estadoProto = PROTO_RECIBIENDO_NUM;
      byteRec = 0;
      bitRec = 7;
      indiceRec = 0;
      byteCompleto = false;
    }
  }

  if(byteCompleto){
    byteCompleto = false;
    switch(estadoProto){
      case PROTO_RECIBIENDO_NUM: {
        bool coincide = true;
        int i = 0;
        while(NUM_TELEFONO[i] != '\0' && Recepcion[i] != '\0'){
          if(NUM_TELEFONO[i] != Recepcion[i]){
            coincide = false;
            break;
          }
          i++;
        }
        if(coincide){
          estadoProto = PROTO_RESPONDIENDO;
        } else {
          iniciarEnvio("NO");
          estadoProto = PROTO_ESPERA;
          Receptor = false;
          protocoloActivo = false;
          pinMode(PIN_CS, INPUT_PULLUP);
        }
        break;
      }
      case PROTO_ESPERA_RESPUESTA:
        if(Recepcion[0] == 'O' && Recepcion[1] == 'K'){
          estadoProto = PROTO_COMUNICACION;
        } else {
          estadoProto = PROTO_ESPERA;
          Emisor = false;
          protocoloActivo = false;
          pinMode(PIN_CS, INPUT_PULLUP);
          estado = REPOSO;
        }
        break;
      case PROTO_COMUNICACION:
        Serial.print("Recibido: ");
        Serial.println(Recepcion);
        indiceRec = 0;
        for(int i = 0; i < 20; i++) Recepcion[i] = 0;
        break;
    }
  }

  if(estadoProto == PROTO_RESPONDIENDO){
    if(estadoBoton == PULS_CAMBIO){
      iniciarEnvio("OK");
      estadoProto = PROTO_COMUNICACION;
    }
  }

  switch(estado){
    case REPOSO:
      digitalWrite(PIN_LEDENTRANTE, LOW);
      digitalWrite(PIN_LEDASCENDENTE, LOW);
      mostrarNumero(Numero);

      if(estadoBoton == PULS_CAMBIO) estadoAnteriorp = millis();

      if(estadoBoton == SUELTO_CAMBIO && (millis() - estadoAnteriorp <= anadirOborrar)){
        if(indice < 9){
          listaValores[indice] = Numero;
          indice++;
          Serial.println("añade");
        } else {
          digitalWrite(PIN_AVISO, HIGH);
          tEncendido = millis();
        }
      } else if(estadoBoton == SUELTO_CAMBIO && (millis() - estadoAnteriorp >= anadirOborrar)){
        for(int i = 0; i < 9; i++){
          listaValores[i] = 0;
          listaRellamada[i] = 0;
        }
        Serial.println("borrado");
        indice = 0;
        estadoAnteriorp = millis();
      }

      if(digitalRead(PIN_AVISO) == HIGH && (millis() - tEncendido >= aviso)){
        digitalWrite(PIN_AVISO, LOW);
      }

      if((estadoInt == CAMBIO_ACTIVO) && (estadoInt2 == INT_REPOSO2)){
        if(digitalRead(PIN_RELLAMADA) == HIGH && indice > 0){
          for(int i = 0; i < 9; i++) listaRellamada[i] = listaValores[i];
          indiceRellamada = indice;
        }
        estado = LLAMANDO;
        indiceSecuencia = 0;
        llamadaSaliente = true;
        tAnteriorInt = millis();
        tLlamada = millis();

        Emisor = true;
        Receptor = false;
        protocoloActivo = true;
        pinMode(PIN_CLK, OUTPUT);
        pinMode(PIN_CS, OUTPUT);
        digitalWrite(PIN_CS, LOW);
        estadoProto = PROTO_ENVIANDO_NUM;
        char numLlamado[10];
        for(int k = 0; k < indice; k++) numLlamado[k] = '0' + listaValores[k];
        numLlamado[indice] = '\0'; 
        iniciarEnvio(numLlamado);
      }

      if(estadoInt2 == CAMBIO_ACTIVO2){
        estado = ME_LLAMAN;
        llamadaSaliente = false;
        actBaja = millis();
        resetFrecuencia = true;
      }

      if(listaValores[0]==1 && listaValores[1]==2 && listaValores[2]==3 &&
         listaValores[3]==4 && listaValores[4]==5 && listaValores[5]==6 &&
         listaValores[6]==0 && listaValores[7]==0 && listaValores[8]==0 &&
         estadoInt == CAMBIO_ACTIVO){
        estado = RECARGAR_SALDO;
      }

      if(digitalRead(PIN_RELLAMADA) == HIGH && estadoInt == CAMBIO_ACTIVO && indice == 0){
        for(int i = 0; i < 9; i++) listaValores[i] = listaRellamada[i];
        indice = indiceRellamada;
        estado = LLAMANDO;
        indiceSecuencia = 0;
        llamadaSaliente = true;
        tAnteriorInt = millis();
        tLlamada = millis();
      }
      break;

    case LLAMANDO:
      digitalWrite(PIN_LEDLLAMANDO, HIGH);
      if(millis() - tAnteriorInt >= llamada){
        if(indiceSecuencia < indice){
          mostrarNumero(listaValores[indiceSecuencia]);
          indiceSecuencia++;
          tAnteriorInt = millis();
        } else {
          digitalWrite(PIN_LED1, LOW);
          digitalWrite(PIN_LED2, LOW);
          digitalWrite(PIN_LED3, LOW);
          digitalWrite(PIN_LED4, LOW);
        }
      }
      if(digitalRead(PIN_LEDLLAMANDO) == HIGH && (millis() - tLlamada >= llamando)){
        digitalWrite(PIN_LEDLLAMANDO, LOW);
        tLlamada = millis();
        estado = REPOSO;
      } else {
        if(estadoInt2 == CAMBIO_ACTIVO2){
          actBaja = millis();
          actLlamadaAnterior = actLlamada;
          estado = ENTRANTE;
          tLlamada = millis();
          Saldo -= 10;
        }
      }
      if(estadoInt == CAMBIO_REPOSO){
        digitalWrite(PIN_LEDLLAMANDO, LOW);
        estado = REPOSO;
      }
      break;

    case ENTRANTE:
      digitalWrite(PIN_LEDENTRANTE, HIGH);
      digitalWrite(PIN_LEDLLAMANDO, LOW);
      if(actLlamadaAnterior == true && actLlamada == false) actBaja = millis();
      actLlamadaAnterior = actLlamada;

      if(estadoProto == PROTO_COMUNICACION){
        if(Serial.available() > 0 && envioTerminado){
          char c = Serial.read();
          if(c != '\n' && c != '\r'){
            char msg[2];
            msg[0] = c;
            msg[1] = '\0';
            iniciarEnvio(msg);
          }
        }
      }

      if((estadoInt == CAMBIO_REPOSO) || (estadoInt2 == CAMBIO_REPOSO2)){
        estado = FIN_LLAMADA;
        tFinLlamada = millis();
        costeMostrado = false;
        digitalWrite(PIN_LEDENTRANTE, LOW);
      } else if(millis() - actBaja >= llamando){
        estado = REPOSO;
        Serial.println(costeTotal);
      } else {
        digitalWrite(PIN_LED1, LOW);
        digitalWrite(PIN_LED2, LOW);
        digitalWrite(PIN_LED3, LOW);
        digitalWrite(PIN_LED4, LOW);
      }
      break;

    case ME_LLAMAN:
      frecuencia_led(actBaja, llamando);
      if(estadoInt2 == CAMBIO_REPOSO2){
        digitalWrite(PIN_LEDASCENDENTE, LOW);
        resetFrecuencia = true;
        estado = REPOSO;
      } else if(estadoInt == CAMBIO_ACTIVO){
        resetFrecuencia = true;
        digitalWrite(PIN_LEDASCENDENTE, HIGH);
        actBaja = millis();
        actLlamadaAnterior = actLlamada;
        tLlamada = millis();
        estado = ENTRANTE;
      } else if(millis() - actBaja >= llamando){
        digitalWrite(PIN_LEDASCENDENTE, LOW);
        estado = REPOSO;
      }
      digitalWrite(PIN_LED1, LOW);
      digitalWrite(PIN_LED2, LOW);
      digitalWrite(PIN_LED3, LOW);
      digitalWrite(PIN_LED4, LOW);
      break;

    case FIN_LLAMADA:
      if(!costeMostrado){
        Serial.print("Coste: ");
        Serial.println(costeTotal);
        costeMostrado = true;
      }
      digitalWrite(PIN_LEDENTRANTE, LOW);
      if(protocoloActivo){
        detenerTimer();
        digitalWrite(PIN_CS, HIGH);
        pinMode(PIN_CS, INPUT_PULLUP);
        pinMode(PIN_CLK, INPUT);
        Emisor = false;
        Receptor = false;
        protocoloActivo = false;
        estadoProto = PROTO_ESPERA;
      }
      for(int i = 0; i < 9; i++) listaValores[i] = listaRellamada[i];
      indice = indiceRellamada;
      estado = REPOSO;
      break;

    case RECARGAR_SALDO:
      Saldo += 10;
      Serial.println("saldo: ");
      Serial.println(Saldo);
      for(int i = 0; i < 9; i++) listaValores[i] = 0;
      indice = 0;
      estado = REPOSO;
      break;
  }
}

void mostrarNumero(int nLocal){
  digitalWrite(PIN_LED1, nLocal & 0b0001);
  digitalWrite(PIN_LED2, nLocal & 0b0010);
  digitalWrite(PIN_LED3, nLocal & 0b0100);
  digitalWrite(PIN_LED4, nLocal & 0b1000);
}

void frecuencia_led(unsigned long inicio, unsigned long duracionMaxima){
  static unsigned long tParpadeoAnterior = 0;
  static bool estadoLedAscendente = LOW;
  unsigned long transcurrido = millis() - inicio;
  if(transcurrido >= duracionMaxima){
    digitalWrite(PIN_LEDASCENDENTE, LOW);
    return;
  }
  int intervalo = mapeo(transcurrido, 0, duracionMaxima, 500, 50);
  if(millis() - tParpadeoAnterior >= intervalo){
    tParpadeoAnterior = millis();
    estadoLedAscendente = !estadoLedAscendente;
    digitalWrite(PIN_LEDASCENDENTE, estadoLedAscendente);
  }
}

estadosInt gestionInt(estadosInt estadoanterior, bool lecturaActual){
  if(estadoanterior == ACTIVADO || estadoanterior == CAMBIO_ACTIVO)
    if(lecturaActual == 0) return CAMBIO_REPOSO;
    else return ACTIVADO;
  else if(lecturaActual == 1) return CAMBIO_ACTIVO;
  else return INT_REPOSO;
}

estadosInt2 gestionInt2(estadosInt2 estadoanterior2, bool lecturaActual2){
  if(estadoanterior2 == ACTIVADO2 || estadoanterior2 == CAMBIO_ACTIVO2)
    if(lecturaActual2 == 0) return CAMBIO_REPOSO2;
    else return ACTIVADO2;
  else if(lecturaActual2 == 1) return CAMBIO_ACTIVO2;
  else return INT_REPOSO2;
}

float mapeoSimple(float valor2, float rangoEntrada, float rangoSalida){
  return valor2 / rangoEntrada * rangoSalida;
}

float mapeo(float valor, float entMin, float entMax, float salMin, float salMax){
  return salMin + (valor - entMin) * (salMax - salMin) / (entMax - entMin);
}

bool actividad(int valor, int centro, int histeresis, bool estadoAnteriorAct){
  int limiteSup = centro + histeresis;
  int limiteInf = centro - histeresis;
  if(valor >= limiteSup) return 1;
  else if(valor <= limiteInf) return 0;
}

EstadosBoton gestionBoton(EstadosBoton estadoAnteriorPuls, bool lecturaActualPuls){
  if(estadoAnteriorPuls == PULSADO || estadoAnteriorPuls == PULS_CAMBIO)
    if(lecturaActualPuls == 0) return PULSADO;
    else return SUELTO_CAMBIO;
  else if(lecturaActualPuls == 0) return PULS_CAMBIO;
  else return SUELTO;
}

void iniciarEnvio(const char* mensaje){
  int i = 0;
  while(mensaje[i] != '\0' && i < 19){
    Envio[i] = mensaje[i];
    i++;
  }
  Envio[i] = '\n';
  Envio[i+1] = '\0';
  bytesAEnviar = i + 1;
  byteActual = 0;
  bitActual = 7;
  envioTerminado = false;

  int b = (Envio[0] >> 7) & 0x01;
  digitalWrite(PIN_TX, b);

  if(Emisor){
    CLKestado = LOW;
    digitalWrite(PIN_CLK, LOW);
    TIMSK1 |= (1 << OCIE1A);
  }
}

void detenerTimer(){
  TIMSK1 &= ~(1 << OCIE1A);
  digitalWrite(PIN_CLK, LOW);
  CLKestado = LOW;
  envioTerminado = true;
}