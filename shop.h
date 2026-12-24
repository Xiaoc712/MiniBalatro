#ifndef SHOP_H
#define SHOP_H
#include<raylib.h>
#include"cards.h"

typedef enum {SLOT_01,SLOT_01_P, SLOT_02,SLOT_02_P, SLOT_03,SLOT_03_P, BUTTON_01,BUTTON_01_P, BUTTON_02, BUTTON_02_P, OUT} POS;

void Shop_Init();         //初始化商店参数,绘制商店前调用一次
int Shop_Buy(int id);     //购买物品
int Shop_Sell();          //出售物品
void Shop_Update();       //刷新
Joker * Shop_Select(void);       //抽取三张小丑牌用于展示

double rand01();          //随机比例[0,1)
static int WeightedPick(const int weights[], const int blocked[], int n); //抽取随机数

int Shop_Draw();    //绘制商店
POS Mouse_Movements(void);//鼠标动作检测
void Shop_Flash(Rectangle Rec); //点击时的闪光效果
 


#endif