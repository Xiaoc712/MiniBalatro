#ifndef GAME_H
#define GAME_H


typedef enum { GS_INTRO, GS_MENU, GS_PLAYING, GS_CLEAR, GS_OVER, GS_WIN, GS_SHOP } GameState;/* 游戏正在进行，关卡胜利，游戏失败，游戏胜利， 商店 */

extern int money;
extern int cards_left;
extern int round_no;
extern int bonus;
extern int score_gain;
extern int score;
extern int target;
extern int discards_times;
extern int plays_times;
extern int chip;
extern int mul;
extern GameState state;

void Game_NewRun(void);           /* 新的一局游戏，重置金币与关卡 */
int Game_NextRound(void);        /* 下一关，若游戏胜利返回1，游戏失败返回0，状态异常返回-1，否则返回当前关卡数 */
void Game_Judging(void);



int  Game_Target   (void);        /* 本关目标分 */
int  Game_Score    (void);        /* 本关已累计得分 */
int  Game_Plays    (void);        /* 本关还剩几次出牌 */
int  Game_Discards (void);        /* 本关还剩几次弃牌 */
int  Game_Money    (void);        /* 返回当前钱数 */
int  Game_HandCount(void);        /* 现在手上有几张 */
int  Game_HandAt   (int slot);    /* 第 slot 张是哪个牌号 */


int  Game_Play   (const int slots[], int n);  /* 出牌函数，返回得分，失败 -1 */
int  Game_Discard(const int slots[], int n);  /* 弃牌函数，成功 0，失败 -1 */
GameState Game_State(void);                   /* 状态函数，检测当前游戏状态 */



#endif