#ifndef SHOP_H
#define SHOP_H

void Shop_Init();         //初始化商店参数
int Shop_Buy(int id);     //购买物品
int Shop_Sell();          //出售物品
void Shop_Update();       //刷新

int Shop_Draw();    //绘制商店


#endif