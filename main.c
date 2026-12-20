#include<stdio.h>
#include<stdlib.h>
#include<stdbool.h>
#include<time.h>
#include<math.h>

#include"eval.h"
#include"begining.h"
#include"ui.h"
#include"game.h"//游戏状态切换


int main(void)
{
    //---------- 生成随机数种子 ----------
    srand((unsigned)time(NULL));
    

    //---------- 窗口创建 ----------
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);//允许拖动边框改大小，并开启垂直同步
    InitWindow(BG_WIDTH, BG_HEIGHT, TITLE);
    SetWindowMinSize(640, 360);
    InitAudioDevice();//播放音效
    
    ui_init();

    while(!WindowShouldClose()){
        
        ui_update();
        

        //---------- 绘图，缩放后画到窗口上 ----------
        BeginDrawing();
        ClearBackground(BLACK);
        ui_draw();
        

        EndDrawing();
    }
    ui_unload();
    
    CloseAudioDevice();
    CloseWindow();
    return 0;
}