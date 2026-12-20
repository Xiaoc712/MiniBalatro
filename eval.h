#ifndef EVAL_H
#define EVAL_H

/*
 * eval.h —— 牌型判定和基础计分（组会定下的“接口 2”）
 *
 * 先记住牌号：id = 4 * 点数 + 花色，一共 0~51。
 *   点数：0=2，1=3，…，8=10，9=J，10=Q，11=K，12=A
 *   花色：0=红桃，1=黑桃，2=梅花，3=方块
 * 例：0=红桃2，1=黑桃2，2=梅花2，3=方块2，4=红桃3，48=红桃A。
 *
 * 为什么这样编号？因为同一种点数的 4 张牌正好挨在一起：
 *   牌号 / 4 就是点数，牌号 % 4 就是花色（和 ui.c 里 poker 的初始化、
 *   ui_fill_one_hand 里 4*rank + suit 的写法完全一致）。
 *
 * 注意：CHOSEN_MAX 本来应该由新的 cards.h 提供，但数据集成同学还没提交它。
 *       所以下面做了个自动判断：有 cards.h 就用新的；没有就先借旧的
 *       Cards(origin).h 顶一下。等新头文件来了，这里不用改也能直接编。
 */
#if defined(__has_include)
#  if __has_include("cards.h")
#    include "cards.h"
#  else
#    include "Cards(origin).h"
#  endif
#else
#  include "Cards(origin).h"
#endif

//---------- 牌型（数值是组会定好的，别改；数字越小牌越大） ----------
typedef enum {
    HT_ROYAL = 0,     // 皇家同花顺；这次按 9 种牌型算，同花顺一律返回 HT_SF
    HT_SF = 1,        // 同花顺
    HT_FOUR = 2,      // 四条
    HT_FULL = 3,      // 葫芦
    HT_FLUSH = 4,     // 同花
    HT_STRAIGHT = 5,  // 顺子
    HT_THREE = 6,     // 三条
    HT_TWOPAIR = 7,   // 两对
    HT_PAIR = 8,      // 一对
    HT_HIGH = 9       // 高牌：什么牌型都没有，只比最大的一张
} HandType;

// 一次判定的结果，可以理解成 eval 开给 game/UI 的一张“成绩单”
typedef struct {
    HandType type;               // 判出来是什么牌型
    int baseChips, baseMult;     // 牌型自带的筹码和倍率（例：一对是 10 和 2）
    int scoring[CHOSEN_MAX];     // 参与计分的牌号；一对只记那两张，散牌不算
    int scoringCount;            // scoring 数组里实际用了几格（0~5）
} HandResult;

/*
 * 功能：判断这组牌是什么牌型，并给出基础筹码、基础倍率、哪几张牌参与计分。
 * 参数：ids —— 打出去的牌号数组（每个数 0~51）
 *       n   —— 打出去几张（正常是 1~5）
 * 返回：HandResult 成绩单；如果 n 不是 1~5，返回一张 base 全为 0 的空成绩单。
 */
HandResult Eval_Hand(const int ids[], int n);

// 把牌型编号翻成英文名字，比如 HT_PAIR -> "Pair"，打印或界面显示用
const char *Eval_Name(HandType t);

#endif
