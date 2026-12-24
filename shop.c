#include"shop.h"
#include"ui.h"
#include"game.h"

#include<stdio.h>
#include<stdlib.h>
#include<raylib.h>
#include<time.h>


#define SCREEN_HEIGHT_METERS 1                        //窗口相当于现实中的多高（m）
#define PIXELS_PER_METER (720.0 / SCREEN_HEIGHT_METERS) //换算像素

#define SHOP_ITEM_COUNT 3
#define SHOP_UPDATE_BASED_PRICE 2
#define JOKER_MAX 5
#define JOKERS_COUNT 21

#define SHELF_X 300    //货架初始位置：放在左侧计分板右边
#define SHELF_Y -500   //从屏幕上方落入

#define SHELF_X_E 300  //货架最终位置：左右/上下留白对称
#define SHELF_Y_E 200  //小丑牌窗格底部是 24+152=176，留 24px 间距

#define SHELF_HEIGHT 500  //货架尺寸：底部到 700，留 20px
#define SHELF_WIDTH 960   //右边到 1260，留 20px

#define EDGE_01 3           //货架边缘宽度
#define EDGE_02 20

#define DESC_X_OFFSET (EDGE_02 + 16)             //简介条距货架左边
#define DESC_Y_OFFSET (EDGE_02 + 220)            //简介条位于浅色区域靠下位置
#define DESC_WIDTH (SHELF_WIDTH - 2 * EDGE_02 - 2 * 16) //简介条宽度
#define DESC_HEIGHT 64                            //简介条高度



int Jokers[JOKERS_COUNT] = {0};                                              //存储相应位置的小丑牌是(1)否(0)被买走
int weight[JOKERS_COUNT] = {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1};      //权重数组，与权之和的比值为抽出的概率
int chosed[SHOP_ITEM_COUNT];                                                 //刷新前一轮已展出的小丑牌不能出现在刷新后


Joker Shop_Items[SHOP_ITEM_COUNT];          //商品数组
Joker EMPTY =
{
    -1,
    NULL,
    NULL,
    NULL,
    -1,
    0
};

double g = 9.8 * PIXELS_PER_METER;             //重力加速度
double Btime;                                  //进入商店时的时间
double time_no;                                //实时时间


Vector2 SHELF_INIT = { SHELF_X , SHELF_Y };    //货架初始位置
Vector2 shelf;                                 //货架实时位置
Vector2 P_Update;                              //刷新按钮
Vector2 P_Sell;                                //出售按钮
Vector2 shelf_no;                              //窗格位置                      
Color SHELF_COL = { 22 , 20 , 48 , 245 };     //上层颜色：深靛紫
Color EDGE_COL = { 74 , 56 , 160 , 255 };     //底色/外框：紫罗兰
Color SHELF_IN_COL = { 44 , 54 , 108 , 255 }; //窗格颜色：蓝紫
Color DESC_COL = { 62 , 76 , 148 , 240 };      //简介背景：比窗格稍亮的蓝紫


void Shop_Init()                               //初始化商店，每次进入商店前调用一次
{
    for(int i = 0; i < SHOP_ITEM_COUNT; i++){
        Shop_Items[i]= EMPTY;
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


int Shop_Draw(void)                                 //绘制商店
{
    time_no = GetTime() - Btime;
    shelf.x = SHELF_X;
    shelf.y = SHELF_Y + (g * time_no * time_no)/2;
    float sx = shelf.y < SHELF_Y_E ? shelf.x : SHELF_X_E;
    float sy = shelf.y < SHELF_Y_E ? shelf.y : SHELF_Y_E;
    DrawRectangle(sx , sy , SHELF_WIDTH , SHELF_HEIGHT , EDGE_COL);
    DrawRectangle(sx + EDGE_01 , sy + EDGE_01 , SHELF_WIDTH - 2 * EDGE_01 , SHELF_HEIGHT - 2 * EDGE_01 , SHELF_COL);
    DrawRectangle(sx + EDGE_02 , sy + EDGE_02 , SHELF_WIDTH - 2 * EDGE_02 , SHELF_HEIGHT - 10 * EDGE_02 , SHELF_IN_COL);
    DrawRectangle(sx + DESC_X_OFFSET , sy + DESC_Y_OFFSET , DESC_WIDTH , DESC_HEIGHT , DESC_COL);
    return 0;

}

double rand01(void){
    return (double)rand()/((double)RAND_MAX + 1);
}

static int WeightedPick(const int weights[], const int blocked[], int n)
{
    int total = 0;

    for (int i = 0; i < n; i++) {
        if (!blocked[i]) {
            total += weights[i];
        }
    }

    if (total <= 0) {
        return -1;   //没有可选项
    }

    double r = rand01() * total;

    for (int i = 0; i < n; i++) {
        if (blocked[i]) continue;

        if (r < weights[i]) {
            return i;
        }
        r -= weights[i];
    }

    return -1;       
}

Joker *Shop_Select(void)
{
    int blocked[JOKERS_COUNT] = {0};

    //上一轮展示过的不能再出现
    for (int i = 0; i < SHOP_ITEM_COUNT; i++) {
        if (chosed[i] >= 0 && chosed[i] < JOKERS_COUNT) {
            blocked[chosed[i]] = 1;
        }
    }

    //已经买走的也排除
    for (int i = 0; i < JOKERS_COUNT; i++) {
        if (Jokers[i]) {
            blocked[i] = 1;
        }
    }

    for (int num = 0; num < SHOP_ITEM_COUNT; num++) {
        int Id = WeightedPick(weight, blocked, JOKERS_COUNT);
        if (Id < 0) {
            //可选商品不足 3 个，清空剩余槽位
            Shop_Items[num] = EMPTY;
            continue;
        }

        blocked[Id] = 1;                  //本次已选过，避免重复
        Shop_Items[num] = joker_database[Id];

    }

    //记录本轮展示商品的下标
    for (int i = 0; i < SHOP_ITEM_COUNT; i++) {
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
