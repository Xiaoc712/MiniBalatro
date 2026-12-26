#include"game.h"
#include"cards.h"
#include"ui.h"


#define PLAY_TIMES_MAX 4
#define DISCARD_TIMES_MAX 3
#define MONEY_INIT 4
#define SCORE_INIT 0
#define TARGET_INIT 300
#define CARDS_LEFT_INIT 52
#define SCORE_GAIN_INIT 0
#define BONUS_INIT 3

// ---------- 游戏状态 ----------
GameState state = GS_INTRO;

// ---------- 关卡数据 ----------
int money = MONEY_INIT;
int cards_left = CARDS_LEFT_INIT;
int round_no = 1;
int bonus = BONUS_INIT;
int target = TARGET_INIT;

// ---------- 计分数据 ----------
int score = SCORE_INIT;
int score_gain = 0;
int chip = 0;
int mul = 0;

// ---------- 操作次数 ----------
int discards_times = DISCARD_TIMES_MAX;
int plays_times = PLAY_TIMES_MAX;



//-----------流程控制函数-----------
void Game_NewRun(void)
{
    state = GS_PLAYING;
    money = MONEY_INIT;
    cards_left = CARDS_LEFT_INIT;
    discards_times = DISCARD_TIMES_MAX;
    plays_times = PLAY_TIMES_MAX;
    round_no = 1;
    score = SCORE_INIT;
    target = TARGET_INIT;
    bonus = BONUS_INIT;
    score_gain = SCORE_GAIN_INIT;
    chip = 0;
    mul = 0;    
}
void Game_Judging()
{
    if(plays_times >= 0 && score >= target && round_no < FINAL_ROUND){
        state = GS_CLEAR;
    }
    else if(plays_times >= 0 && score >= target && round_no == FINAL_ROUND){
        state = GS_WIN;
    }
    else if(plays_times == 0 && score < target){
        state = GS_OVER;
    }
}
int Game_NextRound(void)
{
    Game_Judging();
    switch(state){
        case GS_CLEAR:{
            round_no++;
            ui_shuffle(Deck, 52);//洗牌
            deck_top = Deck;//从第一张牌开始抽
            cards_left = 52;//剩余52张
            mul = 0;
            chip = 0;
            plays_times = PLAY_TIMES_MAX;
            discards_times = DISCARD_TIMES_MAX;
            score_gain = SCORE_GAIN_INIT;
            target += SCORE_STEP+(round_no*50);
            score = SCORE_INIT;
            state = GS_SHOP;
            return round_no;
        }
        case GS_WIN:{
            return 1;
        }
        case GS_OVER:{
            return 0;
        }
        default:{
            return -1;
        }
    }
}





/*
int  Game_Play   (const int slots[], int n){
    int chosen_values[CHOSEN_MAX];
    int temp;
    
    if(n > CHOSEN_MAX){
        printf("出牌数超过上限！\n");
        return -1;
    }
    else if(plays_times == 0){
        printf("出牌数超过剩余次数！\n");
        return -1;
    }
    else{
        for(int i = 0; i < n; i++){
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
    for(int i = 0; i < n; i++){
        chosen_values[i] = Game_HandAt(slots[i]);
        hand[slots[i]] = -1;                             //将手牌中选择的牌置为-1，表示已出
    }
    score += ？？？(chosen_values);             //调用计分函数
    plays_times--;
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
*/
GameState Game_State(void){
    return state;
}