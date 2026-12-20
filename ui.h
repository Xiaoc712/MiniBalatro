#ifndef UI_H
#define UI_H

#include<raylib.h>
#include "cards.h"



// ---------- 窗口信息 ----------
#define BG_WIDTH  1280
#define BG_HEIGHT 720
#define TITLE  "MiniBalatro"

// ---------- 背景信息 ----------
#define RADIUS 460

static const Vector2 CIRCLE_CENTER = { BG_WIDTH / 2, (int)(BG_HEIGHT*(0.44)) };

// ---------- 配色主题 ----------
typedef struct {
    Color bgTop;        // 背景上
    Color bgBottom;     // 背景下
    Color glowInner;    // 光晕中心
    Color glowOuter;    // 光晕边缘
} Theme;
 
static const Theme THEMES[] = {
    // 紫色
    { { 58, 38, 96, 255 }, { 16, 11, 30, 255 }, { 150, 100, 230, 55 }, { 150, 100, 230, 0 } },
    // 绿色
    { { 58, 116, 92, 255 }, { 18, 46, 37, 255}, { 120, 200, 165, 70 }, { 90, 170, 135, 0 } }
};
#define THEME_COUNT 2

// ---------- 卡面路径信息 ----------
static const char *SUIT_NAME[4] = { "Hearts", "Spades", "Clubs", "Diamonds" };
static const char *RANK_NAME[13] = { "2","3","4","5","6","7","8","9","10","J","Q","K","A" };

#define CARD_DIR "./resource/poker_card1/PNG/Cards/"

// ---------- 字体加载信息 ----------
#define FONT_PATH "./resource/font/fusion-pixel-12px-proportional-zh_hans.ttf"
static const char *CN_TEXT =
    "目标分数出牌弃牌金币回合剩余牌堆小丑购买下一关通关失败继续开始游戏商店至少得分奖励理牌"
    "0123456789/$:()+- "
    "，。：；！？、（）【】·…—"
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";


// ---------- 计分面板信息 ----------
//主背景
#define PANEL_X 30 //面板左上角
#define PANEL_Y 0
#define PANEL_WIDTH 248
#define PANEL_HEIGHT 720
#define EDGELINE_WIDTH 3//描边宽度
static const Color PANEL_GREY_COLOR = {45, 56, 58, 245};//计分板底层背景
static const Color PANEL_EDGELINE_COLOR = {0, 100, 168, 255};//计分板描边
//目标分数控件
static const Rectangle PANEL_TARGET_DOWN_REC = {38, 10, 232, 180};
static const Rectangle PANEL_TARGET_BG_REC = {42, 50, 224, 136};
static const Rectangle PANEL_TARGET_UP_REC = {125, 70, 130, 95};
static const Rectangle PANEL_TARGET_BAR_REC = {42, 14, 224, 32};//顶端横条
static const Color PANEL_BGBLUE_COLOR = {13, 59, 97, 250};
static const Vector2 PANEL_TARGET_TEXT_VECTOR = {158, 75};
static const Vector2 PANEL_TARGET_VECTOR = {190, 91};
static const Vector2 PANEL_BONUS_VECTOR = {190, 131};
//回合分数控件
static const Rectangle PANEL_SCORE_BG_REC = {38, 198, 232, 58};
static const Rectangle PANEL_SCORE_UP_REC = {88, 204, 174, 46};
static const Color PANEL_BLACK_COLOR = {22, 33, 35, 255};//控件上层颜色
static const Vector2 PANEL_ROUND_SCORE_TEXT_VECTOR = {48, 205};
static const Vector2 PANEL_SCORE_TEXT_VECTOR = {48, 227};
static const Vector2 PANEL_SCORE_VECTOR = {176, 196};
//计算分数控件
static const Rectangle PANEL_SCORE_CAL_BG_REC = {38, 264, 232, 149};
static const Rectangle PANEL_SCORE_CAL_LEFT_REC = {48, 338, 86, 64};
static const Rectangle PANEL_SCORE_CAL_RIGHT_REC = {174, 338, 86, 64};
static const Color PANEL_BLUE_COLOR = {0, 144, 253, 255};//左侧筹码蓝
static const Color PANEL_RED_COLOR = {254, 74, 64, 255};//右侧倍率红
static const Vector2 PANEL_CHIP_VECTOR = {93, 351};//筹码位置
static const Vector2 PANEL_X_VECTOR = {142, 342};
static const Vector2 PANEL_MUL_VECTOR = {218, 351};//倍率位置
//出牌弃牌控件
static const Rectangle PANEL_PLAYCARD_REC = {43, 421, 100, 85};
static const Rectangle PANEL_PLAYCARD_UP_REC = {49, 448, 88, 50};
static const Rectangle PANEL_DISCARD_REC = {165, 421, 100, 85};
static const Rectangle PANEL_DISCARD_UP_REC = {171, 448, 88, 50};
static const Vector2 PANEL_PLAY_VECTOR = {77, 422};
static const Vector2 PANEL_PLAY_CNT_VECTOR = {95, 449};
static const Vector2 PANEL_DISCARD_VECTOR = {200, 422};
static const Vector2 PANEL_DISCARD_CNT_VECTOR = {218, 449};
//金币控件
static const Rectangle PANEL_MONEY_REC = {38, 514, 232, 80};
static const Rectangle PANEL_MONEY_UP_REC = {48, 522, 212, 64};
static const Color PANEL_GOLD_COLOR = {240, 190, 60, 255};
static const Vector2 PANEL_MONEY_VECTOR = {154, 524};
//游戏流程控件
static const Rectangle PANEL_ROUND_REC = {160, 602, 110, 110};
static const Rectangle PANEL_ROUND_UP_REC = {166, 641, 98, 63};
static const Color PANEL_ORANGE_COLOR = {240, 150, 60, 255};
static const Vector2 PANEL_ROUND_TEXT_VECTOR = {199, 610};
static const Vector2 PANEL_ROUND_VECTOR = {217, 645};
// ---------- 手牌信息 ----------
#define CARD_TEX_WIDTH 112
#define CARD_TEX_HEIGHT 152
#define HAND_STEP 84//手牌间距
#define HAND_LEFT_GAP 390//手牌与两边侧边距
#define HAND_UP_GAP 495//手牌与顶端距离
#define ARC 2.2 //弧形系数
#define TILT 2.5 //旋转系数

// ---------- 小丑牌绘制 ----------
static const Rectangle JOKER_SLOT_REC = {386, 24, 596, 152};
static const Color JOKER_SLOT_COLOR = {255, 255, 255, 14};

// ---------- 开始游戏按钮 ----------
static const Rectangle BTN_START_REC = {540, 470, 200, 70};
// ---------- 出牌弃牌按钮 ----------
static const Rectangle BTN_PLAYCARD_REC = {480, 615, 140, 65};
static const Rectangle BTN_DISCARD_REC = {744, 615, 140, 65};
static const Vector2 BTN_PLAY_VECTOR = {518, 622};
static const Vector2 BTN_DISCARD_VECTOR = {782, 622};
#define BTN_CENTER_X  682//两个按钮中心

// ---------- 理牌按钮 ----------
static const Rectangle BTN_SORT_REC = {642, 625, 80, 45};
static const Color BTN_SORT_COLOR = {250, 146, 0, 255};

// ---------- 卡背信息 ----------
#define BACK_X 1160
#define BACK_Y 580

// ---------- 事件处理 ----------
#define HAND_LIFT 25//手牌被选中时上浮量

// ---------- 函数声明 ----------
//绘图函数
void ui_load_resource();//资源加载
void ui_draw_text_center(Font font, const char * s, Vector2 vector, float fontsize, float spacing, Color color);//居中打印文字
void ui_draw_panel();//绘制计分板
void ui_draw_joker();//小丑牌绘制
void ui_draw_hand();//卡牌绘制
void ui_draw_play();//出牌绘制
void ui_draw_back(Texture2D back_tex);//卡背绘制
void ui_draw_btn();//出牌弃牌按钮绘制
void ui_draw_sort_btn();//理牌按钮绘制


//事件处理函数
Vector2 ui_screen_to_world(Vector2 mouse_screen_vector);//将鼠标点击坐标转换到画布上对应位置坐标
Rectangle ui_hand_rec(int i);//算出真实手牌位置
Rectangle ui_view_hand_rec(int i);//算出手牌显示位置
void ui_select_hand(Vector2 mouse_world_vector);//点击手牌处理,注：判定矩形是竖直的，会有略微误差

void ui_sort_suit_card(int cnt, int *v);//按花色排序
void ui_sort_rank_card(int cnt, int *v);//按点数排序
void ui_remove_hand();//将剩余手牌整理到左边
int ui_play();//出牌处理
int ui_discards();//弃牌处理
void ui_shuffle(Card * Deck, int n);//洗牌函数
int ui_fill_one_hand();//抽一张牌
void ui_start_new_game(void);//初始化函数

// ---------- UI公共接口 ----------
void ui_init(void);
void ui_update(void);
void ui_draw(void);
void ui_unload(void);
#endif