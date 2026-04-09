/*
 * mm-naive.c - 가장 단순한 형태의 malloc 패키지 예제.
 *
 * 현재 구현은 성능은 빠를 수 있지만 메모리 효율은 매우 나쁩니다.
 * 새 블록이 필요할 때마다 brk 포인터를 늘려서 힙을 계속 확장합니다.
 * 각 블록은 순수한 payload만 가지며, 헤더나 푸터가 없습니다.
 * 한 번 할당된 블록은 합쳐지지도 않고 재사용되지도 않습니다.
 * realloc 역시 mm_malloc과 mm_free를 바로 조합해서 처리합니다.
 *
 * 학생은 이 주석을 자신이 만든 해결 방식 설명으로 바꿔도 됩니다.
 */
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <unistd.h>
#include <string.h>

#include "mm.h"
#include "memlib.h"

/*********************************************************
 * 학생 안내:
 * 다른 작업보다 먼저 아래 구조체에 팀 정보를 입력하세요.
 ********************************************************/
team_t team = {
    /* 팀 이름 */
    "ateam",
    /* 첫 번째 팀원 이름 */
    "Harry Bovik",
    /* 첫 번째 팀원 이메일 */
    "bovik@cs.cmu.edu",
    /* 두 번째 팀원 이름 (없으면 빈 문자열) */
    "",
    /* 두 번째 팀원 이메일 (없으면 빈 문자열) */
    ""};

/* 워드(4바이트) 또는 더블워드(8바이트) 정렬 */
#define ALIGNMENT 8

/* size를 ALIGNMENT의 배수로 올림 */
#define ALIGN(size) (((size) + (ALIGNMENT - 1)) & ~0x7)

#define SIZE_T_SIZE (ALIGN(sizeof(size_t)))

/*
 * mm_init - malloc 패키지를 초기화한다.
 */
int mm_init(void)
{
    return 0;
}

/*
 * mm_malloc - brk 포인터를 늘려 새 블록을 할당한다.
 * 항상 정렬 단위의 배수 크기로 할당한다.
 */
void *mm_malloc(size_t size)
{
    int newsize = ALIGN(size + SIZE_T_SIZE);
    void *p = mem_sbrk(newsize);
    if (p == (void *)-1)
        return NULL;
    else
    {
        *(size_t *)p = size;
        return (void *)((char *)p + SIZE_T_SIZE);
    }
}

/*
 * mm_free - 현재 naive 구현에서는 아무 일도 하지 않는다.
 */
void mm_free(void *ptr)
{
}

/*
 * mm_realloc - mm_malloc과 mm_free를 조합해서 단순하게 구현한다.
 */
void *mm_realloc(void *ptr, size_t size)
{
    void *oldptr = ptr;
    void *newptr;
    size_t copySize;

    newptr = mm_malloc(size);
    if (newptr == NULL)
        return NULL;
    copySize = *(size_t *)((char *)oldptr - SIZE_T_SIZE);
    if (size < copySize)
        copySize = size;
    memcpy(newptr, oldptr, copySize);
    mm_free(oldptr);
    return newptr;
}
