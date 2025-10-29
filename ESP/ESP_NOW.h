/*
 * 센서부 (Master ESP32)
 * 빗물센서 + 진동센서 감지 → ESP-NOW 통신 → 구동부로 전송
 * 실제 센서 미연결 시에도 시뮬레이션 동작 가능하도록 개선
 */

#include <esp_now.h>
#include <WiFi.h>

// ============================================
// 설정 섹션
// ============================================

// ★ 실제 환경에서는 아래 변수를 false로 변경 ★
bool SIMULATION_MODE = true; // true: 테스트용 시뮬레이션, false: 실제 센서 사용

// 구동부 ESP32의 MAC 주소를 입력해야 함 (구동부 시리얼 모니터에서 확인 가능)
uint8_t broadcastAddress[] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};

// 센서 핀 정의
const int rainSensorPin = 25;
const int shockSensorPin = 26;

// 딥슬립 주기 설정
#define uS_TO_S_FACTOR 1000000ULL
#define TIME_TO_SLEEP 10  // 10초마다 깨어나서 감지

// ============================================
// 데이터 구조 정의
// ============================================
typedef struct struct_message {
  bool isRaining;
  bool isShocked;
} struct_message;

struct_message myData;

// ============================================
// 콜백 함수: 데이터 전송 결과 확인
// ============================================
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.print("전송 상태: ");
  if (status == ESP_NOW_SEND_SUCCESS) Serial.println("성공");
  else Serial.println("실패");
}

// ============================================
// 시뮬레이션 모드용 랜덤 이벤트 함수
// ============================================
void simulateSensorInput() {
  // 0~9 중 난수 발생 → 2~3은 비 감지, 7~8은 진동 감지
  int rainChance = random(0, 10);
  int shockChance = random(0, 10);

  myData.isRaining = (rainChance >= 2 && rainChance <= 3);
  myData.isShocked = (shockChance >= 7 && shockChance <= 8);

  Serial.print("[SIM] Rain: ");
  Serial.print(myData.isRaining);
  Serial.print(", Shock: ");
  Serial.println(myData.isShocked);
}

// ============================================
// 실제 센서 입력 함수
// ============================================
void readRealSensors() {
  // LOW = 감지, HIGH = 미감지
  myData.isRaining = (digitalRead(rainSensorPin) == LOW);
  myData.isShocked = (digitalRead(shockSensorPin) == LOW);

  Serial.print("[REAL] Rain: ");
  Serial.print(myData.isRaining);
  Serial.print(", Shock: ");
  Serial.println(myData.isShocked);
}

// ============================================
// Setup
// ============================================
void setup() {
  Serial.begin(115200);
  delay(500);

  // Wi-Fi 스테이션 모드 설정
  WiFi.mode(WIFI_STA);

  // ESP-NOW 초기화
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW 초기화 실패");
    return;
  }

  // 콜백 등록
  esp_now_register_send_cb(OnDataSent);

  // 피어(수신자) 등록
  esp_now_peer_info_t peerInfo;
  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (!esp_now_is_peer_exist(broadcastAddress)) {
    if (esp_now_add_peer(&peerInfo) != ESP_OK) {
      Serial.println("피어 추가 실패");
      return;
    }
  }

  // 핀 설정 (실제 센서 사용 시)
  pinMode(rainSensorPin, INPUT_PULLUP);
  pinMode(shockSensorPin, INPUT_PULLUP);

  Serial.println("\n=== 센서부 (Master) 시작 ===");

  // ============================================
  // 1. 센서 데이터 읽기
  // ============================================
  if (SIMULATION_MODE) {
    simulateSensorInput();
  } else {
    readRealSensors();
  }

  // ============================================
  // 2. 조건 충족 시 전송
  // ============================================
  if (myData.isRaining && myData.isShocked) {
    Serial.println("비 감지 + 진동 감지 → CLOSE 신호 전송");
    esp_err_t result = esp_now_send(broadcastAddress, (uint8_t*)&myData, sizeof(myData));
    if (result == ESP_OK) Serial.println("전송 완료");
    else Serial.println("전송 오류");
  } else {
    Serial.println("조건 미충족 → 대기");
  }

  // ============================================
  // 3. 딥슬립 모드 진입
  // ============================================
  Serial.println("딥슬립 진입...");
  esp_sleep_enable_timer_wakeup(TIME_TO_SLEEP * uS_TO_S_FACTOR);
  Serial.flush();
  esp_deep_sleep_start();
}

void loop() {
  // 딥슬립 사용 중이므로 loop()는 실행되지 않음
}
