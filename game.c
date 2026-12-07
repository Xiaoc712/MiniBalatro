#include<stdio.h>
#include"game.h"
#include"Cards(Origin).h"


#define PLAY_TIMES_MAX 3
#define DISCARD_TIMES_MAX 3
#define MONEY_INIT 4
#define SCORE_INIT 0
#define TARGET_INIT 300
#define CARDS_LEFT_INIT 52


static int money;
static int cards_left;
static int Round;
static int score;
static int target;
static int discard_times;
static int play_times;
static GameState gs;

//-----------流程控制函数-----------
void Game_NewRun(void)
{
    if(Game_State() == GS_PLAYING || Game_State() == GS_SHOP || Game_State() == GS_CLEAR){
        printf("状态异常，无法开启新游戏。\n");
        return;
    }                                    //检测开始条件
    money = MONEY_INIT;
    cards_left = CARDS_LEFT_INIT;
    discard_times = DISCARD_TIMES_MAX;
    play_times = PLAY_TIMES_MAX;
    Round = 1;
    score = SCORE_INIT;
    target = TARGET_INIT;
    gs = GS_PLAYING;                     //初始化数据
}
int Game_NextRound()
{
    if(Round < FINAL_ROUND && Game_State() == GS_CLEAR){
        Round++;
        target += SCORE_STEP;
        gs = GS_PLAYING;
        return Round;
    }
    else if(Round == FINAL_ROUND && Game_State() == GS_CLEAR){
        gs = GS_WIN;
        return 1;
    }
    else if(Game_State() == GS_OVER){
        return 0;
    }
    else{
        printf("状态异常，无法进入下一关。\n");
        return -1;
    }

}



int  Game_Target   (void)
{
    return target;
}

int  Game_Score    (void){
    return score;
}

int  Game_Plays    (void){
    return play_times;
}

int  Game_Discards (void){
    return discard_times;
}

int  Game_Money    (void){
    return money;
}

int  Game_HandCount(void){
    return cards_left;
}

int  Game_HandAt   (int slot){
    return hand[slot];
}


int  Game_Play   (const int slots[], int n){
    int chosen_values[CHOSEN_MAX];
    int temp;
    int size = sizeof(slots)/sizeof(slots[0]);
    if(size > CHOSEN_MAX){
        printf("出牌数超过上限！\n");
        return -1;
    }
    else if(play_times == 0){
        printf("出牌数超过剩余次数！\n");
        return -1;
    }
    else{
        for(int i = 0; i < size; i++){
            if(slots[i] < 0 || slots[i] >= HAND_SIZE){
                printf("出牌序号异常！\n");
                return -1;
            }
            else if(hand[slots[i]] == -1){
                printf("出牌位置无牌！\n");
                return -1;
            }
        }
    }
    for(int i = 0; i < size; i++){
        chosen_values[i] = HandAt(slots[i]);
        hand[slots[i]] = -1;                             //将手牌中选择的牌置为-1，表示已出
    }
    score += score_calculate(chosen_values);             //调用计分函数
    play_times--;
    for(int i = 0, j = 0; i < HAND_SIZE; i++){
        if(hand[i] != -1){
            temp = hand[i];
            hand[i] = hand[j];
            hand[j] = temp; 
            j++;                                         //将手牌中未出牌的牌前移
        }
    }
    return score;
}
int  Game_Discard(const int slots[], int n){}
GameState Game_State(void){}