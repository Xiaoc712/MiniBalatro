#include<raylib.h>
#include<stdio.h>
#include<stdlib.h>
#include<time.h>

#include "Cards(origin).h"
#include "ui.h"


int target = 300;
int money = 4;
int round_no;

int score;
int plays;
int discards;

Card poker[52]; //定义扑克牌身份

Card Deck[52]; //随机顺序牌库
Card * deck_top = Deck;//洗牌时指向牌堆顶

int hand[HAND_SIZE];//定义手牌，代表手牌序号
int hand_cnt = HAND_SIZE;

int main(void)
{
    //---------- 生成随机数种子 ----------
    srand((unsigned)time(NULL));
    

    //按点数从小到大为扑克牌初始化，顺序为红桃2，黑桃2，梅花2，方片2，红桃3···
    for(int i = 0; i < 13; i++){
        for(int j = 0; j < 4; j++){
            poker[4 * i + j].suit = j;
            poker[4 * i + j].rank = i;
        }
    }
    /*printf("花色    点数\n");
    for(int i = 0; i < 52; i++){
            printf("%-7d %d\n",poker[i].suit,poker[i].rank);
    }*/
    for(int i = 0; i < 52; i++){
        Deck[i] = poker[i];
    }

    //---------- 洗牌 ----------
    shuffle(Deck, 52);

    //---------- 发牌 ----------
    for(int i = 0; i < HAND_SIZE; i++){
        hand[i] = -1;//-1代表当前位置没有手牌
    }
    fill_hand(hand);


    
    return 0;
}

void shuffle(Card * Deck, int n)//洗牌函数
{
    for(int i = n - 1; i > 0; i--){
        int j = rand()%(i + 1);
        Card temp = Deck[i];
        Deck[i] = Deck[j];
        Deck[j] = temp;
    }
}

void fill_hand(int * hand)//抽牌至手牌上限
{   
    for(int i = 0; i < HAND_SIZE; i++){
        if (deck_top >= Deck + 52) break;
        if(hand[i] == -1 && deck_top < Deck + 52){
            hand[i] = 4*deck_top->rank + deck_top->suit;
            deck_top++;
        }
    }
}

