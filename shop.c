#include"shop.h"
#include"ui.h"
#include"game.h"

#include<stdio.h>
#include<stdlib.h>

#include<time.h>


#define SCREEN_HEIGHT_METERS 1                        //窗口相当于现实中的多高（m）
#define PIXELS_PER_METER (720.0 / SCREEN_HEIGHT_METERS) //换算像素

#define SHOP_ITEM_COUNT 3
#define SHOP_UPDATE_BASED_PRICE 2
#define JOKER_MAX 5
#define JOKERS_COUNT 21

#define SHELF_X 290    //货架初始位置：紧贴左侧计分板右边
#define SHELF_Y -500   //从屏幕上方落入

#define SHELF_X_E 290  //货架最终位置：左侧距计分板约 9px
#define SHELF_Y_E 260  //货架下移，上方留出 260px 放已买的小丑牌

#define SHELF_HEIGHT 450  //货架尺寸：底部到 710，距窗口底 10px
#define SHELF_WIDTH 980   //右边到 1270，距窗口右 10px
#define SHELF_IN_HEIGHT 354 //内部浅色区域高度：顶部 20 + 浅色区 + 底部按钮区 76 = 450

#define EDGE_01 3           //货架边缘宽度
#define EDGE_02 20

#define SLOT_COUNT 3
#define SLOT_WIDTH 200     //小丑牌显示尺寸 176×239，槽位四周多留边
#define SLOT_HEIGHT 272
#define SLOT_GAP 40
#define SLOT_X_OFFSET 150  //三个槽位在 980 宽货架内水平居中
#define SLOT_Y_OFFSET 28

#define JOKER_TEX_W 176
#define JOKER_TEX_H 239
#define JOKER_TEX_X_OFF ((SLOT_WIDTH - JOKER_TEX_W) / 2)
#define JOKER_TEX_Y_OFF ((SLOT_HEIGHT - JOKER_TEX_H) / 2)

#define DESC_X_OFFSET (EDGE_02 + 16)             //简介条距货架左边
#define DESC_Y_OFFSET (SLOT_Y_OFFSET + SLOT_HEIGHT + 8) //简介条位于槽位下方
#define DESC_WIDTH (SHELF_WIDTH - 2 * EDGE_02 - 2 * 16) //简介条宽度
#define DESC_HEIGHT 44                            //简介条高度

#define BUTTON_WIDTH 160
#define BUTTON_HEIGHT 45

#define FLASH_TIME 0.15f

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
Texture2D JOKERS[21];

static const char *JOKER_FILE_NAMES[JOKERS_COUNT] = {
    "NormalJoker", "LustyJoker", "GreedyJoker", "WrathfulJoker",
    "GluttonousJoker", "JollyJoker", "ZanyJoker", "MadJoker",
    "CrazyJoker", "DrollJoker", "SlyJoker", "WilyJoker",
    "CleverJoker", "DeviousJoker", "CraftyJoker", "HalfJoker",
    "JokerStencil", "BannerJoker", "MysticSummit", "LoyaltyCard",
    "MisprintJoker"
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

Color RARITY[3] = { { 0 , 177 , 255 , 255 } , { 98 , 255 , 190 , 255 } , { 129 , 0 , 255 , 255 } };

Color BUTTON_U   = { 242, 193, 78, 255 };
Color BUTTON_B = { 72, 189, 170, 255 };

Color BUTTON_TEXT = { 26, 22, 48, 255 };

Color FLASH = { 255, 255, 255, 70 };    //闪光

Rectangle slot_Area[SLOT_COUNT];
Rectangle Update_Button;
Rectangle Buy_Button;

static Font SHOP_FONT;
static int shop_font_own = 0;
static int shop_resources_loaded = 0;

static const char *SHOP_FONT_CHARS =
    "一三丑个为之于会位余使倍六具出分剩加包半卡印古可合同含四回奸如婪子对小峰帜开弃张心怒怪打敏数方旗时明暴有机条果桃梅槽模次欲段每滑片牌狂狡猾率疯的码神秘积稽空第等筹算精红聪自色花若计让诈贪跨身还野错阴阶险随顺食黑"
    "刷新购买简介"
    "$×0123456789+-(),.:/ "
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";

static void Shop_LoadResources(void)
{
    if (shop_resources_loaded) return;

    char path[256];
    for (int i = 0; i < JOKERS_COUNT; i++) {
        snprintf(path, sizeof(path), "./resource/joker/%02d_%s.png", i + 1, JOKER_FILE_NAMES[i]);
        JOKERS[i] = LoadTexture(path);
    }

    int cp_count = 0;
    int *cps = LoadCodepoints(SHOP_FONT_CHARS, &cp_count);
    SHOP_FONT = LoadFontEx(FONT_PATH, 32, cps, cp_count);
    UnloadCodepoints(cps);
    shop_font_own = (SHOP_FONT.texture.id != 0);
    if (!shop_font_own) SHOP_FONT = GetFontDefault();

    shop_resources_loaded = 1;
}

static void Shop_UnloadResources(void)
{
    if (!shop_resources_loaded) return;
    for (int i = 0; i < JOKERS_COUNT; i++) {
        if (JOKERS[i].id != 0) UnloadTexture(JOKERS[i]);
    }
    if (shop_font_own) UnloadFont(SHOP_FONT);
    shop_resources_loaded = 0;
}


void Shop_Init()                               //初始化商店，每次进入商店前调用一次
{
    Shop_LoadResources();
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
POS Mouse_Movements(void)
{
    Vector2 Mouse = GetMousePosition();
    for (int i = 0; i < SLOT_COUNT; i++) {
        if (CheckCollisionPointRec(Mouse, slot_Area[i])) {
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return (POS)(SLOT_01_P + i * 2);
            return (POS)(SLOT_01 + i * 2);
        }
    }
    if (CheckCollisionPointRec(Mouse, Update_Button)) {
        return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) ? BUTTON_01_P : BUTTON_01;
    }
    if (CheckCollisionPointRec(Mouse, Buy_Button)) {
        return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) ? BUTTON_02_P : BUTTON_02;
    }
    return OUT;
}

int Shop_Draw(void)                                 //绘制商店
{
    POS M;
    time_no = GetTime() - Btime;
    shelf.x = SHELF_X;
    shelf.y = SHELF_Y + (g * time_no * time_no)/2;
    float sx = shelf.y < SHELF_Y_E ? shelf.x : SHELF_X_E;
    float sy = shelf.y < SHELF_Y_E ? shelf.y : SHELF_Y_E;
    DrawRectangle(sx , sy , SHELF_WIDTH , SHELF_HEIGHT , EDGE_COL);
    DrawRectangle(sx + EDGE_01 , sy + EDGE_01 , SHELF_WIDTH - 2 * EDGE_01 , SHELF_HEIGHT - 2 * EDGE_01 , SHELF_COL);
    DrawRectangle(sx + EDGE_02 , sy + EDGE_02 , SHELF_WIDTH - 2 * EDGE_02 , SHELF_IN_HEIGHT , SHELF_IN_COL);
    DrawRectangle(sx + DESC_X_OFFSET , sy + DESC_Y_OFFSET , DESC_WIDTH , DESC_HEIGHT , DESC_COL);
    for (int i = 0; i < SLOT_COUNT; i++) {
        Rectangle slot = {
            sx + SLOT_X_OFFSET + i * (SLOT_WIDTH + SLOT_GAP),
            sy + SLOT_Y_OFFSET,
            SLOT_WIDTH,
            SLOT_HEIGHT
        };
        DrawRectangleRec(slot, RARITY[Shop_Items[i].rarity]);
        if (Shop_Items[i].id >= 0 && Shop_Items[i].id < JOKERS_COUNT && JOKERS[Shop_Items[i].id].id != 0) {
            Texture2D tex = JOKERS[Shop_Items[i].id];
            DrawTexturePro(tex,
                (Rectangle){ 0, 0, (float)tex.width, (float)tex.height },
                (Rectangle){ slot.x + JOKER_TEX_X_OFF, slot.y + JOKER_TEX_Y_OFF,
                            JOKER_TEX_W, JOKER_TEX_H },
                (Vector2){ 0, 0 }, 0, WHITE);
        }
        slot_Area[i] = (Rectangle){ slot.x + JOKER_TEX_X_OFF, slot.y + JOKER_TEX_Y_OFF,
                                    JOKER_TEX_W, JOKER_TEX_H };
    }
    Buy_Button = (Rectangle){sx + SHELF_WIDTH/2 - EDGE_02 - BUTTON_WIDTH,
                             sy + EDGE_02 + SHELF_IN_HEIGHT + 15,
                             BUTTON_WIDTH, BUTTON_HEIGHT};
    Update_Button = (Rectangle){sx + SHELF_WIDTH/2 + EDGE_02,
                             sy + EDGE_02 + SHELF_IN_HEIGHT + 15,
                             BUTTON_WIDTH, BUTTON_HEIGHT};

    DrawRectangleRounded(Buy_Button,0.5,10,BUTTON_B);        
    DrawRectangleRounded(Update_Button,0.5,10,BUTTON_U);

    DrawText("UPDATE",Update_Button.x + 8,Update_Button.y + 5,35,BUTTON_TEXT);
    DrawText("BUY",Buy_Button.x + 45,Buy_Button.y + 5,35,BUTTON_TEXT);

    M = Mouse_Movements();
    int desc_idx = 0;
    if (M == SLOT_02 || M == SLOT_02_P) desc_idx = 1;
    else if (M == SLOT_03 || M == SLOT_03_P) desc_idx = 2;
    else if (M == OUT) desc_idx = -1;
    if (Shop_Items[desc_idx].id >= 0) {
        const char *desc = Shop_Items[desc_idx].desc ? Shop_Items[desc_idx].desc : "";
        const int price = Shop_Items[desc_idx].price ? Shop_Items[desc_idx].price : 0;
        DrawTextEx(SHOP_FONT, desc,
            (Vector2){ sx + DESC_X_OFFSET + 8, sy + DESC_Y_OFFSET + 5 }, 30, 1, WHITE);
        DrawTextEx(SHOP_FONT,"$",
            (Vector2){ sx + DESC_X_OFFSET + 700, sy + DESC_Y_OFFSET + 5 }, 30, 1, WHITE);
        DrawTextEx(SHOP_FONT,TextFormat("%d",price),
            (Vector2){ sx + DESC_X_OFFSET + 715, sy + DESC_Y_OFFSET + 5 }, 30, 1, WHITE);
    }
    switch(M){
    case SLOT_01:{
        DrawRectangleRec(slot_Area[0],FLASH);
        break;
    }
    case SLOT_01_P:{
        break;
    }
    case SLOT_02:{
        DrawRectangleRec(slot_Area[1],FLASH);
        break;
    }
    case SLOT_02_P:{
        break;
    }
    case SLOT_03:{
        DrawRectangleRec(slot_Area[2],FLASH);
        break;
    }
    case SLOT_03_P:{
        break;
    }
    case BUTTON_01:{
        DrawRectangleRounded(Update_Button,0.5,10,FLASH);
        break;
    }
    case BUTTON_01_P:{
        break;
    }
    case BUTTON_02:{
        DrawRectangleRounded(Buy_Button,0.5,10,FLASH);
        break;
    }
    case BUTTON_02_P:{
        break;
    }
    default:break;
    }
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
    Shop_Select();


}

int Shop_Buy(int id)
{

    return id;
}

#ifdef SHOP_STANDALONE
int main(void)
{
    srand((unsigned)time(NULL));
    InitWindow(1280,720,"test");
    Shop_Init();
    Shop_Select();
    while(!WindowShouldClose()){
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && Mouse_Movements() == BUTTON_01_P) {
            Shop_Update();
        }
        BeginDrawing();
        ClearBackground(WHITE);
        Shop_Draw();
        EndDrawing();
    }
    Shop_UnloadResources();
    CloseWindow();
    return 0;
}
#endif
