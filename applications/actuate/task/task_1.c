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

#include "led.h"
#include "beep.h"
#include "rc522.h"
#include "matrix.h"
#include "BH1750.h"
#include "ATK_MV1268D.h"

extern uint8_t lora;
static uint8_t wifi_data[8] = { 0x55, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0xBB };
extern uint8_t temp, humi;
extern int light;
extern int gas_value;
extern uint8_t flame;

void send_to_nextion_n_n(rt_device_t lcd_dev,const char* prefix,const char* suffix, const char *format, ...)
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

void RW1_thread1(void)
{
    OLED_Init();
    OLED_ShowChinese(1,1,0,16,1);
    OLED_ShowChinese(16,1,1,16,1);
    OLED_ShowChinese(32,1,2,16,1);
    OLED_ShowChinese(48,1,3,16,1);
    OLED_ShowChinese(64,1,4,16,1);
    OLED_ShowChinese(80,1,5,16,1);
    OLED_ShowChinese(96,1,6,16,1);
    OLED_ShowChinese(112,1,7,16,1);
    OLED_Refresh();
    flame_Init();

    uint8_t num = 0;



    const char* prefix2 = "page1.t2.txt=\"";
    const char* prefix4 = "page1.t4.txt=\"";
    const char* prefix6 = "page1.t6.txt=\"";
    const char* prefix8 = "page1.t8.txt=\"";
    const char* prefix10 = "page1.t10.txt=\"";
    const char* suffix = "\"";

    char flame_TRUEstate[] = "ture";
    char flame_FALSEstate[] = "false";


    while(1)
    {
/*
         if(num >= 5)
         {
             num = 0;
             send_to_nextion_n_n(lcd_dev, prefix2, suffix, "%d",temp);
             rt_thread_mdelay(2);
             send_to_nextion_n_n(lcd_dev, prefix4, suffix, "%d",humi);
             rt_thread_mdelay(2);
             send_to_nextion_n_n(lcd_dev, prefix6, suffix, "%d",light);
             rt_thread_mdelay(2);
             send_to_nextion_n_n(lcd_dev, prefix8, suffix, "%d",gas_value);
             rt_thread_mdelay(2);
             if(flame == 1)
             {
                send_to_nextion_n_n(lcd_dev, prefix10, suffix, "%s",flame_TRUEstate);
             }else {
                 send_to_nextion_n_n(lcd_dev, prefix10, suffix, "%s",flame_FALSEstate);
             }
         }
*/

        if(lora != 0)
        {
            set_Photovoltaic_panel_mode(lora,1);
            lora = 0;
        }

        if (Taskshutdown != 1) {

            return;
        }
        rt_thread_mdelay(100);
        num++;
    }
}




void task_1(void)
{
    Taskshutdown = 1;
    rt_mb_send(task1_thread_mailbox,(rt_ubase_t)RW1_thread1);
}


