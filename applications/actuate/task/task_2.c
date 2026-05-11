/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-01-16     lp666       the first version
 */
#include "all_task.h"
#include "DHT11.h"
#include "bkrc_voice.h"
#include "Ultrasonic.h"
#include "ATK_MV1268D.h"
#include "beep.h"

extern uint8_t lora;
extern uint8_t start;
extern uint8_t out;

extern void send_to_nextion_0(rt_device_t lcd_dev,const char* prefix);
void send_to_nextion_1_n(rt_device_t lcd_dev,const char* prefix,const char* suffix, const char *format, ...)
{
    // 定义一个足够大的缓冲区存放格式化后的字符串
    char text_buffer[256];
    va_list args;
    va_start(args, format);
    int n = vsnprintf(text_buffer, sizeof(text_buffer), format, args);
    va_end(args);

    if (n < 0) {
        rt_kprintf("格式化错误！\n");
        return;
    }

    // 构造发送给 Nextion 的完整命令：前缀 + 格式化后的文本 + 后缀 + 3个0xFF结尾
//    const char* prefix = "page0.t1.txt=\"";
//    const char* suffix = "\"";

    size_t prefix_len = strlen(prefix);
    size_t text_len   = strlen(text_buffer);
    size_t suffix_len = strlen(suffix);
    rt_kprintf("prefix_len = %d,text_len = %d,suffix_len = %d\n",prefix_len,text_len,suffix_len);

    // 总长度：前缀 + 文本 + 后缀 + 3个0xFF + 1个'\0'
    size_t total_len = prefix_len + text_len + suffix_len + 3 + 1;

    rt_uint8_t* buffer = (rt_uint8_t*)rt_malloc(total_len);
    if (!buffer)
    {
        rt_kprintf("内存分配失败!\n");
        return;
    }
    memset(buffer, 0, total_len);

    // 拼接命令：依次复制前缀、格式化后的文本、后缀
    memcpy(buffer, prefix, prefix_len);
    memcpy(buffer + prefix_len, text_buffer, text_len);
    memcpy(buffer + prefix_len + text_len, suffix, suffix_len);

    // 添加 3 个0xFF 作为 Nextion命令结束标志
    buffer[prefix_len + text_len + suffix_len + 0] = 0xFF;
    buffer[prefix_len + text_len + suffix_len + 1] = 0xFF;
    buffer[prefix_len + text_len + suffix_len + 2] = 0xFF;

    // 最后一个字节置为'\0'
    buffer[prefix_len + text_len + suffix_len + 3] = '\0';

    // 发送数据时不包括最后的'\0'
    size_t write_len = prefix_len + text_len + suffix_len + 3;
    rt_device_write(lcd_dev, 0, buffer, write_len);

    rt_kprintf("Send to Nextion (含0xFFx3): %s\n", buffer);
    rt_free(buffer);
}

static void RW2_thread1(void)
{
    unsigned int start_time = rt_tick_get();

        // ══════ 一绿(面板1) 二蓝(面板2) 三红(面板3) 四灰(面板4) ══════

        // ID=1(除尘中/正常) — 左侧ID灯=pic0, 右侧模式灯=pic1
        const char* kuang0  = "page2.t0.pic=0";   // 面板1总框 → 绿框(正常)
        const char* kuang11 = "page2.t9.pic=1";    // 面板2外框 → 蓝框
        const char* kuang12 = "page2.t10.pic=2";   // 面板3外框 → 红框
        const char* kuang13 = "page2.t11.pic=3";   // 面板4外框 → 灰框
        const char* kuang1  = "page2.t1.pic=0";    // 面板1 左侧 ①绿 ID正常
        const char* kuang2  = "page2.t2.pic=0";    // 面板2 左侧 ②蓝 ID正常
        const char* kuang3  = "page2.t3.pic=0";    // 面板3 左侧 ③红 ID正常
        const char* kuang4  = "page2.t4.pic=0";    // 面板4 左侧 ④灰 ID正常
        const char* kuang5  = "page2.t5.pic=1";    // 面板1 右侧 ①绿 除尘中
        const char* kuang6  = "page2.t6.pic=1";    // 面板2 右侧 ②蓝 除尘中
        const char* kuang7  = "page2.t7.pic=1";    // 面板3 右侧 ③红 除尘中
        const char* kuang8  = "page2.t8.pic=1";    // 面板4 右侧 ④灰 除尘中

        // ID=2(复位/异常) 或 ID=0(空闲) — 左侧ID灯=pic3, 右侧模式灯=pic2
        const char* kuang1_1 = "page2.t1.pic=3";   // 面板1 左侧 ①绿 离线/异常
        const char* kuang2_1 = "page2.t2.pic=3";   // 面板2 左侧 ②蓝 离线/异常
        const char* kuang3_1 = "page2.t3.pic=3";   // 面板3 左侧 ③红 离线/异常
        const char* kuang4_1 = "page2.t4.pic=3";   // 面板4 左侧 ④灰 离线/异常
        const char* kuang5_1 = "page2.t5.pic=2";   // 面板1 右侧 ①绿 复位/异常
        const char* kuang6_1 = "page2.t6.pic=2";   // 面板2 右侧 ②蓝 复位/异常
        const char* kuang7_1 = "page2.t7.pic=2";   // 面板3 右侧 ③红 复位/异常
        const char* kuang8_1 = "page2.t8.pic=2";   // 面板4 右侧 ④灰 复位/异常

        // out!=0(紧急出界报警)
        const char* kuang0_2 = "page2.t0.pic=2";   // 面板1总框 → 红色报警框
    //    const char* kuang0_2 = "page2.t0.pic=26";
    //    const char* kuang11_2 = "page2.t9.pic=28";
    //    const char* kuang12_2 = "page2.t10.pic=30";
    //    const char* kuang13_2 = "page2.t11.pic=32";
    //    const char* kuang1_2 = "page2.t1.pic=25";
    //    const char* kuang2_2 = "page2.t2.pic=25";
    //    const char* kuang3_2 = "page2.t3.pic=25";
    //    const char* kuang4_2 = "page2.t4.pic=25";
    //    const char* kuang5_2 = "page2.t5.pic=24";
    //    const char* kuang6_2 = "page2.t6.pic=24";
    //    const char* kuang7_2 = "page2.t7.pic=24";
    //    const char* kuang8_2 = "page2.t8.pic=24";

    /*
     *  面板颜色: ①绿  ②蓝  ③红  ④灰  (一绿二蓝三红四灰)
     *
     *  控件    面板    含义              ID=1 除尘(正常)    ID=0空闲/ID=2复位(异常)
     *  ──────────────────────────────────────────────────────────────────────────
     *  t0      全局    总状态框          pic=0(绿框)         pic=2(红框报警)
     *  t1       1      左侧 ID状态灯     pic=0(绿亮)         pic=3(绿灭)
     *  t2       2      左侧 ID状态灯     pic=0(蓝亮)         pic=3(蓝灭)
     *  t3       3      左侧 ID状态灯     pic=0(红亮)         pic=3(红灭)
     *  t4       4      左侧 ID状态灯     pic=0(灰亮)         pic=3(灰灭)
     *  t5       1      右侧 工作模式灯   pic=1(绿,除尘中)    pic=2(绿,复位)
     *  t6       2      右侧 工作模式灯   pic=1(蓝,除尘中)    pic=2(蓝,复位)
     *  t7       3      右侧 工作模式灯   pic=1(红,除尘中)    pic=2(红,复位)
     *  t8       4      右侧 工作模式灯   pic=1(灰,除尘中)    pic=2(灰,复位)
     *  t9       2      面板外框          pic=1(蓝框)
     *  t10      3      面板外框          pic=2(红框)
     *  t11      4      面板外框          pic=3(灰框)
     */


    while(1){

        switch(lora)
        {
            case 1:set_Photovoltaic_panel_mode(1,1);lora = 0;break;
            case 2:set_Photovoltaic_panel_mode(2,1);lora = 0;break;
            case 3:set_Photovoltaic_panel_mode(3,1);lora = 0;break;
            case 4:set_Photovoltaic_panel_mode(4,1);lora = 0;break;
            case 5:set_Photovoltaic_panel_mode(1,2);lora = 0;break;
            case 6:set_Photovoltaic_panel_mode(2,2);lora = 0;break;
            case 7:set_Photovoltaic_panel_mode(3,2);lora = 0;break;
            case 8:set_Photovoltaic_panel_mode(4,2);lora = 0;break;
        }

        if(start == 1)
        {
            ATK_MV1268D_TxT_Check(0,0);
            start = 0;
        }
        if(out != 0)
        {
            out++;
            send_to_nextion_0(lcd_dev,kuang0_2);
            send_to_nextion_0(lcd_dev,kuang1);
            send_to_nextion_0(lcd_dev,kuang5_1);
            if(out < 10)
            {
                beep_music(7,500);
                beep_music(0,500);
                beep_music(0,0);
            }
        }

        if (rt_tick_get() - start_time > 1000)
        {
            start_time = rt_tick_get();
            for (int i = 1; i <= 4; i++)
            {
                if (mv1268Data.TimID[i - 1] != 0)
                {
                    if(mv1268Data.ID[i - 1]  == 1)
                    {
                        if(i == 1 && out == 0)
                        {
                            rt_kprintf("ID1_1\n");
                            send_to_nextion_0(lcd_dev,kuang0);
                            send_to_nextion_0(lcd_dev,kuang1);
                            send_to_nextion_0(lcd_dev,kuang5);
                        }
                        else if(i == 2)
                        {
                            rt_kprintf("ID1_2\n");
                            send_to_nextion_0(lcd_dev,kuang11);
                            send_to_nextion_0(lcd_dev,kuang2);
                            send_to_nextion_0(lcd_dev,kuang6);
                        }
                        else if(i == 3)
                        {
                            rt_kprintf("ID1_3\n");
                            send_to_nextion_0(lcd_dev,kuang12);
                            send_to_nextion_0(lcd_dev,kuang3);
                            send_to_nextion_0(lcd_dev,kuang7);
                        }
                        else if(i == 4)
                        {
                            rt_kprintf("ID1_4\n");
                            send_to_nextion_0(lcd_dev,kuang13);
                            send_to_nextion_0(lcd_dev,kuang4);
                            send_to_nextion_0(lcd_dev,kuang8);
                        }

                    }
                    else if(mv1268Data.ID[i - 1]  == 2)
                    {
                        if(i == 1 && out == 0)
                        {
                            rt_kprintf("ID2_1\n");
                            send_to_nextion_0(lcd_dev,kuang0);
                            send_to_nextion_0(lcd_dev,kuang1_1);
                            send_to_nextion_0(lcd_dev,kuang5_1);

                        }
                        else if(i == 2)
                        {
                            rt_kprintf("ID2_3\n");
                            send_to_nextion_0(lcd_dev,kuang11);
                            send_to_nextion_0(lcd_dev,kuang2_1);
                            send_to_nextion_0(lcd_dev,kuang6_1);

                        }
                        else if(i == 3)
                        {
                            rt_kprintf("ID2_3\n");
                            send_to_nextion_0(lcd_dev,kuang12);
                            send_to_nextion_0(lcd_dev,kuang3_1);
                            send_to_nextion_0(lcd_dev,kuang7_1);
                        }
                        else if(i == 4)
                        {
                            rt_kprintf("ID2_4\n");
                            send_to_nextion_0(lcd_dev,kuang13);
                            send_to_nextion_0(lcd_dev,kuang4_1);
                            send_to_nextion_0(lcd_dev,kuang8_1);
                        }
                    }
                    else if(mv1268Data.ID[i - 1]  == 0){
                        if(i == 1 && out == 0)
                        {
                            rt_kprintf("ID0_1\n");
                            send_to_nextion_0(lcd_dev,kuang0);
                            send_to_nextion_0(lcd_dev,kuang1_1);
                            send_to_nextion_0(lcd_dev,kuang5);
                        }
                        else if(i == 2)
                        {
                            rt_kprintf("ID0_2\n");
                            send_to_nextion_0(lcd_dev,kuang11);
                            send_to_nextion_0(lcd_dev,kuang2_1);
                            send_to_nextion_0(lcd_dev,kuang6);

                        }
                        else if(i == 3)
                        {
                            rt_kprintf("ID0_3\n");
                            send_to_nextion_0(lcd_dev,kuang12);
                            send_to_nextion_0(lcd_dev,kuang3_1);
                            send_to_nextion_0(lcd_dev,kuang7);
                        }
                        else if(i == 4)
                        {
                            rt_kprintf("ID0_4\n");
                            send_to_nextion_0(lcd_dev,kuang13);
                            send_to_nextion_0(lcd_dev,kuang4_1);
                            send_to_nextion_0(lcd_dev,kuang8);
                        }
                    }
                }
            }
        }
        if (Taskshutdown != 2) {

            return;  // 退出任务
        }

        rt_thread_mdelay(100);
    }
}


void task_2(void)
{
    Taskshutdown = 2;
    rt_mb_send(task1_thread_mailbox,(rt_ubase_t)RW2_thread1);

}
