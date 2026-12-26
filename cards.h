#ifndef CARDS_H
#define CARDS_H
//---------- 卡牌信息 ----------
typedef enum { HEART, SPADE, CLUB, DIAMOND }Suit;
typedef enum { Two, Three, Four, Five, Six, Seven, Eight, Nine, Ten, Jack, Queen, King, Ace }Rank;
typedef struct {
    Rank rank;
    Suit suit;  
}Card;

extern Card Deck[52];
extern Card *deck_top;
extern int hand_cnt;

#define HAND_SIZE 8 //手牌上限
#define CHOSEN_MAX 5 //出牌上限
extern int card_selected[CHOSEN_MAX];
extern int selected_cnt;
//---------- 牌型信息 ----------
typedef enum { Royal_Flush, Straight_Flush, Four_of_a_Kind, Full_House, Flush, Straight, Three_of_a_Kind, Two_Pair, One_Pair, High_card } PokerHandType;





// ---------- 小丑牌 ----------
#define MAX_JOKER_SLOT 5//小丑牌最多同时拥有5张
// 小丑牌稀有度
typedef enum { COMMON, UNCOMMON, RARE } Rarity;
typedef struct Joker Joker;

typedef void (*JokerEffect)(int *card_selected, int selected_cnt,
                            int *chips, int *multiplier,
                            PokerHandType hand_type, Joker *joker_slots);

struct Joker
{
    int id;//牌的序号
    const char *name;//牌名
    const char *desc;//介绍
    JokerEffect effect;//牌效
    int price;//商店价格
    Rarity rarity;//稀有度
};

extern Joker joker_slots[MAX_JOKER_SLOT];
extern const Joker joker_database[];

void joker_excute(Joker *joker_slots, int *chips, int *multiplier);
void joker_slot_init(void);
void Delete(Joker *joker_slots, int index);//移除小丑牌并左移补位
//---------- 游戏流程 ----------
#define FINAL_ROUND 10
#define SCORE_STEP 150

extern Card poker[52];
extern int hand[HAND_SIZE];

//---------- 函数声明 ----------
void shuffle(Card * Deck, int n);//洗牌函数
void fill_hand(int * hand);//抽牌至手牌上限
int hand_type(int *cards);/*判断手牌类型函数，输入的是经过排序的待操作牌值数组*/
void joker_scoring(int *chips, int *multiply, int card_type);/*调用已经购买的joker的计分函数*/
int score_calculate(int *chosen);/*计分函数*/

#endif