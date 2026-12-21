//这部分是临时的定义，从Cards（orign）里copy的
#include<stdio.h>
#include<stdbool.h>
#include "cards.h"
#include "game.h"
#include <stdlib.h>
#include "eval.h"
#define MAX_JOKER_SLOT 5//小丑牌最多同时拥有5张

// ---------- 扑克牌数据 ----------
Card poker[52];

// ---------- 牌堆数据 ----------
Card Deck[52];
Card *deck_top = Deck;

// ---------- 手牌数据 ----------
int hand[HAND_SIZE];
int hand_cnt = 0;
int card_selected[CHOSEN_MAX] = {};
int selected_cnt = 0;
// 稀有度（对应 COMMON 等）
typedef enum { COMMON, UNCOMMON, RARE } Rarity;
typedef struct Joker Joker;
// 小丑牌效果函数指针（与下方各效果函数的参数一致）
typedef void (*JokerEffect)(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots);
typedef struct Joker
{
    int id;//牌的序号
    const char *name;//牌名
    const char *desc;//介绍
    JokerEffect effect;//牌效
    int price;//商店价格
    Rarity rarity;//稀有度

}Joker;

//小丑牌卡槽，从左到右依次触发效果
Joker joker_slots[MAX_JOKER_SLOT]=
{
    {-1, NULL, NULL, NULL, 0, COMMON},
    {-1, NULL, NULL, NULL, 0, COMMON},
    {-1, NULL, NULL, NULL, 0, COMMON},
    {-1, NULL, NULL, NULL, 0, COMMON},
    {-1, NULL, NULL, NULL, 0, COMMON},
};
//卡槽的初始化函数
void joker_slot_init(void)
{
    for(int i = 0; i < MAX_JOKER_SLOT; i++)
    {
        joker_slots[i].id = -1;
        joker_slots[i].name = NULL;
        joker_slots[i].desc = NULL;
        joker_slots[i].effect = NULL;
        joker_slots[i].price = 0;
        joker_slots[i].rarity =COMMON;
    }
}
//从左到右执行小丑牌效果的函数
void joker_excute(Joker *joker_slots,int *chips,int *multiplier )
{
    int i;
    for(i=0;i<MAX_JOKER_SLOT;i++){
        if (joker_slots[i].id != -1 && joker_slots[i].effect != NULL)
            joker_slots[i].effect(card_selected,selected_cnt,chips,multiplier,eval_hand_type(),joker_slots);
    }
}
//删除或销毁小丑牌
void Delete(Joker *joker_slots,int index)
{
    int i;
    for(i=index;i<MAX_JOKER_SLOT-1;i++)
    {
        joker_slots[i]=joker_slots[i+1];
    }
    joker_slots[i].id = -1;
    joker_slots[i].name = NULL;
    joker_slots[i].desc=NULL;
    joker_slots[i].effect = NULL;
    joker_slots[i].price = 0;
    joker_slots[i].rarity = COMMON;
}
//交换两张小丑牌的位置
void Swap(Joker *joker_slots,int index1,int index2)
{
    Joker temp=joker_slots[index1];
    joker_slots[index1]=joker_slots[index2];
    joker_slots[index2]=temp;
}
//1 普通小丑，使倍率加4 $3 普通
void NormalJoker(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots)
{
    *multiplier+=4;
}
//2 色欲小丑，每打出一张红桃倍率加4 $4 普通
void LustyJoker(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots)
{
    int i=0;
    while (i<selected_cnt)
    {
        if(card_selected[i]%4==HEART)
            *multiplier+=4;
        i++;
    }
}        
//3 贪婪小丑，每打出一张方片倍率加4 $4 普通
void GreedyJoker(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots)   
{
    int i=0;
    while (i<selected_cnt)
    {
        if(card_selected[i]%4==DIAMOND)
            *multiplier+=4;
        i++;
    }
}
//4 暴怒小丑,每打出一张黑桃倍率加4 $4 普通
void WrathfulJoker(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots) 
{
    int i=0;
    while (i<selected_cnt)
    {
        if(card_selected[i]%4==SPADE)
            *multiplier+=4;
        i++;
    }
}
//5 暴食小丑，每打出一张梅花倍率加4 普通
void GluttonousJoker(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots)
{
    int i=0;
    while (i<selected_cnt)
    {
        if(card_selected[i]%4==CLUB)
            *multiplier+=4;
        i++;
    }
} 
//6 开心小丑，打出的牌包含对子时加8倍率 $3 普通
void JollyJoker(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots)
{
    if(hand_type==Three_of_a_Kind||hand_type==Two_Pair||hand_type==One_Pair||hand_type==Four_of_a_Kind||hand_type==Full_House)
        *multiplier+=8;
}
//7 古怪小丑，打出的牌包含三条时加12倍率 $4 普通
void ZanyJoker(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots)
{
    if(hand_type==Three_of_a_Kind||hand_type==Four_of_a_Kind||hand_type==Full_House)
        *multiplier+=12; 
}
//8 疯狂小丑，打出的牌包含四条时加20倍率 $4 普通
void MadJoker(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots)
{
    if(hand_type==Four_of_a_Kind)
        *multiplier+=20;
}
//9 狂野小丑，打出的牌包含顺子时加12倍率 $4 普通
void CrazyJoker(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots)
{
    if(hand_type==Royal_Flush||hand_type==Straight_Flush||hand_type==Straight)
        *multiplier+=12;
}
//10 滑稽小丑，打出的牌包含同花时加10倍率 $4 普通
void DrollJoker(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots)
{
    if(hand_type==Royal_Flush||hand_type==Straight_Flush||hand_type==Flush)
        *multiplier+=10;
}
//11 奸诈小丑，打出的牌包含对子时加50筹码 $3 普通
void SlyJoker(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots)
{
    if(hand_type==Three_of_a_Kind||hand_type==Two_Pair||hand_type==One_Pair||hand_type==Four_of_a_Kind||hand_type==Full_House)
        *chips+=50;
}
//12 狡猾小丑，打出的牌包含三条时加100筹码 $4 普通
void WilyJoker(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots)
{
    if(hand_type==Three_of_a_Kind||hand_type==Four_of_a_Kind||hand_type==Full_House)
        *chips+=100;
}
//13 聪敏小丑，打出的牌包含四条时加150筹码 $4 普通
void CleverJoker(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots)
{
    if(hand_type==Four_of_a_Kind)
        *chips+=150;
}
//14 阴险小丑，打出的牌包含顺子时加100筹码 $4 普通
void DeviousJoker(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots)
{
    if(hand_type==Royal_Flush||hand_type==Straight_Flush||hand_type==Straight)
        *chips+=100;
}
//15 精明小丑，打出的牌包含同花时加80筹码 $4 普通
void CraftyJoker(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots)
{
    if(hand_type==Royal_Flush||hand_type==Straight_Flush||hand_type==Flush)
        *chips+=80;
}
//16 半张小丑 如果打出的牌小于等于三张，加20倍率 $5 普通
void HalfJoker(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots) 
{
    if(selected_cnt<=3)
        *multiplier+=20;
}
//17 模具小丑 没有一个空槽位（包括自己），倍率乘的倍数加1 $8 罕见
void JokerStencil(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots)

{
    int i,empty=1;
    for(i=0;i<MAX_JOKER_SLOT;i++)
        {
            if (joker_slots[i].id==-1)
                empty++;
        }
    *multiplier*=empty;
}
//18 旗帜 出牌计分阶段，每剩余一次弃牌机会加40筹码 $5 普通
void BannerJoker(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots)
{
    if (discards_times > 0)
        *chips += discards_times * 40;
}

//19 神秘之峰 剩余0次弃牌次数时，倍率加15 $5 普通
void MysticSummit(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots)
{
    if(discards_times==0)
        *multiplier+=15;
}
//20 积分卡 每出六次牌，让第六次倍率乘4 $5 罕见
void LoyaltyCard(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots)
{
    static int counter=0;
    counter++;
    if(counter%6==0) 
        *multiplier*=4;
}
//21 印错小丑 随机加n的概率，n为0-23 $4 普通
void MisprintJoker(int *card_selected,int selected_cnt,int *chips,int *multiplier,PokerHandType hand_type,Joker *joker_slots)
{
    int r=rand();
    *multiplier+=r%24;
}
//小丑牌库
const Joker joker_database[]={{1,"小丑","使倍率+4",NormalJoker,4,COMMON},
    {2,"色欲小丑","每打出一张红桃牌使倍率+4",LustyJoker,4,COMMON},{3,"贪婪小丑","每打出一张方片牌使倍率+4",GreedyJoker,4,COMMON},
    {4,"暴怒小丑","每打出一张黑桃牌使倍率+4",WrathfulJoker,4,COMMON},{5,"暴食小丑","每打出一张梅花牌使倍率+4",GluttonousJoker,4,COMMON},
    {6,"开心小丑","打出的牌包含对子时+8倍率",JollyJoker,3,COMMON},{7,"古怪小丑","打出的牌包含三条时+12倍率",ZanyJoker,4,COMMON},
    {8,"疯狂小丑","打出的牌包含四条时+20倍率",MadJoker,4,COMMON},{9,"狂野小丑","打出的牌包含顺子时+12倍率",CrazyJoker,4,COMMON},
    {10,"滑稽小丑","打出的牌包含同花时+10倍率",DrollJoker,4,COMMON},{11,"奸诈小丑","打出的牌包含对子时+50筹码",SlyJoker,3,COMMON},
    {12,"狡猾小丑","打出的牌包含三条时+100筹码",WilyJoker,4,COMMON},{13,"聪敏小丑","打出的牌包含四条时+150筹码",CleverJoker,4,COMMON},
    {14,"阴险小丑","打出的牌包含顺子时+100筹码",DeviousJoker,4,COMMON},{15,"精明小丑","打出的牌包含同花时加80筹码",CraftyJoker,4,COMMON},
    {16,"半张小丑"," 如果打出的牌小于等于三张+20倍率",HalfJoker,5,COMMON},
    {17,"模具小丑","若还有n个空槽位(自身算一个空槽位),倍率×n",JokerStencil,8,UNCOMMON},
    {18,"旗帜","出牌计分阶段,每剩余一次弃牌机会+40筹码",BannerJoker,5,COMMON},
    {19,"神秘之峰","剩余0次弃牌次数时,倍率+15",MysticSummit,5,COMMON},{20,"积分卡","每出六次牌(可跨回合),让第六次的倍率×4",LoyaltyCard,5,UNCOMMON},
    {21,"印错小丑","倍率随机+n,n为0-23",MisprintJoker,4,COMMON}};