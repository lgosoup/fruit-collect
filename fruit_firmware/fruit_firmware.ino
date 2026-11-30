/*
 * 감귤 비파괴 당도 추정 장치 - 측정 펌웨어
 *
 * 보드  : Arduino Nano
 * 센서  : SparkFun AS7265x (18채널, 410–940nm)
 * 광원  : 근적외선 LED 12개 (730, 765, 810, 860, 900, 940nm 각 2개)
 *         2N2222 트랜지스터 1개로 12개를 동시에 켜고 끈다 (D4 제어)
 *
 * 동작  : 시리얼 입력(Enter) 1회마다
 *         1) LED 끈 상태에서 18채널 측정 (주변광)
 *         2) LED 켠 상태에서 18채널 측정 (주변광 + LED 반사광)
 *         결과를 CSV 두 줄로 출력한다.
 *
 * 출력  : no,type,410,435,...,940
 *         1,OFF,값18개
 *         1,ON,값18개
 *         '#'으로 시작하는 줄은 안내문이다 (데이터 아님).
 *
 * LED와 센서 채널 대응
 *   730nm LED -> 730nm 채널
 *   765nm LED -> 760nm 채널 (센서에 765nm 채널이 없어 가장 가까운 채널)
 *   810nm LED -> 810nm 채널
 *   860nm LED -> 860nm 채널
 *   900nm LED -> 900nm 채널
 *   940nm LED -> 940nm 채널
 *   410–705nm 12개 채널: 대응하는 LED 없음 (빛 새어 들어옴·간섭 확인용)
 */

#include <Wire.h>
#include "SparkFun_AS7265X.h"

const int LED_CTRL_PIN = 4;   // 2N2222 베이스 제어선 (흰 선)
AS7265X sensor;

float offData[18];            // LED 끈 상태 측정값 (410 -> 940nm 순서)
float onData[18];             // LED 켠 상태 측정값 (410 -> 940nm 순서)
unsigned int measureNo = 0;   // 측정 번호 (부팅 후 1부터)

// 센서의 보정값(Calibrated) 18개를 파장 순서대로 배열에 저장
// 센서 내부 채널 이름(A–W)은 파장 순서와 다르므로 아래 순서를 바꾸지 않는다
void read18Channels(float targetArray[]) {
  targetArray[0]  = sensor.getCalibratedA(); // 410nm
  targetArray[1]  = sensor.getCalibratedB(); // 435nm
  targetArray[2]  = sensor.getCalibratedC(); // 460nm
  targetArray[3]  = sensor.getCalibratedD(); // 485nm
  targetArray[4]  = sensor.getCalibratedE(); // 510nm
  targetArray[5]  = sensor.getCalibratedF(); // 535nm
  targetArray[6]  = sensor.getCalibratedG(); // 560nm
  targetArray[7]  = sensor.getCalibratedH(); // 585nm
  targetArray[8]  = sensor.getCalibratedR(); // 610nm
  targetArray[9]  = sensor.getCalibratedI(); // 645nm
  targetArray[10] = sensor.getCalibratedS(); // 680nm
  targetArray[11] = sensor.getCalibratedJ(); // 705nm
  targetArray[12] = sensor.getCalibratedT(); // 730nm  <- 730nm LED
  targetArray[13] = sensor.getCalibratedU(); // 760nm  <- 765nm LED
  targetArray[14] = sensor.getCalibratedV(); // 810nm  <- 810nm LED
  targetArray[15] = sensor.getCalibratedW(); // 860nm  <- 860nm LED
  targetArray[16] = sensor.getCalibratedK(); // 900nm  <- 900nm LED
  targetArray[17] = sensor.getCalibratedL(); // 940nm  <- 940nm LED
}

// "번호,종류,값1,...,값18" 한 줄 출력
void printRow(const char* type, float data[]) {
  Serial.print(measureNo);
  Serial.print(",");
  Serial.print(type);
  for (int i = 0; i < 18; i++) {
    Serial.print(",");
    Serial.print(data[i], 2);
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(1000);        // 시리얼 연결 시 재부팅 직후 잡음이 지나가도록 대기
  Serial.println();   // 잡음 글자가 남아도 다음 출력은 새 줄에서 시작
  Wire.begin();

  pinMode(LED_CTRL_PIN, OUTPUT);
  digitalWrite(LED_CTRL_PIN, LOW);   // 부팅 시 LED 소등

  if (sensor.begin() == false) {
    Serial.println("# ERROR: AS7265x 센서를 찾을 수 없습니다. A4(SDA), A5(SCL), 3V3, GND 배선을 확인하세요.");
    while (1);
  }

  // 센서 보드 내장 LED(백색·IR·UV)와 상태 표시등을 모두 끈다 (외부 LED 12개만 사용)
  sensor.disableIndicator();
  sensor.disableBulb(AS7265x_LED_WHITE);
  sensor.disableBulb(AS7265x_LED_IR);
  sensor.disableBulb(AS7265x_LED_UV);

  // CSV 헤더 (열 이름 = 파장 nm)
  Serial.println("no,type,410,435,460,485,510,535,560,585,610,645,680,705,730,760,810,860,900,940");
  Serial.println("# READY: Enter를 누르면 1회 측정합니다. (OFF 줄, ON 줄 순서로 출력)");
}

void loop() {
  if (Serial.available() > 0) {
    // 줄바꿈 문자까지 모두 도착하도록 잠깐 기다린 뒤 입력 버퍼를 비운다
    // (기다리지 않으면 Enter 한 번에 측정이 두 번 실행됨)
    delay(20);
    while (Serial.available() > 0) {
      Serial.read();
    }

    measureNo++;

    // 1) LED 끈 상태 측정 (주변광)
    digitalWrite(LED_CTRL_PIN, LOW);
    delay(50);                         // LED 완전 소등 대기
    sensor.takeMeasurements();         // 18채널 동시 측정, 끝날 때까지 대기
    read18Channels(offData);

    // 2) LED 켠 상태 측정 (주변광 + LED 반사광)
    digitalWrite(LED_CTRL_PIN, HIGH);
    delay(100);                        // LED 밝기 안정화 대기
    sensor.takeMeasurements();
    digitalWrite(LED_CTRL_PIN, LOW);   // 측정 직후 소등 (결과는 센서에 저장되어 있음)
    read18Channels(onData);
    Serial.print("# raw810="); Serial.println(sensor.getV());

    // 3) 원값 출력 (차이 계산·음수 보정 없음. 계산은 엑셀이나 모델에서 한다)
    printRow("OFF", offData);
    printRow("ON", onData);
  }
}