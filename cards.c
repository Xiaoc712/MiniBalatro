//这部分是临时的定义，从Cards（orign）里copy的
#include<stdio.h>
#include<cards.h>

#include "cards.h"

// ---------- 扑克牌数据 ----------
Card poker[52];

// ---------- 牌堆数据 ----------
Card Deck[52];
Card *deck_top = Deck;

// ---------- 手牌数据 ----------
int hand[HAND_SIZE];
int hand_cnt = 0;
int card_selected[CHOSEN_MAX] = {0};
int selected_cnt = 0;

typedef enum { HEART, SPADE, CLUB, DIAMOND }Suit;
typedef enum { Two, Three, Four, Five, Six, Seven, Eight, Nine, Ten, Jack, Queen, King, Ace }Rank;
typedef enum { Royal_Flush, Straight_Flush, Four_of_a_Kind, Full_House, Flush, Straight, Three_of_a_Kind, Two_Pair, One_Pair, High_card } PokerHandType;
//这里要整一个卡槽，从左到右依次触发

int NormalJoker(int multiplier)//最基础的小丑牌，使倍率加4 $3
{
    multiplier+=4;
    return multiplier;
}
//下面的四个都要传入打出牌的花色和数量，以及倍率
int LustyJoker(int *suit_of_card,int multiplier,int amount_of_card)//色欲小丑，每打出一张红桃倍率加4 $4
{
    int i=0;
    while (i<amount_of_card)
    {
        if(suit_of_card[i]==HEART)
            multiplier+=4;
        i++;
    }
    return multiplier;
}        
int GreedyJoker(int *suit_of_card,int multiplier,int amount_of_card)   //贪婪小丑，每打出一张方片倍率加4 $4
{
    int i=0;
    while (i<amount_of_card)
    {
        if(suit_of_card[i]==DIAMOND)
            multiplier+=4;
        i++;
    }
    return multiplier;
}

int WrathfulJoker(int *suit_of_card,int multiplier,int amount_of_card) //暴怒小丑,每打出一张黑桃倍率加4 $4
{
    int i=0;
    while (i<amount_of_card)
    {
        if(suit_of_card[i]==SPADE)
            multiplier+=4;
        i++;
    }
    return multiplier;
}
int GluttonousJoker(int *suit_of_card,int multiplier,int amount_of_card)//暴食小丑，每打出一张梅花倍率加4
{
    int i=0;
    while (i<amount_of_card)
    {
        if(suit_of_card[i]==CLUB)
            multiplier+=4;
        i++;
    }
    return multiplier;
} 
int JollyJoker(int multiplier,int poker_hand_type)//开心小丑，打出的牌包含对子时加8倍率 $3
{
    if(poker_hand_type==Three_of_a_Kind||poker_hand_type==Two_Pair||poker_hand_type==One_Pair||poker_hand_type==Four_of_a_Kind||poker_hand_type==Full_House)
        multiplier+=8;
    return multiplier;
}
int ZanyJoker(int multiplier,int poker_hand_type)//古怪小丑，打出的牌包含三条时加12倍率 $4
{
    if(poker_hand_type==Three_of_a_Kind||poker_hand_type==Four_of_a_Kind||poker_hand_type==Full_House)
        multiplier+=12;
    return multiplier; 
}
int MadJoker(int multiplier,int poker_hand_type)//疯狂小丑，打出的牌包含四条时加20倍率 $4
{
    if(poker_hand_type==Four_of_a_Kind)
        multiplier+=20;
    return multiplier; 
}
int CrazyJoker(int multiplier,int poker_hand_type)//狂野小丑，打出的牌包含顺子时加12倍率 $4
{
    if(poker_hand_type==Royal_Flush||poker_hand_type==Straight_Flush||poker_hand_type==Straight)
        multiplier+=12;
    return multiplier; 
}
int DrollJoker(int multiplier,int poker_hand_type)//滑稽小丑，打出的牌包含同花时加10倍率 $4
{
    if(poker_hand_type==Royal_Flush||poker_hand_type==Straight_Flush||poker_hand_type==Flush)
        multiplier+=10;
    return multiplier; 
}
int SlyJoker(int chips,int poker_hand_type)//奸诈小丑，打出的牌包含对子时加50筹码 $3
{
    if(poker_hand_type==Three_of_a_Kind||poker_hand_type==Two_Pair||poker_hand_type==One_Pair||poker_hand_type==Four_of_a_Kind||poker_hand_type==Full_House)
        chips+=50;
    return chips; 
}
int WilyJoker(int chips,int poker_hand_type)//狡猾小丑，打出的牌包含三条时加100筹码 $4
{
    if(poker_hand_type==Three_of_a_Kind||poker_hand_type==Four_of_a_Kind||poker_hand_type==Full_House)
        chips+=100;
    return chips; 
}
int CleverJoker(int chips,int poker_hand_type)//聪敏小丑，打出的牌包含四条时加150筹码 $4
{
    if(poker_hand_type==Four_of_a_Kind)
        chips+=150;
    return chips; 
}
int DeviousJoker(int chips,int poker_hand_type)//阴险小丑，打出的牌包含顺子时加100筹码 $4
{
    if(poker_hand_type==Royal_Flush||poker_hand_type==Straight_Flush||poker_hand_type==Straight)
        chips+=100;
    return chips; 
}
int CraftyJoker(int chips,int poker_hand_type)//精明小丑，打出的牌包含同花时加80筹码 $4
{
    if(poker_hand_type==Royal_Flush||poker_hand_type==Straight_Flush||poker_hand_type==Flush)
        chips+=80;
    return chips; 
}
int HalfJoker(int amount_of_cards,int multiplier) //半张小丑 如果打出的牌小于等于三张，加20倍率
{
    if(amount_of_cards<=3)
        multiplier+=20;
    return multiplier;
}
