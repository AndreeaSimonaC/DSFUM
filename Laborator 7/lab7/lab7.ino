int MOSI_pin = 11;
int SlaveSelect_pin = 10;
int Clock_pin = 13;

byte max7219_reg_noop = 0x00;
byte max7219_reg_digit0 = 0x01;
byte max7219_reg_digit1 = 0x02;
byte max7219_reg_digit2 = 0x03;
byte max7219_reg_digit3 = 0x04;
byte max7219_reg_digit4 = 0x05;
byte max7219_reg_digit5 = 0x06;
byte max7219_reg_digit6 = 0x07;
byte max7219_reg_digit7 = 0x08;
byte max7219_reg_decodeMode = 0x09;
byte max7219_reg_intensity = 0x0a;
byte max7219_reg_scanLimit = 0x0b;
byte max7219_reg_shutdown = 0x0c;
byte max7219_reg_displayTest = 0x0f;

void putByte(byte data) {
  for (int i = 7; i >= 0; i--) {
    digitalWrite(Clock_pin, LOW);
    digitalWrite(MOSI_pin, data & (0x01 << i));
    digitalWrite(Clock_pin, HIGH);
  }
}

//void toMax( byte reg, byte col) {
//  digitalWrite(SlaveSelect_pin, LOW);
//  putByte(reg);
//  putByte(col);
//  digitalWrite(SlaveSelect_pin,HIGH);
//}

void toMax_2matrici(byte reg, byte date_matrice_1, byte date_matrice_2) {
  digitalWrite(SlaveSelect_pin, LOW);

  putByte(reg);
  putByte(date_matrice_2);

  putByte(reg);
  putByte(date_matrice_1);

  digitalWrite(SlaveSelect_pin, HIGH);
}

void setAll(byte reg, byte value) {
  toMax_2matrici(reg, value, value);
}

void setup() {

  pinMode(MOSI_pin, OUTPUT);
  pinMode(Clock_pin, OUTPUT);
  pinMode(SlaveSelect_pin, OUTPUT);
  digitalWrite(Clock_pin, HIGH);

  //toMax(max7219_reg_scanLimit, 0x07);
  //toMax(max7219_reg_decodeMode, 0x00);
  //toMax(max7219_reg_shutdown, 0x01);
  //toMax(max7219_reg_displayTest, 0x00);
  //for (int i=1; i<=8; i++) {
  //toMax(i,0);
  //}
  //toMax(max7219_reg_intensity, 0x00);

  setAll(max7219_reg_scanLimit, 0x07);
  setAll(max7219_reg_decodeMode, 0x00);
  setAll(max7219_reg_shutdown, 0x01);
  setAll(max7219_reg_displayTest, 0x00);

  for (int i = 1; i <= 8; i++) {
    setAll(i, 0);
  }
  setAll(max7219_reg_intensity, 0x04);
}

void loop() {
  toMax_2matrici(max7219_reg_digit0, B11111111, B11111111);
  toMax_2matrici(max7219_reg_digit7, B11111111, B11111111);
  for (int pozitie = 0; pozitie <= 13; pozitie++) {
    byte date_m1 = 0;
    byte date_m2 = 0;
    date_m1 = B00000001;
    date_m2 = B10000000;
    if (pozitie < 7) {
      date_m1 = date_m1 | (1 << (pozitie + 1));
    } else {
      date_m2 = date_m2 | (1 << (pozitie - 7));
    }
    for (int rand = 2; rand <= 7; rand++) {
      toMax_2matrici(rand, date_m1, date_m2);
    }
    delay(100);
  }

  for (int pozitie = 12; pozitie >= 1; pozitie--) {
    byte date_m1 = B00000001;
    byte date_m2 = B10000000;

    if (pozitie < 7) {
      date_m1 = date_m1 | (1 << (pozitie + 1));
    } else {
      date_m2 = date_m2 | (1 << (pozitie - 7));
    }

    for (int rand = 2; rand <= 7; rand++) {
      toMax_2matrici(rand, date_m1, date_m2);
    }
    delay(100);
  }

  //toMax(1,B11011011);
  //toMax(2,B11011011);
  //toMax(3,B11010011);
  //toMax(4,B11001111);
  //toMax(5,B11011111);
  //toMax(6,B10000011);
  //toMax(7,B01111111);
  //toMax(8,B11111111);

  //int dir=1, k=0;
  //for(;;)s
  //{
  //k+=dir;
  //if ((k==7)||(k==0)) dir*=-1;
  //toMax(max7219_reg_intensity, k);
  //delay(100);
  //}
}