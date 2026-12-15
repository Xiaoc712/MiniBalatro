#include<stdio.h>
#include<stdlib.h>
#include<stdbool.h>
#include<time.h>
#include<math.h>

#include"Cards(origin).h"
#include"begining.h"
#include"ui.h"
#include"game.h"//游戏状态切换

extern Shader Bg_shader;
extern int uRes;
extern int uTime;

GameState state = GS_INTRO;//初始界面

int target = 300;
int money = 4;
int round_no;
int bonus = 3;//每关获胜基础奖励

int score = 0;
int score_gain = 0;//每次出牌增加的分数
int plays_times = 4;//出牌
int discards_times = 3;//弃牌
int chip = 0;//筹码
int mul = 0;//倍率

int hand[HAND_SIZE];//定义手牌，代表手牌序号
int hand_cnt = 0;//手牌数量
int hand_show_cnt = 0;//当前显示的手牌数量
int hand_selected[HAND_SIZE] = {0};//标志手牌是否被选中
static int card_selected[CHOSEN_MAX] = {0};//元素为打出去的牌的序号
static int selected_cnt = 0;//打出去牌的数量

Card poker[52]; //定义扑克牌身份
Card Deck[52]; //随机顺序牌库
Card * deck_top = Deck;//洗牌时指向牌堆顶

Camera2D camera = {0};//建立摄像机
Texture2D card_tex[52];//卡牌纹理
Texture2D back_tex[9];//卡背纹理
Texture2D zju_logo;
Texture2D zju_name_white;
Texture2D zju_name_blue;
float zju_name_alpha = 0.0;
Sound hand_fill_sound;//补牌音效
Sound card_play_sound;//出牌音效
Font font_small;//字体
Font font_big;

Vector2 mouse_world_vector;//鼠标点击位置在画布上的坐标

float time_per_frame;
float intro_timer = 0;//开场动画计时
float btn_start_flash = 0;
float btn_play_flash = 0;//出牌按钮闪光时间
float btn_discard_flash = 0;
float btn_sort_flash = 0;
float card_play_elapsed = 0;//出牌后开始计时
float hand_refill_timer = 0;//补牌间隔
float hand_sort_show_timer = 0;//理牌补牌间隔
float switch_timer = 0;//界面切换间隔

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
    for(int i = 0; i < 52; i++){
        Deck[i] = poker[i];
    }


    //---------- 随机配色主题 ----------
    Theme theme = THEMES[rand() % THEME_COUNT];
    //---------- 随机卡背样式 ----------
    int back_type = rand()%9;

    //---------- 窗口创建 ----------
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);//允许拖动边框改大小，并开启垂直同步
    InitWindow(BG_WIDTH, BG_HEIGHT, TITLE);
    SetWindowMinSize(640, 360);
    InitAudioDevice();//播放音效
    //---------- 资源加载 ----------
    ui_load_resource();
    Bg_Init();//开始界面初始化

    while(!WindowShouldClose()){
        //给每帧时间设置上限
        time_per_frame = GetFrameTime();
        if (time_per_frame > 0.02f)
            time_per_frame = 0.02f;
        //算缩放
        float window_width  = (float)GetScreenWidth();
        float window_height = (float)GetScreenHeight();
        camera.zoom = fminf(window_width / BG_WIDTH, window_height / BG_HEIGHT);
        camera.offset  = (Vector2){
            (window_width  - BG_WIDTH  * camera.zoom) * 0.5f,
            (window_height - BG_HEIGHT * camera.zoom) * 0.5f
        };
        //获得鼠标位置
        mouse_world_vector = ui_screen_to_world(GetMousePosition());
        //状态切换
        if(switch_timer > 0){
            switch_timer += time_per_frame;
        }
        if(switch_timer >= 0.15f){
            switch_timer = 0;
            switch(state){
                case GS_INTRO:
                    state = GS_MENU;
                    break;
                case GS_MENU:
                    ui_start_new_game();
                    state = GS_PLAYING;
                    break;
                case GS_PLAYING:
                    state = GS_MENU;
                    break;
                default:
                    break;
            }
        }
        //---------- 状态更新 ----------
        switch(state){
            case GS_INTRO:
                intro_timer += time_per_frame;//开场动画播放时间
                /*if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
                    state = GS_MENU;
                }*/
                if(intro_timer < 0.8)
                    zju_name_alpha = intro_timer/0.8;//0.8秒渐进
                else if(intro_timer < 2.0) 
                    zju_name_alpha = 1.0;
                else if(intro_timer <= 2.6)
                    zju_name_alpha = 1.0 - (intro_timer - 2.0)/0.6;//0.6秒渐出
                else if(intro_timer > 2.6){
                    state = GS_MENU;
                }
                break;
            case GS_MENU:
                if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
                    if(CheckCollisionPointRec(mouse_world_vector, BTN_START_REC) && switch_timer == 0){
                        switch_timer = 0.0001f;//启动转换界面计时
                        btn_start_flash = 0.15;
                    }
                }
                if (btn_start_flash > 0)
                    btn_start_flash -= time_per_frame;
                break;
            case GS_PLAYING:
                if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
                    if(CheckCollisionPointCircle(mouse_world_vector, (Vector2){95, 658}, 46) && switch_timer == 0){//点击浙大校徽返回菜单界面
                        switch_timer = 0.0001f;//启动返回菜单计时
                    }
                    if(CheckCollisionPointRec(mouse_world_vector, BTN_PLAYCARD_REC)){//出牌
                        if(ui_play()){
                            btn_play_flash = 0.15;//闪光时间设置
                            card_play_elapsed = 0;//出牌后开始计时
                        }
                    }else if(CheckCollisionPointRec(mouse_world_vector, BTN_DISCARD_REC)){//弃牌
                        if(ui_discards()){
                            btn_discard_flash = 0.15;
                        }
                    }else if(CheckCollisionPointRec(mouse_world_vector, BTN_SORT_REC)){//理牌
                        btn_sort_flash = 0.15;//理牌按钮闪光
                        ui_sort_suit_card(hand_cnt, hand);
                        ui_sort_rank_card(hand_cnt, hand);
                        hand_show_cnt = 0;//点击理牌后，展示手牌清空
                        hand_sort_show_timer = 0;//补牌间隔清零
                        for (int i = 0; i < HAND_SIZE; i++)//排序后清空选中，防止错位
                            hand_selected[i] = 0;
                    }else{
                        ui_select_hand(mouse_world_vector);//鼠标点击手牌判断
                    }
                }
                
                if(btn_play_flash > 0){//按钮闪光颜色衰减
                    btn_play_flash -= time_per_frame;
                }
                if(btn_discard_flash > 0){
                    btn_discard_flash -= time_per_frame;
                }
                if(btn_sort_flash > 0){
                    btn_sort_flash -= time_per_frame;
                }
                if(selected_cnt > 0){//计时器时间流逝
                    card_play_elapsed += time_per_frame;
                }
                if(hand_refill_timer < 0.1 && hand_cnt < HAND_SIZE){//补牌间隔计时
                    hand_refill_timer += time_per_frame;
                }
                if(hand_show_cnt < hand_cnt){//实际展示手牌小于真实手牌数时补牌（理牌）
                    hand_sort_show_timer += time_per_frame;
                    if(hand_sort_show_timer >= 0.1) {
                        hand_show_cnt++;
                        PlaySound(hand_fill_sound);
                        hand_sort_show_timer = 0;//理牌时间间隔清零
                    }
                }

                if(card_play_elapsed > selected_cnt*0.2 + 1.3){//出去的牌消失
                    selected_cnt = 0;
                    card_play_elapsed = 0;
                }
                if(hand_refill_timer >= 0.1){//经过补牌间隔时间，开始补牌
                    ui_fill_one_hand();
                    hand_refill_timer = 0;//重新计时
                }
                break;
            default:
                break;
        }
        
        

        //---------- 绘图，缩放后画到窗口上 ----------
        BeginDrawing();
        ClearBackground(BLACK);
        BeginMode2D(camera);//进入2D相机模式，画出的图先经过变换再绘制到屏幕上

        switch(state){
            case GS_INTRO:
                DrawTexturePro(zju_name_blue,
                    (Rectangle){ 0, 0, (float)zju_name_blue.width, (float)zju_name_blue.height },
                    (Rectangle){ 440, 300, 400, 123 },
                    (Vector2){ 0, 0 }, 0,
                    Fade(WHITE, zju_name_alpha));
                break;
            case GS_MENU:
                //开始背景绘制
                Bg_Draw();
                ui_draw_text_center(font_big, "BALATRO", (Vector2){640, 300}, 60, 0, WHITE);
                //开始按钮绘制
                DrawRectangleRounded(BTN_START_REC, 0.3, 10, ColorBrightness(PANEL_BLUE_COLOR, 0.45f * btn_start_flash / 0.15f));
                ui_draw_text_center(font_big, "开始游戏",
                        (Vector2){BTN_START_REC.x + BTN_START_REC.width/2,
                                  BTN_START_REC.y + 11},
                        48, 0, WHITE);
                break;
            case GS_PLAYING:
                //---------- 游戏界面背景绘制 ----------
                DrawRectangleGradientV(0, 0, BG_WIDTH, BG_HEIGHT, theme.bgTop, theme.bgBottom);
                DrawCircleGradient(CIRCLE_CENTER, RADIUS, theme.glowInner, theme.glowOuter);

                //---------- 计分板绘制 ----------
                ui_draw_panel();

                //---------- 卡牌绘制 ----------
                ui_draw_play();//绘制打出的牌
                ui_draw_hand();

                //---------- 卡背绘制 ----------
                ui_draw_back(back_tex[back_type]);

                //---------- 按钮绘制 ----------
                ui_draw_btn();//出牌弃牌按钮绘制
                ui_draw_sort_btn();//理牌按钮绘制
                
                //---------- 小丑牌槽位绘制 ----------
                ui_draw_joker();

                break;
            default:
                break;
        }
        
        EndMode2D();
        EndDrawing();
    }
    //---------- 开示动画显存释放 ----------
    Bg_UpLoad();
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

    //---------- 音效释放 ----------
    UnloadSound(hand_fill_sound);
    UnloadSound(card_play_sound);
    
    CloseAudioDevice();
    CloseWindow();
    return 0;
}

void ui_load_resource()//资源加载
{
    //---------- 浙大校徽、校名加载 ----------
    zju_logo = LoadTexture("./resource/zju_logo.png");
    SetTextureFilter(zju_logo, TEXTURE_FILTER_BILINEAR);
    zju_name_white = LoadTexture("./resource/zju_name_white.png");
    zju_name_blue  = LoadTexture("./resource/zju_name_blue.png");
    SetTextureFilter(zju_name_blue,  TEXTURE_FILTER_BILINEAR);//优化缩放抗锯齿
    SetTextureFilter(zju_name_white, TEXTURE_FILTER_BILINEAR);
    if (zju_logo.id == 0) {
        printf("logo 加载失败\n");
    }

    //---------- 卡牌加载 ----------
    for(int i = 0; i < 52; i++){
            char card_path[256];
            snprintf(card_path, sizeof(card_path), "%scard%s%s.png", CARD_DIR, SUIT_NAME[poker[i].suit], RANK_NAME[poker[i].rank]);
            //printf("%s\n", path);
            card_tex[i] = LoadTexture(card_path);
            SetTextureFilter(card_tex[i], TEXTURE_FILTER_BILINEAR);
    }
    //卡牌加载检查
    for(int i = 0; i < 52; i++){
        if (card_tex[i].id == 0) {
            printf("纹理加载失败！\n");
        }
    }
    
    //---------- 卡背加载 ----------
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
        }
    }
    //---------- 字体加载 ----------
    int font_cnt = 0;
    int *font_cps = LoadCodepoints(CN_TEXT, &font_cnt);
    font_small = LoadFontEx(FONT_PATH, 24, font_cps, font_cnt);
    font_big = LoadFontEx(FONT_PATH, 60, font_cps, font_cnt);
    UnloadCodepoints(font_cps);
    //---------- 字体加载检查 ----------
    if (font_small.texture.id == 0) {
        printf("字体加载失败：%s\n", FONT_PATH);
    }
    //---------- 音效加载 ----------
    hand_fill_sound = LoadSound("./resource/poker_card1/Bonus/cardSlide2.ogg");
    card_play_sound = LoadSound("./resource/poker_card1/Bonus/cardPlace1.ogg");
    SetSoundVolume(hand_fill_sound, 0.40f);
    SetSoundVolume(card_play_sound, 0.40f);
    //音效加载检查
    if(hand_fill_sound.frameCount == 0 || card_play_sound.frameCount == 0)
        printf("音效加载失败\n");
}

void ui_draw_text_center(Font font, const char * s, Vector2 vector, float fontsize, float spacing, Color color)//居中打印文字
{
    float text_width = MeasureTextEx(font, s, fontsize, 0).x;
    DrawTextEx(font, s, (Vector2){vector.x - text_width/2.0, vector.y}, fontsize, spacing, color);
}

void ui_draw_panel()//计分板绘制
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
    ui_draw_text_center(font_big, TextFormat("%d",plays_times), PANEL_PLAY_CNT_VECTOR, 48, 0, PANEL_BLUE_COLOR);
    DrawTextEx(font_small, "弃牌", PANEL_DISCARD_VECTOR, 24, 0, WHITE);
    ui_draw_text_center(font_big, TextFormat("%d",discards_times), PANEL_DISCARD_CNT_VECTOR, 48, 0, PANEL_RED_COLOR);

    //金币控件
    DrawRectangleRounded(PANEL_MONEY_REC, 0.2, 10, PANEL_BLACK_COLOR);
    DrawRectangleRounded(PANEL_MONEY_UP_REC, 0.3, 10, PANEL_GREY_COLOR);

    ui_draw_text_center(font_big, TextFormat("$ %d",money), PANEL_MONEY_VECTOR, 60, 0, PANEL_GOLD_COLOR);

    //游戏流程控件
    DrawRectangleRounded(PANEL_ROUND_REC, 0.22, 10, PANEL_BLACK_COLOR);
    DrawRectangleRounded(PANEL_ROUND_UP_REC, 0.35, 10, PANEL_GREY_COLOR);

    DrawTextEx(font_small, "回合", PANEL_ROUND_TEXT_VECTOR, 24, 0, WHITE);
    ui_draw_text_center(font_big, TextFormat("%d",round_no), PANEL_ROUND_VECTOR, 54, 0, PANEL_ORANGE_COLOR);

    //浙大校徽绘制
    Color logo_blue_color = BLUE;
    if (state == GS_PLAYING && switch_timer > 0) {
        logo_blue_color = ColorBrightness(BLUE, 0.8f * (1.0f - switch_timer / 0.15f));
    }
    DrawTexturePro(
        zju_logo, 
        (Rectangle){0, 0, (float)zju_logo.width, (float)zju_logo.height},
        (Rectangle){49, 612, 92, 92},
        (Vector2){0, 0},
        0, logo_blue_color);
}

void ui_draw_hand()//手牌绘制
{
    //---------- 手牌绘制 ----------
    for(int i = 0; i < hand_show_cnt; i++){
        if(hand[i] < 0 || hand[i] >= 52) continue; //越界保护
        float hand_center_index = (HAND_SIZE - 1) * 0.5f;//相对偏移中心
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

void ui_draw_btn()//出牌弃牌按钮绘制
{
    Color play_color = PANEL_BLUE_COLOR;
    if (plays_times <= 0) {
        play_color = ColorBrightness(play_color, -0.45f);//禁用按钮，压暗
    } else if (btn_play_flash > 0) {
        play_color = ColorBrightness(play_color, 0.45f * btn_play_flash / 0.15f);
    }

    Color discard_color = PANEL_RED_COLOR;
    if (discards_times <= 0) {
        discard_color = ColorBrightness(discard_color, -0.45f);
    } else if (btn_discard_flash > 0) {
        discard_color = ColorBrightness(discard_color, 0.45f * btn_discard_flash / 0.15f);
    }

    DrawRectangleRounded(BTN_PLAYCARD_REC, 0.3, 10, play_color);
    DrawRectangleRounded(BTN_DISCARD_REC, 0.3, 10, discard_color);

    
    Color text_dark_color = (plays_times <= 0) ? ColorBrightness(WHITE, -0.55f) : WHITE;
    DrawTextEx(font_big, "出牌", BTN_PLAY_VECTOR, 48, 0, text_dark_color);

    text_dark_color = (discards_times <= 0) ? ColorBrightness(WHITE, -0.55f) : WHITE;
    DrawTextEx(font_big, "弃牌", BTN_DISCARD_VECTOR, 48, 0, text_dark_color);
}

void ui_draw_sort_btn()//理牌按钮绘制
{
    DrawRectangleRounded(BTN_SORT_REC, 0.25, 10, ColorBrightness(BTN_SORT_COLOR, 0.45*btn_sort_flash/0.15));
    ui_draw_text_center(font_small, "理牌", (Vector2){682, 636}, 24, 0, WHITE);
}

void ui_draw_joker()//小丑牌绘制
{
    DrawRectangleRounded(JOKER_SLOT_REC, 0.15, 10, JOKER_SLOT_COLOR);   
}

Vector2 ui_screen_to_world(Vector2 mouse_screen_vector)//将屏幕坐标转换为世界坐标
{
    Vector2 mouse_world_vector = GetScreenToWorld2D(mouse_screen_vector, camera);
    
    if (mouse_world_vector.x < 0 || mouse_world_vector.x >= BG_WIDTH || mouse_world_vector.y < 0 || mouse_world_vector.y >= BG_HEIGHT)
        mouse_world_vector = (Vector2){-1, -1};
    return mouse_world_vector;
}

Rectangle ui_hand_rec(int i)//算出手牌真实位置
{
    float hand_center_index = (HAND_SIZE - 1) * 0.5f;//相对偏移中心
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

void ui_select_hand(Vector2 mouse_world_vector)//点击手牌处理,注：判定矩形是竖直的，会有略微误差
{
    for(int i = hand_show_cnt - 1; i >= 0; i--){//从右往左循环，先判断鼠标是否点击到上层手牌
        if(CheckCollisionPointRec(mouse_world_vector, ui_view_hand_rec(i)) && hand[i] != -1){
            hand_selected[i] = !hand_selected[i];
            break;//点击到上层手牌后退出循环，防止重复选牌
        }
    }
}

void ui_remove_hand()//将剩余手牌整理到左边
{
    int k = 0;
    for(int i = 0; i < hand_cnt; i++){
        if(hand[i] != -1){
            hand[k++] = hand[i];
        }
    }
    for(int i = k; i < hand_cnt; i++){//将右侧位置设为-1
        hand[i] = -1;
    }
    hand_show_cnt = hand_cnt = k;//现在剩余手牌数目
}

int ui_play()//出牌处理
{
    int temp_selected_cnt = 0;
    for(int i = 0; i < hand_cnt; i++){//算出了几张牌
        if(hand_selected[i] == 1){
            temp_selected_cnt++;
        }
    }
    if(temp_selected_cnt > CHOSEN_MAX || temp_selected_cnt < 1 || plays_times <= 0){//校验
        return false;
    }else{
        selected_cnt = temp_selected_cnt;
    }
    for(int i = 0, j = 0; i < hand_cnt; i++){
        if(hand_selected[i] == 1){
            card_selected[j] = hand[i];//计入出牌数组
            j++;
            hand[i] = -1;//手牌被打出
            hand_selected[i] = 0;
        }
    }
    ui_remove_hand();
    score_gain = 300;//暂定300
    score += score_gain;
    plays_times--;//扣出牌次数
    ui_sort_suit_card(selected_cnt, card_selected);//将出去的牌排序
    ui_sort_rank_card(selected_cnt, card_selected);
    return true;
}

int ui_discards()//弃牌处理
{
    int temp_selected_cnt = 0;
    for(int i = 0; i < hand_cnt; i++){//算弃了几张牌
        if(hand_selected[i] == 1){
            temp_selected_cnt++;
        }
    }
    if(temp_selected_cnt > CHOSEN_MAX || temp_selected_cnt < 1 || discards_times <= 0){//校验
        return false;
    }
    for(int i = 0; i < hand_cnt; i++){
        if(hand_selected[i] == 1){
            hand[i] = -1;//手牌被打出
            hand_selected[i] = 0;
        }
    }
    ui_remove_hand();
    discards_times--;//扣弃牌次数
    return true;
}

void ui_draw_play()//出牌绘制
{
    for (int i = 0; i < selected_cnt; i++){
        if (card_selected[i] < 0 || card_selected[i] >= 52)//校验
            continue;
        if(card_play_elapsed > 0.2*i){
            DrawTexturePro(
                card_tex[card_selected[i]],
                (Rectangle){0, 0, (float)card_tex[card_selected[i]].width, (float)card_tex[card_selected[i]].height},
                (Rectangle){BTN_CENTER_X - (selected_cnt*112 + (selected_cnt - 1)*10)/2.0 + 56 + i*122, 310, CARD_TEX_WIDTH, CARD_TEX_HEIGHT},
                (Vector2){56, 76},
                0, WHITE);
        }
    }
    if(card_play_elapsed > 0.2*selected_cnt + 0.3){
        ui_draw_text_center(font_big, TextFormat("+%d", score_gain), (Vector2){BTN_CENTER_X, 175}, 60, 0, WHITE);//画加分飘字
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

void ui_sort_suit_card(int cnt, int *v)//按花色排序
{
    for(int i = 0; i < cnt - 1; i++){
        for(int j = 0; j < cnt - 1 - i; j++){
            if(v[j] > v[j + 1]){
                int temp = v[j];
                v[j] = v[j + 1];
                v[j + 1] = temp;
            }
        }
    }
}

void ui_sort_rank_card(int cnt, int *v)//按点数排序
{
    for(int i = 0; i < cnt - 1; i++){
        for(int j = 0; j < cnt - 1 - i; j++){
            if(v[j]/4 > v[j + 1]/4){
                int temp = v[j];
                v[j] = v[j + 1];
                v[j + 1] = temp;
            }
        }
    }
}

int ui_fill_one_hand()//抽一张牌
{   
    for(int i = 0; i < HAND_SIZE; i++){
        if (deck_top >= Deck + 52)//牌堆空了，牌堆顶指针指到外面
            return false;
        if(hand[i] == -1){//找第一个空位
            hand[i] = 4*deck_top->rank + deck_top->suit;
            deck_top++;
            hand_cnt++;
            return true;
        }
    }
    return false;//手牌已满，未进入循环
}

void ui_start_new_game(void)//初始化函数
{
    //重新洗牌，牌堆指针回到顶部
    ui_shuffle(Deck, 52);
    deck_top = Deck;
    //清空手牌
    for (int i = 0; i < HAND_SIZE; i++) {
        hand[i] = -1;
        hand_selected[i] = 0;
    }
    hand_cnt = 0;
    hand_show_cnt = 0;

    //清掉上一局残留的动画状态
    hand_refill_timer = 0;
    hand_sort_show_timer = 0;
    card_play_elapsed = 0;
    selected_cnt = 0;

    //次数和分数
    plays_times = 4;
    discards_times = 3;
    score = 0;
}