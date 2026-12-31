#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include "../../CYDTicker/investment_math.h"
#include "../../CYDTicker/persistent_store.h"
#include <atomic>
#include <cassert>
#include <cstdio>
#include <memory>
#include <map>

void convertToJson(const Money& m,JsonVariant json){json.set((double)m);}
void convertFromJson(JsonVariantConst json,String& s){s=json.as<const char*>();}
WebServer server;
struct SerialMock {void println(const char*){}} Serial;
int dataMutex=0,prefsMutex=0;constexpr int portMAX_DELAY=0;
constexpr int MIN_REFRESH=10,DEFAULT_REFRESH=60;
template<class T>T constrain(T value,T minimum,T maximum){return std::min(maximum,std::max(minimum,value));}
struct PreferencesMock {
  void begin(const char*,bool){}void end(){}
  bool isKey(const char*){return false;}
  String getString(const char*,const char* fallback){return fallback;}
  int getInt(const char*,int fallback){return fallback;}
  float getFloat(const char*,float fallback){return fallback;}
  bool getBool(const char*,bool fallback){return fallback;}
} prefs;
void xSemaphoreTake(int,int){}void xSemaphoreGive(int){}
void sendMutationResult(bool ok,const String& error,const char* = "/"){
  JsonDocument doc;doc["ok"]=ok;if(!ok)doc["error"]=error;String data;serializeJson(doc,data);server.send(ok?200:400,"application/json",data);
}
time_t parseDateYMD(const String& date){return parseCalendarDate(date.c_str());}
#include "mutations-under-test.h"
unsigned long clockMs=1;
unsigned long millis(){return clockMs;}
uint32_t esp_random(){static uint32_t next=123456789;return ++next;}
