# UI工作日志

>该程序UI设计由C语言库***raylib***中函数完成
>
>代码存储在两个文件中，**ui.h**存储常量宏和函数声明、**ui.c**存储实现绘图的代码

## 绘图

### 窗口缩放

***raylib***中创建的窗口默认是固定的，无法拖动、无法缩放

```c
SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
RenderTexture2D canvas = LoadRenderTexture(BG_WIDTH, BG_HEIGHT);
SetTextureFilter(canvas.texture, TEXTURE_FILTER_POINT);//优化缩放时像素效果
...
BeginTextureMode(canvas);
...
EndTextureMode();
...
BeginDrawing();
{
    ClearBackground(BLACK);
    DrawTexturePro(
        canvas.texture,
        (Rectangle){ 0, 0, BG_WIDTH, -BG_HEIGHT },//加'-'颠倒y轴
        (Rectangle){ offX, offY, view_width, view_height },
        (Vector2){ 0, 0 }, 0.0f, WHITE);
}
EndDrawing();
UnloadRenderTexture(canvas);

```

上述代码先创建一个了一个虚拟画布，将绘图全部画在画布上，随后将画布按比例缩放并贴在窗口上，最后关闭窗口之前释放画布显存
注：垂直同步增强帧率和画面的稳定性、SetTextureFilter()可以优化缩放时像素画风的保持、画布中原点坐标在左下角，而窗口中原点坐标在左上角，故**DrawTexturePro()中用-BG_HEIGHT**使得画面上下颠倒，保证显示正确

### 窗口创建

```c
InitWindow(BG_WIDTH, BG_HEIGHT, TITLE);
while(!WindowShouldClose()){
    BeginDrawing();
    //绘制图形界面
    EndDrawing();
}
CloseWindow();
```

调用InitWindow函数创建窗口，该函数只会画一帧然后立刻执行CloseWindow结束，故使用while循环，在未接收到关闭窗口指令时保持窗口打开状态

### 绘制背景

```c
DrawRectangleGradientV(···);
DrawCircleGradient(···);
```

调用如上函数，绘制一个铺满窗口的矩形，提供矩形上下边缘的颜色，做出渐变色效果
再画一个中心明亮边缘暗淡的圆，达到光晕的效果
>目前程序中有两种背景风格，每局随机选取配色主题

### 绘制手牌

>扑克牌牌面是Kenney · Boardgame Pack v2的开源图形，为CC0授权
>**Kenny官方链接**<kenney.nl/assets/boardgame-pack>

#### 牌面加载

```c
Texture2D card_tex[52];
char card_path[256];
card_tex[i] = LoadTexture(card_path);
```

如上代码中Texture2D是一个结构体，可以调用LoadTexture函数把卡面图片传入Texture card_tex[i]中，便于后续绘图（Texture2D中数据存储在显存中）
==如何把文件中的图片传给card_tex呢？==
把文件路径输入52次显然不是一个简洁高效的方法，我选择使用如下方式解决

```c
snprintf(card_path, sizeof(card_path), "%scard%s%s.png", ...);
```

**snprintf可以将" "中的字符串拼接起来写入card_path中**，卡面图片的路径为"%scard%s%s.png"的格式，故采用循环即可传入图片
顺手做个卡面加载检查，如果card_tex[i].id == 0，关闭窗口并结束程序

#### 牌面绘制

```c
DrawTexturePro(
Texture2D texture, Rectangle srcrec, Rectangle dstrec, Vector2 origin, float rotation, Color tint
);
```

调用如上函数，参数为纹理、源矩形、目标位置矩形、旋转中心、旋转角度、叠加染色
经过反复调试位置和旋转，最终达到的效果是手牌在屏幕上略重叠，自然铺开
**注：在CloseWindow之前要将Texture card_tex[i]中显存释放**

### 绘制计分板

```c
void ui_draw_panel(Font font_small, Font font_big);
```

绘制计分板需要分多层画出多个块，代码复杂、任务繁重，我选择放在一个函数中，其中涉及到的常量全都存储在ui.h中，这一部分需要对颜色、位置、大小、形状十分敏感，需要**对绘图函数非常熟悉**，最重要的还需要有**足够的耐心**反复调整绘图效果

#### 绘出浙大校徽

这一部分与绘制手牌类似，步骤是先下载logo图片，再用LoadTexture()函数载入程序中，接着绘制纹理，最后释放显存
问题出现在窗口的缩放上，如果把logo画在画布上，缩放会使图案变成像素风，故我选择将画布贴到窗口后再单独绘制logo

#### 绘出文字

***raylib***原生不支持中文字体，我选择自己下载一个像素风字体：Fusion Pixel Font（缝合像素字体），作者 TakWolf，开源，OFL-1.1 授权。
>Fusion Pixel Font字体下载地址：<https://github.com/TakWolf/fusion-pixel-font/releases>

```c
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
```

上述代码中CN_TEXT是所用用到的文字所连成的字符串，font_cnt是该字符串中“码点”数量，LoadCodepoints()函数接收一个字符串和一个int，将字符串中UTF-8 编码的字符转化为Unicode码点（int），**该函数申请一块动态内存，返回该内存区的地址**，于是字符的码点存储在了font_cps指向的数组中
接着，调用LoadFontEx(FONT_PATH, 24, font_cps, font_cnt)，==将所有码点表示的字符图案画到一个纹理上==，该函数的第二个参数表示字符在该纹理上的大小，后续画出字符便会将该纹理中的字符取出进行缩放后显示
注：我烧出了两个字形图分别为font_small和font_big这两个字形图中字符像素数量不同，根据所需字符大小选择两种不同的字形图，保证字符的清晰度
ps：不要忘记释放字体所用的显存

此时写出的文字默认为左对齐，我们想要的效果为居中对齐

```c
void ui_draw_text_center(Font font, const char * s, Vector2 vector, float fontsize, float spacing, Color color)
{
    float text_width = MeasureTextEx(font, s, fontsize, 0).x;
    DrawTextEx(font, s, (Vector2){vector.x - text_width/2.0, vector.y}, fontsize, spacing, color);
}
```

上述代码可以测量出一段文字的宽度，再将文字向左移动width/2的长度，保证文字居中打印

## 事件处理

### 坐标转换

我们用鼠标点击屏幕，可以通过**GetMousePosition()**来获取鼠标当前位置，但是当点获取的坐标是相对于游戏窗口的坐标，我们需要将**窗口坐标转换为虚拟画布坐标**，便于我们做事件判断

```c
Vector2 ui_screen_to_canvas(Vector2 mouse_screen_vector)
{
    Vector2 mouse_canvas_vector;
    mouse_canvas_vector.x = (mouse_screen_vector.x - offX)/scale;
    mouse_canvas_vector.y = (mouse_screen_vector.y - offY)/scale;
    if (mouse_canvas_vector.x < 0 || mouse_canvas_vector.x >= BG_WIDTH || mouse_canvas_vector.y < 0 || mouse_canvas_vector.y >= BG_HEIGHT)
        mouse_canvas_vector = (Vector2){-1, -1};
    return mouse_canvas_vector;
}
```

考虑如上代码offX,offY代表窗口黑边宽度，scale是游戏窗口与虚拟画布大小比例，显然上述函数即可完成所需的坐标转换
注：当鼠标点击到黑边范围时，返回（-1，-1），防止后续坐标误判

### 点击手牌处理

```c
if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
            mouse_canvas_vector = ui_screen_to_canvas(GetMousePosition());
            ui_select_hand(mouse_canvas_vector);
        }
```

上述代码中ui_select_hand()函数判定鼠标点击位置是否在手牌上，我们来看看这个函数是怎么实现的

```c
void ui_select_hand(Vector2 mouse_canvas_vector)/
{
    for(int i = hand_cnt - 1; i >= 0; i--){
        if(CheckCollisionPointRec(mouse_canvas_vector, ui_view_hand_rec(i))){
            hand_selected[i] = !hand_selected[i];
            break;
        }
    }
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
```

我们需要算出每张手牌所在位置，由于手牌是从左向右依次重叠的，所以我们要**从右往左依次判断鼠标是否点击到这张牌**，为了避免一次性选中多张牌，没选中一张牌后break退出循环
难点在与如何判断鼠标是否点击到手排上了呢？我们来看一下下面这张图片
![手牌显示位置与实际位置对比](UI工作日志/demo_img/MiniBalatro手牌显示位置与实际位置对比.png)
这里暴露出一个严重的问题，==牌的实际位置与视觉位置有很大差异==，我选择写两个函数，分别返回牌的实际位置（用来操作手牌弹出）和视觉位置（用来处理鼠标选中）
>偏差的原因是为了绘出带有角度的手牌，我设定矩形旋转中心为牌的中心，故手牌的视觉中心对应了图片中实际位置的左上角，详见ui.c中**void ui_draw_hand(Texture2D * card_tex)**函数
注：由于牌的旋转角度，算出的竖直矩形与显示出牌的位置有误差，不影响游玩，故忽略，![误差图](UI工作日志/demo_img/MiniBalatro手牌点击范围误差.png)

### 出牌处理
