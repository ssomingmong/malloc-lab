#ifndef __CONFIG_H_
#define __CONFIG_H_

/*
 * config.h - malloc lab 설정 파일
 *
 * Copyright (c) 2002, R. Bryant and D. O'Hallaron, All rights reserved.
 * May not be used, modified, or copied without permission.
 */

/*
 * 드라이버가 기본 trace 파일을 찾을 때 사용하는 기본 경로이다.
 * 실행 시 -t 옵션으로 다른 경로를 지정할 수 있다.
 */
#define TRACEDIR "./traces/"

/*
 * 드라이버가 기본적으로 테스트할 trace 파일 목록이다.
 * 테스트 세트에서 trace를 추가하거나 빼고 싶다면 이 목록을 바꿀 수 있다.
 * 예를 들어 realloc 구현을 요구하지 않는다면 마지막 두 trace를 지워도 된다.
 */
#define DEFAULT_TRACEFILES \
  "amptjp-bal.rep",\
  "cccp-bal.rep",\
  "cp-decl-bal.rep",\
  "expr-bal.rep",\
  "coalescing-bal.rep",\
  "random-bal.rep",\
  "random2-bal.rep",\
  "binary-bal.rep",\
  "binary2-bal.rep",\
  "realloc-bal.rep",\
  "realloc2-bal.rep"

/*
 * 이 값은 기준 시스템에서 libc malloc이 이 trace들로 보이는
 * 대략적인 성능을 뜻한다. throughput 점수가 과도하게 커지지 않도록
 * 상한선을 두기 위한 값이다. 학생 구현이 AVG_LIBC_THRUPUT를 넘더라도
 * 추가 이득은 없다. 너무 빠르기만 하고 품질이 나쁜 malloc 구현을
 * 막기 위한 장치다.
 */
#define AVG_LIBC_THRUPUT      600E3  /* 초당 60만 연산 */

 /* 
  * 공간 활용도(UTIL_WEIGHT)와 처리량(1 - UTIL_WEIGHT)이
  * 최종 성능 점수에 얼마나 반영되는지 정하는 값이다.
  */
#define UTIL_WEIGHT .60

/* 
 * 정렬 단위 바이트 수 (4 또는 8)
 */
#define ALIGNMENT 8  

/* 
 * 힙의 최대 크기(바이트 단위)
 */
#define MAX_HEAP (20*(1<<20))  /* 20MB */

/*****************************************************************************
 * 측정 방식 하나만 골라 1로 설정한다.
 *****************************************************************************/
#define USE_FCYC   0   /* K-best 방식을 쓰는 cycle counter (x86, Alpha 전용) */
#define USE_ITIMER 0   /* interval timer 방식 (대부분의 Unix에서 사용 가능) */
#define USE_GETTOD 1   /* gettimeofday 방식 (대부분의 Unix에서 사용 가능) */

#endif /* __CONFIG_H */
