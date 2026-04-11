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

//---------------------------------------------------------------------------
//기본 크기
#define WSIZE 4     //word size 4바이트
#define DSIZE 8     //double word size 8바이트
#define CHUNKSIZE (1<<12)   //힙 공간이 부족할 때 운영체제에 추가로 요청하는 메모리의 기본 단위 (1<<12 쉬프트 연산을하면 2^12 값인 4096이 나옴)

//큰 값 고르기
#define MAX(x, y) ((x) > (y)? (x) : (y))    //요청크기와 기본 확장 크기 중 큰 쪽을 선택해야할 때 자주 쓴다.

//크기와 할당 상태를 한 값에 넣기
#define PACK(size, alloc) ((size) | (alloc))    //블록의 크기와 현재 사용 중인지 할당 여부 두 가지 정보를 하나의 4바이트 안에 합쳐서 넣어줌

//메모리 읽기 / 쓰기
#define GET(p) (*(unsigned int *)(p))   //p가 가리키는 곳에 있는 4바이트 정수 읽으라는 뜻
#define PUT(p, val) (*(unsigned int *)(p) = (val))  //p가 가리키는 곳의 값에 val을 대입

//크기와 할당 여부 꺼내기
#define GET_SIZE(p) (GET(p) & ~0x7) //뒤의 3비트를 지운다.
#define GET_ALLOC(p) (GET(p) & 0x1)    //맨 마지막 1비트만 본다.

//헤더 위치 찾기
#define HDRP(bp) ((char *)(bp) - WSIZE)

//푸터 위치 찾기
#define FTRP(bp) ((char *)(bp) + GET_SIZE(HDRP(bp)) - DSIZE)

//다음 블록 찾기
#define NEXT_BLKP(bp) ((char *)(bp) + GET_SIZE(((char *)(bp) - WSIZE)))

//이전 블록 찾기
#define PREV_BLKP(bp) ((char *)(bp) - GET_SIZE(((char *)(bp) - DSIZE)))

static char *heap_listp;
//---------------------------------------------------------------------------
/*
 * mm_init - malloc 패키지를 초기화한다.
 */
int mm_init(void)
{
    if((heap_listp = mem_sbrk(4 * WSIZE)) == (void*) - 1) return -1;    //시작 구조 놓을 공간 확보

    PUT(heap_listp, 0); //패딩
    PUT(heap_listp + (1 * WSIZE), PACK(DSIZE, 1));  //프롤로그 헤더
    PUT(heap_listp + (2 * WSIZE), PACK(DSIZE, 1));  //플로로그 푸터
    PUT(heap_listp + (3 * WSIZE), PACK(0, 1));  //에필로그 헤더
    heap_listp += DSIZE;    //기준 포인터 이동
    
    if(extend_heap(CHUNKSIZE/WSIZE) == NULL) return -1; //실제로 사용할 첫 free block을 만들기 위해 힙을 한 번 더 늘린다. 실패하면 -1 반환
    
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
