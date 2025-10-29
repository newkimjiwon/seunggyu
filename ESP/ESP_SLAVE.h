#include <esp_now.h>
#include <WiFi.h>
#include <Preferences.h>

Preferences preferences;

// 수신 데이터 구조체
typedef struct struct_message {
  bool isRaining;
  bool isShocked;
} struct_message;

struct_message incomingData;

// TB6612FNG 모터 제어 핀
const int AIN1 = 13, AIN2 = 12, PWMA = 14;
const int BIN1 = 27, BIN2 = 26, PWMB = 25;
const int STBY = 32;

// 버튼 핀
const int BTN_OPEN = 33, BTN_STOP = 19, BTN_CLOSE = 18;

// 전류 센서 핀
const int ACS712_PIN = 35;

// 상태 관리용
#define CURRENT_THRESHOLD 200
#define WINDOW_STATUS_KEY "status"

enum WindowState { STATE_OPEN, STATE_CLOSED, STATE_MOVING };
WindowState windowState = STATE_OPEN;
bool autoCloseEnabled = true;

// 수신 콜백 함수
void OnDataRecv(const uint8_t *mac, const uint8_t *incoming, int len) {
  memcpy(&incomingData, incoming, sizeof(incomingData));
  Serial.printf("수신: 비=%d, 진동=%d\n", incomingData.isRaining, incomingData.isShocked);

  if (incomingData.isRaining && incomingData.isShocked && autoCloseEnabled && windowState != STATE_CLOSED) {
    Serial.println("비 감지 → 창문 자동 닫힘");
    driveMotor(1); // 닫기
  }
}

// 모터 제어 함수
void driveMotor(int dir) {
  digitalWrite(STBY, HIGH);
  if (dir == 1) { // 닫기
    digitalWrite(AIN1, HIGH); digitalWrite(AIN2, LOW);
    digitalWrite(BIN1, HIGH); digitalWrite(BIN2, LOW);
  } else if (dir == -1) { // 열기
    digitalWrite(AIN1, LOW); digitalWrite(AIN2, HIGH);
    digitalWrite(BIN1, LOW); digitalWrite(BIN2, HIGH);
  }
  analogWrite(PWMA, 200);
  analogWrite(PWMB, 200);
  windowState = STATE_MOVING;
}

void stopMotor() {
  digitalWrite(AIN1, LOW); digitalWrite(AIN2, LOW);
  digitalWrite(BIN1, LOW); digitalWrite(BIN2, LOW);
  analogWrite(PWMA, 0);
  analogWrite(PWMB, 0);
  windowState = STATE_MOVING;
}

void checkCurrentAndStop() {
  int val = analogRead(ACS712_PIN);
  if (val > CURRENT_THRESHOLD) {
    stopMotor();
    windowState = STATE_CLOSED;
    Serial.println("전류 임계값 초과 → 창문 닫힘 완료");
  }
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW 초기화 실패");
    return;
  }
  esp_now_register_recv_cb(OnDataRecv);

  pinMode(AIN1, OUTPUT); pinMode(AIN2, OUTPUT);
  pinMode(BIN1, OUTPUT); pinMode(BIN2, OUTPUT);
  pinMode(STBY, OUTPUT);
  pinMode(BTN_OPEN, INPUT_PULLUP);
  pinMode(BTN_STOP, INPUT_PULLUP);
  pinMode(BTN_CLOSE, INPUT_PULLUP);
  pinMode(ACS712_PIN, INPUT);

  Serial.println("구동부 (Slave) 시작");
}

void loop() {
  // 버튼 제어
  if (digitalRead(BTN_OPEN) == LOW) {
    Serial.println("수동 열기");
    driveMotor(-1);
  } else if (digitalRead(BTN_CLOSE) == LOW) {
    Serial.println("수동 닫기");
    driveMotor(1);
  } else if (digitalRead(BTN_STOP) == LOW) {
    Serial.println("정지");
    stopMotor();
  }

  if (windowState == STATE_MOVING) checkCurrentAndStop();
  delay(100);
}
