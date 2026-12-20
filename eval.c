#include "eval.h"

/*
 * eval.c —— 牌型判定和基础计分
 *
 * 把一次出牌想成老师给 5 个学生排队：
 *   1. 先点名：数一数每个点数来了几张、每个花色来了几张（Eval_CountCards）
 *   2. 再看队形：是不是同花、顺子，有没有对子……（Eval_IsFlush / Eval_IsStraight / Eval_GetType）
 *   3. 查表发底薪：这个牌型自带多少筹码、多少倍率（Eval_BaseChips / Eval_BaseMult）
 *   4. 点名领奖：哪几张牌真正参与计分（Eval_SelectScoring）
 */

//---------- 几个好记的数字，别在代码里到处写 4、13、5 ----------
#define EVAL_SUIT_COUNT       4   // 花色只有 4 种
#define EVAL_RANK_COUNT       13  // 点数从 2 到 A，一共 13 个
#define EVAL_POKER_HAND_SIZE  5   // 顺子、同花必须正好 5 张才算

//---------- 每个牌型自带的“底薪” ----------
// 下标就是上面的 HandType，比如 Eval_BaseChips[HT_PAIR] = 10。
// 顺序：ROYAL、SF、FOUR、FULL、FLUSH、STRAIGHT、THREE、TWOPAIR、PAIR、HIGH
static const int Eval_BaseChips[HT_HIGH + 1] = {
    100, 100, 60, 40, 35, 30, 30, 20, 10, 5
};
static const int Eval_BaseMult[HT_HIGH + 1] = {
    8, 8, 7, 4, 4, 4, 3, 2, 2, 1
};

/*
 * 把出的牌记到两本“小账本”上：
 *   rankCount[13]：第 r 格记“点数为 r 的牌有几张”（r：0=2，…，12=A）
 *   suitCount[4] ：第 s 格记“花色为 s 的牌有几张”（0=红桃，1=黑桃，2=梅花，3=方块）
 *
 * 牌号 = 4*点数 + 花色，所以：
 *   ids[i] / 4 → 点数（同一种点数的 4 张牌牌号正好连在一起）
 *   ids[i] % 4 → 花色
 * 例：红桃5 的牌号 = 4*3 + 0 = 12，12/4=3（第 3 格，代表5），12%4=0（红桃）。
 */
static void Eval_CountCards(const int ids[], int n,
                            int rankCount[EVAL_RANK_COUNT],
                            int suitCount[EVAL_SUIT_COUNT])
{
    int i;

    // 每次判定前一定先清零，不然上一把的计数会一直累加（旧代码就专门提醒过这个坑）
    for (i = 0; i < EVAL_RANK_COUNT; i++) rankCount[i] = 0;
    for (i = 0; i < EVAL_SUIT_COUNT; i++) suitCount[i] = 0;

    for (i = 0; i < n; i++) {
        rankCount[ids[i] / EVAL_SUIT_COUNT]++;  // 给对应的点数格记一笔
        suitCount[ids[i] % EVAL_SUIT_COUNT]++;  // 给对应的花色格记一笔
    }
}

/*
 * 判断同花：5 张牌的花色必须全都一样。
 * 换个说法：把牌一张张丢进 4 个“花色筐”，有一个筐里正好装了 5 张，就是同花。
 * 少于 5 张不可能同花（规则：同花必须凑满 5 张）。
 */
static int Eval_IsFlush(const int suitCount[EVAL_SUIT_COUNT], int n)
{
    int i;

    if (n != EVAL_POKER_HAND_SIZE) return 0;  // 不是 5 张，直接不是同花

    for (i = 0; i < EVAL_SUIT_COUNT; i++) {
        if (suitCount[i] == EVAL_POKER_HAND_SIZE) return 1;  // 某个花色正好 5 张
    }
    return 0;
}

/*
 * 判断顺子：5 张牌的点数要像楼梯一样一级一级连续，而且不能重复。
 * 做法分三步：
 *   1. 数亮着灯的点数格（distinct）：必须正好 5 格，重复了就不是顺子
 *   2. 看最亮与最小差 4：比如 2,3,4,5,6 最大减最小 = 4
 *   3. 还有 A 当 1 用的特殊楼梯 A,2,3,4,5，编号不连续，要单独看
 * A 也可以当最大的：10,J,Q,K,A 差值正好是 4，会在第 2 步被抓到。
 */
static int Eval_IsStraight(const int rankCount[EVAL_RANK_COUNT], int n)
{
    int i;
    int distinct = 0;
    int firstRank = -1;
    int lastRank = -1;

    if (n != EVAL_POKER_HAND_SIZE) return 0;  // 不是 5 张，直接不是顺子

    for (i = 0; i < EVAL_RANK_COUNT; i++) {  // 逐个看 13 个点数格亮没亮
        if (rankCount[i] > 0) {
            distinct++;
            if (firstRank < 0) firstRank = i;  // 第一个亮的是最小点数
            lastRank = i;                      // 最后一个亮的是最大点数
        }
    }

    if (distinct != EVAL_POKER_HAND_SIZE) return 0;  // 有重复点数，比如 2,2,3,4,5
    if (lastRank - firstRank == EVAL_POKER_HAND_SIZE - 1) return 1;  // 普通顺子

    // A 当 1：A、2、3、4、5 这 5 格必须都亮着
    return rankCount[Ace] > 0 && rankCount[Two] > 0 &&
           rankCount[Three] > 0 && rankCount[Four] > 0 &&
           rankCount[Five] > 0;
}

/*
 * 判牌型的“裁判”。从最厉害的牌型开始问，谁先符合就判谁：
 *   同花顺 > 四条 > 葫芦 > 同花 > 顺子 > 三条 > 两对 > 一对 > 高牌
 *
 * 三个小计数：
 *   pairs  = “正好 2 张一样的点数”有几组 → 1 组是一对，2 组是两对
 *   threes = “正好 3 张一样的点数”有几组
 *   fours  = “正好 4 张一样的点数”有几组
 * 葫芦 = 一个三条 + 一个对子（threes == 1 && pairs == 1）。
 */
static HandType Eval_GetType(const int rankCount[EVAL_RANK_COUNT],
                             const int suitCount[EVAL_SUIT_COUNT], int n)
{
    int i;
    int pairs = 0;
    int threes = 0;
    int fours = 0;
    int flush;
    int straight;

    for (i = 0; i < EVAL_RANK_COUNT; i++) {
        if (rankCount[i] == 2) pairs++;        // 这个点数正好 2 张 → 一组对子
        else if (rankCount[i] == 3) threes++;   // 正好 3 张 → 一组三条
        else if (rankCount[i] == 4) fours++;    // 正好 4 张 → 一组四条
    }

    flush = Eval_IsFlush(suitCount, n);         // 是不是同花
    straight = Eval_IsStraight(rankCount, n);   // 是不是顺子

    // 从最厉害的牌型开始问，符合哪个就先 return 哪个
    if (straight && flush) return HT_SF;            // 又顺又同花：同花顺
    if (fours == 1) return HT_FOUR;                 // 四条
    if (threes == 1 && pairs == 1) return HT_FULL;  // 三条 + 一对 = 葫芦
    if (flush) return HT_FLUSH;                     // 同花
    if (straight) return HT_STRAIGHT;               // 顺子
    if (threes == 1) return HT_THREE;               // 三条
    if (pairs == 2) return HT_TWOPAIR;              // 两对
    if (pairs == 1) return HT_PAIR;                 // 一对
    return HT_HIGH;                                 // 都不是，就是高牌
}

/*
 * 高牌时，只有点数最大的那一张能“上场领分”，其他牌只是陪跑。
 * 例：2、3、4、5、8 既不是顺子也没有对子，只有 8 那一张参与计分。
 */
static void Eval_SelectHighCard(const int ids[], int n, HandResult *result)
{
    int i;
    int best = 0;  // 先让第 0 张当“老大”

    for (i = 1; i < n; i++) {  // 一张张比，点数更大的就当新的“老大”
        if (ids[i] / EVAL_SUIT_COUNT > ids[best] / EVAL_SUIT_COUNT) {
            best = i;
        }
    }

    result->scoring[result->scoringCount] = ids[best];  // 只记“老大”的牌号
    result->scoringCount++;
}

/*
 * 按“这个点数一共有几张”来挑计分牌。
 * countA、countB 是想要的张数：一对写 2、2；三条写 3、3；
 * 葫芦写 3、2（三张的那组和对子的两张都要）。
 * 按出牌顺序挑，这样 scoring 里的顺序和输入顺序一样。
 */
static void Eval_FillByRankCount(const int ids[], int n,
                                 const int rankCount[],
                                 int countA, int countB,
                                 HandResult *result)
{
    int i;

    for (i = 0; i < n; i++) {
        int count = rankCount[ids[i] / EVAL_SUIT_COUNT];  // 这张牌的点数一共有几张

        if (count == countA || count == countB) {
            result->scoring[result->scoringCount] = ids[i];
            result->scoringCount++;
        }
    }
}

/*
 * 按牌型点名“哪些牌参与计分”：
 *   高牌：最大的 1 张
 *   一对：成对的那 2 张；两对：两组对子共 4 张
 *   三条：那 3 张；四条：那 4 张
 *   葫芦：三张 + 对子，5 张全算
 *   顺子 / 同花 / 同花顺：出的 5 张全算
 * 没被点到的散牌不计分。比如一对 10 带三张散牌，只有两张 10 算。
 */
static void Eval_SelectScoring(const int ids[], int n,
                               const int rankCount[], HandResult *result)
{
    int i;

    switch (result->type) {
    case HT_HIGH:
        Eval_SelectHighCard(ids, n, result);
        break;
    case HT_PAIR:
    case HT_TWOPAIR:
        Eval_FillByRankCount(ids, n, rankCount, 2, 2, result);  // 挑“成双成对”的点数
        break;
    case HT_THREE:
        Eval_FillByRankCount(ids, n, rankCount, 3, 3, result);  // 挑正好 3 张的点数
        break;
    case HT_FULL:
        Eval_FillByRankCount(ids, n, rankCount, 3, 2, result);  // 三条 + 对子全收
        break;
    case HT_FOUR:
        Eval_FillByRankCount(ids, n, rankCount, 4, 4, result);  // 挑正好 4 张的点数
        break;
    default:
        // 顺子、同花、同花顺：5 张牌全部计分
        for (i = 0; i < n; i++) {
            result->scoring[result->scoringCount] = ids[i];
            result->scoringCount++;
        }
        break;
    }
}

/*
 * 总入口：一次出牌的判定都从这里开始。
 * 就像做一顿饭：先备菜（数牌）→ 下锅（判牌型）→ 查菜谱（查基础筹码/倍率）
 * → 装盘（挑计分牌）→ 端出去（返回 HandResult 成绩单）。
 */
HandResult Eval_Hand(const int ids[], int n)
{
    int rankCount[EVAL_RANK_COUNT];  // 13 个点数格子的小账本
    int suitCount[EVAL_SUIT_COUNT];  // 4 个花色格子的小账本
    int i;
    HandResult result;

    // 先把成绩单擦干净，防止没填的格子带出上一把的脏数据
    result.type = HT_HIGH;
    result.baseChips = 0;
    result.baseMult = 0;
    result.scoringCount = 0;
    for (i = 0; i < CHOSEN_MAX; i++) result.scoring[i] = 0;

    // 张数不对就返回空成绩单，防止下面访问 ids[0] 或写爆 scoring 数组
    if (n < 1 || n > CHOSEN_MAX) return result;

    Eval_CountCards(ids, n, rankCount, suitCount);       // 1. 两本小账本记好
    result.type = Eval_GetType(rankCount, suitCount, n); // 2. 裁判判牌型
    result.baseChips = Eval_BaseChips[result.type];      // 3. 查表拿基础筹码
    result.baseMult = Eval_BaseMult[result.type];        //    再拿基础倍率
    Eval_SelectScoring(ids, n, rankCount, &result);      // 4. 挑出要计分的牌

    return result;
}

/*
 * 把牌型编号翻译成英文名字。打印测试结果、界面显示时用的“翻译官”。
 * 例：HT_PAIR -> "Pair"，HT_SF -> "Straight Flush"。
 */
const char *Eval_Name(HandType t)
{
    switch (t) {
    case HT_ROYAL:    return "Royal Flush";     // 皇家同花顺
    case HT_SF:       return "Straight Flush";  // 同花顺
    case HT_FOUR:     return "Four of a Kind";  // 四条
    case HT_FULL:     return "Full House";      // 葫芦
    case HT_FLUSH:    return "Flush";           // 同花
    case HT_STRAIGHT: return "Straight";        // 顺子
    case HT_THREE:    return "Three of a Kind"; // 三条
    case HT_TWOPAIR:  return "Two Pair";        // 两对
    case HT_PAIR:     return "Pair";            // 一对
    case HT_HIGH:     return "High Card";       // 高牌
    default:          return "Unknown";         // 不认识的值
    }
}
