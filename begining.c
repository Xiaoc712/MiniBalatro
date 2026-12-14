#include<raylib.h>
#include"begining.h"


int Bg_Init()                                 //初始化着色器，放在开始绘图之前
{
    Bg_shader = LoadShaderFromMemory(0, FRAG);
    if(!IsShaderValid(Bg_shader))
    {
        TraceLog(LOG_ERROR, "shader 编译失败");
        return -1;
    }
    uRes = GetShaderLocation(Bg_shader, "uRes");
    uTime = GetShaderLocation(Bg_shader, "uTime");
    return 0;
}
int Bg_Draw()                                //绘制背景，放在绘图循环中
{
    float res[2] = {(float)GetScreenWidth(), (float)GetScreenHeight()};
    SetShaderValue(Bg_shader, uRes, res, SHADER_UNIFORM_VEC2);
    float time = GetTime();
    SetShaderValue(Bg_shader, uTime, &time, SHADER_UNIFORM_FLOAT);
    BeginShaderMode(Bg_shader);
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), WHITE);
    EndShaderMode();
    return 0;
}
int Bg_UpLoad()                             //释放着色器，放在结束绘图之后，关闭窗口之前
{
    UnloadShader(Bg_shader);
    return 0;
}