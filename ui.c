#include<stdio.h>

#include"ui.h"
#include"Cards(origin).h"

int target = 300;
int money = 4;
int round_no;

int score;
int plays;
int discards;
int hand[HAND_SIZE];//定义手牌，代表手牌序号
int hand_cnt = HAND_SIZE;

int main(void)
{

    //---------- 随机配色主题 ----------
    Theme theme = THEMES[rand() % THEME_COUNT];
    //---------- 随机卡背样式 ----------
    int back_type = rand()%9;
    //---------- 窗口创建 ----------
    InitWindow(BG_WIDTH, BG_HEIGHT, TITLE);
    SetTargetFPS(60);

    //---------- 卡牌加载 ----------
    Texture2D card_tex[52];
    for(int i = 0; i < 52; i++){
            char card_path[256];
            snprintf(card_path, sizeof(card_path), "%scard%s%s.png", CARD_DIR, SUIT_NAME[poker[i].suit], RANK_NAME[poker[i].rank]);
            //printf("%s\n", path);
            card_tex[i] = LoadTexture(card_path);
    }
    //卡牌加载检查
    for(int i = 0; i < 52; i++){
        if (card_tex[i].id == 0) {
            printf("纹理加载失败！\n");
            CloseWindow();
            return 1;
        }
    }
    //---------- 卡背加载 ----------
    Texture2D back_tex[9];
    for(int i = 0; i < 9; i++){
        char back_path[256];
        char * back_color[3] = {"blue", "green", "red"};
        int back_number[3] = {2, 4, 5};
        snprintf(back_path, sizeof(back_path), "%scardBack_%s%d.png", CARD_DIR, back_color[i/3], back_number[i%3]);
        //printf("%s\n", back_path);
        back_tex[i] = LoadTexture(back_path);
    }
    //卡背加载检查
    for(int i = 0; i < 9; i++){       
        if (back_tex[i].id == 0) {
            printf("纹理加载失败！\n");
            CloseWindow();
            return 1;
        }
    }
    while(!WindowShouldClose()){
        //绘图
        BeginDrawing();
        ClearBackground(WHITE);
        
        //---------- 背景绘制 ----------
        DrawRectangleGradientV(0, 0, BG_WIDTH, BG_HEIGHT, theme.bgTop, theme.bgBottom);
        DrawCircleGradient(CIRCLE_CENTER, RADIUS, theme.glowInner, theme.glowOuter);

        //---------- 计分板绘制 ----------
        draw_panel(target, score, money, round_no, plays, discards);

        //---------- 卡牌绘制 ----------
        for(int i = 0; i < hand_cnt; i++){
            if(hand[i] < 0 || hand[i] >= 52) continue; //越界保护
            DrawTexturePro(
                card_tex[hand[i]],
                //纹理裁剪大小
                (Rectangle){ 0, 0, (float)card_tex[hand[i]].width, (float)card_tex[hand[i]].height },
                //绘制位置（左上坐标x， y， 宽， 高）
                (Rectangle){ HAND_LEFT_GAP + i*HAND_STEP, HAND_UP_GAP + ARC*(i - (hand_cnt - 1)/2)*(i - (hand_cnt - 1)/2), CARD_TEX_WIDTH, CARD_TEX_HEIGHT },
                //旋转中心
                (Vector2){ 56, 76 },
                //旋转角度
                TILT*(i - (hand_cnt - 1)/2),
                //染色
                WHITE
            );
        }        

        //---------- 卡背绘制 ----------
        DrawTexturePro(
                back_tex[back_type],
                //纹理裁剪大小
                (Rectangle){ 0, 0, (float)back_tex[back_type].width, (float)back_tex[back_type].height },
                //绘制位置（左上坐标x， y， 宽， 高）
                (Rectangle){ BACK_X, BACK_Y, CARD_TEX_WIDTH, CARD_TEX_HEIGHT },
                //旋转中心
                (Vector2){ 56, 76 },
                //旋转角度
                0,
                //染色
                WHITE
            );

        //---------- 按钮绘制 ----------
        EndDrawing();
        //事件处理
    }

    //---------- 卡牌显存释放 ----------
    for(int i = 0; i < 52; i++){
        UnloadTexture(card_tex[i]);
    }

    //---------- 卡背显存释放 ----------
    for(int i = 0; i < 9; i++){
        UnloadTexture(back_tex[i]);
    }

    CloseWindow();
    return 0;
}

void draw_panel(int target, int score, int money, int round_no, int plays, int discards)
{
    DrawRectangle(PANEL_X, PANEL_Y, PANEL_WIDTH, PANEL_HEIGHT, PANEL_BG_COLOR);
}