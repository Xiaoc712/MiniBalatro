#include<stdio.h>
#include<stdlib.h>
#include<stdbool.h>
#include<time.h>
#include<math.h>

#include"begining.h"
#include"ui.h"
#include"game.h"//游戏状态切换
#include"cards.h"
#include"eval.h"

// ---------- 文字与卡面索引 ----------
static const char *CN_TEXT =
    "目标分数出牌弃牌金币回合剩余牌堆小丑购买下一关通关失败继续开始游戏商店至少得分奖励理牌"
    "皇家同花顺四条葫芦子三两对高"
    "0123456789/$:()+- "
    "，。：；！？、（）【】·…—"
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";

static const char *const HAND_TYPE_NAME[] = {
    [Royal_Flush] = "皇家同花顺",
    [Straight_Flush] = "同花顺",
    [Four_of_a_Kind] = "四条",
    [Full_House] = "葫芦",
    [Flush] = "同花",
    [Straight] = "顺子",
    [Three_of_a_Kind] = "三条",
    [Two_Pair] = "两对",
    [One_Pair] = "一对",
    [High_card] = "高牌"
};

static const char *SUIT_NAME[4] = { "Hearts", "Spades", "Clubs", "Diamonds" };
static const char *RANK_NAME[13] = { "2","3","4","5","6","7","8","9","10","J","Q","K","A" };

// ---------- 界面设置 ----------
static Camera2D camera = {0};
static Theme theme;
static int back_type;

// ---------- 图片资源 ----------
static Texture2D card_tex[52];
static Texture2D back_tex[9];
static Texture2D zju_logo;
static Texture2D menu_logo;
static Texture2D zju_name_white;
static Texture2D zju_name_blue;
static Texture2D win_tex;
static Texture2D fail_tex;

// ---------- 音效资源 ----------
static Sound hand_fill_sound;
static Sound card_play_sound;

// ---------- 字体资源 ----------
static Font font_cn;
static Font font_small;
static Font font_big;

// ---------- 手牌显示与选择 ----------
static int hand_show_cnt = 0;//显示手牌数量
static int hand_selected[HAND_SIZE] = {0};//每张手牌是否被选中
static int preview_cards[CHOSEN_MAX];//当前选中的牌，用于预览算分
static int preview_cnt = 0;//选中的牌数

// ---------- 动画控制 ----------
static float zju_name_alpha = 0;
static float intro_timer = 0;
static float btn_start_flash = 0;
static float btn_play_flash = 0;
static float btn_discard_flash = 0;
static float btn_sort_flash = 0;
static float card_play_elapsed = 0;
static const float SCORE_SHOW_TIME = 1.0f;//加分数字显示一秒后计入总分
static float hand_refill_timer = 0;
static float hand_sort_show_timer = 0;
static float switch_timer = 0;

// ---------- 资源加载 ----------
static void ui_load_resource(void)//资源加载
{
    //---------- 浙大校徽、校名加载 ----------
    zju_logo = LoadTexture("./resource/zju_logo.png");
    SetTextureFilter(zju_logo, TEXTURE_FILTER_BILINEAR);
    menu_logo = LoadTexture("./resource/menu_logo.png");
    SetTextureFilter(menu_logo, TEXTURE_FILTER_BILINEAR);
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
    font_cn = LoadFontEx(FONT_CN_PATH, 96, font_cps, font_cnt);//为两倍窗口缩放保留清晰度
    SetTextureFilter(font_cn.texture, TEXTURE_FILTER_BILINEAR);
    font_small = LoadFontEx(FONT_PATH, 48, font_cps, font_cnt);
    font_big = LoadFontEx(FONT_PATH, 60, font_cps, font_cnt);
    SetTextureFilter(font_small.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(font_big.texture, TEXTURE_FILTER_BILINEAR);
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

    //---------- 胜利、失败纹理加载 ----------
    win_tex = LoadTexture("./resource/result_win.png");
    fail_tex = LoadTexture("./resource/result_over.png");

}

// ---------- 相机与坐标转换 ----------
static void ui_update_camera(void)//算缩放
{
    //算缩放
    float window_width  = (float)GetScreenWidth();
    float window_height = (float)GetScreenHeight();
    camera.zoom = fminf(window_width / BG_WIDTH, window_height / BG_HEIGHT);
    camera.offset  = (Vector2){
        (window_width  - BG_WIDTH  * camera.zoom) * 0.5f,
        (window_height - BG_HEIGHT * camera.zoom) * 0.5f
    };
}

static Vector2 ui_screen_to_world(Vector2 mouse_screen_vector)//将屏幕坐标转换为世界坐标
{
    Vector2 mouse_world_vector = GetScreenToWorld2D(mouse_screen_vector, camera);

    if (mouse_world_vector.x < 0 || mouse_world_vector.x >= BG_WIDTH || mouse_world_vector.y < 0 || mouse_world_vector.y >= BG_HEIGHT)
        mouse_world_vector = (Vector2){-1, -1};
    return mouse_world_vector;
}

static Rectangle ui_hand_rec(int i)//算出手牌真实位置
{
    float hand_center_index = (HAND_SIZE - 1) * 0.5f;//相对偏移中心
    return (Rectangle){
        HAND_LEFT_GAP + i*HAND_STEP,
        HAND_UP_GAP + ARC*(i - hand_center_index)*(i - hand_center_index) - (hand_selected[i] ? HAND_LIFT : 0),
        CARD_TEX_WIDTH,
        CARD_TEX_HEIGHT
    };
}

static Rectangle ui_view_hand_rec(int i)//算出手牌显示位置
{
    Rectangle r = ui_hand_rec(i);
    r.x -= CARD_TEX_WIDTH  / 2.0f;
    r.y -= CARD_TEX_HEIGHT / 2.0f;
    return r;
}

// ---------- 牌堆与排序 ----------
void ui_shuffle(Card * Deck, int n)//洗牌函数
{
    for(int i = n - 1; i > 0; i--){
        int j = rand()%(i + 1);
        Card temp = Deck[i];
        Deck[i] = Deck[j];
        Deck[j] = temp;
    }
}

static int ui_fill_one_hand(void)//抽一张牌
{
    for(int i = 0; i < HAND_SIZE; i++){
        if (deck_top >= Deck + 52)//牌堆空了，牌堆顶指针指到外面
            return false;
        if(hand[i] == -1){//找第一个空位
            hand[i] = 4*deck_top->rank + deck_top->suit;
            deck_top++;
            cards_left--;
            hand_cnt++;
            return true;
        }
    }
    return false;//手牌已满，未进入循环
}

static void ui_sort_suit_card(int cnt, int *v)//按花色排序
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

static void ui_sort_rank_card(int cnt, int *v)//按点数排序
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

// ---------- 手牌操作与计分预览 ----------
static void ui_update_preview(void)//预览筹码与倍率值
{
    preview_cnt = 0;

    for(int i = 0; i < hand_cnt; i++){
        if(hand_selected[i] && hand[i] != -1){
            if(preview_cnt >= CHOSEN_MAX){
                preview_cnt = 0;
                eval_hand(preview_cards, 0);
                return;
            }

            preview_cards[preview_cnt] = hand[i];//选中的手牌
            preview_cnt++;
        }
    }

    eval_hand(preview_cards, preview_cnt);
}

static void ui_select_hand(Vector2 mouse_world_vector)//点击手牌处理,注：判定矩形是竖直的，会有略微误差
{
    for(int i = hand_show_cnt - 1; i >= 0; i--){//从右往左循环，先判断鼠标是否点击到上层手牌
        if(CheckCollisionPointRec(mouse_world_vector, ui_view_hand_rec(i)) && hand[i] != -1){
            hand_selected[i] = !hand_selected[i];
            ui_update_preview();//选牌刷新筹码倍率预览
            break;//点击到上层手牌后退出循环，防止重复选牌
        }
    }
}

static void ui_sort_hand(void)
{
    ui_sort_suit_card(hand_cnt, hand);
    ui_sort_rank_card(hand_cnt, hand);
    hand_show_cnt = 0;//点击理牌后，展示手牌清空
    hand_sort_show_timer = 0;//补牌间隔清零
    for (int i = 0; i < HAND_SIZE; i++)//排序后清空选中，防止错位
        hand_selected[i] = 0;
    ui_update_preview();//理牌更新预览
}

static void ui_remove_hand(void)//将剩余手牌整理到左边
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

static int ui_play(void)//出牌处理
{
    if (selected_cnt > 0) return false;//上一手尚未结算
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
    preview_cnt = 0;
    score_gain = eval_hand(card_selected, selected_cnt);
    card_play_elapsed = 0;
    plays_times--;//扣出牌次数
    ui_sort_suit_card(selected_cnt, card_selected);//将出去的牌排序
    ui_sort_rank_card(selected_cnt, card_selected);
    return true;
}

static int ui_discards(void)//弃牌处理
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
    ui_update_preview();//弃牌更新预览
    discards_times--;//扣弃牌次数
    return true;
}

// ---------- 新开局与界面切换 ----------
static void ui_start_new_game(void)//初始化函数
{
     Game_NewRun();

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
    ui_update_preview();//初始化预览
}

static void ui_update_transition(float time_per_frame)//开始游戏按钮处理
{
    if (switch_timer <= 0)
        return;

    switch_timer += time_per_frame;
    if (switch_timer < 0.15f)
        return;

    switch_timer = 0;
    if (state == GS_MENU)
        ui_start_new_game();
    else if (state == GS_PLAYING)
        state = GS_MENU;
}

// ---------- 牌局输入与动画 ----------
static void ui_handle_play_input(Vector2 mouse_world_vector)
{
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        return;

    if (CheckCollisionPointCircle(mouse_world_vector, (Vector2){95, 658}, 46)) {
        if (switch_timer == 0)
            switch_timer = 0.0001f;
    } else if (CheckCollisionPointRec(mouse_world_vector, BTN_PLAYCARD_REC)) {
        if (ui_play())
            btn_play_flash = 0.15f;
    } else if (CheckCollisionPointRec(mouse_world_vector, BTN_DISCARD_REC)) {
        if (ui_discards())
            btn_discard_flash = 0.15f;
    } else if (CheckCollisionPointRec(mouse_world_vector, BTN_SORT_REC)) {
        btn_sort_flash = 0.15f;
        ui_sort_hand();
    } else {
        ui_select_hand(mouse_world_vector);
    }
}

static void ui_update_btn_flash(float time_per_frame)
{
    if(btn_play_flash > 0){//按钮闪光颜色衰减
        btn_play_flash -= time_per_frame;
    }
    if(btn_discard_flash > 0){
        btn_discard_flash -= time_per_frame;
    }
    if(btn_sort_flash > 0){
        btn_sort_flash -= time_per_frame;
    }
}

static float ui_score_show_start(void)
{
    return 0.2f * selected_cnt + 0.3f;
}

static void ui_update_play_animation(float time_per_frame)
{
    if (selected_cnt == 0)
        return;

    card_play_elapsed += time_per_frame;
    if (card_play_elapsed < ui_score_show_start() + SCORE_SHOW_TIME)
        return;

    // 飘字结束后结算一次，再用最终分数判断胜负
    score += score_gain;
    selected_cnt = 0;
    card_play_elapsed = 0;
    score_gain = 0;
    ui_update_preview();
    Game_Judging();
}

static void ui_update_hand_animation(float time_per_frame)
{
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

    if(hand_refill_timer >= 0.1){//经过补牌间隔时间，开始补牌
        ui_fill_one_hand();
        hand_refill_timer = 0;//重新计时
    }
}

// ---------- 各界面状态更新 ----------
static void ui_update_intro(float time_per_frame)
{
    intro_timer += time_per_frame;//开场动画播放时间
    if(intro_timer < 0.8)
        zju_name_alpha = intro_timer/0.8;//0.8秒渐进
    else if(intro_timer < 2.0)
        zju_name_alpha = 1.0;
    else if(intro_timer <= 2.6)
        zju_name_alpha = 1.0 - (intro_timer - 2.0)/0.6;//0.6秒渐出
    else if(intro_timer > 2.6){
        state = GS_MENU;
    }
}

static void ui_update_menu(Vector2 mouse_world_vector, float time_per_frame)
{
    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        if(CheckCollisionPointRec(mouse_world_vector, BTN_START_REC) && switch_timer == 0){
            switch_timer = 0.0001f;//启动转换界面计时
            btn_start_flash = 0.15;
        }
    }
    if (btn_start_flash > 0)
        btn_start_flash = fmaxf(0.0f, btn_start_flash - time_per_frame);
}

static void ui_update_playing(Vector2 mouse_world_vector, float time_per_frame)
{
    ui_handle_play_input(mouse_world_vector);
    ui_update_btn_flash(time_per_frame);
    ui_update_play_animation(time_per_frame);

    // 结算可能已切换到过关、胜利或失败界面
    if (state == GS_PLAYING)
        ui_update_hand_animation(time_per_frame);
}

static void ui_update_result(Vector2 mouse_world_vector)
{
    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        if(CheckCollisionPointRec(mouse_world_vector, (Rectangle){377, 518, 273, 76})){
            ui_start_new_game();//再来一局
        }else if(CheckCollisionPointRec(mouse_world_vector, (Rectangle){669, 520, 235, 72})){
            state = GS_MENU;//返回主菜单
        }
    }
}

// ---------- 绘图函数 ----------
static void ui_draw_text_center(Font font, const char * s, Vector2 vector, float fontsize, float spacing, Color color)//居中打印文字
{
    float text_width = MeasureTextEx(font, s, fontsize, 0).x;
    DrawTextEx(font, s, (Vector2){vector.x - text_width/2.0, vector.y}, fontsize, spacing, color);
}

static void ui_draw_menu(void){//绘制菜单
    //开始背景绘制
    Bg_Draw();//背景动画
    DrawTexturePro(
        menu_logo,
        (Rectangle){0, 0, menu_logo.width, menu_logo.height},
        (Rectangle){BG_WIDTH / 2.0f, 280, menu_logo.width * 0.6f, menu_logo.height * 0.6f},
        (Vector2){menu_logo.width * 0.3f, menu_logo.height * 0.3f},
        0,
        WHITE
    );
    //开始按钮绘制
    Color start_color = ColorBrightness(BTN_START_COLOR, 0.45f * btn_start_flash / 0.15f);
    DrawRectangleRounded(BTN_START_REC, 0.26f, 10, BTN_START_BG_COLOR);
    DrawRectangleRounded(BTN_START_BORDER_REC, 0.24f, 10, BTN_START_BORDER_COLOR);
    DrawRectangleRounded(BTN_START_INNER_REC, 0.20f, 10, start_color);

    const float font_size = 48.0f;
    Vector2 text_pos = {
        BTN_START_INNER_REC.x + BTN_START_INNER_REC.width / 2,
        BTN_START_INNER_REC.y + (BTN_START_INNER_REC.height - font_size) / 2
    };
    ui_draw_text_center(font_cn, "开始游戏", text_pos, font_size, 0, WHITE);
}

static void ui_draw_panel(void)//计分板绘制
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

    DrawTextEx(font_cn, "至少得分", PANEL_TARGET_TEXT_VECTOR, 24, 0, WHITE);
    ui_draw_text_center(font_big, TextFormat("%d",target), PANEL_TARGET_VECTOR, 48, 0, PANEL_RED_COLOR);
    ui_draw_text_center(font_small, TextFormat("%d $", bonus), PANEL_BONUS_VECTOR, 36, 0, PANEL_GOLD_COLOR);

    //回合分数控件
    DrawRectangleRounded(PANEL_SCORE_BG_REC, 0.3, 10, PANEL_BLACK_COLOR);//下层
    DrawRectangleRounded(PANEL_SCORE_UP_REC, 0.35, 10, PANEL_GREY_COLOR);//上层

    DrawTextEx(font_cn, "回合", PANEL_ROUND_SCORE_TEXT_VECTOR, 22, 0, WHITE);
    DrawTextEx(font_cn, "分数", PANEL_SCORE_TEXT_VECTOR, 22, 0, WHITE);
    ui_draw_text_center(font_big, TextFormat("%d",score), PANEL_SCORE_VECTOR, 60, 0, WHITE);

    //计算分数控件
    DrawRectangleRounded(PANEL_SCORE_CAL_BG_REC, 0.12, 10, PANEL_BLACK_COLOR);
    DrawRectangleRounded(PANEL_SCORE_CAL_LEFT_REC, 0.3, 10, PANEL_BLUE_COLOR);
    DrawRectangleRounded(PANEL_SCORE_CAL_RIGHT_REC, 0.3, 10, PANEL_RED_COLOR);

    if (chip > 0) {
        Vector2 pos = {
            PANEL_SCORE_CAL_BG_REC.x + PANEL_SCORE_CAL_BG_REC.width / 2,
            (PANEL_SCORE_CAL_BG_REC.y + PANEL_SCORE_CAL_LEFT_REC.y) / 2 - 20
        };
        ui_draw_text_center(font_cn, HAND_TYPE_NAME[eval_hand_type()], pos, 36, 0, WHITE);
    }

    ui_draw_text_center(font_small, TextFormat("%d",chip), PANEL_CHIP_VECTOR, 48, 0, WHITE);
    DrawTextEx(font_big, "X", PANEL_X_VECTOR, 56, 0, PANEL_RED_COLOR);
    ui_draw_text_center(font_small, TextFormat("%d",mul), PANEL_MUL_VECTOR, 48, 0, WHITE);

    //出牌弃牌控件
    DrawRectangleRounded(PANEL_PLAYCARD_REC, 0.25, 10, PANEL_BLACK_COLOR);
    DrawRectangleRounded(PANEL_PLAYCARD_UP_REC, 0.3, 10, PANEL_GREY_COLOR);
    DrawRectangleRounded(PANEL_DISCARD_REC, 0.25, 10, PANEL_BLACK_COLOR);
    DrawRectangleRounded(PANEL_DISCARD_UP_REC, 0.3, 10, PANEL_GREY_COLOR);

    DrawTextEx(font_cn, "出牌", PANEL_PLAY_VECTOR, 24, 0, WHITE);
    ui_draw_text_center(font_big, TextFormat("%d",plays_times), PANEL_PLAY_CNT_VECTOR, 48, 0, PANEL_BLUE_COLOR);
    DrawTextEx(font_cn, "弃牌", PANEL_DISCARD_VECTOR, 24, 0, WHITE);
    ui_draw_text_center(font_big, TextFormat("%d",discards_times), PANEL_DISCARD_CNT_VECTOR, 48, 0, PANEL_RED_COLOR);

    //金币控件
    DrawRectangleRounded(PANEL_MONEY_REC, 0.2, 10, PANEL_BLACK_COLOR);
    DrawRectangleRounded(PANEL_MONEY_UP_REC, 0.3, 10, PANEL_GREY_COLOR);

    ui_draw_text_center(font_big, TextFormat("$ %d",money), PANEL_MONEY_VECTOR, 60, 0, PANEL_GOLD_COLOR);

    //游戏流程控件
    DrawRectangleRounded(PANEL_ROUND_REC, 0.22, 10, PANEL_BLACK_COLOR);
    DrawRectangleRounded(PANEL_ROUND_UP_REC, 0.35, 10, PANEL_GREY_COLOR);

    DrawTextEx(font_cn, "回合", PANEL_ROUND_TEXT_VECTOR, 24, 0, WHITE);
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

static void ui_draw_hand(void)//手牌绘制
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

static void ui_draw_play(void)//出牌绘制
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
    if(selected_cnt > 0 && card_play_elapsed >= ui_score_show_start()){
        ui_draw_text_center(font_big, TextFormat("+%d", score_gain), (Vector2){BTN_CENTER_X, 175}, 60, 0, WHITE);//画加分飘字
    }
}

static void ui_draw_back(Texture2D back_tex)//卡背绘制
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

static void ui_draw_btn(void)//出牌弃牌按钮绘制
{
    Color play_color = PANEL_BLUE_COLOR;
    bool play_disabled = plays_times <= 0 || selected_cnt > 0;
    if (play_disabled) {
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


    Color text_dark_color = play_disabled ? ColorBrightness(WHITE, -0.55f) : WHITE;
    DrawTextEx(font_cn, "出牌", BTN_PLAY_VECTOR, 48, 0, text_dark_color);

    text_dark_color = (discards_times <= 0) ? ColorBrightness(WHITE, -0.55f) : WHITE;
    DrawTextEx(font_cn, "弃牌", BTN_DISCARD_VECTOR, 48, 0, text_dark_color);
}

static void ui_draw_sort_btn(void)//理牌按钮绘制
{
    DrawRectangleRounded(BTN_SORT_REC, 0.25, 10, ColorBrightness(BTN_SORT_COLOR, 0.45*btn_sort_flash/0.15));
    ui_draw_text_center(font_cn, "理牌", (Vector2){682, 636}, 24, 0, WHITE);
}

static void ui_draw_joker(void)//小丑牌绘制
{
    DrawRectangleRounded(JOKER_SLOT_REC, 0.15, 10, JOKER_SLOT_COLOR);
}

static void ui_draw_win(void)//胜利界面绘制
{
    Bg_Draw();
    DrawTexturePro(win_tex, (Rectangle){0, 0, 1300, 1200}, (Rectangle){315, 60, 650, 600}, (Vector2){0, 0}, 0, WHITE);
    ui_draw_text_center(font_small, TextFormat("%d", FINAL_ROUND),
    (Vector2){704, 339}, 36, 0, WHITE);
    ui_draw_text_center(font_big, TextFormat("%d", score),
    (Vector2){515, 428}, 60, 0, WHITE);
    ui_draw_text_center(font_big, TextFormat("%d", target),
    (Vector2){768, 428}, 60, 0, PANEL_RED_COLOR);
}

static void ui_draw_fail(void)//失败界面绘制
{
    Bg_Draw();
    DrawTexturePro(fail_tex, (Rectangle){0, 0, 1300, 1200}, (Rectangle){315, 60, 650, 600}, (Vector2){0, 0}, 0, WHITE);
    ui_draw_text_center(font_big, TextFormat("%d", score),
    (Vector2){515, 428}, 60, 0, WHITE);
    ui_draw_text_center(font_big, TextFormat("%d", target),
    (Vector2){768, 428}, 60, 0, PANEL_RED_COLOR);
}

// ---------- UI 公共接口 ----------
void ui_init(void)//封装初始化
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
    theme = THEMES[rand() % THEME_COUNT];
    //---------- 随机卡背样式 ----------
    back_type = rand()%9;

    //---------- 资源加载 ----------
    ui_load_resource();
    Bg_Init();//开始界面初始化
}

void ui_update(void)//更新
{
    float time_per_frame = fminf(GetFrameTime(), 0.02f);
    ui_update_camera();
    Vector2 mouse_world_vector = ui_screen_to_world(GetMousePosition());

    ui_update_transition(time_per_frame);
    switch (state) {
        case GS_INTRO:
            ui_update_intro(time_per_frame);
            break;
        case GS_MENU:
            ui_update_menu(mouse_world_vector, time_per_frame);
            break;
        case GS_PLAYING:
            ui_update_playing(mouse_world_vector, time_per_frame);
            break;
        case GS_WIN:
        case GS_OVER:
            ui_update_result(mouse_world_vector);
            break;
        case GS_CLEAR:
        case GS_SHOP:
            break;
    }
}

void ui_draw(void)//封装绘图
{
    BeginMode2D(camera);//进入2D相机模式，画出的图先经过变换再绘制到屏幕上
    switch(state){
            case GS_INTRO://开场绘制
                DrawTexturePro(zju_name_blue,
                    (Rectangle){ 0, 0, (float)zju_name_blue.width, (float)zju_name_blue.height },
                    (Rectangle){ 440, 300, 400, 123 },
                    (Vector2){ 0, 0 }, 0,
                    Fade(WHITE, zju_name_alpha));
                break;
            case GS_MENU:
                ui_draw_menu();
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
            case GS_CLEAR://当前关卡通过

                break;

            case GS_WIN://最终胜利
                ui_draw_win();
                break;

            case GS_OVER:
                ui_draw_fail();
                break;
            default:
                break;
        }
    EndMode2D();
}

void ui_unload(void)//封装释放显存
{
    //---------- 开示动画显存释放 ----------
    Bg_UpLoad();
    UnloadTexture(zju_name_white);
    UnloadTexture(zju_name_blue);
    //---------- 浙大校徽显存释放 ----------
    if(zju_logo.id != 0)
        UnloadTexture(zju_logo);
    //---------- 菜单logo显存释放 ----------
    if(menu_logo.id != 0)
        UnloadTexture(menu_logo);
    //---------- 卡牌显存释放 ----------
    for(int i = 0; i < 52; i++){
        UnloadTexture(card_tex[i]);
    }
    //---------- 胜利、失败显存释放 ----------
    UnloadTexture(win_tex);
    UnloadTexture(fail_tex);
    //---------- 卡背显存释放 ----------
    for(int i = 0; i < 9; i++){
        UnloadTexture(back_tex[i]);
    }

    //---------- 字体显存释放 ----------
    UnloadFont(font_cn);
    UnloadFont(font_small);
    UnloadFont(font_big);

    //---------- 音效释放 ----------
    UnloadSound(hand_fill_sound);
    UnloadSound(card_play_sound);
}
