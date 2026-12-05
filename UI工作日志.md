# UI工作日志

>该程序UI设计由C语言库***raylib***中函数完成
>
>代码存储在两个文件中，**ui.h**存储常量宏和函数声明、**ui.c**存储实现绘图的代码

## 绘图

### 窗口创建

```c
InitWindow(BG_WIDTH, BG_HEIGHT, TITLE);
SetTargetFPS(60);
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
```
