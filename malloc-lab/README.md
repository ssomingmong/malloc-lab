#####################################################################
# CS:APP Malloc Lab
# 학생용 안내 파일
#
# Copyright (c) 2002, R. Bryant and D. O'Hallaron, All rights reserved.
# May not be used, modified, or copied without permission.
#
######################################################################

****************
주요 파일
****************

mm.{c,h}
	직접 구현할 malloc 패키지입니다.
	제출 대상 파일은 mm.c이며, 수정해야 하는 유일한 파일도 mm.c입니다.

mdriver.c
	mm.c가 올바르게 동작하는지 검사하는 채점 드라이버입니다.

short{1,2}-bal.rep
	시작할 때 사용하기 좋은 아주 작은 trace 파일 2개입니다.

Makefile
	드라이버를 빌드할 때 사용하는 파일입니다.

****************************************
드라이버 실행을 돕는 다른 지원 파일
****************************************

config.h		malloc lab 드라이버 설정 파일
fsecs.{c,h}		여러 타이머 패키지를 공통 방식으로 감싸는 래퍼 함수
clock.{c,h}		Pentium, Alpha 계열 cycle counter에 접근하는 함수
fcyc.{c,h}		CPU cycle 기반 타이머 함수
ftimer.{c,h}		interval timer와 gettimeofday 기반 타이머 함수
memlib.{c,h}		힙과 sbrk 동작을 흉내 내는 모듈

********************************
드라이버 빌드와 실행 방법
********************************
드라이버를 빌드하려면 셸에서 아래처럼 입력하면 됩니다.

	unix> make

아주 작은 테스트 trace 하나만 실행하려면 아래처럼 입력합니다.

	unix> mdriver -V -f short1-bal.rep

`-V` 옵션은 trace 진행 과정과 요약 정보를 더 자세히 보여줍니다.

사용 가능한 옵션 목록을 보려면 아래 명령을 사용합니다.

	unix> mdriver -h
