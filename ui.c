#include<stdio.h>
#include<stdlib.h>
#include<time.h>
#include<math.h>

#include"Cards(origin).h"
#include"ui.h"

int target = 300;
int money = 4;
int round_no;
int bonus = 3;//每关获胜基础奖励

int score = 0;
int plays;//出牌
int discards;//弃牌
int chip = 0;//筹码
int mul = 0;//倍率

int hand[HAND_SIZE];//定义手牌，代表手牌序号
int hand_cnt = HAND_SIZE;
int hand_selected[HAND_SIZE] = {0};//标志手牌是否被选中

Card poker[52]; //定义扑克牌身份
Card Deck[52]; //随机顺序牌库
Card * deck_top = Deck;//洗牌时指向牌堆顶

float scale = 1.0f;//窗口大小与画布大小的比例
float offX = 0.0f, offY = 0.0f;//缩放后黑边大小

Vector2 mouse_canvas_vector;//鼠标点击位置在画布上的坐标


int main(void)
{
    //---------- 生成随机数种子 ----------
    srand((unsigned)time(NULL));
    

    //按点数从小到大为扑克牌初始化，顺序为红桃2，黑桃2，梅花2，方片2，红桃3···
    for(int i = 0; i < 13; i++){
        for(int j = 0; j < 4; j++){
            poker[4 * i + j].suit = j;
            poker[4 * i + j].rank = i;
        }
    }
    /*printf("花色    点数\n");
    for(int i = 0; i < 52; i++){
            printf("%-7d %d\n",poker[i].suit,poker[i].rank);
    }*/
    for(int i = 0; i < 52; i++){
        Deck[i] = poker[i];
    }

    //---------- 洗牌 ----------
    ui_shuffle(Deck, 52);

    //---------- 发牌 ----------
    for(int i = 0; i < HAND_SIZE; i++){
        hand[i] = -1;//-1代表当前位置没有手牌
    }
    ui_fill_hand(hand);


    //---------- 随机配色主题 ----------
    Theme theme = THEMES[rand() % THEME_COUNT];
    //---------- 随机卡背样式 ----------
    int back_type = rand()%9;



    //---------- 窗口创建 ----------
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);//允许拖动边框改大小，并开启垂直同步
    InitWindow(BG_WIDTH, BG_HEIGHT, TITLE);
    SetWindowMinSize(640, 360);
    //建立虚拟画布
    RenderTexture2D canvas = LoadRenderTexture(BG_WIDTH, BG_HEIGHT);
    SetTextureFilter(canvas.texture, TEXTURE_FILTER_POINT);//优化缩放时像素效果

    //---------- 浙大校徽加载 ----------
    Texture2D zju_logo = LoadTexture("./resource/zju_logo.png");
    if (zju_logo.id == 0) {
        printf("logo 加载失败\n");
    }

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
    //---------- 字体加载 ----------
    int font_cnt = 0;
    int *font_cps = LoadCodepoints(CN_TEXT, &font_cnt);
    Font font_small = LoadFontEx(FONT_PATH, 24, font_cps, font_cnt);
    Font font_big = LoadFontEx(FONT_PATH, 60, font_cps, font_cnt);
    UnloadCodepoints(font_cps);
    //---------- 字体加载检查 ----------
    if (font_small.texture.id == 0) {
        printf("字体加载失败：%s\n", FONT_PATH);
        CloseWindow();
        return 1;
    }
    SetTextureFilter(font_small.texture, TEXTURE_FILTER_POINT);//缩放时优化像素字显示效果


    while(!WindowShouldClose()){
        //鼠标点击处理
        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
            mouse_canvas_vector = ui_screen_to_canvas(GetMousePosition());
            if(CheckCollisionPointRec(mouse_canvas_vector, BTN_PLAYCARD_REC)){//出牌

            }else if(CheckCollisionPointRec(mouse_canvas_vector, BTN_DISCARD_REC)){//弃牌

            }else{
                ui_select_hand(mouse_canvas_vector);//鼠标点击手牌判断
            }
        }
        

        //---------- 绘图，画到虚拟画布上 ----------
        BeginTextureMode(canvas);
        ClearBackground(WHITE);
        
        //---------- 背景绘制 ----------
        DrawRectangleGradientV(0, 0, BG_WIDTH, BG_HEIGHT, theme.bgTop, theme.bgBottom);
        DrawCircleGradient(CIRCLE_CENTER, RADIUS, theme.glowInner, theme.glowOuter);

        //---------- 计分板绘制 ----------
        ui_draw_panel(font_small, font_big);

        //---------- 卡牌绘制 ----------
        ui_draw_hand(card_tex);

        //---------- 卡背绘制 ----------
        ui_draw_back(back_tex[back_type]);

        //---------- 按钮绘制 ----------
        DrawRectangleRounded(BTN_PLAYCARD_REC, 0.3, 10, PANEL_BLUE_COLOR);
        DrawRectangleRounded(BTN_DISCARD_REC, 0.3, 10, PANEL_RED_COLOR);

        DrawTextEx(font_big, "出牌", BTN_PLAY_VECTOR, 48, 0, WHITE);
        DrawTextEx(font_big, "弃牌", BTN_DISCARD_VECTOR, 48, 0, WHITE);
        
        //---------- 小丑牌槽位绘制 ----------
        ui_draw_joker();
        EndTextureMode();

        //将画布等比缩放贴到窗口,留出黑边
        float window_width = (float)GetScreenWidth();
        float window_height = (float)GetScreenHeight();

        scale = fminf(window_width / BG_WIDTH, window_height / BG_HEIGHT);   //取小的比例，保证不变形
        float view_width = BG_WIDTH * scale;//绘图部分的宽
        float view_height = BG_HEIGHT * scale;//绘图部分的高
        offX = (window_width - view_width) * 0.5f;
        offY = (window_height - view_height) * 0.5f;

        BeginDrawing();
        {
            ClearBackground(BLACK);
            DrawTexturePro(
                canvas.texture,
                (Rectangle){ 0, 0, BG_WIDTH, -BG_HEIGHT },//加'-'颠倒y轴
                (Rectangle){ offX, offY, view_width, view_height },
                (Vector2){ 0, 0 }, 0.0f, WHITE);
            //浙大校徽绘制
            DrawTexturePro(
                zju_logo, 
                (Rectangle){0, 0, (float)zju_logo.width, (float)zju_logo.height},
                (Rectangle){offX + 49*scale, offY + 612*scale, 92*scale, 92*scale},
                (Vector2){0, 0},
                0, BLUE);
        }
        EndDrawing();
    }
    //---------- 浙大校徽显存释放 ----------
    if(zju_logo.id != 0)
        UnloadTexture(zju_logo);
    //---------- 卡牌显存释放 ----------
    for(int i = 0; i < 52; i++){
        UnloadTexture(card_tex[i]);
    }

    //---------- 卡背显存释放 ----------
    for(int i = 0; i < 9; i++){
        UnloadTexture(back_tex[i]);
    }

    //---------- 字体显存释放 ----------
    UnloadFont(font_small);
    UnloadFont(font_big);

    //---------- 虚拟画布显存释放 ----------
    UnloadRenderTexture(canvas);

    CloseWindow();
    return 0;
}

void ui_draw_text_center(Font font, const char * s, Vector2 vector, float fontsize, float spacing, Color color)//居中打印文字
{
    float text_width = MeasureTextEx(font, s, fontsize, 0).x;
    DrawTextEx(font, s, (Vector2){vector.x - text_width/2.0, vector.y}, fontsize, spacing, color);
}

void ui_draw_panel(Font font_small, Font font_big)//计分板绘制
{
    //主背景
    DrawRectangle(PANEL_X, PANEL_Y, PANEL_WIDTH, PANEL_HEIGHT, PANEL_GREY_COLOR);//背景底色
    DrawRectangle(PANEL_X - EDGELINE_WIDTH, PANEL_Y, EDGELINE_WIDTH, PANEL_HEIGHT, PANEL_EDGELINE_COLOR);
    DrawRectangle(PANEL_X + PANEL_WIDTH, PANEL_Y, EDGELINE_WIDTH, PANEL_HEIGHT, PANEL_EDGELINE_COLOR);
    
    //绘制目标分数控件
    DrawRectangleRounded(PANEL_TARGET_DOWN_REC, 0.1, 10, PANEL_BLACK_COLOR);
    DrawRectangleRounded(PANEL_TARGET_BG_REC, 0.15, 10, PANEL_BGBLUE_COLOR);
    DrawRectangleRounded(PANEL_TARGET_UP_REC, 0.3, 10, PANEL_BLACK_COLOR);
    DrawRectangleRounded(PANEL_TARGET_BAR_REC, 0.35, 10, PANEL_BLUE_COLOR);

    DrawTextEx(font_small, "至少得分", PANEL_TARGET_TEXT_VECTOR, 24, 0, WHITE);
    ui_draw_text_center(font_big, TextFormat("%d",target), PANEL_TARGET_VECTOR, 48, 0, PANEL_RED_COLOR);
    ui_draw_text_center(font_small, TextFormat("%d $", bonus), PANEL_BONUS_VECTOR, 36, 0, PANEL_GOLD_COLOR);
    
    //回合分数控件
    DrawRectangleRounded(PANEL_SCORE_BG_REC, 0.3, 10, PANEL_BLACK_COLOR);//下层
    DrawRectangleRounded(PANEL_SCORE_UP_REC, 0.35, 10, PANEL_GREY_COLOR);//上层

    DrawTextEx(font_small, "回合", PANEL_ROUND_SCORE_TEXT_VECTOR, 22, 0, WHITE);
    DrawTextEx(font_small, "分数", PANEL_SCORE_TEXT_VECTOR, 22, 0, WHITE);
    ui_draw_text_center(font_big, TextFormat("%d",score), PANEL_SCORE_VECTOR, 60, 0, WHITE);
    
    //计算分数控件
    DrawRectangleRounded(PANEL_SCORE_CAL_BG_REC, 0.12, 10, PANEL_BLACK_COLOR);
    DrawRectangleRounded(PANEL_SCORE_CAL_LEFT_REC, 0.3, 10, PANEL_BLUE_COLOR);
    DrawRectangleRounded(PANEL_SCORE_CAL_RIGHT_REC, 0.3, 10, PANEL_RED_COLOR);
    
    ui_draw_text_center(font_small, TextFormat("%d",chip), PANEL_CHIP_VECTOR, 36, 0, WHITE);
    DrawTextEx(font_big, "X", PANEL_X_VECTOR, 56, 0, PANEL_RED_COLOR);
    ui_draw_text_center(font_small, TextFormat("%d",mul), PANEL_MUL_VECTOR, 36, 0, WHITE);
    
    //出牌弃牌控件
    DrawRectangleRounded(PANEL_PLAYCARD_REC, 0.25, 10, PANEL_BLACK_COLOR);
    DrawRectangleRounded(PANEL_PLAYCARD_UP_REC, 0.3, 10, PANEL_GREY_COLOR);
    DrawRectangleRounded(PANEL_DISCARD_REC, 0.25, 10, PANEL_BLACK_COLOR);
    DrawRectangleRounded(PANEL_DISCARD_UP_REC, 0.3, 10, PANEL_GREY_COLOR);

    DrawTextEx(font_small, "出牌", PANEL_PLAY_VECTOR, 24, 0, WHITE);
    ui_draw_text_center(font_big, TextFormat("%d",plays), PANEL_PLAY_CNT_VECTOR, 48, 0, PANEL_BLUE_COLOR);
    DrawTextEx(font_small, "弃牌", PANEL_DISCARD_VECTOR, 24, 0, WHITE);
    ui_draw_text_center(font_big, TextFormat("%d",discards), PANEL_DISCARD_CNT_VECTOR, 48, 0, PANEL_RED_COLOR);

    //金币控件
    DrawRectangleRounded(PANEL_MONEY_REC, 0.2, 10, PANEL_BLACK_COLOR);
    DrawRectangleRounded(PANEL_MONEY_UP_REC, 0.3, 10, PANEL_GREY_COLOR);

    ui_draw_text_center(font_big, TextFormat("$ %d",money), PANEL_MONEY_VECTOR, 60, 0, PANEL_GOLD_COLOR);

    //游戏流程控件
    DrawRectangleRounded(PANEL_ROUND_REC, 0.22, 10, PANEL_BLACK_COLOR);
    DrawRectangleRounded(PANEL_ROUND_UP_REC, 0.35, 10, PANEL_GREY_COLOR);

    DrawTextEx(font_small, "回合", PANEL_ROUND_TEXT_VECTOR, 24, 0, WHITE);
    ui_draw_text_center(font_big, TextFormat("%d",round_no), PANEL_ROUND_VECTOR, 54, 0, PANEL_ORANGE_COLOR);

}

void ui_draw_hand(Texture2D * card_tex)//卡牌绘制
{
    //---------- 卡牌绘制 ----------
    for(int i = 0; i < hand_cnt; i++){
        if(hand[i] < 0 || hand[i] >= 52) continue; //越界保护
        float hand_center_index = (hand_cnt - 1) * 0.5f;//相对偏移中心
        DrawTexturePro(
            card_tex[hand[i]],
            //纹理裁剪大小
            (Rectangle){ 0, 0, (float)card_tex[hand[i]].width, (float)card_tex[hand[i]].height },
            //绘制位置（左上坐标x， y， 宽， 高）
            ui_hand_rec(i),
            //旋转中心
            (Vector2){ 56, 76 },
            //旋转角度
            TILT*(i - hand_center_index),
            //染色
            WHITE
        );
        //DrawRectangleLinesEx(ui_hand_rec(i), 1, RED);
        //DrawRectangleLinesEx(ui_view_hand_rec(i), 1, RED);
    }
}

void ui_draw_back(Texture2D back_tex)//卡背绘制
{
    DrawTexturePro(
        back_tex,
        //纹理裁剪大小
        (Rectangle){ 0, 0, (float)back_tex.width, (float)back_tex.height },
        //绘制位置（左上坐标x， y， 宽， 高）
        (Rectangle){ BACK_X, BACK_Y, CARD_TEX_WIDTH, CARD_TEX_HEIGHT },
        //旋转中心
        (Vector2){ 56, 76 },
        //旋转角度
        0,
        //染色
        WHITE
    );
}

void ui_draw_joker()//小丑牌绘制
{
    DrawRectangleRounded(JOKER_SLOT_REC, 0.15, 10, JOKER_SLOT_COLOR);   
}

Vector2 ui_screen_to_canvas(Vector2 mouse_screen_vector)//将鼠标点击坐标转换到画布上对应位置坐标
{
    Vector2 mouse_canvas_vector;
    mouse_canvas_vector.x = (mouse_screen_vector.x - offX)/scale;
    mouse_canvas_vector.y = (mouse_screen_vector.y - offY)/scale;
    if (mouse_canvas_vector.x < 0 || mouse_canvas_vector.x >= BG_WIDTH || mouse_canvas_vector.y < 0 || mouse_canvas_vector.y >= BG_HEIGHT)
        mouse_canvas_vector = (Vector2){-1, -1};
    return mouse_canvas_vector;
}

Rectangle ui_hand_rec(int i)//算出手牌真实位置
{
    float hand_center_index = (hand_cnt - 1) * 0.5f;//相对偏移中心
    return (Rectangle){
        HAND_LEFT_GAP + i*HAND_STEP,
        HAND_UP_GAP + ARC*(i - hand_center_index)*(i - hand_center_index) - (hand_selected[i] ? HAND_LIFT : 0),
        CARD_TEX_WIDTH,
        CARD_TEX_HEIGHT
    };
}

Rectangle ui_view_hand_rec(int i)//算出手牌显示位置
{
    Rectangle r = ui_hand_rec(i);
    r.x -= CARD_TEX_WIDTH  / 2.0f;
    r.y -= CARD_TEX_HEIGHT / 2.0f;
    return r;
}

void ui_select_hand(Vector2 mouse_canvas_vector)//点击手牌处理,注：判定矩形是竖直的，会有略微误差
{
    for(int i = hand_cnt - 1; i >= 0; i--){//从右往左循环，先判断鼠标是否点击到上层手牌
        if(CheckCollisionPointRec(mouse_canvas_vector, ui_view_hand_rec(i))){
            hand_selected[i] = !hand_selected[i];
            break;//点击到上层手牌后退出循环，防止重复选牌
        }
    }
}

void ui_shuffle(Card * Deck, int n)//洗牌函数
{
    for(int i = n - 1; i > 0; i--){
        int j = rand()%(i + 1);
        Card temp = Deck[i];
        Deck[i] = Deck[j];
        Deck[j] = temp;
    }
}

void ui_fill_hand(int * hand)//抽牌至手牌上限
{   
    for(int i = 0; i < HAND_SIZE; i++){
        if (deck_top >= Deck + 52) break;
        if(hand[i] == -1 && deck_top < Deck + 52){
            hand[i] = 4*deck_top->rank + deck_top->suit;
            deck_top++;
        }
    }
}