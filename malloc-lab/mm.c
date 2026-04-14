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
    "정글 1조",
    /* 첫 번째 팀원 이름 */
    "김민철",
    /* 첫 번째 팀원 이메일 */
    "알아서 뭐하게",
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

/* explicit free list용 포인터 접근 매크로
 * free block의 payload 앞쪽에 prev/next 포인터를 저장한다.
 * bp가 가리키는 위치(payload 시작)에 prev 포인터,
 * 그 다음 8바이트 위치에 next 포인터가 들어간다.
 */
#define PREV_FREEP(bp) *(void **)(bp)
#define NEXT_FREEP(bp) (*(void **)((char *)(bp) + sizeof(void *)))

/* explicit free list에서 최소 블록 크기:
 * 헤더(4) + prev 포인터(8) + next 포인터(8) + 푸터(4) = 24바이트
 */
#define MINBLOCKSIZE 24

static char *heap_listp;            /* 힙 전체 순회용 기준 포인터 (프롤로그 블록 위치) */
static void *extend_heap(size_t words);
static void *coalesce(void *bp);
static void *find_fit(size_t asize);
static void place(void *bp, size_t asize);
static void *free_listp = NULL;     /* explicit free list의 시작 노드 (가장 최근에 해제된 블록) */
static void insert_node(void *bp);  /* free list 맨 앞에 노드를 삽입 */
static void remove_node(void *bp);  /* free list에서 노드를 제거 */

/*
 * mm_init
 * 힙을 처음 사용할 수 있는 기본 형태로 세팅하는 함수.
 *
 * 이 함수가 하는 일:
 * 1. 패딩 / 프롤로그 / 에필로그를 메모리에 기록한다.
 * 2. heap_listp를 이후 블록 순회에 편한 위치로 옮긴다.
 * 3. 실제로 malloc이 사용할 첫 free block을 만들기 위해 extend_heap을 호출한다.
 */
int mm_init(void)
{

    free_listp = NULL;

    /* [패딩][프롤로그 헤더][프롤로그 푸터][에필로그 헤더]
     * 총 4워드(16바이트) 공간 확보
     */
    if ((heap_listp = mem_sbrk(4 * WSIZE)) == (void *)-1)
        return -1;

    /* 정렬을 맞추기 위한 패딩 */
    PUT(heap_listp, 0);

    /* 프롤로그 블록:
     * 크기 8바이트(헤더+푸터), 할당된 가짜 블록
     * 맨 앞 경계 처리를 쉽게 하기 위해 둔다
     */
    PUT(heap_listp + (1 * WSIZE), PACK(DSIZE, 1));   // 프롤로그 헤더
    PUT(heap_listp + (2 * WSIZE), PACK(DSIZE, 1));   // 프롤로그 푸터

    /* 힙 끝을 표시하는 에필로그 헤더
     * 크기 0, 할당 상태 1로 둔다
     */
    PUT(heap_listp + (3 * WSIZE), PACK(0, 1));

    /* heap_listp는 이후 블록 순회에서 기준 포인터로 사용한다.
     * 패딩이 아닌 프롤로그 블록 쪽을 가리키도록 이동
     */
    heap_listp += DSIZE;

    /* 실제로 사용할 첫 free block을 만들기 위해 힙을 한 번 더 확장 */
    if (extend_heap(CHUNKSIZE / WSIZE) == NULL)
        return -1;

    return 0;   
}

/*
 * extend_heap
 * 힙이 부족할 때 힙을 더 늘리고, 새로 늘어난 공간을 free block으로 만드는 함수.
 *
 * 이 함수가 하는 일:
 * 1. words를 실제 바이트 크기로 바꾼다.
 * 2. mem_sbrk로 힙을 확장한다.
 * 3. 새 free block의 헤더/푸터를 기록한다.
 * 4. 새 에필로그 헤더를 다시 기록한다.
 * 5. 앞 블록도 free라면 coalesce로 합친다.
 *
 * 왜 필요한가:
 * - malloc이 들어갔을 때 들어갈 free block이 없으면 힙을 더 늘려야 하기 때문
 */
static void *extend_heap(size_t words)
{
    char *bp;
    size_t size;

    /* 블록 크기를 8바이트 정렬에 맞춘다.
     * WSIZE는 4바이트이므로 words가 홀수면 하나 더 늘려 짝수 워드로 맞춘다.
     */
    if (words % 2)
        size = (words + 1) * WSIZE;
    else
        size = words * WSIZE;

    /* 힙 확장.
     * 성공하면 새로 확보된 공간의 시작 주소를 반환
     */
    bp = mem_sbrk(size);
    if ((long)bp == -1)
        return NULL;

    /* 새 free block 생성:
     * 지금 새로 확보한 공간을 하나의 free block으로 표시
     */
    PUT(HDRP(bp), PACK(size, 0));   // 새 free block 헤더
    PUT(FTRP(bp), PACK(size, 0));   // 새 free block 푸터

    /* 힙 끝이 뒤로 밀렸으므로 새 에필로그 헤더를 다시 써야 한다 */
    PUT(HDRP(NEXT_BLKP(bp)), PACK(0, 1));

    /* 앞 블록도 free면 합쳐서 더 큰 free block으로 만든다 */
    return coalesce(bp);
}

/*
 * coalesce
 * 현재 free block 주변의 free block과 병합하는 함수.
 *
 * 이 함수가 하는 일:
 * - 이전 블록과 다음 블록의 할당 여부를 확인
 * - 총 4가지 경우로 나눠 병합
 *
 * 왜 필요한가:
 * - free block이 잘게 쪼개져 있으면 큰 요청을 처리하기 어려워진다
 * - 인접한 free block은 가능한 한 합쳐서 큰 free block으로 유지하는 것이 좋다
 */
static void *coalesce(void *bp)
{
    /* 이전 블록 / 다음 블록의 alloc bit 확인 */
    size_t prev_alloc = GET_ALLOC(FTRP(PREV_BLKP(bp)));
    size_t next_alloc = GET_ALLOC(HDRP(NEXT_BLKP(bp)));

    /* 현재 블록 크기 */
    size_t size = GET_SIZE(HDRP(bp));

    /* case 1: 양옆 모두 할당 상태
     * -> 합칠 수 없으므로 그대로 반환
     */
    if (prev_alloc && next_alloc) {
        insert_node(bp);
        return bp;
    }

    /* case 2: 다음 블록만 free
     * -> 현재 + 다음 블록을 하나로 합친다
     */
    else if (prev_alloc && !next_alloc) {
        remove_node(NEXT_BLKP(bp));
        size += GET_SIZE(HDRP(NEXT_BLKP(bp)));
        PUT(HDRP(bp), PACK(size, 0));
        PUT(FTRP(bp), PACK(size, 0));
        insert_node(bp);

        return bp;
    }

    /* case 3: 이전 블록만 free
     * -> 이전 + 현재 블록을 하나로 합친다
     * -> 병합 후 시작 위치는 이전 블록이므로 bp를 옮긴다
     */
    else if (!prev_alloc && next_alloc) {
        remove_node(PREV_BLKP(bp));
        size += GET_SIZE(HDRP(PREV_BLKP(bp)));

        PUT(FTRP(bp), PACK(size, 0));
        PUT(HDRP(PREV_BLKP(bp)), PACK(size, 0));

        bp = PREV_BLKP(bp);
        insert_node(bp);
        return bp;
    }

    /* case 4: 이전 / 다음 블록 모두 free
     * -> 세 블록을 하나로 합친다
     * -> 병합 후 시작 위치는 이전 블록이므로 bp를 옮긴다
     */
    else {
        remove_node(PREV_BLKP(bp));
        remove_node(NEXT_BLKP(bp));

        size += GET_SIZE(HDRP(PREV_BLKP(bp))) + GET_SIZE(HDRP(NEXT_BLKP(bp)));

        PUT(HDRP(PREV_BLKP(bp)), PACK(size, 0));
        PUT(FTRP(NEXT_BLKP(bp)), PACK(size, 0));

        bp = PREV_BLKP(bp);
        insert_node(bp);
        return bp;
    }

    return bp;
}

/*
 * find_fit
 * first-fit 방식으로 요청 크기에 맞는 free block을 찾는 함수.
 *
 * 이 함수가 하는 일:
 * - heap_listp부터 시작해서 힙을 앞에서부터 순회
 * - free 상태이고 크기가 충분한 첫 블록을 반환
 *
 * 왜 필요한가:
 * - malloc은 힙을 무조건 늘리는 게 아니라
 *   먼저 기존 free block 중에서 재사용 가능한 공간을 찾아야 하기 때문
 */
// static void *find_fit(size_t asize)
// {
//     void *bp;

//     /* 에필로그는 size가 0이므로
//      * size > 0 조건으로 에필로그 전까지 순회
//      */
//     for (bp = heap_listp; GET_SIZE(HDRP(bp)) > 0; bp = NEXT_BLKP(bp)) {

//         /* 현재 블록이 free이고, 요청 크기 asize가 들어갈 수 있으면 반환 */
//         if ((GET_ALLOC(HDRP(bp)) == 0) && (asize <= GET_SIZE(HDRP(bp))))
//             return bp;
//     }

//     /* 끝까지 못 찾으면 실패 */
//     return NULL;
// }

/*
 * find_fit (explicit free list 버전)
 * free list를 순회하면서 요청 크기에 맞는 첫 번째 블록을 찾는다.
 *
 * implicit 버전과의 차이:
 * - implicit: 힙 전체를 처음부터 끝까지 순회 (할당된 블록도 다 지나감)
 * - explicit: free 블록만 연결된 리스트를 순회 (할당된 블록은 건너뜀 → 더 빠름)
 */
static void *find_fit(size_t asize) {
    void *bp;

    /* free list의 첫 노드(free_listp)부터 시작해서
     * next 포인터를 따라가며 순회한다.
     * NULL을 만나면 리스트 끝이므로 종료.
     */
    for(bp = free_listp; bp != NULL; bp = NEXT_FREEP(bp)) {
        if(GET_SIZE(HDRP(bp)) >= asize) {
            return bp;
        }
    }

    /* 끝까지 못 찾으면 실패 */
    return NULL;
}


/*
 * place
 * find_fit이 찾아준 free block에 실제로 요청 블록을 배치하는 함수.
 *
 * 이 함수가 하는 일:
 * - 현재 free block 크기(csize)를 확인
 * - 요청 크기(asize)를 넣고도 충분히 남으면 split
 * - 남는 공간이 너무 작으면 통째로 할당
 *
 * 왜 필요한가:
 * - 큰 free block을 그대로 다 써버리면 메모리 활용이 비효율적일 수 있다
 * - 가능한 경우 필요한 만큼만 할당하고 나머지는 free block으로 남긴다
 */
static void place(void *bp, size_t asize)
{
    /* 현재 free block 전체 크기 */
    size_t csize = GET_SIZE(HDRP(bp));

    remove_node(bp);

    /* 남는 공간이 최소 블록 크기(보통 16바이트) 이상이면 split 가능 */
    if ((csize - asize) >= MINBLOCKSIZE) {

        /* 앞부분을 allocated block으로 사용 */
        PUT(HDRP(bp), PACK(asize, 1));
        PUT(FTRP(bp), PACK(asize, 1));

        /* 남은 뒷부분을 새 free block으로 둔다 */
        bp = NEXT_BLKP(bp);
        PUT(HDRP(bp), PACK(csize - asize, 0));
        PUT(FTRP(bp), PACK(csize - asize, 0));

        insert_node(bp);
    }

    /* 남는 공간이 너무 작으면 split하지 않고 전체 블록을 통째로 할당 */
    else {
        PUT(HDRP(bp), PACK(csize, 1));
        PUT(FTRP(bp), PACK(csize, 1));
    }
}


/*
 * mm_malloc
 * 사용자가 요청한 크기만큼 메모리를 할당하고 그 시작 주소를 반환하는 함수.
 *
 * 이 함수가 하는 일:
 * 1. 요청 크기를 정렬 규칙에 맞는 실제 블록 크기(asize)로 변환한다.
 * 2. find_fit으로 기존 free block 중 재사용 가능한 공간을 먼저 찾는다.
 * 3. 찾으면 place로 그 자리에 배치하고 반환한다.
 * 4. 못 찾으면 extend_heap으로 힙을 늘린 뒤 배치한다.
 *
 * 왜 필요한가:
 * - 힙을 무조건 늘리는 게 아니라 기존 free block을 먼저 재사용해야
 *   메모리를 효율적으로 쓸 수 있기 때문
 */
void *mm_malloc(size_t size)
{
    size_t asize;       /* 정렬과 헤더/푸터 오버헤드를 반영한 실제 블록 크기 */
    size_t extendsize;  /* 힙을 더 늘려야 할 때 사용할 크기 */
    char *bp;

    /* 크기 0 요청은 유효하지 않으므로 즉시 반환 */
    if (size == 0) return NULL;

    /* 최소 블록 크기 보장:
     * 헤더(4) + 푸터(4) = 8바이트 오버헤드가 있으므로
     * payload가 아무리 작아도 전체 블록은 최소 16바이트여야 한다
     */
    if (size <= DSIZE)
        asize = 2 * DSIZE;

    /* 일반 크기 요청:
     * 사용자가 요청한 크기(size)에 헤더/푸터 오버헤드(DSIZE)를 더한 뒤,
     * DSIZE - 1을 더해서 8바이트 배수로 올림 처리한다.
     */
    else
        asize = DSIZE * ((size + DSIZE + (DSIZE - 1)) / DSIZE);

    /* 1단계: 기존 free block에서 맞는 공간을 먼저 찾는다 */
    if ((bp = find_fit(asize)) != NULL) {
        place(bp, asize);
        return bp;
    }

    /* 2단계: 맞는 공간이 없으면 힙을 늘린다.
     * 요청 크기와 CHUNKSIZE 중 큰 쪽으로 늘린다.
     * 이유: 너무 조금씩 늘리면 extend_heap 호출이 잦아져 비효율적이기 때문
     */
    extendsize = MAX(asize, CHUNKSIZE);
    bp = extend_heap(extendsize / WSIZE);
    if (bp == NULL) return NULL;

    place(bp, asize);
    return bp;
}

/*
 * mm_free
 * 사용 중인 블록을 반납하고 free 상태로 바꾸는 함수.
 *
 * 이 함수가 하는 일:
 * 1. 해당 블록의 크기를 헤더에서 읽는다.
 * 2. 헤더와 푸터의 alloc bit를 0으로 바꿔 free 상태로 표시한다.
 * 3. coalesce를 호출해 인접한 free block과 합친다.
 *
 * 왜 필요한가:
 * - alloc bit를 0으로 바꿔야 find_fit이 이 블록을 재사용 가능한 공간으로 인식한다.
 * - coalesce를 바로 호출해야 외부 단편화를 줄일 수 있다.
 */
void mm_free(void *bp)
{
    /* 블록 크기를 헤더에서 읽는다 */
    size_t size = GET_SIZE(HDRP(bp));

    /* 헤더와 푸터를 free 상태(alloc=0)로 갱신한다 */
    PUT(HDRP(bp), PACK(size, 0));
    PUT(FTRP(bp), PACK(size, 0));

    /* 인접한 free block이 있으면 합친다 */
    coalesce(bp);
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

/*
 * insert_node
 * free block을 free list의 맨 앞에 삽입하는 함수. (LIFO 방식)
 *
 * 이 함수가 하는 일:
 * 1. 새 노드의 prev를 NULL로 설정 (맨 앞이니까 이전이 없다)
 * 2. 새 노드의 next를 기존 첫 노드(free_listp)로 연결
 * 3. 기존 첫 노드가 있으면 그 노드의 prev를 새 노드로 연결
 * 4. free_listp를 새 노드로 갱신
 *
 * 왜 맨 앞에 넣는가:
 * - 가장 최근에 해제된 블록을 먼저 재사용하면
 *   캐시 효율이 좋고 구현도 단순하다
 */
void insert_node(void *bp){
    PREV_FREEP(bp) = NULL;          /* 맨 앞이므로 prev 없음 */
    NEXT_FREEP(bp) = free_listp;    /* 기존 첫 노드를 next로 연결 */

    /* 기존 첫 노드가 있으면, 그 노드의 prev를 새 노드로 설정 */
    if(free_listp != NULL) {
        PREV_FREEP(free_listp) = bp;
    }

    /* free list의 시작을 새 노드로 갱신 */
    free_listp = bp;
}

/*
 * remove_node
 * free list에서 특정 블록을 제거하는 함수.
 *
 * 이 함수가 하는 일:
 * - bp의 앞 노드와 뒷 노드를 직접 이어붙여서 bp를 리스트에서 빼낸다
 * - bp가 맨 앞(free_listp)이면 free_listp를 다음 노드로 갱신한다
 *
 * 언제 호출되는가:
 * - place: free block을 할당할 때 (더 이상 free가 아니니까 리스트에서 빼야 함)
 * - coalesce: 병합 대상 블록을 리스트에서 빼고, 합친 블록을 다시 넣을 때
 */
void remove_node(void *bp) {
    /* bp 앞에 노드가 있으면: 앞 노드의 next를 bp의 next로 연결 */
    if(PREV_FREEP(bp) != NULL) {
        NEXT_FREEP(PREV_FREEP(bp)) = NEXT_FREEP(bp);
    }
    /* bp가 맨 앞이면: free_listp를 bp의 next로 갱신 */
    else {
        free_listp = NEXT_FREEP(bp);
    }

    /* bp 뒤에 노드가 있으면: 뒷 노드의 prev를 bp의 prev로 연결 */
    if(NEXT_FREEP(bp) != NULL) {
        PREV_FREEP(NEXT_FREEP(bp)) = PREV_FREEP(bp);
    }
}