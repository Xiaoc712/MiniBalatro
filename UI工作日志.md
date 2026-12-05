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
