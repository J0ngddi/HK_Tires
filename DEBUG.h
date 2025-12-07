//DEBUG.h


#ifndef DEBUG_H
#define DEBUG_H


// ====== DEBUG 모드 설정 ======
#define DEBUG_MODE 1    // 1 = 디버그 출력 활성화, 0 = 비활성화
#define DEBUG_SERIAL Serial  // 사용할 시리얼 포트 지정
// ============================

#if DEBUG_MODE
  #define DEBUG_BEGIN(x)    DEBUG_SERIAL.begin(x)
  #define DEBUG_PRINT(x)    DEBUG_SERIAL.print(x)
  #define DEBUG_PRINTLN(x)  DEBUG_SERIAL.println(x)
#else
  #define DEBUG_BEGIN(x)
  #define DEBUG_PRINT(x)
  #define DEBUG_PRINTLN(x)
#endif

#endif
