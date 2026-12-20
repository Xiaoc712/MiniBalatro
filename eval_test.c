#include <stdio.h>
#include "eval.h"

/*
 * eval_test.c —— 不开窗口，拿 30 组牌考一考 Eval_Hand
 *
 * 每一行就是一道“对答案”的题：
 *   名字 | 出的牌号 | 张数 | 期望牌型 | 基础筹码 | 基础倍率 | 期望计分牌 | 计分牌数量
 * 全部 PASS 才说明牌型、底薪、计分牌都判对了。
 * 最后还会额外查一下 n=0、n=6 的张数越界情况。
 *
 * 编译：gcc -std=c11 -Wall -Wextra -Werror -o eval_test.exe eval.c eval_test.c
 * 运行：.\eval_test.exe
 */

/* 一组测试牌例：输入、期望牌型、基础筹码/倍率、计分牌号和数量 */
typedef struct {
    const char *name;
    int ids[CHOSEN_MAX];
    int n;
    HandType expectedType;
    int expectedBaseChips;
    int expectedBaseMult;
    int expectedScoring[CHOSEN_MAX];
    int expectedScoringCount;
} EvalTestCase;

/* 对答案：实际计分牌的“数量和顺序”都要和期望一模一样 */
static int Test_CompareScoring(const HandResult *actual, const EvalTestCase *tc)
{
    int i;

    if (actual->scoringCount != tc->expectedScoringCount) return 0;

    for (i = 0; i < tc->expectedScoringCount; i++) {
        if (actual->scoring[i] != tc->expectedScoring[i]) return 0;
    }
    return 1;
}

/* 跑一组牌例，把 Eval_Hand 的成绩单和标准答案逐项比对，打印 PASS / FAIL */
static void Test_RunCase(const EvalTestCase *tc, int *checks, int *failures)
{
    HandResult got = Eval_Hand(tc->ids, tc->n);
    int ok = got.type == tc->expectedType
          && got.baseChips == tc->expectedBaseChips
          && got.baseMult == tc->expectedBaseMult
          && Test_CompareScoring(&got, tc);

    (*checks)++;
    if (ok) {
        printf("PASS  %-28s %-16s %d x %d  scoring=%d\n",
               tc->name, Eval_Name(got.type),
               got.baseChips, got.baseMult, got.scoringCount);
        return;
    }

    (*failures)++;
    printf("FAIL  %-28s expected %-16s %d x %d  scoring=%d\n",
           tc->name, Eval_Name(tc->expectedType),
           tc->expectedBaseChips, tc->expectedBaseMult,
           tc->expectedScoringCount);
    printf("      %-28s got      %-16s %d x %d  scoring=%d\n",
           "", Eval_Name(got.type),
           got.baseChips, got.baseMult, got.scoringCount);
}

/* 张数不对（0 张、6 张）时，Eval_Hand 应该给空成绩单，不能越界读内存 */
static void Test_BadCount(int *failures)
{
    const int ids[1] = {0};
    HandResult zero = Eval_Hand(ids, 0);
    HandResult tooMany = Eval_Hand(ids, CHOSEN_MAX + 1);
    int ok = zero.scoringCount == 0 && zero.baseChips == 0 && zero.baseMult == 0
          && tooMany.scoringCount == 0 && tooMany.baseChips == 0 && tooMany.baseMult == 0;

    if (ok) {
        printf("PASS  bad-count guard: n=0 / n=6 return an empty result\n");
    } else {
        printf("FAIL  bad-count guard: n=0 / n=6 should return an empty result\n");
        (*failures)++;
    }
}

int main(void)
{
    static const EvalTestCase cases[] = {
        /* 1 */  { "single card 2",             {0},                     1, HT_HIGH,      5, 1, {0},                        1 },
        /* 2 */  { "high card 8",               {0, 5, 10, 15, 24},      5, HT_HIGH,      5, 1, {24},                       1 },
        /* 3 */  { "high card ace",             {48, 1, 6, 11, 16},      5, HT_HIGH,      5, 1, {48},                       1 },
        /* 4 */  { "pair of 2s",               {0, 1, 4, 8, 20},        5, HT_PAIR,     10, 2, {0, 1},                     2 },
        /* 5 */  { "pair of 10s",              {32, 33, 0, 4, 8},       5, HT_PAIR,     10, 2, {32, 33},                   2 },
        /* 6 */  { "pair of aces",             {48, 49, 4, 8, 12},      5, HT_PAIR,     10, 2, {48, 49},                   2 },
        /* 7 */  { "two pair 2s and 3s",       {0, 1, 4, 5, 20},        5, HT_TWOPAIR,  20, 2, {0, 1, 4, 5},               4 },
        /* 8 */  { "two pair 10s and Js",      {32, 33, 36, 37, 0},     5, HT_TWOPAIR,  20, 2, {32, 33, 36, 37},           4 },
        /* 9 */  { "two pair aces and 2s",     {48, 49, 0, 1, 24},      5, HT_TWOPAIR,  20, 2, {48, 49, 0, 1},             4 },
        /* 10 */ { "three 2s",                 {0, 1, 2, 4, 20},        5, HT_THREE,    30, 3, {0, 1, 2},                  3 },
        /* 11 */ { "three kings",              {44, 45, 46, 0, 4},      5, HT_THREE,    30, 3, {44, 45, 46},               3 },
        /* 12 */ { "three aces",               {48, 49, 50, 0, 4},      5, HT_THREE,    30, 3, {48, 49, 50},               3 },
        /* 13 */ { "straight 2-6",             {0, 5, 10, 15, 16},      5, HT_STRAIGHT, 30, 4, {0, 5, 10, 15, 16},         5 },
        /* 14 */ { "straight shuffled",        {15, 0, 10, 5, 16},      5, HT_STRAIGHT, 30, 4, {15, 0, 10, 5, 16},         5 },
        /* 15 */ { "straight A-2-3-4-5",       {48, 1, 6, 11, 12},      5, HT_STRAIGHT, 30, 4, {48, 1, 6, 11, 12},         5 },
        /* 16 */ { "straight 10-J-Q-K-A",      {32, 37, 42, 47, 48},    5, HT_STRAIGHT, 30, 4, {32, 37, 42, 47, 48},       5 },
        /* 17 */ { "flush hearts 2,3,4,5,8",   {0, 4, 8, 12, 24},       5, HT_FLUSH,    35, 4, {0, 4, 8, 12, 24},          5 },
        /* 18 */ { "flush spades 2,3,4,5,9",   {1, 5, 9, 13, 29},       5, HT_FLUSH,    35, 4, {1, 5, 9, 13, 29},          5 },
        /* 19 */ { "full house 2s over 3s",    {0, 1, 4, 5, 6},         5, HT_FULL,     40, 4, {0, 1, 4, 5, 6},            5 },
        /* 20 */ { "full house 5s over 2s",    {12, 13, 14, 0, 1},      5, HT_FULL,     40, 4, {12, 13, 14, 0, 1},         5 },
        /* 21 */ { "four 2s",                  {0, 1, 2, 3, 20},        5, HT_FOUR,     60, 7, {0, 1, 2, 3},               4 },
        /* 22 */ { "four jacks",               {36, 37, 38, 39, 0},     5, HT_FOUR,     60, 7, {36, 37, 38, 39},           4 },
        /* 23 */ { "straight flush hearts 2-6",{0, 4, 8, 12, 16},       5, HT_SF,      100, 8, {0, 4, 8, 12, 16},          5 },
        /* 24 */ { "straight flush wheel",     {48, 0, 4, 8, 12},       5, HT_SF,      100, 8, {48, 0, 4, 8, 12},          5 },
        /* 25 */ { "straight flush Broadway",  {32, 36, 40, 44, 48},    5, HT_SF,      100, 8, {32, 36, 40, 44, 48},       5 },
        /* 26 */ { "straight flush spades 2-6",{1, 5, 9, 13, 17},       5, HT_SF,      100, 8, {1, 5, 9, 13, 17},          5 },
        /* 27 */ { "pair with 2 cards",        {0, 1},                  2, HT_PAIR,     10, 2, {0, 1},                     2 },
        /* 28 */ { "two pair with 4 cards",    {0, 1, 4, 5},            4, HT_TWOPAIR,  20, 2, {0, 1, 4, 5},               4 },
        /* 29 */ { "three with 3 cards",       {0, 1, 2},               3, HT_THREE,    30, 3, {0, 1, 2},                  3 },
        /* 30 */ { "four with 4 cards",        {0, 1, 2, 3},            4, HT_FOUR,     60, 7, {0, 1, 2, 3},               4 },
    };

    int count = (int)(sizeof(cases) / sizeof(cases[0]));
    int checks = 0;
    int failures = 0;
    int i;

    for (i = 0; i < count; i++) {  // 把 30 组牌例一组一组送进去考
        Test_RunCase(&cases[i], &checks, &failures);
    }
    Test_BadCount(&failures);       // 再额外查一下张数越界的情况

    printf("\n%d / %d passed\n", checks - failures, checks);
    return failures == 0 ? 0 : 1;
}
