//Tire_Control.cpp

#include "Tire_Control.h"


uint8_t loop_count = 0;
uint8_t pointer = 0;
uint32_t now;
uint32_t last;


machine_t machine[MACHINE_COUNT] = {
  //{sensor UP, sensor DOWN, motor UP, motor DOWN, state, timer, flag, safety_timer}
  {3, 2, 35, 34, 0x00, 0, 0, 0},
  {5, 4, 37, 36, 0x00, 0, 0, 0},
  {7, 6, 39, 38, 0x00, 0, 0, 0},
  {9, 8, 41, 40, 0x00, 0, 0, 0},
  {11, 10, 43, 42, 0x00, 0, 0, 0},

  {23, 22, 45, 44, 0x00, 0, 0, 0},
  {25, 24, 47, 46, 0x00, 0, 0, 0},
  {27, 26, 49, 48, 0x00, 0, 0, 0},
  {29, 28, 51, 50, 0x00, 0, 0, 0},
  {31, 30, 53, 52, 0x00, 0, 0, 0},
};



void initRS485(){
  DEBUG_PRINTLN("initRS485()");
  Serial1.begin(9600);
  pinMode(DE_RE, OUTPUT);
  digitalWrite(DE_RE, LOW); // LOW:수신, HIGH:송신
  DEBUG_PRINTLN(" - COMPLETED\n");
}

void initSensors(){
  DEBUG_PRINTLN("initSensors()");
  for(uint8_t i=0; i<MACHINE_COUNT; i++){
    pinMode(machine[i].sensor_up, INPUT_PULLUP);
    pinMode(machine[i].sensor_down, INPUT_PULLUP);
  }
  DEBUG_PRINTLN(" - COMPLETED\n");
}





void standBy(int sec){
  DEBUG_PRINT("standBy(");
  DEBUG_PRINT(sec);
  DEBUG_PRINTLN(")");
  last = millis();
  uint8_t count = 0;
  while(count < sec){
    now = millis();
    if((now - last) >= 1000){
      count ++;
      DEBUG_PRINT(" - Standby [ ");
      DEBUG_PRINT(count);
      DEBUG_PRINT(" / ");
      DEBUG_PRINT(sec);
      DEBUG_PRINTLN(" ]");
      last = millis();
    }
  }
  last = millis();
  DEBUG_PRINTLN(" - COMPLETED\n");
}





// Tire_Control.cpp 상단 기존 전역 근처에 교체
#define SENSOR_DEBOUNCE 50

// 마지막 "안정 판독"과 타이머
static uint8_t  raw_read[MACHINE_COUNT] = {0};
static uint8_t  stable_state[MACHINE_COUNT] = {0}; // machine[i].state 미커밋 상태 보관
static uint32_t stable_since[MACHINE_COUNT] = {0};

static inline void readOne(uint8_t i){
  // 활성 LOW 스위치 → 내부 풀업 사용
  uint8_t up   = !digitalRead(machine[i].sensor_up);
  uint8_t down = !digitalRead(machine[i].sensor_down);
  raw_read[i]  = (up << 1) | down;
}

void updateSensors(){
  uint32_t t = millis();
  for(uint8_t i=0; i<MACHINE_COUNT; i++){
    uint8_t prev_raw = raw_read[i];
    readOne(i);
    if(raw_read[i] != prev_raw){
      // 변화가 시작된 시점 찍고, 안정 카운트 리셋
      stable_since[i] = t;
    }
    // 같은 값이 SENSOR_DEBOUNCE 이상 유지되면 커밋
    if(t - stable_since[i] >= SENSOR_DEBOUNCE){
      if(stable_state[i] != raw_read[i]){
        stable_state[i] = raw_read[i];
        machine[i].state = stable_state[i]; // 최종 커밋

        // 즉시 처리해야 할 에러 상태
        if(machine[i].state == S_ERROR){
          // 상/하 리미트 동시 감지 → 즉시 정지 & 락
          digitalWrite(machine[i].motor_up,   OFF);
          digitalWrite(machine[i].motor_down, OFF);
          machine[i].flag = BREAK;
          DEBUG_PRINT("[ERR] Dual limit: ");
          DEBUG_PRINTLN(i);
        }
      }
    }
  }
}



void initMotors(){
  DEBUG_PRINTLN("initMotors()");
  uint8_t cnt;
  for(uint8_t i=0; i<MACHINE_COUNT; i++){
    pinMode(machine[i].motor_up, OUTPUT);
    pinMode(machine[i].motor_down, OUTPUT);
    machine[i].flag = GOING_DOWN;
    digitalWrite(machine[i].motor_up, OFF);
    digitalWrite(machine[i].motor_down, OFF);
    
  }
  while(1){
    cnt = 0;
    updateSensors();

    // if(DEBUG_MODE){
    //   DEBUG_PRINTLN("== init IGNORED ==\n");
    //   for(uint8_t i=0; i<MACHINE_COUNT; i++){
    //     machine[i].flag = WAITING_LOW;
    //   }
    //   return;
    // }

    for(uint8_t i=0; i<MACHINE_COUNT; i++){
      if(machine[i].state == S_LOW){
        digitalWrite(machine[i].motor_up, OFF);
        digitalWrite(machine[i].motor_down, OFF);
        cnt ++;
      }else{
        digitalWrite(machine[i].motor_up, OFF);
        digitalWrite(machine[i].motor_down, ON);
      }
    }

    if(cnt >= MACHINE_COUNT){
      for(uint8_t i=0; i<MACHINE_COUNT; i++){
        digitalWrite(machine[i].motor_up, OFF);
        digitalWrite(machine[i].motor_down, OFF);
        machine[i].flag = WAITING_LOW;
      }
      break;
    }
    DEBUG_PRINTLN(cnt);

  }
  DEBUG_PRINTLN(" - COMPLETED\n");
}




void MotorUP(){
  machine[pointer].flag = GOING_UP;
  machine[pointer].move_started = millis(); // ← 시작 시각 기록
  DEBUG_PRINT("MotorUP("); DEBUG_PRINT(pointer); DEBUG_PRINTLN(")");

  digitalWrite(machine[pointer].motor_up,   ON);
  digitalWrite(machine[pointer].motor_down, OFF);

  last = millis();
  pointer++;

  if(pointer == MACHINE_COUNT){
    digitalWrite(DE_RE, HIGH);
    Serial1.println("Y");
    digitalWrite(DE_RE, LOW);
    loop_count++; // 순환 카운트
    pointer = 0;
    DEBUG_PRINTLN(" - SIGNAL SENT : Y");
    DEBUG_PRINT(" - loop_count : "); DEBUG_PRINTLN(loop_count);
  }
  DEBUG_PRINT(" - FLAG : ");
  DEBUG_PRINTLN(flag);
  DEBUG_PRINTLN(" - COMPLETED\n");
}







void MotorDOWN(int i){
  DEBUG_PRINT(" - FLAG/STATE : ");
  DEBUG_PRINT(machine[0].flag);
  DEBUG_PRINT(" /  ");
  DEBUG_PRINTLN(machine[0].state);

  digitalWrite(machine[i].motor_up, OFF);
  digitalWrite(machine[i].motor_down, OFF);

  if(machine[i].flag == GOING_UP){
    machine[i].timer = millis();
    machine[i].flag = WAITING_HIGH;
    DEBUG_PRINT("MotorDOWN(");
    DEBUG_PRINT(i);
    DEBUG_PRINTLN(")");
    DEBUG_PRINTLN(" - STANDBY");
  }

  uint32_t stay = millis() - machine[i].timer;

  if(machine[i].flag == WAITING_HIGH){
    if(stay < HIGH_STANDBY){
      digitalWrite(machine[i].motor_up, OFF);
      digitalWrite(machine[i].motor_down, OFF);
    }else{
      digitalWrite(machine[i].motor_up, OFF);
      digitalWrite(machine[i].motor_down, ON);
      machine[i].flag = GOING_DOWN;
      DEBUG_PRINTLN(" - COMPLETED\n");
    }
  }
}
