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

int Jokers[JOKERS_COUNT] = {0};//本局买过的小丑牌，卖出后仍然保留记录
int weight[JOKERS_COUNT] = {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1};      //权重数组，与权之和的比值为抽出的概率
int chosed[SHOP_ITEM_COUNT];                                                 //刷新前一轮已展出的小丑牌不能出现在刷新后
int slots_chosen[SHOP_ITEM_COUNT] = {0};                                     //槽位是（1）否（0）被选中
                                          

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
static float shop_time = 0;//商店入场时间
static const float shop_duration = 0.36f;
float flash_time = 0.0;                        //实时闪光时间
int Update_Money = 2;                          //刷新金额


Vector2 SHELF_INIT = { SHELF_X , SHELF_Y };    //货架初始位置
Vector2 shelf;                                 //货架实时位置
Vector2 P_Update;                              //刷新按钮
Vector2 P_Sell;                                //出售按钮
Vector2 shelf_no;                              //窗格位置    

Color SHELF_COL = { 22 , 20 , 48 , 245 };      //上层颜色：深靛紫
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

void Shop_UnloadResources(void)   //释放资源
{
    if (!shop_resources_loaded) return;
    for (int i = 0; i < JOKERS_COUNT; i++) {
        if (JOKERS[i].id != 0) UnloadTexture(JOKERS[i]);
    }
    if (shop_font_own) UnloadFont(SHOP_FONT);
    shop_resources_loaded = 0;
}


void Shop_ResetRun(void)//只在开始新的一局时重置
{
    for(int i = 0; i < JOKERS_COUNT; i++)
        Jokers[i] = 0;
    joker_slot_init();
}

static int Shop_FreeSlot(void)//查找当前空槽
{
    for(int i = 0; i < MAX_JOKER_SLOT; i++){
        if(joker_slots[i].id == -1)return i;
    }
    return -1;
}

static bool Shop_CanBuy(int slot)//购买按钮和实际扣款共用判断
{
    if(slot < 0 || slot >= SHOP_ITEM_COUNT)return false;
    Joker item = Shop_Items[slot];
    return item.id >= 0 && item.id < JOKERS_COUNT && !Jokers[item.id]
        && item.price >= 0 && money >= item.price && Shop_FreeSlot() >= 0;
}

Rectangle Shop_OwnedRec(int slot)//小丑牌绘制和点击使用同一个矩形
{
    float step = JOKER_SLOT_REC.width / MAX_JOKER_SLOT;
    float height = JOKER_SLOT_REC.height - 12;
    float width = height * JOKER_TEX_W / JOKER_TEX_H;
    float x = JOKER_SLOT_REC.x + slot * step + (step - width) / 2;
    return (Rectangle){x, JOKER_SLOT_REC.y + 6, width, height};
}

void Shop_DrawOwned(void)//只绘制当前持有的小丑牌
{
    if(!shop_resources_loaded)return;
    for(int i = 0; i < MAX_JOKER_SLOT; i++){
        int id = joker_slots[i].id;
        if(id < 0 || id >= JOKERS_COUNT || !JOKERS[id].id)continue;
        DrawTexturePro(
            JOKERS[id],
            (Rectangle){0, 0, JOKERS[id].width, JOKERS[id].height},
            Shop_OwnedRec(i),
            (Vector2){0, 0}, 0, WHITE
        );
    }
}

bool Shop_Ready(void)//货架弹入完成
{
    return shop_time >= shop_duration;
}

void Shop_UpdateEntrance(void)//每帧只更新一次，招牌和货架同步
{
    shop_time = (float)(GetTime() - Btime);
}

float Shop_Progress(void)//招牌和货架共用进度，末尾轻微回弹
{
    if(Shop_Ready())return 1;
    float t = shop_time / shop_duration - 1;
    return 1 + 1.6f * t*t*t + 0.6f * t*t;
}

float Shop_OffsetY(void)//货架和下一关按钮共用偏移量
{
    return (BG_HEIGHT - SHELF_Y_E) * (1 - Shop_Progress());
}

static POS flash_button = OUT;

void Shop_Init(void)//每次进入商店时重置货架
{
    Shop_LoadResources();
    Btime = GetTime();
    shop_time = 0;
    Update_Money = SHOP_UPDATE_BASED_PRICE;
    flash_time = 0;
    flash_button = OUT;
    for(int i = 0; i < SHOP_ITEM_COUNT; i++){
        Shop_Items[i] = EMPTY;
        chosed[i] = -1;
        slots_chosen[i] = 0;
    }
}

POS Mouse_Movements(Vector2 Mouse)               //检测鼠标位置
{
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



int Shop_Draw(Vector2 mouse_world_vector)                                 //绘制商店
{
    POS M;//鼠标位置


    /*原来的货架下落动画
    shelf.x = SHELF_X;
    shelf.y = SHELF_Y + (g * time_no * time_no)/2;  //实时货架位置

    float sx = shelf.y < SHELF_Y_E ? shelf.x : SHELF_X_E;
    float sy = shelf.y < SHELF_Y_E ? shelf.y : SHELF_Y_E;    //实际使用的货架位置
    */

    //货架从下方弹入
    float sx = SHELF_X_E;
    float sy = SHELF_Y_E + Shop_OffsetY();

    DrawRectangle(sx , sy , SHELF_WIDTH , SHELF_HEIGHT , PANEL_RED_COLOR);                                                      //底色矩形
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

    //商店弹出完成后才允许操作
    M = Shop_Ready() ? Mouse_Movements(mouse_world_vector) : OUT;
    int desc_idx = -1;                                                          //要绘制简介的槽位，即已经点击选择的槽位
    if (slots_chosen[0]) desc_idx = 0;
    else if (slots_chosen[1]) desc_idx = 1;
    else if (slots_chosen[2]) desc_idx = 2;

    if (desc_idx >= 0 && desc_idx < SLOT_COUNT && Shop_Items[desc_idx].id >= 0) {  
        const char *desc = Shop_Items[desc_idx].desc ? Shop_Items[desc_idx].desc : "";
        const int price = Shop_Items[desc_idx].price ? Shop_Items[desc_idx].price : 0;
        DrawTextEx(SHOP_FONT, desc,  //简介
            (Vector2){ sx + DESC_X_OFFSET + 8, sy + DESC_Y_OFFSET + 5 }, 30, 1, WHITE);
        DrawTextEx(SHOP_FONT, TextFormat("$%d", price),//小丑牌价格
            (Vector2){ sx + DESC_X_OFFSET + 700, sy + DESC_Y_OFFSET + 5 }, 30, 1, PANEL_GOLD_COLOR);
    }

    if(slots_chosen[0])DrawRectangleRounded(slot_Area[0],0.5,10,FLASH);   //如果某个槽位被选中，那么变灰
    else if(slots_chosen[1])DrawRectangleRounded(slot_Area[1],0.5,10,FLASH);
    else if(slots_chosen[2])DrawRectangleRounded(slot_Area[2],0.5,10,FLASH);

    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        if(M >= SLOT_01 && M <= SLOT_03){
            int slot = M - SLOT_01;
            if(Shop_Items[slot].id >= 0){
                if(desc_idx >= 0)slots_chosen[desc_idx] = 0;
                if(desc_idx != slot)slots_chosen[slot] = 1;
            }
        }else if(M == BUTTON_01 && money >= Update_Money){
            Shop_Update();
            flash_button = M;
            flash_time = FLASH_TIME;
        }else if(M == BUTTON_02 && Shop_Buy(desc_idx) == 0){
            flash_button = M;
            flash_time = FLASH_TIME;
        }
    }

    //金币不足、未选牌或没有空槽时禁用对应按钮
    Color disabled = {10, 12, 26, 155};
    if(money < Update_Money)
        DrawRectangleRounded(Update_Button, 0.5f, 10, disabled);
    if(desc_idx < 0 || !slots_chosen[desc_idx] || !Shop_CanBuy(desc_idx))
        DrawRectangleRounded(Buy_Button, 0.5f, 10, disabled);

    if(flash_time > 0){
        Rectangle btn = flash_button == BUTTON_01 ? Update_Button : Buy_Button;
        DrawRectangleRounded(btn, 0.5f, 10, Fade(WHITE, 0.35f * flash_time / FLASH_TIME));
        flash_time -= GetFrameTime();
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
    if(money < Update_Money)return;
    Shop_Select();
    money -= Update_Money;
    Update_Money += 2;
    for(int i = 0; i < SHOP_ITEM_COUNT; i++){    //解除选定
        slots_chosen[i] = 0;
    }
}

int Shop_Sell(int slot)//卖出后保留本局购买记录
{
    if(slot < 0 || slot >= MAX_JOKER_SLOT)return -1;
    Joker item = joker_slots[slot];
    if(item.id < 0 || item.id >= JOKERS_COUNT || item.price < 0)return -1;

    money += item.price / 2;
    Delete(joker_slots, slot);
    return 0;
}

int Shop_Buy(int slot)
{
    if(!Shop_CanBuy(slot))return -1;
    int id = Shop_Items[slot].id;
    int index = Shop_FreeSlot();
    joker_slots[index] = Shop_Items[slot];//当前持有，按槽位顺序计分
    Jokers[id] = 1;//本局已购买，刷新时排除
    money -= Shop_Items[slot].price;
    slots_chosen[slot] = 0;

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
    Shop_ResetRun();
    Shop_Init();
    Shop_Select();
    while(!WindowShouldClose()){
        BeginDrawing();
        ClearBackground(WHITE);
        Shop_UpdateEntrance();
        Shop_DrawOwned();
        Shop_Draw(GetMousePosition());
        EndDrawing();
    }
    Shop_UnloadResources();
    CloseWindow();
    return 0;
}
#endif
