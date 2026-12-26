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
#include"rlgl.h"
#include"shop.h"

// ---------- 文字与卡面索引 ----------
static const char *CN_TEXT =
    "目标分数出牌弃牌金币回合剩余牌堆小丑购买下一关通关失败继续开始游戏商店至少得分奖励理牌"
    "皇家同花顺四条葫芦子三两对高"
    "0123456789/$:()+- "
    "，。：；！？、（）【】·…—"
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"
    "领取次数每次基础来变强吧"
    "卖卡个为之于会位使倍六具加包半印古可含奸如婪峰帜张心怒怪打敏方旗时明暴有机果桃梅槽模欲段滑片狂狡猾率疯的码神秘积稽空第等筹算精红聪自色若计让诈贪跨身还野错阴阶险随食黑,×";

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
static Texture2D shop_sign;//商店招牌
static Texture2D zju_name_white;
static Texture2D zju_name_blue;
static Texture2D win_tex;
static Texture2D fail_tex;

// ---------- 音效资源 ----------
static Sound hand_fill_sound;
static Sound card_play_sound;
static Sound coin_sound;//金币到账音效
static int joker_selected = -1;//当前查看的小丑牌槽位
static const Rectangle BTN_SELL_REC = {838, 196, 132, 46};

// ---------- 字体资源 ----------
static Font font_cn;
static Font font_small;
static Font font_big;
static Font font_panel;//计分板数字和加分飘字

// ---------- 手牌显示与选择 ----------
static int hand_show_cnt = 0;//显示手牌数量
static int hand_selected[HAND_SIZE] = {0};//每张手牌是否被选中
static int preview_cards[CHOSEN_MAX];//当前选中的牌，用于预览算分
static int preview_cnt = 0;//选中的牌数

// ---------- 动画控制 ----------
static float zju_name_alpha = 0;
static float intro_timer = 0;
static float btn_start_flash = 0;//点击开始游戏按钮计时
static float btn_play_flash = 0;
static float btn_discard_flash = 0;
static float btn_sort_flash = 0;
static float card_play_elapsed = 0;//累积出牌动画播放时间
static const float SCORE_SHOW_TIME = 1.0f;//加分数字显示一秒后，左侧计分板总分变化
static float hand_refill_timer = 0;//补牌动画间隔
static float hand_sort_show_timer = 0;
static float switch_timer = 0;
static const Rectangle BTN_NEXT_REC = {1080, 649, 160, 45};//下一关按钮
static float clear_timer = 0;//回合结算动画时间
static const float gather_end = 0.40f;//聚拢结束
static const float fly_start = 0.48f;//换牌背后停顿0.08秒
static const float fly_end = 0.64f;//手牌飞入牌堆耗时0.16秒
static float btn_claim_flash = 0;//领取金币按钮闪光时间
static float claim_timer = 0;//结算领取金币后动画时间
static bool claimed = false;//是否已经领取奖励

// ---------- 资源加载 ----------
static void ui_load_resource(void)//资源加载
{
    //---------- 浙大校徽、校名加载 ----------
    zju_logo = LoadTexture("./resource/zju_logo.png");
    SetTextureFilter(zju_logo, TEXTURE_FILTER_BILINEAR);
    shop_sign = LoadTexture("./resource/shop_sign.png");
    if(shop_sign.id != 0){
        GenTextureMipmaps(&shop_sign);
        SetTextureFilter(shop_sign, TEXTURE_FILTER_TRILINEAR);
    }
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
    //计分板只加载数字和符号，放大时保留像素边缘
    int panel_cnt = 0;
    int *panel_cps = LoadCodepoints("0123456789$ X-+", &panel_cnt);
    font_panel = LoadFontEx(FONT_PATH, 144, panel_cps, panel_cnt);
    UnloadCodepoints(panel_cps);
    SetTextureFilter(font_panel.texture, TEXTURE_FILTER_POINT);
    //---------- 字体加载检查 ----------
    if (font_small.texture.id == 0) {
        printf("字体加载失败：%s\n", FONT_PATH);
    }
    //---------- 音效加载 ----------
    hand_fill_sound = LoadSound("./resource/poker_card1/Bonus/cardSlide2.ogg");
    card_play_sound = LoadSound("./resource/poker_card1/Bonus/cardPlace1.ogg");
    coin_sound = LoadSound("./resource/coin.ogg");
    if(coin_sound.frameCount > 0)
        SetSoundVolume(coin_sound, 0.55f);
    SetSoundVolume(hand_fill_sound, 0.40f);
    SetSoundVolume(card_play_sound, 0.40f);
    //音效加载检查
    if(hand_fill_sound.frameCount == 0 || card_play_sound.frameCount == 0 || coin_sound.frameCount == 0)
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

static void ui_sort_hand(void)//理牌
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
    joker_selected = -1;
    Shop_ResetRun();//新局清空购买记录和小丑牌槽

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
    else if (state == GS_PLAYING || state == GS_CLEAR || state == GS_SHOP)
        state = GS_MENU;
}

// ---------- 牌局输入与动画 ----------
static void ui_handle_play_input(Vector2 mouse_world_vector)//鼠标点击判断
{
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))//如果这一帧没有按下鼠标左键，就直接结束当前函数
        return;

    if (CheckCollisionPointRec(mouse_world_vector, BTN_PLAYCARD_REC)) {
        if (ui_play())//如果能够正常出牌
            btn_play_flash = 0.15f;
    } else if (CheckCollisionPointRec(mouse_world_vector, BTN_DISCARD_REC)) {
        if (ui_discards())//如果能够正常弃牌
            btn_discard_flash = 0.15f;
    } else if (CheckCollisionPointRec(mouse_world_vector, BTN_SORT_REC)) {
        btn_sort_flash = 0.15f;
        ui_sort_hand();//理牌
    } else {
        ui_select_hand(mouse_world_vector);//检测是否点击手牌
    }
}

static void ui_update_btn_flash(float time_per_frame)//出牌、弃牌、理牌按钮闪光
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

static float ui_score_show_start(void)//计算点击出牌后多长时间显示加分数字
{
    return 0.2f * selected_cnt + 0.3f;//每张牌0.2s，额外0.3s
}

static void ui_update_play_animation(float time_per_frame)//出牌动画、出牌计分、分数判断
{
    if (selected_cnt == 0)
        return;

    card_play_elapsed += time_per_frame;
    if (card_play_elapsed < ui_score_show_start() + SCORE_SHOW_TIME)//动画播放完后加分
        return;

    //飘字结束后结算一次，再用最终分数判断胜负
    score += score_gain;
    selected_cnt = 0;
    card_play_elapsed = 0;//出牌动画播放时间清零
    score_gain = 0;
    ui_update_preview();
    Game_Judging();//判断是否结束该回合
    if(state == GS_CLEAR){//初始化结算状态
        clear_timer = 0;
        claim_timer = 0;
        btn_claim_flash = 0;
        claimed = false;
        PlaySound(hand_fill_sound);
    }
}

static void ui_update_hand_animation(float time_per_frame)//补牌动画
{
    if(hand_refill_timer < 0.1 && hand_cnt < HAND_SIZE){//补牌间隔时间累积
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
static void ui_update_intro(float time_per_frame)//开场动画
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

static void ui_update_menu(Vector2 mouse_world_vector, float time_per_frame)//开始游戏按钮计时
{
    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        if(CheckCollisionPointRec(mouse_world_vector, BTN_START_REC) && switch_timer == 0){
            switch_timer = 0.0001f;//启动转换界面计时
            btn_start_flash = 0.15f;
        }
    }
    if (btn_start_flash >= 0)
        btn_start_flash -= time_per_frame;
}

static bool ui_handle_joker_input(Vector2 mouse_world_vector)//查看和卖出已持有的小丑牌
{
    if(!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))return false;
    if(joker_selected >= 0 && CheckCollisionPointRec(mouse_world_vector, BTN_SELL_REC)){
        if(Shop_Sell(joker_selected) == 0 && state == GS_PLAYING && preview_cnt > 0)
            ui_update_preview();//更新当前选牌的筹码和倍率
        joker_selected = -1;
        return true;
    }
    for(int i = 0; i < MAX_JOKER_SLOT; i++){
        if(joker_slots[i].id < 0)continue;
        if(CheckCollisionPointRec(mouse_world_vector, Shop_OwnedRec(i))){
            joker_selected = joker_selected == i ? -1 : i;
            return true;
        }
    }
    joker_selected = -1;//点击其他位置收起介绍
    return false;
}

static void ui_update_playing(Vector2 mouse_world_vector, float time_per_frame)//游戏中每帧更新、判断
{
    if(selected_cnt > 0 || !ui_handle_joker_input(mouse_world_vector))
        ui_handle_play_input(mouse_world_vector);
    ui_update_btn_flash(time_per_frame);
    ui_update_play_animation(time_per_frame);

    //如果未切到下一界面就补牌
    if (state == GS_PLAYING)
        ui_update_hand_animation(time_per_frame);
}

static float ui_clear_progress(void)//结算面板弹出进度
{
    const float panel_start = fly_end + 0.15f;//收牌后稍作停顿
    float t = (clear_timer - panel_start) / 0.3f;
    if(t <= 0)return 0;
    if(t >= 1)return 1;
    return 1 - (1 - t)*(1 - t)*(1 - t);//三次缓出
}

static void ui_update_clear(Vector2 mouse_world_vector, float time_per_frame)//结算时间更新、音效播放
{
    float last_time = clear_timer;//上一帧时间
    clear_timer += time_per_frame;
    //飞入牌堆音效
    if(last_time < fly_start && clear_timer >= fly_start){
        PlaySound(card_play_sound);
    }
    //收牌动画结束
    if(last_time < fly_end && clear_timer >= fly_end){
        //清空手牌
        for(int i = 0; i < HAND_SIZE; i++){
            hand[i] = -1;
            hand_selected[i] = 0;
        }
        hand_cnt = 0;
        hand_show_cnt = 0;
        //重置补牌动画
        hand_refill_timer = 0;
        hand_sort_show_timer = 0;
        //重新洗牌
        ui_shuffle(Deck, 52);
        deck_top = Deck;
        cards_left = 52;
    }
    if(!claimed && ui_clear_progress() >= 1 && ui_handle_joker_input(mouse_world_vector))return;
    //领取奖励
    if(!claimed && ui_clear_progress() >= 1){//未被领取过
        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
            if(CheckCollisionPointRec(mouse_world_vector, (Rectangle){484, 280, 400, 64})){
                claimed = true;
                btn_claim_flash = 0.15f;
                money += bonus + plays_times;
            }
        }
    }
    //领取后计时
    if(claimed){
        claim_timer += time_per_frame;
        if(claim_timer >= 0.4f){//结算面板收回完成
            Shop_Init();//初始化商店
            Shop_Select();//抽取小丑牌
            Game_NextRound();//进入下一回合的商店
        }
    }
    //领取按钮闪光
    if(btn_claim_flash > 0){
        btn_claim_flash -= time_per_frame;
        if(btn_claim_flash < 0)
            btn_claim_flash = 0;
    }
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

static void ui_draw_shop_sign(void)//商店招牌
{
    float y = -180 + 224 * Shop_Progress();
    DrawRectangleRounded((Rectangle){38, y, 232, 176}, 0.12f, 12, PANEL_RED_COLOR);
    DrawRectangleRounded((Rectangle){42, y + 4, 224, 168}, 0.1f, 12, PANEL_BLACK_COLOR);
    if(shop_sign.id != 0){
        DrawTexturePro(
            shop_sign,
            (Rectangle){0, 0, shop_sign.width, shop_sign.height},
            (Rectangle){46, y + 15, 216, 106},
            (Vector2){0, 0}, 0, WHITE
        );
    }else{
        ui_draw_text_center(font_big, "SHOP", (Vector2){154, y + 38}, 60, 0, PANEL_GOLD_COLOR);
    }
    ui_draw_text_center(font_cn, "来变强吧！", (Vector2){154, y + 124}, 30, 0, PANEL_GOLD_COLOR);
}

static void ui_draw_scores(void)//目标分数和回合分数
{
    //结算时两个分数控件一起上移
    float t = state == GS_CLEAR ? ui_clear_progress() : 0;
    if(t > 0){
        BeginScissorMode(0, (int)camera.offset.y, GetScreenWidth(), GetScreenHeight());
        rlPushMatrix();
        rlTranslatef(0, -(PANEL_SCORE_BG_REC.y + PANEL_SCORE_BG_REC.height) * t, 0);
    }
    //绘制目标分数控件
    DrawRectangleRounded(PANEL_TARGET_DOWN_REC, 0.1, 10, PANEL_BLACK_COLOR);
    DrawRectangleRounded(PANEL_TARGET_BG_REC, 0.15, 10, PANEL_BGBLUE_COLOR);
    DrawRectangleRounded(PANEL_TARGET_UP_REC, 0.3, 10, PANEL_BLACK_COLOR);
    DrawRectangleRounded(PANEL_TARGET_BAR_REC, 0.35, 10, PANEL_BLUE_COLOR);

    DrawTextEx(font_cn, "至少得分", PANEL_TARGET_TEXT_VECTOR, 24, 0, WHITE);
    ui_draw_text_center(font_panel, TextFormat("%d",target), PANEL_TARGET_VECTOR, 48, 0, PANEL_RED_COLOR);
    ui_draw_text_center(font_panel, TextFormat("%d $", bonus), PANEL_BONUS_VECTOR, 36, 0, PANEL_GOLD_COLOR);

    //回合分数控件
    DrawRectangleRounded(PANEL_SCORE_BG_REC, 0.3, 10, PANEL_BLACK_COLOR);//下层
    DrawRectangleRounded(PANEL_SCORE_UP_REC, 0.35, 10, PANEL_GREY_COLOR);//上层

    DrawTextEx(font_cn, "回合", PANEL_ROUND_SCORE_TEXT_VECTOR, 22, 0, WHITE);
    DrawTextEx(font_cn, "分数", PANEL_SCORE_TEXT_VECTOR, 22, 0, WHITE);
    ui_draw_text_center(font_panel, TextFormat("%d",score), PANEL_SCORE_VECTOR, 60, 0, WHITE);

    if(t > 0){
        rlPopMatrix();
        EndScissorMode();
    }
}

static void ui_draw_panel(void)//计分板绘制
{
    Color edge = state == GS_SHOP ? PANEL_RED_COLOR : PANEL_EDGELINE_COLOR;
    //主背景
    DrawRectangle(PANEL_X, PANEL_Y, PANEL_WIDTH, PANEL_HEIGHT, PANEL_GREY_COLOR);//背景底色
    DrawRectangle(PANEL_X - EDGELINE_WIDTH, PANEL_Y, EDGELINE_WIDTH, PANEL_HEIGHT, edge);
    DrawRectangle(PANEL_X + PANEL_WIDTH, PANEL_Y, EDGELINE_WIDTH, PANEL_HEIGHT, edge);

    if(state == GS_SHOP)
        ui_draw_shop_sign();
    else
        ui_draw_scores();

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

    ui_draw_text_center(font_panel, TextFormat("%d",chip), PANEL_CHIP_VECTOR, 48, 0, WHITE);
    DrawTextEx(font_panel, "X", PANEL_X_VECTOR, 56, 0, PANEL_RED_COLOR);
    ui_draw_text_center(font_panel, TextFormat("%d",mul), PANEL_MUL_VECTOR, 48, 0, WHITE);

    //出牌弃牌控件
    DrawRectangleRounded(PANEL_PLAYCARD_REC, 0.25, 10, PANEL_BLACK_COLOR);
    DrawRectangleRounded(PANEL_PLAYCARD_UP_REC, 0.3, 10, PANEL_GREY_COLOR);
    DrawRectangleRounded(PANEL_DISCARD_REC, 0.25, 10, PANEL_BLACK_COLOR);
    DrawRectangleRounded(PANEL_DISCARD_UP_REC, 0.3, 10, PANEL_GREY_COLOR);

    DrawTextEx(font_cn, "出牌", PANEL_PLAY_VECTOR, 24, 0, WHITE);
    ui_draw_text_center(font_panel, TextFormat("%d",plays_times), PANEL_PLAY_CNT_VECTOR, 48, 0, PANEL_BLUE_COLOR);
    DrawTextEx(font_cn, "弃牌", PANEL_DISCARD_VECTOR, 24, 0, WHITE);
    ui_draw_text_center(font_panel, TextFormat("%d",discards_times), PANEL_DISCARD_CNT_VECTOR, 48, 0, PANEL_RED_COLOR);

    //金币控件
    DrawRectangleRounded(PANEL_MONEY_REC, 0.2, 10, PANEL_BLACK_COLOR);
    DrawRectangleRounded(PANEL_MONEY_UP_REC, 0.3, 10, PANEL_GREY_COLOR);

    ui_draw_text_center(font_panel, TextFormat("$ %d",money), PANEL_MONEY_VECTOR, 60, 0, PANEL_GOLD_COLOR);

    //游戏流程控件
    DrawRectangleRounded(PANEL_ROUND_REC, 0.22, 10, PANEL_BLACK_COLOR);
    DrawRectangleRounded(PANEL_ROUND_UP_REC, 0.35, 10, PANEL_GREY_COLOR);

    DrawTextEx(font_cn, "回合", PANEL_ROUND_TEXT_VECTOR, 24, 0, WHITE);
    ui_draw_text_center(font_panel, TextFormat("%d",round_no), PANEL_ROUND_VECTOR, 54, 0, PANEL_ORANGE_COLOR);

    //浙大校徽绘制
    Color logo_blue_color = BLUE;
    if (switch_timer > 0) {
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
        //加分飘字使用点采样，位置对齐到整数像素
        const char *text = TextFormat("+%d", score_gain);
        float width = MeasureTextEx(font_panel, text, 60, 0).x;
        float x = roundf(BTN_CENTER_X - width / 2);
        DrawTextEx(font_panel, text, (Vector2){x, 177}, 60, 0, Fade(BLACK, 0.55f));
        DrawTextEx(font_panel, text, (Vector2){x, 175}, 60, 0, WHITE);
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
    ui_draw_text_center(//显示当前手牌数量
        font_small,
        TextFormat("%d/52", cards_left),
        (Vector2){BACK_X, BACK_Y + 96},
        24,
        0,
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
    Shop_DrawOwned();
    if(joker_selected < 0)return;

    //小丑牌信息
    Joker item = joker_slots[joker_selected];
    DrawRectangleRoundedLinesEx(Shop_OwnedRec(joker_selected), 0.12f, 10, 3, PANEL_GOLD_COLOR);
    DrawRectangleRounded((Rectangle){386, 182, 596, 74}, 0.22f, 12, PANEL_BLACK_COLOR);
    DrawTextEx(font_cn, item.name, (Vector2){402, 185}, 30, 0, PANEL_GOLD_COLOR);
    float size = 24;
    float width = MeasureTextEx(font_cn, item.desc, size, 0).x;
    if(width > 424)size *= 424 / width;
    DrawTextEx(font_cn, item.desc, (Vector2){402, 232 - size / 2}, size, 0, WHITE);

    //卖出按钮
    Color color = PANEL_RED_COLOR;
    if(CheckCollisionPointRec(ui_screen_to_world(GetMousePosition()), BTN_SELL_REC))
        color = ColorBrightness(color, 0.2f);
    DrawRectangleRounded(BTN_SELL_REC, 0.42f, 12, color);
    ui_draw_text_center(font_cn, TextFormat("卖出 $%d", item.price / 2), (Vector2){904, 204}, 30, 0, WHITE);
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

static void ui_draw_game_base(void)//封装绘制背景、计分板、牌堆、小丑牌槽位
{
    //背景
    DrawRectangleGradientV(0, 0, BG_WIDTH, BG_HEIGHT, theme.bgTop, theme.bgBottom);
    DrawCircleGradient(CIRCLE_CENTER, RADIUS, theme.glowInner, theme.glowOuter);
    //计分板
    ui_draw_panel();
    //牌堆
    ui_draw_back(back_tex[back_type]);
    //小丑牌槽位
    ui_draw_joker();
}

static void ui_draw_clear_panel(float y)//绘制结算界面卡片
{
    //结算框外层描边
    DrawRectangleRounded(
        (Rectangle){380, y, 608, 550},
        0.06f, 16,
        PANEL_EDGELINE_COLOR
    );
    //结算框底板
    DrawRectangleRounded(
        (Rectangle){384, y + 4, 600, 550},
        0.06f, 16,
        PANEL_GREY_COLOR
    );
    //奖励明细背景
    DrawRectangleRounded(
        (Rectangle){396, y + 16, 576, 240},
        0.08f, 16,
        PANEL_BLACK_COLOR
    );
    //领取按钮描边
    DrawRectangleRounded(
        (Rectangle){484, y + 30, 400, 64},
        0.3f, 16,
        WHITE
    );
    //领取按钮主体
    DrawRectangleRounded(
        (Rectangle){488, y + 34, 392, 56},
        0.3f, 16,
        ColorBrightness(PANEL_ORANGE_COLOR, 0.6f * btn_claim_flash / 0.15f)
    );
    ui_draw_text_center(
        font_cn,
        TextFormat("领取：$%d", bonus + plays_times),
        (Vector2){684, y + 38},
        48,
        0,
        WHITE
    );
    //目标分数标题
    ui_draw_text_center(
        font_cn, "至少得分",
        (Vector2){466, y + 102},
        24, 0, WHITE
    );
    //目标分数
    ui_draw_text_center(
        font_big, TextFormat("%d", target),
        (Vector2){466, y + 129},
        52, 0, PANEL_RED_COLOR
    );
    //基础奖励
    for(int i = 0; i < bonus; i++){
        ui_draw_text_center(
            font_small, "$",
            (Vector2){942 - i * 19, y + 135},
            40, 0, PANEL_GOLD_COLOR
        );
    }
    //虚线分隔
    for(int x = 416; x <= 952; x += 14){
        DrawRectangle(x, y + 192, 3, 3, WHITE);
    }
    //剩余出牌次数
    ui_draw_text_center(
        font_big, TextFormat("%d", plays_times),
        (Vector2){438, y + 200},
        48, 0, PANEL_BLUE_COLOR
    );
    //奖励说明
    ui_draw_text_center(
        font_cn, "剩余出牌次数（每次$1）",
        (Vector2){550, y + 212},
        24, 0, WHITE
    );
    //剩余出牌奖励
    for(int i = 0; i < plays_times; i++){
        ui_draw_text_center(
            font_small, "$",
            (Vector2){942 - i * 19, y + 204},
            40, 0, PANEL_GOLD_COLOR
        );
    }
}

static void ui_draw_clear(void)//结算界面绘制
{
    //确定手牌聚拢中心
    float hand_center_index = (HAND_SIZE - 1) * 0.5f;//中间手牌
    float center_x = HAND_LEFT_GAP + hand_center_index * HAND_STEP;
    float center_y = HAND_UP_GAP;
    if(clear_timer < gather_end){//第一阶段：聚拢手牌
        float t = clear_timer / gather_end;//t范围为0-1
        t = 1 - (1 - t)*(1 - t);//聚拢减速
        
        for(int i = 0; i < hand_show_cnt; i++){//遍历手牌
            if(hand[i] < 0 || hand[i] >= 52)
                continue;
            //获取手牌位置和旋转角度
            Rectangle r = ui_hand_rec(i);
            float angle = TILT * (i - hand_center_index);
            //手牌位置和角度变化
            r.x += (center_x - r.x) * t;
            r.y += (center_y - r.y) * t;
            angle *= (1 - t);
            //画正在聚拢的手牌
            DrawTexturePro(
                card_tex[hand[i]],
                (Rectangle){0, 0, card_tex[hand[i]].width, card_tex[hand[i]].height},
                r,
                (Vector2){56, 76},
                angle,
                WHITE
            );
        }
    }else if(clear_timer < fly_end && hand_show_cnt > 0){//第二阶段：飞入牌堆
        float t = (clear_timer - fly_start) / (fly_end - fly_start);
        if(t < 0)t = 0;//有短暂时间间隔
        t = t * t;//飞入加速
        //飞入牌堆的手牌中心点坐标
        float x = center_x + (BACK_X - center_x) * t;
        float y = center_y + (BACK_Y - center_y) * t;
        //画飞入牌堆过程的手牌
        DrawTexturePro(
            back_tex[back_type],
            (Rectangle){0, 0, back_tex[back_type].width, back_tex[back_type].height},
            (Rectangle){x, y, CARD_TEX_WIDTH, CARD_TEX_HEIGHT},
            (Vector2){56, 76},
            0,
            WHITE
        );
    }else{//第三阶段：结算框弹出
        float t = ui_clear_progress();
        if(t <= 0)return;
        //从屏幕底部移动到指定位置
        float y = BG_HEIGHT + (250 - BG_HEIGHT) * t;
        //领取后结算框向下收回
        if(claimed && claim_timer > 0.15f){
            float k = (claim_timer - 0.15f) / 0.25f;

            if(k > 1)k = 1;

            k = k * k;//加速下落

            y = 250 + (BG_HEIGHT - 250) * k;
        }
        ui_draw_clear_panel(y);
    }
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
    float time_per_frame = fminf(GetFrameTime(), 0.02f);//每帧时间
    ui_update_camera();
    Vector2 mouse_world_vector = ui_screen_to_world(GetMousePosition());

    ui_update_transition(time_per_frame);
    int last_money = money;
    GameState last_state = state;
    //显示计分板时都可以点击校徽返回主菜单
    if(state == GS_PLAYING || state == GS_CLEAR || state == GS_SHOP){
        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointCircle(mouse_world_vector, (Vector2){95, 658}, 46))
            switch_timer = 0.0001f;
        if(switch_timer > 0)return;
    }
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
            ui_update_clear(mouse_world_vector, time_per_frame);
            break;
        case GS_SHOP:
            Shop_UpdateEntrance();
            if(Shop_Ready() && ui_handle_joker_input(mouse_world_vector))break;
            //进商店时已经调用过Game_NextRound，离开时直接发牌
            if(Shop_Ready() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse_world_vector, BTN_NEXT_REC))
                state = GS_PLAYING;
            break;
    }
    if(state != last_state)joker_selected = -1;
    //奖励和卖出小丑牌共用到账音效，开局初始化不播放
    if(state == last_state && money > last_money && coin_sound.frameCount > 0)
        PlaySound(coin_sound);
}

void ui_draw(void)//封装绘图
{
    Vector2 mouse_world_vector = ui_screen_to_world(GetMousePosition());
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
                //背景、计分板、牌堆、小丑牌槽位
                ui_draw_game_base();
                //出牌、手牌绘制
                ui_draw_play();
                ui_draw_hand();
                //---------- 按钮绘制 ----------
                ui_draw_btn();//出牌弃牌按钮绘制
                ui_draw_sort_btn();//理牌按钮绘制
                break;
            case GS_CLEAR://当前关卡通过
                ui_draw_game_base();
                //回合胜利结算绘制
                ui_draw_clear();
                break;
            case GS_SHOP:{//商店界面绘制
                BeginScissorMode(0, (int)camera.offset.y, GetScreenWidth(), (int)(BG_HEIGHT * camera.zoom));
                ui_draw_game_base();
                Shop_Draw(switch_timer > 0 ? (Vector2){-1, -1} : mouse_world_vector);
                Rectangle next = BTN_NEXT_REC;
                next.y += Shop_OffsetY();
                DrawRectangleRounded(next, 0.5f, 10, PANEL_RED_COLOR);
                ui_draw_text_center(font_cn, "下一关", (Vector2){1160, next.y + 6}, 32, 0, WHITE);
                EndScissorMode();
                break;
            }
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
    Shop_UnloadResources();
    Bg_UpLoad();
    UnloadTexture(zju_name_white);
    UnloadTexture(zju_name_blue);
    //---------- 浙大校徽显存释放 ----------
    if(zju_logo.id != 0)
        UnloadTexture(zju_logo);
    //---------- 菜单logo显存释放 ----------
    if(shop_sign.id != 0)
        UnloadTexture(shop_sign);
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
    UnloadFont(font_panel);

    //---------- 音效释放 ----------
    UnloadSound(hand_fill_sound);
    UnloadSound(card_play_sound);
    if(coin_sound.frameCount > 0)UnloadSound(coin_sound);
}
