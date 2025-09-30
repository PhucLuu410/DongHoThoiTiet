#include <SPI.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <Arduino_JSON.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <XPT2046_Touchscreen.h>
#include <SPI.h>
#include "RTClib.h"
#include "Image.h"
#include <EEPROM.h>
//------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
#define EEPROM_SIZE 512
#define TFT_CS 15
#define TFT_DC 2
#define TFT_RST 4
#define TOUCH_CS 5
#define TOUCH_CLK 26
#define TOUCH_MISO 25
#define TOUCH_MOSI 27
//------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
const char* ssid = "TQC";
const char* password = "vnta2016@";
//------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
String openWeatherMapApiKey = "16b8d84197cbfb6b8d7a625f319179a1";
String lat = "10.79";
String lon = "106.66";
String jsonBuffer;
//------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
SPIClass touchSPI(HSPI);
XPT2046_Touchscreen ts(TOUCH_CS);
RTC_DS1307 rtc;
Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS, TFT_DC, TFT_RST);
//------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
char daysOfTheWeek[7][12] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
extern const uint16_t BackGround[76816];
extern const uint16_t Day_Icon[2528];
extern const uint16_t Night_Icon[2528];
extern const uint16_t BrokenClouds[2528];
extern const uint16_t ClearSky[2528];
extern const uint16_t FewCloud[2528];
extern const uint16_t Mist[2528];
extern const uint16_t Rain[2528];
extern const uint16_t ScatteredClouds[2528];
extern const uint16_t ShowerRain[2528];
extern const uint16_t Snow[2528];
extern const uint16_t Thunderstorm[2528];
extern const uint16_t DownArrow[5056];
extern const uint16_t UpArrow[5056];
extern const uint16_t Exit[416];
extern const uint16_t SaveTime[416];
extern const uint16_t Next[416];
extern const uint16_t KeyPad[14416];
int ClockCurrentTime = 0, ClockLastTime = 0;
int WeatherCurrentTime = 0, WeatherLastTime = 0;
int Temperature, Humidity, WindSpeed, Pressure;
String Weather;
uint8_t Day_State = 0;
int px, py, TouchFlag = 0;
unsigned long touchStartTime = 0;
bool inSetTimeMode = false;
int setHour, setMinute, setSecond;
int year, month, day, hour, minute, second;
int ScreenFlag = 0;
int DayFlag = 0;
String KeyPadString = "";
//------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  tft.begin();
  EEPROM.begin(EEPROM_SIZE);
  tft.setRotation(1);
  touchSPI.begin(TOUCH_CLK, TOUCH_MISO, TOUCH_MOSI, TOUCH_CS);
  ts.begin(touchSPI);
  tft.fillScreen(ILI9341_WHITE);
  if (!rtc.begin()) {
    tft.setTextColor(ILI9341_YELLOW);
    tft.setTextSize(3);
    tft.setCursor(10, 10);
    tft.print("Cannot Connect to RTC!!!!!");
  }
  ReadEEPROM2DS1307();
  for (int i = 0; i < 3; i++) {
    tft.drawLine(0, 80 + i, 320, 80 + i, ILI9341_ORANGE);
    tft.drawLine(0, 160 + i, 320, 160 + i, ILI9341_ORANGE);
    tft.drawLine(130 + i, 0, 130 + i, 80, ILI9341_ORANGE);
  }
  tft.fillRect(0, 0, 130, 80, ILI9341_LIGHTGREY);
}
void loop() {

  checkTouchArea();
  if (ScreenFlag == 0) {
    DateUpdate();
    WeatherUpdate();
  }
}
//------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
String httpGETRequest(const char* serverName) {
  WiFiClient client;
  HTTPClient http;
  http.begin(client, serverName);
  int httpResponseCode = http.GET();
  String payload = "{}";
  if (httpResponseCode > 0) {
    payload = http.getString();
  } else {
  }
  http.end();
  return payload;
}
//--------------------------------------
void DateUpdate() {
  ClockCurrentTime = millis();
  DateTime now = rtc.now();
  
  if ((ClockCurrentTime - ClockLastTime) > 1000) {
    // In thứ
    tft.setTextSize(2);
    tft.fillRect(15, 30, 110, 20, ILI9341_LIGHTGREY);
    tft.setTextColor(ILI9341_RED, ILI9341_LIGHTGREY);
    tft.setCursor(15, 30);
    tft.print(daysOfTheWeek[now.dayOfTheWeek()]);


    // In ngày tháng năm
    tft.setTextSize(2);
    tft.fillRect(145, 15, 160, 20, ILI9341_WHITE);  // xóa vùng cũ
    tft.setTextColor(ILI9341_OLIVE, ILI9341_WHITE);
    tft.setCursor(145, 15);
    tft.print(now.day(), DEC);
    tft.print("/");
    tft.print(now.month(), DEC);
    tft.print("/");
    tft.print(now.year(), DEC);


    // In giờ phút giây
    // Giờ và phút
    tft.fillRect(145, 50, 70, 20, ILI9341_WHITE);
    tft.setTextSize(2);
    tft.setTextColor(ILI9341_OLIVE, ILI9341_WHITE);
    tft.setCursor(145, 50);
    tft.print(now.hour(), DEC);
    tft.print(":");
    tft.print(now.minute(), DEC);
    tft.print(":");


    // Giây
    tft.fillRect(220, 50, 50, 20, ILI9341_WHITE);
    tft.print(now.second(), DEC);


    // Icon ngày và đêm
    tft.fillRect(260, 15, 50, 50, ILI9341_WHITE);
    Day_State = now.hour();
    if (Day_State >= 7 && Day_State < 18) {
      tft.drawRGBBitmap(260, 15, Day_Icon, 50, 50);
    } else {
      tft.drawRGBBitmap(260, 15, Night_Icon, 50, 50);
    }
    ClockLastTime = ClockCurrentTime;
  }
  EEPROM.write(0,now.second());
  EEPROM.write(1,now.minute());
  EEPROM.write(2,now.hour());
  EEPROM.write(3,now.day());
  EEPROM.write(4,now.month());
  EEPROM.write(6,now.year());
  EEPROM.commit();
}
//--------------------------------------
void WeatherUpdate() {
  WeatherCurrentTime = millis();
  if (WeatherCurrentTime - WeatherLastTime > 500) {
    String serverPath = "http://api.openweathermap.org/data/2.5/weather?lat=" + lat + "&lon=" + lon + "&units=metric&appid=" + openWeatherMapApiKey;
    jsonBuffer = httpGETRequest(serverPath.c_str());
    JSONVar myObject = JSON.parse(jsonBuffer);

    Temperature = myObject["main"]["temp"];
    Humidity = myObject["main"]["humidity"];
    WindSpeed = myObject["wind"]["speed"];
    Pressure = myObject["main"]["pressure"];
    Weather = String(myObject["weather"][0]["description"]);

    tft.setTextSize(2);

    // TEMP
    tft.fillRect(15, 100, 130, 20, ILI9341_WHITE);
    tft.setTextColor(ILI9341_OLIVE, ILI9341_WHITE);
    tft.setCursor(15, 100);
    tft.print("TEMP: ");
    tft.print(Temperature);
    tft.print(" 'C");

    // HUMI
    tft.fillRect(15, 130, 130, 20, ILI9341_WHITE);
    tft.setCursor(15, 130);
    tft.print("HUMI: ");
    tft.print(Humidity);
    tft.print(" %");

    // WIND
    tft.fillRect(160, 100, 150, 20, ILI9341_WHITE);
    tft.setCursor(160, 100);
    tft.print("WIND: ");
    tft.print(WindSpeed);
    tft.print(" m/s");

    // PRES
    tft.fillRect(160, 130, 150, 20, ILI9341_WHITE);
    tft.setCursor(160, 130);
    tft.print("PRES: ");
    tft.print(Pressure);
    tft.print(" Pa");


    // WEATHER ICON + TEXT
    tft.fillRect(260, 180, 50, 50, ILI9341_WHITE);  // clear icon zone
    tft.fillRect(15, 190, 230, 20, ILI9341_WHITE);  // clear text zone
    tft.setTextColor(ILI9341_DARKCYAN, ILI9341_WHITE);
    tft.setTextSize(2);
    tft.setCursor(15, 190);
    if (Weather == "broken clouds") {
      tft.print("MAY TAN");
      tft.drawRGBBitmap(260, 180, BrokenClouds, 50, 50);
    } else if (Weather == "clear sky") {
      tft.print("QUANG DANG");
      tft.drawRGBBitmap(260, 180, ClearSky, 50, 50);
    } else if (Weather == "few clouds") {  // sửa lại: clouds
      tft.print("IT MAY");
      tft.drawRGBBitmap(260, 180, FewCloud, 50, 50);
    } else if (Weather == "mist") {
      tft.print("AM U");
      tft.drawRGBBitmap(260, 180, Mist, 50, 50);
    } else if (Weather == "light rain") {
      tft.print("MUA NHO");
      tft.drawRGBBitmap(260, 180, Rain, 50, 50);
    } else if (Weather == "scattered clouds") {
      tft.print("MAY THUA");
      tft.drawRGBBitmap(260, 180, ScatteredClouds, 50, 50);
    } else if (Weather == "thunderstorm with light rain") {
      tft.print("MUA NHO + SET");
      tft.drawRGBBitmap(260, 180, ShowerRain, 50, 50);
    } else if (Weather == "thunderstorm with rain") {
      tft.print("MUA + SET");
      tft.drawRGBBitmap(260, 180, ShowerRain, 50, 50);
    } else if (Weather == "thunderstorm") {
      tft.print("SAM SET");
      tft.drawRGBBitmap(260, 180, Thunderstorm, 50, 50);
    } else if (Weather == "overcast clouds") {
      tft.print("AM U");
      tft.drawRGBBitmap(260, 180, Mist, 50, 50);
    } else if (Weather == "moderate rain") {
      tft.print("MUA VUA");
      tft.drawRGBBitmap(260, 180, Rain, 50, 50);
    } else {
      tft.print("UNKNOWN");
    }
    WeatherLastTime = WeatherCurrentTime;
  }
}
//--------------------------------------
void checkTouchArea() {
  while (ts.touched()) {
    TS_Point p = ts.getPoint();
    int x = p.x;
    int y = p.y;

    if (ScreenFlag == 0) {
      if (x >= 400 && x <= 2200 && y >= 2800 && y <= 3500) {
        tft.fillRect(133, 0, 187, 80, ILI9341_LIGHTGREY);
        delay(300);
        ScreenFlag = 1;
        tft.fillScreen(ILI9341_WHITE);
        openSetTimeScreen();
      }
    }

    else if (ScreenFlag == 1) {
      // HOUR UP
      if (x >= 3100 && x <= 3400 && y >= 1600 && y <= 1900) {
        tft.fillRect(50, 85, 35, 35, ILI9341_WHITE);
        hour = (hour + 1) % 24;
        showTimeValue();
        delay(50);
      }
      // HOUR DOWN
      if (x >= 3100 && x <= 3400 && y >= 700 && y <= 1000) {
        tft.fillRect(50, 85, 35, 35, ILI9341_WHITE);
        hour = (hour - 1 + 24) % 24;
        showTimeValue();
        delay(50);
      }

      // MINUTE UP
      if (x >= 2100 && x <= 2400 && y >= 1600 && y <= 1900) {
        tft.fillRect(133, 85, 35, 35, ILI9341_WHITE);
        minute = (minute + 1) % 60;
        showTimeValue();
        delay(50);
      }
      // MINUTE DOWN
      if (x >= 2100 && x <= 2400 && y >= 700 && y <= 1000) {
        tft.fillRect(133, 85, 35, 35, ILI9341_WHITE);
        minute = (minute - 1 + 60) % 60;
        showTimeValue();
        delay(50);
      }

      // SECOND UP
      if (x >= 1100 && x <= 1400 && y >= 1600 && y <= 1900) {
        tft.fillRect(220, 85, 35, 35, ILI9341_WHITE);
        second = (second + 1) % 60;
        showTimeValue();
        delay(50);
      }
      // SECOND DOWN
      if (x >= 1100 && x <= 1400 && y >= 700 && y <= 1000) {
        tft.fillRect(220, 85, 35, 35, ILI9341_WHITE);
        second = (second - 1 + 60) % 60;
        showTimeValue();
        delay(50);
      }

      // Nút lưu
      if (x >= 400 && x <= 700 && y >= 2800 && y <= 3100) {
        EEPROM.write(0, second);
        EEPROM.write(1, minute);
        EEPROM.write(2, hour);
        EEPROM.commit();
        setRTCDateTime(year, month, day, hour, minute, second);
        while (ts.touched())
          ;
      }

      // Nút thoát
      if (x >= 400 && x <= 700 && y >= 3400 && y <= 3700) {
        ScreenFlag = 0;
        tft.fillScreen(ILI9341_WHITE);
        for (int i = 0; i < 3; i++) {
          tft.drawLine(0, 80 + i, 320, 80 + i, ILI9341_ORANGE);
          tft.drawLine(0, 160 + i, 320, 160 + i, ILI9341_ORANGE);
          tft.drawLine(130 + i, 0, 130 + i, 80, ILI9341_ORANGE);
        }
        tft.fillRect(0, 0, 130, 80, ILI9341_LIGHTGREY);
        while (ts.touched())
          ;
      }

      // Nút Chỉnh thứ ngày tháng năm
      if (x >= 400 && x <= 700 && y >= 2200 && y <= 2500) {
        ScreenFlag = 2;
        tft.fillScreen(ILI9341_WHITE);
        openSetDayScreen();
        while (ts.touched())
          ;
      }

    }
    else if (ScreenFlag == 2) {
      ReadKeyPad(x, y);
      if (DayFlag == 0) {
        tft.setTextSize(3);
        tft.setTextColor(ILI9341_RED);
        tft.setCursor(40, 50);
        tft.print("DAY: ");
      }
      if (DayFlag == 1) {
        tft.setTextSize(3);
        tft.setTextColor(ILI9341_RED);
        tft.setCursor(40, 50);
        tft.print("MONTH: ");
      }
      if (DayFlag == 2) {
        tft.setTextSize(3);
        tft.setTextColor(ILI9341_RED);
        tft.setCursor(40, 50);
        tft.print("YEAR: ");
      }

      // Nut thoat
      if (x >= 400 && x <= 700 && y >= 3400 && y <= 3700) {
        while (ts.touched())
          ;
        ScreenFlag = 0;
        KeyPadString = "";
        tft.fillScreen(ILI9341_WHITE);
        for (int i = 0; i < 3; i++) {
          tft.drawLine(0, 80 + i, 320, 80 + i, ILI9341_ORANGE);
          tft.drawLine(0, 160 + i, 320, 160 + i, ILI9341_ORANGE);
          tft.drawLine(130 + i, 0, 130 + i, 80, ILI9341_ORANGE);
        }
        tft.fillRect(0, 0, 130, 80, ILI9341_LIGHTGREY);
      }

      //Nut luu
      if (x >= 400 && x <= 700 && y >= 2800 && y <= 3100) {

        EEPROM.write(3, day);
        EEPROM.write(4, month);
        EEPROM.write(5, year);
        EEPROM.commit();
        setRTCDateTime(year, month, day, hour, minute, second);
        while (ts.touched())
          ;
      }
    }
  }
}
//--------------------------------------
void openSetTimeScreen() {
  tft.setTextSize(3);
  tft.setTextColor(ILI9341_RED);
  tft.setCursor(90, 10);
  tft.print("SET TIME");

  tft.setTextSize(3);
  tft.setTextColor(ILI9341_BLUE);
  tft.setCursor(20, 50);
  tft.print("HOUR:");
  tft.setCursor(128, 50);
  tft.print("MIN:");
  tft.setCursor(215, 50);
  tft.print("SEC:");

  tft.setTextSize(3);
  tft.setTextColor(ILI9341_BLUE);
  tft.setCursor(50, 85);
  tft.print(hour);
  tft.setCursor(133, 85);
  tft.print(minute);
  tft.setCursor(220, 85);
  tft.print(second);



  tft.drawRGBBitmap(35, 120, UpArrow, 50, 50);
  tft.drawRGBBitmap(35, 180, DownArrow, 50, 50);

  tft.drawRGBBitmap(118, 120, UpArrow, 50, 50);
  tft.drawRGBBitmap(118, 180, DownArrow, 50, 50);

  tft.drawRGBBitmap(201, 120, UpArrow, 50, 50);
  tft.drawRGBBitmap(201, 180, DownArrow, 50, 50);

  tft.drawRGBBitmap(295, 10, Exit, 20, 20);
  tft.drawRGBBitmap(295, 50, SaveTime, 20, 20);
  tft.drawRGBBitmap(295, 90, Next, 20, 20);

  checkTouchArea();
}
//--------------------------------------
void openSetDayScreen() {
  tft.setTextSize(3);
  tft.setTextColor(ILI9341_RED);
  tft.setCursor(95, 10);
  tft.print("SET DAY");
  tft.setTextColor(ILI9341_GREEN);


  tft.drawRGBBitmap(295, 10, Exit, 20, 20);
  tft.drawRGBBitmap(295, 50, SaveTime, 20, 20);
  tft.drawRGBBitmap(295, 90, Next, 20, 20);

  tft.fillRect(40, 100, 60, 30, ILI9341_LIGHTGREY);
  tft.fillRect(120, 100, 60, 30, ILI9341_LIGHTGREY);
  tft.fillRect(200, 100, 60, 30, ILI9341_LIGHTGREY);
  tft.fillRect(40, 150, 60, 30, ILI9341_LIGHTGREY);
  tft.fillRect(120, 150, 60, 30, ILI9341_LIGHTGREY);
  tft.fillRect(200, 150, 60, 30, ILI9341_LIGHTGREY);
  tft.fillRect(40, 200, 60, 30, ILI9341_LIGHTGREY);
  tft.fillRect(120, 200, 60, 30, ILI9341_LIGHTGREY);
  tft.fillRect(200, 200, 60, 30, ILI9341_LIGHTGREY);
  tft.fillRect(280, 120, 30, 30, ILI9341_LIGHTGREY);
  tft.fillRect(280, 170, 30, 30, ILI9341_LIGHTGREY);

  tft.setCursor(65, 105);
  tft.print("1");
  tft.setCursor(145, 105);
  tft.print("2");
  tft.setCursor(225, 105);
  tft.print("3");
  tft.setCursor(65, 155);
  tft.print("4");
  tft.setCursor(145, 155);
  tft.print("5");
  tft.setCursor(225, 155);
  tft.print("6");
  tft.setCursor(65, 205);
  tft.print("7");
  tft.setCursor(145, 205);
  tft.print("8");
  tft.setCursor(225, 205);
  tft.print("9");

  tft.setTextSize(2);
  tft.setCursor(290, 125);
  tft.print("X");
  tft.setCursor(285, 180);
  tft.print("->");
  checkTouchArea();
}
//--------------------------------------
void setRTCDateTime(int year, int month, int day, int hour, int minute, int second) {
  rtc.adjust(DateTime(year, month, day, hour, minute, second));
}
//--------------------------------------
void showTimeValue() {
  tft.setTextSize(3);
  tft.setTextColor(ILI9341_BLUE, ILI9341_WHITE);
  tft.setCursor(50, 85);
  tft.print(hour);
  tft.setCursor(133, 85);
  tft.print(minute);
  tft.setCursor(220, 85);
  tft.print(second);
}
//--------------------------------------
void showDayValue() {
  tft.fillRect(85, 55, 150, 30, ILI9341_WHITE);  // Xóa nội dung cũ
  tft.setTextSize(3);
  tft.setTextColor(ILI9341_BLUE);
  tft.setCursor(150, 50);
  tft.print(KeyPadString);
}
//--------------------------------------
void ReadKeyPad(int x, int y) {

  while (ts.touched()) {
    // 1 2 3
    if (x >= 2800 && x <= 3200 && y >= 1900 && y <= 2300) {
      tft.fillRect(40, 100, 60, 30, ILI9341_DARKGREY);
      delay(100);
      while (ts.touched())
        ;
      KeyPadString += "1";
      showDayValue();
      openSetDayScreen();
    }
    if (x >= 2000 && x <= 2400 && y >= 1900 && y <= 2300) {
      tft.fillRect(120, 100, 60, 30, ILI9341_DARKGREY);
      delay(100);
      while (ts.touched())
        ;
      KeyPadString += "2";
      showDayValue();
      openSetDayScreen();
    }
    if (x >= 1200 && x <= 1600 && y >= 1900 && y <= 2300) {
      tft.fillRect(200, 100, 60, 30, ILI9341_DARKGREY);
      delay(100);
      while (ts.touched())
        ;
      KeyPadString += "3";
      showDayValue();
      openSetDayScreen();
    }

    // 4 5 6
    if (x >= 2800 && x <= 3200 && y >= 1200 && y <= 1600) {
      tft.fillRect(40, 150, 60, 30, ILI9341_DARKGREY);
      delay(100);
      while (ts.touched())
        ;
      KeyPadString += "4";
      showDayValue();
      openSetDayScreen();
    }
    if (x >= 2000 && x <= 2400 && y >= 1200 && y <= 1600) {
      tft.fillRect(120, 150, 60, 30, ILI9341_DARKGREY);
      delay(100);
      while (ts.touched())
        ;
      KeyPadString += "5";
      showDayValue();
      openSetDayScreen();
    }
    if (x >= 1200 && x <= 1600 && y >= 1200 && y <= 1600) {
      tft.fillRect(200, 150, 60, 30, ILI9341_DARKGREY);
      delay(100);
      while (ts.touched())
        ;
      KeyPadString += "6";
      showDayValue();
      openSetDayScreen();
    }


    // 7 8 9
    if (x >= 2800 && x <= 3200 && y >= 500 && y <= 900) {
      tft.fillRect(40, 200, 60, 30, ILI9341_DARKGREY);
      delay(100);
      while (ts.touched())
        ;
      KeyPadString += "7";
      showDayValue();
      openSetDayScreen();
    }
    if (x >= 2000 && x <= 2400 && y >= 500 && y <= 900) {
      tft.fillRect(120, 200, 60, 30, ILI9341_DARKGREY);
      delay(100);
      while (ts.touched())
        ;
      KeyPadString += "8";
      showDayValue();
      openSetDayScreen();
    }
    if (x >= 1200 && x <= 1600 && y >= 500 && y <= 900) {
      tft.fillRect(200, 200, 60, 30, ILI9341_DARKGREY);
      delay(100);
      while (ts.touched())
        ;
      KeyPadString += "9";
      showDayValue();
      openSetDayScreen();
    }
    if (x >= 700 && x <= 900 && y >= 1600 && y <= 1900) {
      tft.fillRect(280, 120, 30, 30, ILI9341_LIGHTGREY);
      tft.fillRect(30, 40, 180, 40, ILI9341_WHITE);
      delay(50);
      while (ts.touched())
        ;
      KeyPadString = "";
      showDayValue();
      openSetDayScreen();
    }


    if (x >= 700 && x <= 900 && y >= 900 && y <= 1200) {
      tft.fillRect(280, 170, 30, 30, ILI9341_LIGHTGREY);
      tft.fillRect(30, 40, 160, 40, ILI9341_WHITE);
      delay(50);
      while (ts.touched())
        ;
      int value = KeyPadString.toInt();
      if (DayFlag == 0) {
        day = value;
      } else if (DayFlag == 1) {
        month = value;
      } else if (DayFlag == 2) {
        year = value;
      }
      openSetDayScreen();
      DayFlag = (DayFlag + 1) % 3;
      KeyPadString = "";
    }
  }
}
//--------------------------------------
void ReadEEPROM2DS1307() {
  second = EEPROM.read(0);
  minute = EEPROM.read(1);
  hour = EEPROM.read(2);
  day = EEPROM.read(3);
  month = EEPROM.read(4);
  year = EEPROM.read(5);
  setRTCDateTime(year, month, day, hour, minute, second);
}
