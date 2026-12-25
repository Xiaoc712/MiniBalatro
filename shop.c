#include"shop.h"
#include"ui.h"
#include"game.h"

#include<stdio.h>
#include<stdlib.h>

#include<time.h>


#define SCREEN_HEIGHT_METERS 1                        //窗口相当于现实中的多高（m）
#define PIXELS_PER_METER (720.0 / SCREEN_HEIGHT_METERS) //换算像素

#define SHOP_ITEM_COUNT 3                              //商店货物数量
#define SHOP_UPDATE_BASED_PRICE 2                      //初始刷新价格
#define JOKER_MAX 5                                    //最多拥有的小丑牌数量
#define JOKERS_COUNT 21                                //小丑牌数量

#define SHELF_X 290    //货架初始位置：紧贴左侧计分板右边
#define SHELF_Y -500   //从屏幕上方落入

#define SHELF_X_E 290  //货架最终位置：左侧距计分板约 9px
#define SHELF_Y_E 260  //货架下移，上方留出 260px 放已买的小丑牌

#define SHELF_HEIGHT 450  //货架尺寸：底部到 710，距窗口底 10px
#define SHELF_WIDTH 980   //右边到 1270，距窗口右 10px
#define SHELF_IN_HEIGHT 354 //内部浅色区域高度：顶部 20 + 浅色区 + 底部按钮区 76 = 450

#define EDGE_01 3           //货架边缘宽度
#define EDGE_02 20          

#define SLOT_COUNT 3       //货架槽位数
#define SLOT_WIDTH 200     //小丑牌显示尺寸 176×239，槽位四周多留边
#define SLOT_HEIGHT 272    
#define SLOT_GAP 40        //槽位之间的间隔

#define SLOT_X_OFFSET 150  //三个槽位在 980 宽货架内水平居中
#define SLOT_Y_OFFSET 28

#define JOKER_TEX_W 176    //小丑牌绘制尺寸
#define JOKER_TEX_H 239
#define JOKER_TEX_X_OFF ((SLOT_WIDTH - JOKER_TEX_W) / 2)
#define JOKER_TEX_Y_OFF ((SLOT_HEIGHT - JOKER_TEX_H) / 2)

#define DESC_X_OFFSET (EDGE_02 + 16)             //简介条距货架左边
#define DESC_Y_OFFSET (SLOT_Y_OFFSET + SLOT_HEIGHT + 8) //简介条位于槽位下方
#define DESC_WIDTH (SHELF_WIDTH - 2 * EDGE_02 - 2 * 16) //简介条宽度
#define DESC_HEIGHT 44                            //简介条高度

#define BUTTON_WIDTH 160    //按钮尺寸
#define BUTTON_HEIGHT 45

#define FLASH_TIME 0.15f    //闪光时间

int Jokers[JOKERS_COUNT] = {0};                                              //存储相应位置的小丑牌是(1)否(0)被买走
int weight[JOKERS_COUNT] = {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1};      //权重数组，与权之和的比值为抽出的概率
int chosed[SHOP_ITEM_COUNT];                                                 //刷新前一轮已展出的小丑牌不能出现在刷新后
int slots_chosen[SHOP_ITEM_COUNT] = {0};                                     //槽位是（1）否（0）被选中
                                          
int Joker_Num = 0;                                                           //买了的小丑数量

Joker Shop_Items[SHOP_ITEM_COUNT];          //商品数组
Joker EMPTY =
{
    -1,
    NULL,
    NULL,
    NULL,
    -1,
    0
};                                         //空槽位
Texture2D JOKERS[21];                      //小丑牌纹理数组

static const char *JOKER_FILE_NAMES[JOKERS_COUNT] = {                     //纹理文件名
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
float flash_time = 0.0;                        //实时闪光时间
int Update_Money = 2;                          //刷新金额


Vector2 SHELF_INIT = { SHELF_X , SHELF_Y };    //货架初始位置
Vector2 shelf;                                 //货架实时位置
Vector2 P_Update;                              //刷新按钮
Vector2 P_Sell;                                //出售按钮
Vector2 shelf_no;                              //窗格位置    

Color SHELF_COL = { 22 , 20 , 48 , 245 };      //上层颜色：深靛紫
Color EDGE_COL = { 74 , 56 , 160 , 255 };      //底色/外框：紫罗兰
Color SHELF_IN_COL = { 44 , 54 , 108 , 255 };  //窗格颜色：蓝紫
Color DESC_COL = { 62 , 76 , 148 , 240 };      //简介背景：比窗格稍亮的蓝紫

Color RARITY[3] = { { 0 , 177 , 255 , 255 } , { 98 , 255 , 190 , 255 } , { 129 , 0 , 255 , 255 } };  //稀有度相应的颜色

Color BUTTON_U   = { 242, 193, 78, 255 };      //按钮颜色
Color BUTTON_B = { 72, 189, 170, 255 };

Color BUTTON_TEXT = { 26, 22, 48, 255 };       //按钮上文本的颜色

Color FLASH = { 255, 255, 255, 90 };           //闪光

Rectangle slot_Area[SLOT_COUNT];               //槽位矩形  

Rectangle Update_Button;                       //按钮矩形
Rectangle Buy_Button;

static Font SHOP_FONT;                         //加载字体
static int shop_font_own = 0;
static int shop_resources_loaded = 0;

static const char *SHOP_FONT_CHARS =
    "一三丑个为之于会位余使倍六具出分剩加包半卡印古可合同含四回奸如婪子对小峰帜开弃张心怒怪打敏数方旗时明暴有机条果桃梅槽模次欲段每滑片牌狂狡猾率疯的码神秘积稽空第等筹算精红聪自色花若计让诈贪跨身还野错阴阶险随顺食黑"
    "刷新购买简介"
    "$×0123456789+-(),.:/ "
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";

static void Shop_LoadResources(void)       //加载资源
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

static void Shop_UnloadResources(void)   //释放资源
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
    Update_Money = SHOP_UPDATE_BASED_PRICE;
    for(int i = 0; i < SHOP_ITEM_COUNT; i++){
        chosed[i] = -1;
    }
    if(round_no == 1){
        for(int i = 0; i < JOKERS_COUNT; i++){
            Jokers[i] = 0;
        }
    }
    for(int i = 0; i < SHOP_ITEM_COUNT; i++){
        slots_chosen[i] = 0;
    }
    Joker_Num = 0;
    for(int i = 0; i < JOKERS_COUNT; i++){
        if(Jokers[i] == 1){
            Joker_Num++;
        }
    }
}
POS Mouse_Movements(void)               //检测鼠标位置
{
    Vector2 Mouse = GetMousePosition();
    for (int i = 0; i < SLOT_COUNT; i++) {
        if (CheckCollisionPointRec(Mouse, slot_Area[i])) {
            return (POS)(SLOT_01 + i);
        }
    }
    if (CheckCollisionPointRec(Mouse, Update_Button)) {
        return BUTTON_01;
    }
    if (CheckCollisionPointRec(Mouse, Buy_Button)) {
        return BUTTON_02;
    }
    return OUT;
}



int Shop_Draw(void)                                 //绘制商店
{
    POS M;//鼠标位置

    time_no = GetTime() - Btime;                    //进入商店计时

    shelf.x = SHELF_X;
    shelf.y = SHELF_Y + (g * time_no * time_no)/2;  //实时货架位置

    float sx = shelf.y < SHELF_Y_E ? shelf.x : SHELF_X_E;
    float sy = shelf.y < SHELF_Y_E ? shelf.y : SHELF_Y_E;    //实际使用的货架位置

    DrawRectangle(sx , sy , SHELF_WIDTH , SHELF_HEIGHT , EDGE_COL);                                                      //底色矩形
    DrawRectangle(sx + EDGE_01 , sy + EDGE_01 , SHELF_WIDTH - 2 * EDGE_01 , SHELF_HEIGHT - 2 * EDGE_01 , SHELF_COL);     //货架主体
    DrawRectangle(sx + EDGE_02 , sy + EDGE_02 , SHELF_WIDTH - 2 * EDGE_02 , SHELF_IN_HEIGHT , SHELF_IN_COL);             //槽位底色矩形
    DrawRectangle(sx + DESC_X_OFFSET , sy + DESC_Y_OFFSET , DESC_WIDTH , DESC_HEIGHT , DESC_COL);                        //简介槽

    for (int i = 0; i < SLOT_COUNT; i++) {          //绘制三个槽位
        Rectangle slot = {
            sx + SLOT_X_OFFSET + i * (SLOT_WIDTH + SLOT_GAP),
            sy + SLOT_Y_OFFSET,
            SLOT_WIDTH,
            SLOT_HEIGHT
        };                                                      //定位槽位矩形
        DrawRectangleRec(slot, RARITY[Shop_Items[i].rarity]);   //稀有度底色
        if (Shop_Items[i].id >= 0 && Shop_Items[i].id < JOKERS_COUNT && JOKERS[Shop_Items[i].id].id != 0) {
            Texture2D tex = JOKERS[Shop_Items[i].id];
            DrawTexturePro(tex,
                (Rectangle){ 0, 0, (float)tex.width, (float)tex.height },
                (Rectangle){ slot.x + JOKER_TEX_X_OFF, slot.y + JOKER_TEX_Y_OFF,
                            JOKER_TEX_W, JOKER_TEX_H },
                (Vector2){ 0, 0 }, 0, WHITE);
        }
        slot_Area[i] = (Rectangle){ slot.x + JOKER_TEX_X_OFF, slot.y + JOKER_TEX_Y_OFF,  //获取小丑牌位置矩形
                                    JOKER_TEX_W, JOKER_TEX_H };                  
    }
    Buy_Button = (Rectangle){sx + SHELF_WIDTH/2 - EDGE_02 - BUTTON_WIDTH,        //定位按钮
                             sy + EDGE_02 + SHELF_IN_HEIGHT + 15,
                             BUTTON_WIDTH, BUTTON_HEIGHT};
    
    Update_Button = (Rectangle){sx + SHELF_WIDTH/2 + EDGE_02,
                             sy + EDGE_02 + SHELF_IN_HEIGHT + 15,
                             BUTTON_WIDTH, BUTTON_HEIGHT};

    DrawRectangleRounded(Buy_Button,0.5,10,BUTTON_B);                            //绘制按钮
    DrawRectangleRounded(Update_Button,0.5,10,BUTTON_U);

    DrawText("UPDATE",Update_Button.x + 8,Update_Button.y + 5,35,BUTTON_TEXT);   //按钮文本
    DrawText("BUY",Buy_Button.x + 45,Buy_Button.y + 5,35,BUTTON_TEXT);

    DrawTextEx(SHOP_FONT, TextFormat("$%d", Update_Money),                       //刷新金额文本
        (Vector2){ Update_Button.x + BUTTON_WIDTH + 16, Update_Button.y - 5 },
        45, 5, BUTTON_U);

    int s=0;
    for(int i = 0; i < SHOP_ITEM_COUNT; i++){
        if(slots_chosen[i]) s = 1;
    }
    if(!s)DrawRectangleRounded(Buy_Button,0.5,10,FLASH);                          //如果没有选中某一张小丑牌，那么购买按钮变灰

    {
        int Bought_Jokers[JOKER_MAX];  //已买小丑牌的编号数组
        int bought_count = 0;          //已买小丑牌数量
        for(int i = 0; i < JOKERS_COUNT && bought_count < JOKER_MAX; i++){
            if(Jokers[i]){
                Bought_Jokers[bought_count] = i;
                bought_count++;
            }
        }         
        if(bought_count > 0){
            float y = 10;                                                     //已买小丑牌放置位置
            float total_width = bought_count * 176 + (bought_count - 1) * 15;
            float x_start = 290 + (980 - total_width) / 2.0f;

            for(int i = 0; i < bought_count; i++){                            //绘制已买小丑牌
                int id = Bought_Jokers[i];
                if(id < 0 || id >= JOKERS_COUNT || JOKERS[id].id == 0) continue;
                DrawTexturePro(JOKERS[id],
                    (Rectangle){ 0, 0, (float)JOKERS[id].width, (float)JOKERS[id].height },
                    (Rectangle){ x_start + i * (176 + 15), y, JOKER_TEX_W, JOKER_TEX_H },
                    (Vector2){ 0, 0 }, 0, WHITE);
            }
        }
    }

    M = Mouse_Movements();                                                      //获取鼠标位置
    int desc_idx = -1;                                                          //要绘制简介的槽位，即已经点击选择的槽位
    if (slots_chosen[0]) desc_idx = 0;
    else if (slots_chosen[1]) desc_idx = 1;
    else if (slots_chosen[2]) desc_idx = 2;

    if (desc_idx >= 0 && desc_idx < SLOT_COUNT && Shop_Items[desc_idx].id >= 0) {  
        const char *desc = Shop_Items[desc_idx].desc ? Shop_Items[desc_idx].desc : "";
        const int price = Shop_Items[desc_idx].price ? Shop_Items[desc_idx].price : 0;
        DrawTextEx(SHOP_FONT, desc,  //简介
            (Vector2){ sx + DESC_X_OFFSET + 8, sy + DESC_Y_OFFSET + 5 }, 30, 1, WHITE);
        DrawTextEx(SHOP_FONT,"$",    //刷新金额
            (Vector2){ sx + DESC_X_OFFSET + 700, sy + DESC_Y_OFFSET + 5 }, 30, 1, WHITE);
        DrawTextEx(SHOP_FONT,TextFormat("%d",price),
            (Vector2){ sx + DESC_X_OFFSET + 715, sy + DESC_Y_OFFSET + 5 }, 30, 1, WHITE);
    }

    if(slots_chosen[0])DrawRectangleRounded(slot_Area[0],0.5,10,FLASH);   //如果某个槽位被选中，那么变灰
    else if(slots_chosen[1])DrawRectangleRounded(slot_Area[1],0.5,10,FLASH);
    else if(slots_chosen[2])DrawRectangleRounded(slot_Area[2],0.5,10,FLASH);

    switch(M){
    case SLOT_01:{//点一下槽位选中，再次点击解除选中
        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && slots_chosen[0] && !slots_chosen[1] && !slots_chosen[2]){
            slots_chosen[0] = 0;
        }
        else if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !slots_chosen[0] && !slots_chosen[1] && !slots_chosen[2]){
            slots_chosen[0] = 1;
        }
        break;
    }
    
    case SLOT_02:{
        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && slots_chosen[1] && !slots_chosen[2] && !slots_chosen[0]){
            slots_chosen[1] = 0;
        }
        else if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !slots_chosen[1] && !slots_chosen[2] && !slots_chosen[0]){
            slots_chosen[1] = 1;
        }
        break;
    }
    
    case SLOT_03:{
        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && slots_chosen[2] && !slots_chosen[1] && !slots_chosen[0]){
            slots_chosen[2] = 0;
        }
        else if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !slots_chosen[2] && !slots_chosen[1] && !slots_chosen[0]){
            slots_chosen[2] = 1;
        }
        break;
    }
    
    case BUTTON_01:{  //点击刷新按钮，闪光并刷新
        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
            flash_time = FLASH_TIME;
            if(money >= Update_Money)
                Shop_Update();
        }
        if(flash_time > 0.0){
                flash_time -= GetFrameTime();
                if(flash_time < 0.0) flash_time = 0.0;
            }
        float k = flash_time / FLASH_TIME;
        Color flash_color = {255, 255, 255, (unsigned char)(90*k)};
        DrawRectangleRounded(Update_Button,0.5,10,flash_color);
        
        
        break;
    }
    
    case BUTTON_02:{  //点击购买按钮，闪光并购买
        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
            flash_time = FLASH_TIME;
            for(int i = 0; i < SHOP_ITEM_COUNT; i++){
                if(slots_chosen[i] && Shop_Items[i].id >= 0 && money >= Shop_Items[i].price && Joker_Num < JOKER_MAX){
                    if(Shop_Buy(i) == 0) break;
                }
            }
            
        }
        if(flash_time > 0.0){
                flash_time -= GetFrameTime();
                if(flash_time < 0.0) flash_time = 0.0;
            }
        float k = flash_time / FLASH_TIME;
        Color flash_color = {255, 255, 255, (unsigned char)(90*k)};
        DrawRectangleRounded(Buy_Button,0.5,10,flash_color);

        break;
        
    }
    
    default:break;
    }
    return 0;
}



double rand01(void){
    return (double)rand()/((double)RAND_MAX + 1);
}

static int WeightedPick(const int weights[], const int blocked[], int n) //按权重抽取一个小丑牌id
{
    int total = 0;

    for (int i = 0; i < n; i++) {    //累加权重
        if (!blocked[i]) {
            total += weights[i];
        }
    }

    if (total <= 0) {
        return -1;   //没有可选项
    }

    double r = rand01() * total;     //取随机

    for (int i = 0; i < n; i++) {
        if (blocked[i]) continue;

        if (r < weights[i]) {
            return i;
        }
        r -= weights[i];
    }                                //判定随机数落在哪个权重区间

    return -1;       
}

Joker *Shop_Select(void)             //抽三张小丑牌
{
    int blocked[JOKERS_COUNT] = {0}; //不能抽到的小丑牌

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
    money -= Update_Money;
    Update_Money += 2;
    for(int i = 0; i < SHOP_ITEM_COUNT; i++){    //解除选定
        slots_chosen[i] = 0;
    }
}

int Shop_Buy(int slot)
{
    //检查购买异常
    if(slot < 0 || slot >= SHOP_ITEM_COUNT){
        return -1;
    }
    int id = Shop_Items[slot].id;
    if(id < 0 || id >= JOKERS_COUNT || Jokers[id]){
        return -1;
    }
    if(Joker_Num >= JOKER_MAX){
        return -1;
    }
    int price = Shop_Items[slot].price;
    if(price < 0 || money < price){
        return -1;
    }                                                          

    money -= price;
    Jokers[id] = 1;                                            //标记已购买
    slots_chosen[slot] = 0;                                    //清除槽位选择状态
    Joker_Num = 0;                                             //初始化已买小丑牌数
    for(int i = 0; i < JOKERS_COUNT; i++){                     //检查已买小丑牌数
        if(Jokers[i]){
            Joker_Num++;
        }
    }

    int blocked[JOKERS_COUNT] = {0};                           //排除不可选中小丑牌
    //已买的不可选
    for (int i = 0; i < JOKERS_COUNT; i++) {
        if (Jokers[i]) {
            blocked[i] = 1;
        }
    }
    //没选中的已经展示出来的和上一轮已经出现的小丑牌不可选
    for(int i = 0; i < SHOP_ITEM_COUNT; i++){
        if(i != slot && Shop_Items[i].id >= 0 && Shop_Items[i].id < JOKERS_COUNT){
            blocked[Shop_Items[i].id] = 1;
        }
        if(chosed[i] >= 0 && chosed[i] < JOKERS_COUNT){
            blocked[chosed[i]] = 1;
        }
    }
    //抽小丑牌
    int Id = WeightedPick(weight, blocked, JOKERS_COUNT);
    if(Id < 0){
        Shop_Items[slot] = EMPTY;
        chosed[slot] = -1;
    }else{
        Shop_Items[slot] = joker_database[Id];
        chosed[slot] = Shop_Items[slot].id;
    }

    return 0;
}
//测试程序
#ifdef SHOP_STANDALONE
int main(void)
{
    srand((unsigned)time(NULL));
    InitWindow(1280,720,"test");
    Shop_Init();
    Shop_Select();
    while(!WindowShouldClose()){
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
