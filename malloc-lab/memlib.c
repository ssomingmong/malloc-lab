/*
 * memlib.c - 메모리 시스템을 흉내 내는 모듈.
 * 학생이 만든 malloc 패키지와 시스템 libc malloc을
 * 같은 환경에서 번갈아 테스트할 수 있게 해준다.
 */
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <unistd.h>
#include <sys/mman.h>
#include <string.h>
#include <errno.h>

#include "memlib.h"
#include "config.h"

/* 내부 전용 변수 */
static char *mem_start_brk;  /* 힙의 첫 바이트를 가리킨다 */
static char *mem_brk;        /* 현재 힙의 마지막 위치를 가리킨다 */
static char *mem_max_addr;   /* 허용되는 가장 큰 힙 주소 */

/* 
 * mem_init - 메모리 시스템 모델을 초기화한다.
 */
void mem_init(void)
{
    /* 가상 메모리를 흉내 낼 저장 공간을 확보한다. */
    if ((mem_start_brk = (char *)malloc(MAX_HEAP)) == NULL) {
	fprintf(stderr, "mem_init_vm: malloc error\n");
	exit(1);
    }

    mem_max_addr = mem_start_brk + MAX_HEAP;  /* 허용되는 최대 힙 주소 */
    mem_brk = mem_start_brk;                  /* 처음에는 힙이 비어 있다 */
}

/* 
 * mem_deinit - 메모리 시스템 모델이 사용한 저장 공간을 해제한다.
 */
void mem_deinit(void)
{
    free(mem_start_brk);
}

/*
 * mem_reset_brk - 흉내 낸 brk 포인터를 초기 위치로 되돌려
 * 비어 있는 힙 상태를 만든다.
 */
void mem_reset_brk()
{
    mem_brk = mem_start_brk;
}

/* 
 * mem_sbrk - sbrk를 단순하게 흉내 낸 함수.
 * 힙을 incr 바이트만큼 늘리고, 새로 늘어난 영역의 시작 주소를 돌려준다.
 * 이 모델에서는 힙 크기를 줄일 수 없다.
 */
void *mem_sbrk(int incr) 
{
    char *old_brk = mem_brk;

    if ( (incr < 0) || ((mem_brk + incr) > mem_max_addr)) {
	errno = ENOMEM;
	fprintf(stderr, "ERROR: mem_sbrk failed. Ran out of memory...\n");
	return (void *)-1;
    }
    mem_brk += incr;
    return (void *)old_brk;
}

/*
 * mem_heap_lo - 힙의 첫 바이트 주소를 돌려준다.
 */
void *mem_heap_lo()
{
    return (void *)mem_start_brk;
}

/* 
 * mem_heap_hi - 힙의 마지막 바이트 주소를 돌려준다.
 */
void *mem_heap_hi()
{
    return (void *)(mem_brk - 1);
}

/*
 * mem_heapsize() - 현재 힙 크기를 바이트 단위로 돌려준다.
 */
size_t mem_heapsize() 
{
    return (size_t)(mem_brk - mem_start_brk);
}

/*
 * mem_pagesize() - 시스템 페이지 크기를 돌려준다.
 */
size_t mem_pagesize()
{
    return (size_t)getpagesize();
}
