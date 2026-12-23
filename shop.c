#include"shop.h"
#include"ui.h"
#include"game.h"
#include<stdio.h>
#include<stdlib.h>
#include<raylib.h>
#include<time.h>


#define SCREEN_HEIGHT_METERS 0.5
#define PIXELS_PER_METER (720.0 / SCREEN_HEIGHT_METERS)

#define SHOP_ITEM_COUNT 3
#define SHOP_UPDATE_BASED_PRICE 2
#define JOKER_MAX 5
#define SHELF_X 290
#define SHELF_Y -720
#define SHELF_X_E 290
#define SHELF_Y_E 0
#define SHELF_HEIGHT 710
#define SHELF_WIDTH 981
#define EDGE 3
#define JOKERS_COUNT 21


int Jokers[JOKERS_COUNT] = {0};                                              //存储相应位置的小丑牌是(1)否(0)被买走
int weight[JOKERS_COUNT] = {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1};      //权重数组，与权之和的比值为抽出的概率
int chosed[SHOP_ITEM_COUNT];                                                 //刷新前一轮已展出的小丑牌不能出现在刷新后


Joker Shop_Items[SHOP_ITEM_COUNT];          //商品数组

double g = 9.8 * PIXELS_PER_METER;             //重力加速度
double Btime;                                  //进入商店时的时间
double time_no;                                //实时时间


Vector2 SHELF_INIT = { SHELF_X , SHELF_Y };    //货架初始位置
Vector2 shelf;                                 //货架实时位置
Vector2 P_Update;                              //刷新按钮
Vector2 P_Sell;                                //出售按钮
Vector2 shelf_no;                              //窗格位置                      
Color SHELF_COL = { 8 , 11 , 31 , 245 };      //上层颜色
Color EDGE_COL = { 38 , 38 , 149 , 255 };     //底色
Color SHELF_IN_COL = { 66 , 98 , 143 , 255 }; //窗格颜色


void Shop_Init()                               //初始化商店，每次进入商店前调用一次
{
    for(int i = 0; i < SHOP_ITEM_COUNT; i++){
        Shop_Items[i].price = -1;
        Shop_Items[i].name = NULL;
        Shop_Items[i].id = -1;
    }
    Btime = GetTime();
    for(int i = 0; i < SHOP_ITEM_COUNT; i++){
        chosed[i] = -1;
    }
    if(round_no == 1){
        for(int i = 0; i < JOKERS_COUNT; i++){
            Jokers[i] = 0;
        }
    }
}


int Shop_Draw()                                 //绘制商店
{
    
    time_no = GetTime() - Btime;
    shelf.x = SHELF_X;
    shelf.y = SHELF_Y + (g * time_no * time_no)/2;
    if(shelf.y < 0){
        DrawRectangle(shelf.x , shelf.y , SHELF_WIDTH , SHELF_HEIGHT , EDGE_COL);
        DrawRectangle(shelf.x + EDGE , shelf.y + EDGE , SHELF_WIDTH - 2 * EDGE , SHELF_HEIGHT - 2 * EDGE , SHELF_COL);

    }
    else{
        DrawRectangle(SHELF_X_E , SHELF_Y_E , SHELF_WIDTH , SHELF_HEIGHT , EDGE_COL);
        DrawRectangle(SHELF_X_E + EDGE , SHELF_Y_E + EDGE , SHELF_WIDTH - 2 * EDGE , SHELF_HEIGHT - 2 * EDGE , SHELF_COL);
    }
    return 0;

}

double rand01(void){
    return (double)rand()/((double)RAND_MAX + 1);
}
Joker * Shop_Select(){                   
    int WE = 0;      //权重和
    int Id;
    int i;          //计数器
    int num = 0;    //第num个位置的随机数抽取
    for(i = 0; i < JOKERS_COUNT; i++){
        WE += weight[i];                                                   //求权重和
    }
    while(num < 3){
        int k = rand01() * WE;                                             //抽取随机数
        for(Id = 0; k >= 0; Id++){
            k -= weight[Id];                                               //k<0说明s是抽到的序号
        }
        for(i = 0; i < SHOP_ITEM_COUNT && Id != chosed[i] && Jokers[Id] != 1; i++);           //检查Id上一轮是否出现过以及是否已经买走
        if(i == SHOP_ITEM_COUNT){
            Shop_Items[num] = joker_database[Id];
            Jokers[Id] = 1;
            num++;
        }
    }
    for(i = 0; i < SHOP_ITEM_COUNT; i++){
        chosed[i] = Shop_Items[i].id;
    }
    return Shop_Items;
}


void Shop_Update()
{
    


}

int Shop_Buy(int id)
{

    return id;
}

int Shop_Sell()
{
    return 0;
}

#define SHOP_STANDALONE

#ifdef SHOP_STANDALONE
int main(void)
{
    srand((unsigned)time(NULL));
    InitWindow(1280,720,"test");
    Shop_Init();
    while(!WindowShouldClose()){

        BeginDrawing();
        ClearBackground(WHITE);
        Shop_Draw();
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
#endif
