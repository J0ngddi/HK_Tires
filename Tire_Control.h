//Tire_Control.h

#include <Arduino.h>
#include "DEBUG.h"

#define MACHINE_COUNT 10
#define DE_RE 13

// ===================[ 가변 상수 ]====================
const uint8_t CYCLE          = 3;      // 회
const uint16_t START_STANDBY = 5;   // (s)
const uint16_t INTERVAL      = 6000;   // (ms)
const uint16_t HIGH_STANDBY  = 1000;   // (ms)
const uint16_t LOW_STANDBY   = 1000;   // (ms)
const uint16_t SAFETY_TIMER  = 40000;  // (ms) //출발 후 SAFETY_TIMER 이후에는 1초 대기 후 자동 복귀
const uint16_t BLOCK_LIMIT   = 120000; // (ms) //SLAVE로부터 통신 못받았을 경우 강제 재시작 시간
const uint16_t UP_TIMEOUT_MS   = 60000; // 상한 미도달 시 상승 타임아웃(예시)
const uint16_t DOWN_TIMEOUT_MS = 60000; // 하한 미도달 시 하강 타임아웃(예시)


// ===================================================


extern uint8_t loop_count;
extern uint32_t now;
extern uint32_t last;
extern uint8_t pointer;

typedef struct {
  uint8_t  sensor_up;
  uint8_t  sensor_down;
  uint8_t  motor_up;
  uint8_t  motor_down;
  uint8_t  state;
  uint32_t timer;        // 일반 대기/스탠바이 용
  uint8_t  flag;
  uint32_t move_started; // ← 이동 시작 시각
} machine_t;


extern machine_t machine[MACHINE_COUNT];

enum SensorState{
  S_MID = 0x00,
  S_LOW = 0x01,
  S_HIGH = 0x02,
  S_ERROR = 0x03
};

enum Logic{
  ON = 1,
  OFF = 0
};


enum Task{
  WAITING_LOW = 0x01,
  GOING_UP = 0x02,
  WAITING_HIGH = 0x03,
  GOING_DOWN = 0x04,
  BREAK = 0x05
};

void initRS485();
void initSensors();
void initMotors();
void updateSensors();
void standBy(int sec);
void MotorUP();
void MotorDOWN(int i);
