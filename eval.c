#include "eval.h"
#include "game.h"
#include "cards.h"

static const int base_chip_table[High_card + 1] = {//各牌型基础筹码
    100, 100, 60, 40, 35, 30, 30, 20, 10, 5
};
static const int base_mul_table[High_card + 1] = {//各牌型基础倍率
    8, 8, 7, 4, 4, 4, 3, 2, 2, 1
};

static PokerHandType type;//牌型

PokerHandType eval_hand_type(void)
{
    return type;
}
static int base_chip;//基础筹码
static int total_chip;//总筹码
static int base_mul;//基础倍率
static int scoring_cards[CHOSEN_MAX];//计分的牌
static int scoring_cnt;//计分的牌数

static int rank_cnt[13] = {0};//统计打出的牌中每个点数数量
static int suit_cnt[4] = {0};//统计打出的牌中每个花色数量

static void eval_count_cards(const int cards[], int cnt)//计算打出牌中点数、花色数量
{
    for (int i = 0; i < 13; i++)
        rank_cnt[i] = 0;
    for (int i = 0; i < 4; i++)
        suit_cnt[i] = 0;

    for (int i = 0; i < cnt; i++) {
        rank_cnt[cards[i] / 4]++;
        suit_cnt[cards[i] % 4]++;
    }
}

static int eval_is_flush(void)//判定是否是同花
{
    for (int i = 0; i < 4; i++) {
        if (suit_cnt[i] == 5)
            return 1;
    }
    return 0;
}

static int eval_is_straight(int cnt)//判定是否是顺子
{
    int distinct_cnt = 0;//不同点数的卡牌数量
    int first_rank = -1;
    int last_rank = -1;

    if (cnt != 5)
        return 0;

    for (int i = 0; i < 13; i++) {
        if (rank_cnt[i] > 0) {
            distinct_cnt++;
            if (first_rank < 0)//出去的牌已经升序排列
                first_rank = i;
            last_rank = i;
        }
    }

    if (distinct_cnt != 5)
        return 0;
    if (last_rank - first_rank == 5 - 1)
        return 1;

    //A，2，3，4，5是顺子
    return rank_cnt[Ace] > 0 && rank_cnt[Two] > 0 &&
           rank_cnt[Three] > 0 && rank_cnt[Four] > 0 &&
           rank_cnt[Five] > 0;
}

static PokerHandType eval_get_type(int cnt)//判断牌型
{
    int pair_cnt = 0;
    int three_cnt = 0;
    int four_cnt = 0;
    int flush;
    int straight;

    for (int i = 0; i < 13; i++) {
        if (rank_cnt[i] == 2)
            pair_cnt++;
        else if (rank_cnt[i] == 3)
            three_cnt++;
        else if (rank_cnt[i] == 4)
            four_cnt++;
    }

    flush = eval_is_flush();
    straight = eval_is_straight(cnt);

    if (straight && flush) {
        if (rank_cnt[Ten] && rank_cnt[Ace])
            return Royal_Flush;
        return Straight_Flush;
    }
    if (four_cnt == 1)
        return Four_of_a_Kind;
    if (three_cnt == 1 && pair_cnt == 1)
        return Full_House;
    if (flush)
        return Flush;
    if (straight)
        return Straight;
    if (three_cnt == 1)
        return Three_of_a_Kind;
    if (pair_cnt == 2)
        return Two_Pair;
    if (pair_cnt == 1)
        return One_Pair;
    return High_card;
}

static void eval_select_high_card(const int cards[], int cnt)//选出高牌
{
    int max_rank_card = 0;
    for (int i = 1; i < cnt; i++) {
        if (cards[i] / 4 > cards[max_rank_card] / 4)
            max_rank_card = i;
    }

    scoring_cards[scoring_cnt] = cards[max_rank_card];
    scoring_cnt++;
}

static void eval_fill_by_rank_cnt(int cnt_a, int cnt_b, const int cards[], int cnt)//将对子、三条、葫芦、四条加入记分牌组
{
    for (int i = 0; i < cnt; i++) {
        int count = rank_cnt[cards[i] / 4];//该点数出现几次

        if (count == cnt_a || count == cnt_b) {//符和条件
            scoring_cards[scoring_cnt] = cards[i];//加入记分牌组
            scoring_cnt++;
        }
    }
}

static void eval_select_scoring(const int cards[], int cnt)//判断牌型+加入记分牌组
{
    switch (type) {
        case High_card:
            eval_select_high_card(cards, cnt);
            break;
        case One_Pair:
        case Two_Pair:
            eval_fill_by_rank_cnt(2, 2, cards, cnt);
            break;
        case Three_of_a_Kind:
            eval_fill_by_rank_cnt(3, 3, cards, cnt);
            break;
        case Full_House:
            eval_fill_by_rank_cnt(3, 2, cards, cnt);
            break;
        case Four_of_a_Kind:
            eval_fill_by_rank_cnt(4, 4, cards, cnt);
            break;
        default://顺子或同花全部加入记分牌
        for (int i = 0; i < cnt; i++) {
            scoring_cards[scoring_cnt] = cards[i];
            scoring_cnt++;
        }
        break;
    }
}

int eval_hand(const int cards[], int cnt)//算分函数
{
    int result = 0;
    type = High_card;
    scoring_cnt = 0;
    chip = 0;
    mul = 0;
    for (int i = 0; i < CHOSEN_MAX; i++)//记分牌清空
        scoring_cards[i] = 0;
    if (!cards || cnt < 1 || cnt > CHOSEN_MAX)
        return result;

    for (int i = 0; i < cnt; i++) {
        if (cards[i] < 0 || cards[i] >= 52)
            return result;
    }

    eval_count_cards(cards, cnt);//算出花色点数数量
    type = eval_get_type(cnt);
    base_chip = base_chip_table[type];
    base_mul = base_mul_table[type];
    eval_select_scoring(cards, cnt);
    total_chip = base_chip;

    for (int i = 0; i < scoring_cnt; i++){//计算总筹码
        int rank = scoring_cards[i] / 4;

        if (rank == Ace)
            total_chip += 11;
        else if (rank >= Jack)
            total_chip += 10;
        else
            total_chip += rank + 2;
    }
    //执行小丑牌效果
    joker_excute(joker_slots,&total_chip,&base_mul);
    chip = total_chip;
    mul = base_mul;

    //计算最终得分
    result = total_chip * base_mul;
    return result;
}
