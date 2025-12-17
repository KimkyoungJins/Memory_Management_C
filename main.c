#include <stdio.h>
#include <stddef.h>

// 21900066 시스템 프로그래밍 메모리 관리 과제
// explicit 방식으로 구현함.

/*
    AI 사용여부
    1. 변수명 설정에 대하여서 질문
    2. 구현에 필요한 API를 이해하기 위한 C언어 문법에 대하여서 질문
    3. 컴파일 에러가 났으나 무엇이 문제인지 도저히 알 수 없었을때 질문
    4. explicit에 대한 이해를 위한 개념 질문

    나머지 구현에 필요한 지식들은 수업자료와 구글링을 참고함. 

    사용법

    컴파일
    gcc -o implicit_mem main.c

    실행
    ./implicit_mem

*/


// 데이터 구조체 정의
// 사용자가 요구하는 데이터의 사이즈를 할당한다. 
typedef struct {
    char data[100];
} data_t;


#define WSIZE 8             // 1워드 크기사이즈
#define DSIZE 16            // 2워드 크기 사이즈
#define CHUNKSIZE 800       // 청크 사이즈

#define PACK(size, alloc) ((size) | (alloc))       
#define GET(p) (*(unsigned long *)(p))              
#define PUT(p, val) (*(unsigned long *)(p) = (unsigned long)(val))
#define GET_SIZE(p) (GET(p) & ~0xF)
#define GET_ALLOC(p) (GET(p) & 0x1)

#define HDRP(bp) ((char *)(bp) - WSIZE) 
#define FTRP(bp) ((char *)(bp) + GET_SIZE(HDRP(bp)) - DSIZE) 

#define NEXT_BLKP(bp) ((char *)(bp) + GET_SIZE(((char *)(bp) - WSIZE)))
#define PREV_BLKP(bp) ((char *)(bp) - GET_SIZE(((char *)(bp) - DSIZE)))

#define PRED_PTR(bp) ((char *)(bp))
#define SUCC_PTR(bp) ((char *)(bp) + WSIZE)

// 실질적으로 데이터가 저장되는 메모리 풀
static unsigned char mem_pool[CHUNKSIZE];

// 명시적 가용 리스트, Explicit list를 활용하기 위한 시작 포인터
static void *free_list_head = NULL;       

// 함수들 선언함
void insert_node(void *bp);
void remove_node(void *bp);
void mm_init();
unsigned char *mm_alloc(size_t size);
void mm_free(unsigned char *p);
void show_mm();


// Explicit 방식으로 하기 때문에 빈 블록의 데이터 영역에 포인터를 저장한다. 
void insert_node(void *bp) {
    PUT(SUCC_PTR(bp), free_list_head);
    PUT(PRED_PTR(bp), NULL);
    if (free_list_head != NULL)
        PUT(PRED_PTR(free_list_head), bp);
    free_list_head = bp;
}

// 이중 연결 리스트의 노트 삭제 로직과 동일하게 작동시킨다.
void remove_node(void *bp) {
    if (bp == free_list_head) {
        free_list_head = (void *)GET(SUCC_PTR(bp));
    } else {
        void *prev = (void *)GET(PRED_PTR(bp));
        void *next = (void *)GET(SUCC_PTR(bp));
        if (prev) PUT(SUCC_PTR(prev), next);
        if (next) PUT(PRED_PTR(next), prev);
    }
}

// 메모리 시스템을 초기화 한다. 
void mm_init() {
    void *bp = (void *)&mem_pool[WSIZE]; 
    PUT(HDRP(bp), PACK(CHUNKSIZE, 0)); 
    PUT(FTRP(bp), PACK(CHUNKSIZE, 0)); 
    free_list_head = NULL;
    insert_node(bp);
}


// 동적 메모리 할당을 위한, 16바이트로 정렬한다. 
unsigned char *mm_alloc(size_t size) {
    if (size == 0) return NULL;
    size_t asize = DSIZE * ((size + (DSIZE) + (DSIZE - 1)) / DSIZE);
    void *bp = free_list_head;

    while (bp != NULL) {
        if (asize <= GET_SIZE(HDRP(bp))) {
            size_t csize = GET_SIZE(HDRP(bp));
            remove_node(bp);
            if ((csize - asize) >= (2 * DSIZE)) { 
                PUT(HDRP(bp), PACK(asize, 1));
                PUT(FTRP(bp), PACK(asize, 1)); 
                void *next_bp = NEXT_BLKP(bp);
                PUT(HDRP(next_bp), PACK(csize - asize, 0));
                PUT(FTRP(next_bp), PACK(csize - asize, 0));
                insert_node(next_bp);
            } else {
                PUT(HDRP(bp), PACK(csize, 1));
                PUT(FTRP(bp), PACK(csize, 1));
            }
            return (unsigned char *)bp;
        }
        bp = (void *)GET(SUCC_PTR(bp));
    }
    return NULL;
}


// free 함수
void mm_free(unsigned char *p) {
    if (p == NULL) {
        printf("Error\n");
        return;
    }
    void *bp = (void *)p;
    size_t size = GET_SIZE(HDRP(bp));
    PUT(HDRP(bp), PACK(size, 0));
    PUT(FTRP(bp), PACK(size, 0));
    
    
    insert_node(bp);
}


// 메모리 상태를 출력시킨다
// 모든 블록을 순회하며 상태를 보여준다. 
void show_mm() {
    void *bp = (void *)&mem_pool[WSIZE];
    int i = 0;
    while (bp < (void *)&mem_pool[CHUNKSIZE]) {
        size_t size = GET_SIZE(HDRP(bp));
        int alloc = GET_ALLOC(HDRP(bp));
        printf("%02d Block header: size=%zu, alloc=%d", i++, size, alloc);
        if (!alloc) {
            printf(" / footer: size=%zu, alloc=%lu", GET_SIZE(FTRP(bp)), (unsigned long)GET_ALLOC(FTRP(bp)));
        }
        printf("\n");
        bp = NEXT_BLKP(bp);
    }
    printf("===\n");
}


#define DO_SHOW( cmd ) printf("<%s>\n", #cmd ); (cmd) ; show_mm();

int main(){
    data_t * p[10];
    DO_SHOW(mm_init());
    DO_SHOW(p[0] = (data_t *)mm_alloc(100)); 
    DO_SHOW(p[1] = (data_t *)mm_alloc(300));
    DO_SHOW(p[2] = (data_t *)mm_alloc(70));
    DO_SHOW(p[3] = (data_t *)mm_alloc(180));
    DO_SHOW(mm_free((unsigned char *)p[2])); 
    DO_SHOW(mm_free((unsigned char *)p[3]));
    DO_SHOW(p[4] = (data_t *)mm_alloc(50));
    DO_SHOW(mm_free((unsigned char *)p[0]));
    DO_SHOW(mm_free((unsigned char *)p[1]));
    DO_SHOW(p[5] = (data_t *)mm_alloc(120));
    DO_SHOW(mm_free((unsigned char *)p[4]));
    DO_SHOW(mm_free((unsigned char *)p[5]));
    return 0;
}