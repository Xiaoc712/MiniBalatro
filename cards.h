#ifndef CARDS_H
#define CARDS_H

//---------- 卡牌信息 ----------
typedef enum { HEART, SPADE, CLUB, DIAMOND }Suit;
typedef enum { Two, Three, Four, Five, Six, Seven, Eight, Nine, Ten, Jack, Queen, King, Ace }Rank;
typedef struct {
    Rank rank;
    Suit suit;  
}Card;

#define HAND_SIZE 8 //手牌上限
#define CHOSEN_MAX 5 //出牌上限

//---------- 牌型信息 ----------
typedef enum { Royal_Flush, Straight_Flush, Four_of_a_Kind, Full_House, Flush, Straight, Three_of_a_Kind, Two_Pair, One_Pair, High_card } PokerHandType;

//---------- 游戏流程 ----------
#define FINAL_ROUND 10
#define SCORE_STEP 150

// ---------- 扑克牌数据 ----------
extern Card poker[52];//52张牌

// ---------- 牌堆数据 ----------
extern Card Deck[52];//牌堆中剩余的牌
extern Card *deck_top;

// ---------- 手牌数据 ----------
extern int hand[HAND_SIZE];
extern int hand_cnt;
extern int card_selected[CHOSEN_MAX] = {0};
extern int selected_cnt = 0;

//---------- 函数声明 ----------
void shuffle(Card * Deck, int n);//洗牌函数
void fill_hand(int * hand);//抽牌至手牌上限
int hand_type(int *cards);/*判断手牌类型函数，输入的是经过排序的待操作牌值数组*/
void joker_scoring(int *chips, int *multiply, int card_type);/*调用已经购买的joker的计分函数*/
int score_calculate(int *chosen);/*计分函数*/

#endif