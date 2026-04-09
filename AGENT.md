# Agent Context — Malloc Lab (Krafton Jungle Week 7)

이 파일은 AI 에이전트 간 컨텍스트 인계를 위해 작성되었습니다.

---

## 학습자 정보

- **신분**: 크래프톤 정글 수강생 (전공자)
- **C 언어 수준**: 전공자지만 완전히 능숙하지는 않음. 포인터/구조체 조금 써봄.
- **CSAPP 9.9장**: 아직 읽지 않음. 이번 주 Day 1에 처음 읽을 예정.
- **학습 스타일**: 스스로 구현할 것. 막히는 개념이 있을 때 AI에게 질문하는 방식. 코드를 대신 짜달라는 게 아니라 개념 설명을 원함.

---

## 과제 개요

- **과제명**: Malloc Lab (CS:APP, CMU)
- **기간**: 2026-04-10 (금) ~ 2026-04-14 (화)
- **목표**: `mm.c` 파일에 `mm_malloc`, `mm_free`, `mm_realloc`, `mm_init` 구현
- **채점 도구**: `./mdriver` (utilization + throughput 기준)
- **구현 단계**: implicit free list → (여유 있으면) explicit free list → (도전) segmented list

---

## 프로젝트 구조

```
malloc_lab_docker/
├── AGENT.md                  ← 이 파일
├── README.md                 ← Docker/DevContainer 세팅 가이드
└── malloc-lab/
    ├── mm.c                  ← 학습자가 구현해야 할 파일 (유일하게 수정하는 파일)
    ├── mm.h
    ├── mdriver.c             ← 채점 드라이버 (수정 불가)
    ├── memlib.c / memlib.h   ← 힙 시뮬레이터 (sbrk 대체)
    ├── Makefile
    ├── short1-bal.rep        ← 간단한 테스트 케이스
    ├── short2-bal.rep
    └── traces/               ← 전체 테스트 trace 파일들
        ├── binary-bal.rep
        ├── binary2-bal.rep
        ├── coalescing-bal.rep
        └── ... (기타 다수)
```

---

## 현재 mm.c 상태

현재 `mm.c`는 naive 구현 상태:
- `mm_init`: 아무것도 안 함 (return 0)
- `mm_malloc`: `mem_sbrk`로 무조건 새 메모리 할당 (재사용 없음)
- `mm_free`: 아무것도 안 함 (메모리 반환 없음)
- `mm_realloc`: `mm_malloc` + `memcpy` + `mm_free` 조합 (비효율적)

이 상태에서 `./mdriver` 실행 시 **out of memory** 에러 발생. 이걸 해결하는 게 첫 번째 목표.

---

## 5일 학습 계획

### Day 1 (금 4/10) — 개념 이해
- CSAPP 9.9.1~9.9.12 전체 정독
- Docker 환경 세팅 및 `./mdriver` 현재 상태 확인
- 주요 매크로 의미 파악: `HDRP`, `FTRP`, `NEXT_BLKP`, `PREV_BLKP`, `PACK`, `GET`, `PUT` 등

### Day 2 (토 4/11) — Implicit 뼈대 구현
- 매크로 정의
- `mm_init` + `extend_heap` 구현
- `mm_malloc` (find_fit + place) first-fit 방식

### Day 3 (일 4/12) — Implicit 완성
- `mm_free` + `coalesce` (4가지 케이스)
- out of memory 에러 해결
- `mm_realloc` 기본 구현
- 전체 trace 테스트 및 점수 기록

### Day 4 (월 4/13) — 버그 잡기 + 점수 개선
- `./mdriver -v`로 상세 에러 디버깅
- first-fit → next-fit 변경
- `mm_realloc` 최적화 (다음 블록 가용 시 제자리 확장)

### Day 5 (화 4/14) — Explicit Free List 도전 or 마무리
- implicit 최종 마무리
- 여유 있으면 explicit free list 구현 (PRED/SUCC 포인터, LIFO 정책)

---

## 핵심 개념 요약

### 블록 구조
```
[ 헤더(4B) | 페이로드 | 패딩 | 풋터(4B) ]
              ↑
              bp (블록 포인터가 가리키는 위치)
```
- 헤더/풋터 하위 1비트: 0 = 가용, 1 = 할당

### Coalescing 4케이스
| 케이스 | 이전 블록 | 다음 블록 | 처리 |
|--------|----------|----------|------|
| 1 | 할당 | 할당 | 현재만 가용 표시 |
| 2 | 할당 | 가용 | 현재 + 다음 합치기 |
| 3 | 가용 | 할당 | 이전 + 현재 합치기 |
| 4 | 가용 | 가용 | 셋 다 합치기 |

### 힙 초기 구조 (mm_init)
```
[ 패딩(4B) | 프롤로그 헤더(4B) | 프롤로그 풋터(4B) | 에필로그 헤더(4B) ]
                                                        ↑ heap_listp
```

### 테스트 명령어
```bash
make                                          # 빌드
./mdriver                                     # 전체 채점
./mdriver -v                                  # 상세 에러 출력
./mdriver -f traces/short1-bal.rep            # 특정 trace만 테스트
./mdriver -f traces/binary2-bal.rep           # 어려운 케이스 테스트
```

---

## AI 에이전트에게 당부하는 것

1. **코드를 대신 짜주지 말 것**. 학습자가 직접 구현한다. 개념 설명과 힌트만 제공할 것.
2. **막히는 개념을 질문하면** 그림/예시를 들어 쉽게 설명할 것. 포인터 계산이 특히 헷갈려한다.
3. **에러 메시지를 가져오면** 원인을 분석해주되, 정답 코드는 주지 말 것.
4. **C 언어에 완전히 능숙하지 않다**는 것을 감안해서, 설명할 때 기초적인 부분도 짚어줄 것.
5. 학습자의 목표는 **이해**이지 점수 최대화가 아님. 하지만 implicit 완성은 꼭 해야 함.
