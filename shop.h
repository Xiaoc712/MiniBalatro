#ifndef SHOP_H
#define SHOP_H
#include<raylib.h>
#include"cards.h"

typedef enum {SLOT_01, SLOT_02, SLOT_03, BUTTON_01, BUTTON_02, OUT} POS;

void Shop_ResetRun(void);
void Shop_DrawOwned(void);
Rectangle Shop_OwnedRec(int slot);
void Shop_UnloadResources(void);
bool Shop_Ready(void);
void Shop_UpdateEntrance(void);
float Shop_Progress(void);
float Shop_OffsetY(void);
void Shop_Init(void);         //初始化商店参数,绘制商店前调用一次
int Shop_Buy(int slot);     //购买物品
int Shop_Sell(int slot);//卖出当前槽位的小丑牌
void Shop_Update();       //刷新
Joker * Shop_Select(void);       //抽取三张小丑牌用于展示

double rand01();          //随机比例[0,1)

int Shop_Draw(Vector2 mouse_world_vector);    //绘制商店
POS Mouse_Movements(Vector2 Mouse);//鼠标动作检测

 


#endif