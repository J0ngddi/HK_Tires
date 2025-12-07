//MASTER.ino

#include "Tire_Control.h" 

void setup() {
  DEBUG_BEGIN(9600); // 시리얼모니터용
  DEBUG_PRINTLN("\n\n\n\n\n\n=====[ MASTER ]=====\n");
  initRS485();
  initSensors();
  initMotors();
  standBy(START_STANDBY); // (s)
}

void loop() {
  updateSensors();


  //INTERVAL 간격으로 UP신호
  now = millis();
  if(((now - last) > INTERVAL) && (machine[pointer].state == S_LOW) && (machine[pointer].flag == WAITING_LOW)){
    MotorUP();
  }






  //위에 도착하면 HIGH_STANDBY대기 후 DOWN신호
  for(uint8_t i=0; i<MACHINE_COUNT; i++){

    if(machine[i].state == S_HIGH){
      MotorDOWN(i);
    }
    
    //안전 복귀 시간
    // if((now - machine[i].safety_timer) > SAFETY_TIMER){
    //   if(machine[i].flag == GOING_UP){
    //     digitalWrite(machine[i].motor_up, OFF);
    //     digitalWrite(machine[i].motor_down, OFF);
    //     machine[i].timer = millis();
    //     machine[i].flag = WAITING_HIGH;
    //   }else if(machine[i].flag == WAITING_HIGH && (now - machine[i].timer > HIGH_STANDBY)){
    //     digitalWrite(machine[i].motor_up, OFF);
    //     digitalWrite(machine[i].motor_down, ON);
    //     machine[i].flag = GOING_DOWN;
    //   }
    // }
  }


  //아래 도착하면 대기
  for(uint8_t i=0; i<MACHINE_COUNT; i++){
    if(machine[i].state == S_LOW){
      if(machine[i].flag == GOING_DOWN){
        DEBUG_PRINT("Arrived : ");
        DEBUG_PRINTLN(i);
        DEBUG_PRINT("Pointer : ");
        DEBUG_PRINTLN(pointer);
        DEBUG_PRINT("\n");


        machine[i].timer = millis();
        machine[i].flag = BREAK;
      }
      digitalWrite(machine[i].motor_down, OFF);
      if(now - machine[i].timer > LOW_STANDBY){
        machine[i].flag = WAITING_LOW;
      }
    }
  }


  //CYCLE만큼 반복 후 신호 대기
  // 기존 if (loop_count > CYCLE) { ... } → 교체
  if(loop_count >= CYCLE){
    DEBUG_PRINTLN("Standby until receive signal");
    uint32_t wait_started = millis();
    bool got = false;
  
    while(true){
      updateSensors(); // ← 대기 중에도 센서, 안전 타임아웃 계속 처리
  
      if(Serial1.available()){
        int c = Serial1.read();
        if(c == 'Y'){
          loop_count = 0;
          got = true;
        }
        // 어떤 값이든 한 바이트 읽었으면 빠져나감
        break;
      }
  
      // BLOCK_LIMIT 초과 시 자동 재개
      if(millis() - wait_started > BLOCK_LIMIT){
        DEBUG_PRINTLN("Timeout waiting for signal");
        loop_count = 0;
        break;
      }
    }
  
    if(got){
      DEBUG_PRINTLN("Received 'Y', resume cycles");
    }
  }






}
